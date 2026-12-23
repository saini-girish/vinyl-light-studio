#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <ArduinoJson.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "Config.h"

// Nanoleaf Shapes touch handler, v0.9.4.
// Primary input: touch-down from Nanoleaf's low-latency UDP touch stream,
// delivered to port 12345 after registering TouchEventsPort in the SSE request.
// Tiles 1 and 5 decide SHORT or LONG from release time; others trigger on touch-down.
// SSE gesture 0 (single tap) remains a fallback if UDP touch data is absent.
// Duplicate SSE events and native double-tap events are suppressed after a
// UDP contact; gestures are always bound to FIXED PHYSICAL panel IDs.
// This task only enqueues commands. Lighting APIs run in the existing main
// task, preserving v0.8.2 Hue synchronization and the website.
namespace NanoleafTouch {
  enum Status : uint8_t {
    STARTING=0, WIFI_OFFLINE, NO_CONFIG, CONNECTING, LISTENING,
    RECEIVED_TILE7, CONNECT_FAILED, HTTP_REJECTED, STREAM_DROPPED,
    MALFORMED_EVENT, BAD_FRAMING, TASK_FAILED
  };
  static std::atomic<uint8_t> status{STARTING};
  static std::atomic<bool> connected{false};
  static std::atomic<bool> udpListening{false};
  static std::atomic<uint32_t> udpDownEvents{0};
  static std::atomic<uint32_t> udpHoldEvents{0};
  static std::atomic<uint32_t> udpUpEvents{0};
  static std::atomic<uint32_t> suppressedDuplicates{0};
  static std::atomic<uint32_t> singleTouchActions{0};
  static std::atomic<int> lastUdpTouchType{-1};
  static std::atomic<int> lastUdpPanelId{-1};
  static std::atomic<uint32_t> handled{0};
  static std::atomic<uint32_t> pendingCount{0};
  static std::atomic<uint32_t> bedroomPendingCount{0};
  static std::atomic<uint32_t> bedroomHandled{0};
  // Global shortcuts use fixed physical NANOLEAF_PANEL_IDS positions;
  // changing the website honeycomb layout never remaps the gesture tiles.
  static std::atomic<uint32_t> candlePending{0};
  static std::atomic<uint32_t> carouselPending{0};
  static std::atomic<uint32_t> alt6Pending{0};
  static std::atomic<uint32_t> alt7Pending{0};
  static std::atomic<uint32_t> doubleTouchActions{0}; // legacy diagnostic
  static std::atomic<uint32_t> longPressActions{0};
  static std::atomic<uint32_t> shortPressActions{0};
  static std::atomic<uint32_t> tile1PendingCount{0};
  static std::atomic<uint32_t> tile2PendingCount{0};
  static std::atomic<uint32_t> tile4PendingCount{0};
  static std::atomic<uint32_t> tile3PendingCount{0};
  static std::atomic<uint32_t> tile5RestorePendingCount{0};
  static std::atomic<uint32_t> tile1Handled{0};
  static std::atomic<uint32_t> tile2Handled{0};
  static std::atomic<uint32_t> tile4Handled{0};
  static std::atomic<uint32_t> tile3Handled{0};
  static std::atomic<uint32_t> tile5RestoreHandled{0};
  static std::atomic<uint32_t> sseMessages{0};
  static std::atomic<uint32_t> reconnects{0};
  static std::atomic<uint32_t> malformed{0};
  static std::atomic<uint32_t> singlesSeen{0};
  static std::atomic<uint32_t> inferredDoubleTaps{0};
  static std::atomic<uint32_t> nativeDoubleTaps{0};
  static std::atomic<uint32_t> lastSingleGapMs{0};
  static std::atomic<uint32_t> pairsTooSlow{0};
  static std::atomic<int> lastPanelId{-1};
  static std::atomic<int> lastGesture{-1};
  static TaskHandle_t worker=nullptr;

  inline const char* statusText() {
    switch((Status)status.load()) {
      case WIFI_OFFLINE: return "Touch listener: ESP32 not on router Wi-Fi";
      case NO_CONFIG: return "Touch listener: Nanoleaf IP/token missing";
      case CONNECTING: return "Connecting to Nanoleaf SSE events";
      case LISTENING: return "Nanoleaf touch stream ready (single touch, tiles 1, 2, 3, 4, 5, 6, 7)";
      case RECEIVED_TILE7: return "Touch/long-press command recognized";
      case CONNECT_FAILED: return "Nanoleaf SSE TCP connection failed; retrying";
      case HTTP_REJECTED: return "Nanoleaf SSE returned non-200 HTTP; retrying";
      case STREAM_DROPPED: return "Nanoleaf SSE socket closed; reconnecting";
      case MALFORMED_EVENT: return "Nanoleaf touch JSON malformed; stream still running";
      case BAD_FRAMING: return "Nanoleaf SSE stream framing error; reconnecting";
      case TASK_FAILED: return "Touch listener task could not start";
      default: return "Nanoleaf touch listener starting";
    }
  }

  // Per-physical-tile contact state survives short SSE reconnects.
  // UDP Down/Hold/Up are tracked per tile, preventing duplicate hold actions.
  struct TapTracker {
    uint32_t lastAcceptedMs=0;
    uint32_t lastUdpEventMs=0;
    uint32_t lastSseSingleMs=0;
    bool udpPressed=false;
    // Consume the first SSE report for this UDP-triggered contact, even if
    // the user's hold lasts much longer than the usual debounce window.
    bool suppressNextSse=false;
    bool contactHandled=false;
    uint32_t contactDownMs=0;
    uint32_t lastLongMs=0;
  };
  static constexpr uint16_t UDP_TOUCH_PORT=12345;
  static constexpr uint32_t TOUCH_DEBOUNCE_MS=260;
  // Long press: 750ms without release, then one action per contact.
  static constexpr uint32_t LONG_PRESS_MS=750;
  static constexpr uint32_t SSE_DUPLICATE_MS=1700;
  static constexpr uint32_t SSE_NATIVE_DUPLICATE_MS=1050;
  static constexpr uint32_t STALE_CONTACT_MS=2500;

  // action 0=tile7 Kitchen SHORT / alternate #7 LONG, 1=tile6 Bedroom SHORT / alternate #1 LONG, 2=tile4 all OFF,
  // 3=tile1 beige, 4=tile2 enabled-room OFF, 5=tile5 restore album, 6=tile3 Nanoleaf-only OFF.
  inline int actionForPanel(int panel){
    return panel==(int)VLS_HUE_TOGGLE_PANEL_ID ? 0 :
      panel==(int)VLS_BEDROOM_TOGGLE_PANEL_ID ? 1 :
      panel==(int)NANOLEAF_PANEL_IDS[3] ? 2 :
      panel==(int)NANOLEAF_PANEL_IDS[0] ? 3 :
      panel==(int)NANOLEAF_PANEL_IDS[1] ? 4 :
      panel==(int)NANOLEAF_PANEL_IDS[4] ? 5 :
      panel==(int)NANOLEAF_PANEL_IDS[2] ? 6 : -1;
  }
  inline bool queueLong(TapTracker &t,uint32_t now,int action){
    if(action!=0 && action!=1 && action!=3 && action!=5)return false;
    if(t.contactHandled)return false;
    t.contactHandled=true;t.lastLongMs=now;t.lastAcceptedMs=now;
    if(action==3)candlePending.fetch_add(1);
    else if(action==5)carouselPending.fetch_add(1);
    else if(action==1)alt6Pending.fetch_add(1);
    else alt7Pending.fetch_add(1);
    longPressActions.fetch_add(1);
    status.store(RECEIVED_TILE7);
    return true;
  }
  inline bool queueTouch(TapTracker &tracker,uint32_t now,int action){
    if(tracker.lastAcceptedMs &&
       (uint32_t)(now-tracker.lastAcceptedMs)<TOUCH_DEBOUNCE_MS){
      suppressedDuplicates.fetch_add(1);return false;
    }
    tracker.lastAcceptedMs=now;
    switch(action){
      case 0:pendingCount.fetch_add(1);handled.fetch_add(1);break;
      case 1:bedroomPendingCount.fetch_add(1);bedroomHandled.fetch_add(1);break;
      case 2:tile4PendingCount.fetch_add(1);tile4Handled.fetch_add(1);break;
      case 3:tile1PendingCount.fetch_add(1);tile1Handled.fetch_add(1);break;
      case 4:tile2PendingCount.fetch_add(1);tile2Handled.fetch_add(1);break;
      case 5:tile5RestorePendingCount.fetch_add(1);tile5RestoreHandled.fetch_add(1);break;
      case 6:tile3PendingCount.fetch_add(1);tile3Handled.fetch_add(1);break;
      default:return false;
    }
    singleTouchActions.fetch_add(1);
    shortPressActions.fetch_add(1);
    status.store(RECEIVED_TILE7);
    return true;
  }
  // Fallback for devices/contacts that don't produce UDP touch data.
  // Ordinary SSE gesture 0 is a SINGLE fallback if the UDP contact is unavailable.
  // A true long press requires controller UDP touch-down/hold or up events.
  inline void dispatchJson(const String &body,TapTracker trackers[7]) {
    JsonDocument d;
    if(deserializeJson(d,body)){
      malformed.fetch_add(1);status.store(MALFORMED_EVENT);return;
    }
    JsonArrayConst events=d["events"].as<JsonArrayConst>();
    if(events.isNull())return;
    sseMessages.fetch_add(1);
    for(JsonObjectConst e:events) {
      const int panel=e["panelId"] | -1;
      const int gesture=e["gesture"] | -1;
      lastPanelId.store(panel);lastGesture.store(gesture);
      const int action=actionForPanel(panel);
      if(action<0)continue;
      TapTracker &t=trackers[action];
      const uint32_t now=millis();
      // A touch-down can precede its SSE gesture by an arbitrarily long hold.
      // Remember that UDP contact until its first SSE gesture, even if the
      // controller never sends a UDP release packet.
      const bool viaUdp=t.suppressNextSse ||
          (t.lastUdpEventMs && (uint32_t)(now-t.lastUdpEventMs)<SSE_DUPLICATE_MS);
      if(gesture==0){
        singlesSeen.fetch_add(1);t.lastSseSingleMs=now;
        // Do not interpret a held contact as a tap before touch-up.
        // If UDP goes missing altogether, use the normal SSE single-tap fallback.
        if(viaUdp){
          t.suppressNextSse=false;
          suppressedDuplicates.fetch_add(1);continue;
        }
        queueTouch(t,now,action);
      }else if(gesture==1){
        nativeDoubleTaps.fetch_add(1);
        // Double-tap no longer has a separate function. On devices with only
        // SSE double events, do not execute an accidental extra action.
        t.suppressNextSse=false;
      }
    }
  }

  // Documented touch UDP payload: 2-byte big-endian count followed by
  // 5-byte entries: panelId(2), type+strength(1), previousPanelId(2).
  // In byte 2, bit 7 is reserved, bits 6..4 are touch type and bits 3..0
  // are strength. Type 1=Down, 2=Hold, 3=Up, 0=Hover, 4=Swipe.
  // Ignore hover/swipes; one Down contact must not re-trigger on Hold.
  inline void dispatchTouchUdp(const uint8_t* data,size_t length,TapTracker trackers[7]){
    if(length<2)return;
    const size_t n=(size_t(data[0])<<8)|data[1];
    if(n==0 || n>32 || length!=2+5*n)return;
    for(size_t k=0;k<n;k++){
      const uint8_t* entry=data+2+k*5;
      const int panel=(int(entry[0])<<8)|entry[1];
      const int touchType=(entry[2]>>4)&0x07;
      const int action=actionForPanel(panel);
      if(action<0 || (touchType!=1 && touchType!=2 && touchType!=3))continue;
      lastUdpPanelId.store(panel);
      lastUdpTouchType.store(touchType);
      TapTracker &t=trackers[action];
      const uint32_t now=millis();
      const bool stale=t.lastUdpEventMs &&
          (uint32_t)(now-t.lastUdpEventMs)>STALE_CONTACT_MS;
      if(touchType==1){
        udpDownEvents.fetch_add(1);
        if(!t.udpPressed || stale){
          t.udpPressed=true;
          t.contactDownMs=now;t.contactHandled=false;
          t.suppressNextSse=true;
          if(action!=0 && action!=1 && action!=3 && action!=5){
            queueTouch(t,now,action);
            t.contactHandled=true;
          }
        }
      }else if(touchType==2){
        udpHoldEvents.fetch_add(1);
        if(!t.udpPressed && (stale || !t.lastUdpEventMs)){
          t.udpPressed=true;t.contactDownMs=now;t.contactHandled=false;
          t.suppressNextSse=true;
          if(action!=0 && action!=1 && action!=3 && action!=5){queueTouch(t,now,action);t.contactHandled=true;}
        }
        if((action==0 || action==1 || action==3 || action==5) && t.udpPressed && !t.contactHandled &&
           (uint32_t)(now-t.contactDownMs)>=LONG_PRESS_MS)
          queueLong(t,now,action);
      }else { // release: short action only if hold did not already fire
        udpUpEvents.fetch_add(1);
        if((action==0 || action==1 || action==3 || action==5) && t.udpPressed && !t.contactHandled){
          if((uint32_t)(now-t.contactDownMs)>=LONG_PRESS_MS)queueLong(t,now,action);
          else queueTouch(t,now,action);
        }
        t.contactHandled=true;t.udpPressed=false;
      }
      t.lastUdpEventMs=now;
    }
  }
  enum ParsePhase : uint8_t { HEADERS, SSE_RAW, CHUNK_SIZE, CHUNK_DATA, CHUNK_CR, CHUNK_LF };
  struct Decoder {
    ParsePhase phase=HEADERS;
    String headerLine,chunkLine,sseLine;
    bool validHttp=false,chunked=false;
    uint32_t bytesLeft=0;
    TapTracker *trackers;
    explicit Decoder(TapTracker t[7]):trackers(t) {}
    bool framingFailed=false,ended=false;

    inline void sseByte(char ch) {
      if(ch=='\n') {
        if(sseLine.endsWith("\r"))sseLine.remove(sseLine.length()-1);
        if(sseLine.startsWith("data:")) {
          String body=sseLine.substring(5);body.trim();
          if(body.length())dispatchJson(body,trackers);
        }
        sseLine="";
      } else if(sseLine.length()<2048) sseLine+=ch;
      else {sseLine="";malformed.fetch_add(1);}
    }

    inline void headerByte(char ch) {
      if(ch!='\n') {
        if(headerLine.length()<768)headerLine+=ch;
        else framingFailed=true;
        return;
      }
      headerLine.trim();
      if(headerLine.length()==0) {
        if(!validHttp){status.store(HTTP_REJECTED);framingFailed=true;return;}
        phase=chunked?CHUNK_SIZE:SSE_RAW;
        connected.store(true);
        status.store(LISTENING);
      } else {
        if(headerLine.startsWith("HTTP/"))
          validHttp=headerLine.indexOf(" 200 ")>=0 || headerLine.endsWith(" 200");
        String lower=headerLine;lower.toLowerCase();
        if(lower.startsWith("transfer-encoding:")&&lower.indexOf("chunked")>=0)
          chunked=true;
      }
      headerLine="";
    }

    inline void input(char ch) {
      switch(phase) {
        case HEADERS: headerByte(ch);break;
        case SSE_RAW: sseByte(ch);break;
        case CHUNK_SIZE:
          if(ch!='\n') {
            if(chunkLine.length()<64)chunkLine+=ch;
            else framingFailed=true;
            break;
          }
          chunkLine.trim();
          {
            int semicolon=chunkLine.indexOf(';');
            if(semicolon>=0)chunkLine=chunkLine.substring(0,semicolon);
            if(!chunkLine.length()){framingFailed=true;break;}
            char *end=nullptr;
            unsigned long n=strtoul(chunkLine.c_str(),&end,16);
            if(end==chunkLine.c_str()||*end!='\0'||n>1048576UL){framingFailed=true;break;}
            chunkLine="";
            if(n==0){ended=true;break;}
            bytesLeft=(uint32_t)n;phase=CHUNK_DATA;
          }
          break;
        case CHUNK_DATA:
          sseByte(ch);
          if(--bytesLeft==0)phase=CHUNK_CR;
          break;
        case CHUNK_CR:
          if(ch=='\r')phase=CHUNK_LF;
          else if(ch=='\n')phase=CHUNK_SIZE;
          else framingFailed=true;
          break;
        case CHUNK_LF:
          if(ch=='\n')phase=CHUNK_SIZE;
          else framingFailed=true;
          break;
      }
    }
  };

  inline void workerLoop(void*) {
    bool startedOnce=false;
    TapTracker trackers[7]; // independent histories for tiles 7, 6, 4, 1, 2, 5, 3 survive reconnects
    while(true) {
      connected.store(false);
      if(WiFi.status()!=WL_CONNECTED) {
        status.store(WIFI_OFFLINE);vTaskDelay(pdMS_TO_TICKS(1500));continue;
      }
      if(!strlen(NANOLEAF_IP)||!strlen(NANOLEAF_AUTH_TOKEN)) {
        status.store(NO_CONFIG);vTaskDelay(pdMS_TO_TICKS(3000));continue;
      }
      status.store(CONNECTING);
      if(startedOnce)reconnects.fetch_add(1);
      startedOnce=true;
      WiFiClient socket;
      if(!socket.connect(NANOLEAF_IP,16021,1800)) {
        status.store(CONNECT_FAILED);vTaskDelay(pdMS_TO_TICKS(2200));continue;
      }
      socket.setNoDelay(true);
      WiFiUDP touchUdp;
      const bool udpReady=touchUdp.begin(UDP_TOUCH_PORT)==1;
      udpListening.store(udpReady);
      String request=String("GET /api/v1/")+NANOLEAF_AUTH_TOKEN+
        "/events?id=4 HTTP/1.1\r\nHost: "+NANOLEAF_IP+
        ":16021\r\nAccept: text/event-stream\r\n"+
        "TouchEventsPort: 12345\r\nAccept-Encoding: identity\r\n"+
        "Cache-Control: no-cache\r\nConnection: keep-alive\r\n\r\n";
      if(socket.print(request)!=request.length()) {
        socket.stop();touchUdp.stop();udpListening.store(false);
        status.store(CONNECT_FAILED);
        vTaskDelay(pdMS_TO_TICKS(2200));continue;
      }
      Decoder parser(trackers);
      uint32_t startMs=millis();
      while(WiFi.status()==WL_CONNECTED) {
        // Drain UDP first: the action is queued at touch-down, not at release.
        // All decoding happens inside this task; no cross-task tracker races.
        if(udpReady){
          for(int packets=0;packets<8;packets++){
            const int available=touchUdp.parsePacket();
            if(available<=0)break;
            uint8_t payload[192];
            const int got=touchUdp.read(payload,sizeof(payload));
            if(got>0)dispatchTouchUdp(payload,(size_t)got,trackers);
          }
        }
        const uint32_t clockNow=millis();
        // Fire a long press at threshold, even if a controller emits only
        // touch-down and touch-up (no intermediate UDP HOLD packets).
        const int longActions[4]={0,1,3,5};
        for(int specialAction:longActions){
          TapTracker &t=trackers[specialAction];
          if(t.udpPressed && !t.contactHandled &&
             (uint32_t)(clockNow-t.contactDownMs)>=LONG_PRESS_MS){
            queueLong(t,clockNow,specialAction);
          }
          // Lost release recovery; a future touch-down must still be possible.
          if(t.udpPressed && (uint32_t)(clockNow-t.lastUdpEventMs)>5000UL){
            t.udpPressed=false;t.contactHandled=true;t.suppressNextSse=false;
          }
        }
        unsigned processed=0;
        while(socket.available()>0 && processed++<1024) {
          int v=socket.read();if(v<0)break;
          parser.input((char)v);
          if(parser.framingFailed||parser.ended)break;
        }
        if(parser.framingFailed||parser.ended) {
          if(status.load()!=HTTP_REJECTED)status.store(BAD_FRAMING);
          break;
        }
        if(!socket.connected()&&!socket.available()) {
          status.store(STREAM_DROPPED);break;
        }
        if(parser.phase==HEADERS && (uint32_t)(millis()-startMs)>10000UL) {
          status.store(HTTP_REJECTED);break;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
      }
      connected.store(false);
      udpListening.store(false);
      socket.stop();
      touchUdp.stop();
      vTaskDelay(pdMS_TO_TICKS(2200));
    }
  }

  inline bool begin() {
    if(worker)return true;
    BaseType_t result=xTaskCreatePinnedToCore(workerLoop,"vls_touch_sse",8192,
      nullptr,1,&worker,0);
    if(result!=pdPASS) {worker=nullptr;status.store(TASK_FAILED);return false;}
    return true;
  }
  inline bool consumeBedroomToggle() {
    uint32_t n=bedroomPendingCount.load();
    while(n>0){if(bedroomPendingCount.compare_exchange_weak(n,n-1))return true;}
    return false;
  }
  inline bool consumeToggle() {
    uint32_t n=pendingCount.load();
    while(n>0) {
      if(pendingCount.compare_exchange_weak(n,n-1))return true;
    }
    return false;
  }
  inline bool consumePending(std::atomic<uint32_t> &counter){
    uint32_t n=counter.load();
    while(n>0){if(counter.compare_exchange_weak(n,n-1))return true;}
    return false;
  }
  inline bool consumeAlternate6(){return consumePending(alt6Pending);}
  inline bool consumeAlternate7(){return consumePending(alt7Pending);}
  inline bool consumeCandlelight(){return consumePending(candlePending);}
  inline bool consumePaletteCarousel(){return consumePending(carouselPending);}
  inline bool consumeTile1Standby(){return consumePending(tile1PendingCount);}
  inline bool consumeTile2OffEnabled(){return consumePending(tile2PendingCount);}
  inline bool consumeTile4OffAll(){return consumePending(tile4PendingCount);}
  inline bool consumeTile3NanoOff(){return consumePending(tile3PendingCount);}
  inline bool consumeTile5Restore(){return consumePending(tile5RestorePendingCount);}
}
