#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "AlbumStore.h"
#include "StandbyStore.h"
#include "CandlelightStore.h"
#include "OrganicPulse.h"

// Nanoleaf local API, port 16021. Static colours and sound-independent
// individual organic breathing animations preserve the logical-to-physical IDs.
// Custom loops are executed by the Nanoleaf controller, not polled by ESP32.
namespace NanoleafBridge {
  static int lastHttpCode=0;
  static String lastMessage="Not yet connected";
  static String lastMode="standby";
  // Startup is an unknown device power state. Restore power once at boot,
  // and after any global OFF gesture, before applying the saved effects.
  // Avoid extra power writes on every later album selection.
  static bool powerRestoreRequired=true;
  inline bool credentialsPresent(){
    return WiFi.status()==WL_CONNECTED&&strlen(NANOLEAF_IP)&&strlen(NANOLEAF_AUTH_TOKEN);
  }
  inline bool configured(){
    if(!credentialsPresent())return false;
    for(int i=0;i<7;i++)if(NANOLEAF_PANEL_IDS[i]==0)return false;
    return true;
  }
  inline int request(const String &method,const String &suffix,const String &body,String *response=nullptr){
    if(!credentialsPresent()){lastMessage="Nanoleaf IP/token/Wi-Fi missing";lastHttpCode=0;return 0;}
    WiFiClient client;HTTPClient http;
    http.setConnectTimeout(2500);http.setTimeout(4000);
    String url=String("http://")+NANOLEAF_IP+":16021/api/v1/"+NANOLEAF_AUTH_TOKEN+suffix;
    if(!http.begin(client,url)){lastMessage="HTTP begin failed";lastHttpCode=-1;return -1;}
    if(method!="GET")http.addHeader("Content-Type","application/json");
    int code=(method=="GET")?http.GET():http.PUT(body);
    if(response&&code==200)*response=http.getString();
    lastHttpCode=code;
    lastMessage=(code>=200&&code<300)?"Nanoleaf request accepted":String("Nanoleaf HTTP ")+code;
    http.end();return code;
  }
  // Shapes local OpenAPI: physical power control is separate from effects.
  // Required because a dark panel must be powered ON before beige/album
  // effects become visible again. Do not confuse "off" with black RGB.
  inline bool setPower(bool turnOn){
    const int code=request("PUT","/state",turnOn?
      "{\"on\":{\"value\":true}}":
      "{\"on\":{\"value\":false}}");
    if(code<200||code>=300)return false;
    powerRestoreRequired=!turnOn;
    if(!turnOn){lastMode="off";lastMessage="Nanoleaf panels powered off";}
    return true;
  }
  inline bool ensurePoweredOn(){
    return !powerRestoreRequired || setPower(true);
  }
  inline String rgbFrame(uint16_t panelId,const String &hex){
    unsigned r=0,g=0,b=0;
    sscanf(hex.c_str(),"#%02x%02x%02x",&r,&g,&b);
    return String(panelId)+" 1 "+String(r)+" "+String(g)+" "+String(b)+" 0 10";
  }
  inline String brightnessScaledHex(const String &hex,uint8_t pct);
  inline bool apply(const String colors[7],const uint8_t* maximum=nullptr) {
    if(!configured()){lastMessage="Panel mapping/token incomplete";return false;}
    String animData="7";
    for(int i=0;i<7;i++)animData+=" "+rgbFrame(NANOLEAF_PANEL_IDS[i],
      maximum?brightnessScaledHex(colors[i],maximum[i]):colors[i]);
    JsonDocument d;
    JsonObject w=d["write"].to<JsonObject>();
    w["command"]="display";w["animType"]="static";w["animData"]=animData;
    w["loop"]=false;w["palette"].to<JsonArray>();
    String json;serializeJson(d,json);
    int code=request("PUT","/effects",json);
    if(code>=200&&code<300){lastMode="static";return true;}
    return false;
  }

  // v0.8.7: Upload ALL panel keyframes with ONE controller-side animation.
  // Each rank is separated by 2 Nanoleaf ticks (200ms). No repeat requests,
  // and no global power flicker before or after the visual transition.
  // Starting-colour frames use positive T (not T=-1) while panels are lit,
  // preventing the forced instantaneous snap that appeared as a flash.
  inline bool playSequencedEffect(const String shown[7],const String target[7],
                                 const uint8_t order[7],bool startBlack){
    if(!configured()){lastMessage="Panel mapping/token incomplete";return false;}
    uint8_t rank[7];
    for(int k=0;k<7;k++){
      if(order[k]>6){lastMessage="Invalid sequence panel";return false;}
      rank[order[k]]=k;
    }
    String animData;
    if(!animData.reserve(560)){lastMessage="Not enough memory for sequence";return false;}
    animData="7";
    for(int i=0;i<7;i++){
      unsigned fr=0,fg=0,fb=0,tr=0,tg=0,tb=0;
      if(sscanf(shown[i].c_str(),"#%02x%02x%02x",&fr,&fg,&fb)!=3 ||
         sscanf(target[i].c_str(),"#%02x%02x%02x",&tr,&tg,&tb)!=3){
        lastMessage="Invalid sequence RGB colour";return false;
      }
      animData+=" "+String(NANOLEAF_PANEL_IDS[i]);
      if(startBlack){
        // First frame starts from black instantly; it is already black.
        // Follow with a black hold and a 100ms fade to the target colour.
        const int count=rank[i]?3:2;
        animData+=" "+String(count)+" 0 0 0 0 -1";
        if(rank[i])animData+=" 0 0 0 0 "+String(rank[i]*2);
        animData+=" "+String(tr)+" "+String(tg)+" "+String(tb)+" 0 1";
      }else{
        // Hold the existing shade smoothly until this panel's turn, then
        // fade to the final shade. Positive first-frame T avoids an instant
        // reset to full brightness when coming from Organic Pulse.
        animData+=" 2 "+String(fr)+" "+String(fg)+" "+String(fb)+" 0 "+
          String(1+rank[i]*2);
        animData+=" "+String(tr)+" "+String(tg)+" "+String(tb)+" 0 1";
      }
    }
    JsonDocument d;
    JsonObject w=d["write"].to<JsonObject>();
    w["command"]="display";
    w["animType"]="custom";
    w["animData"]=animData;
    w["loop"]=false;
    w["colorType"]="HSB";
    w["palette"].to<JsonArray>();
    String json;serializeJson(d,json);
    const int code=request("PUT","/effects",json);
    if(code>=200 && code<300){lastMessage="Seven-panel fast animation accepted (HTTP "+String(code)+")";return true;}
    return false;
  }

  // v0.8.8: Transient brightness ripple for physical touch tiles 6 and 7.
  // One controller-side custom effect sends all seven tracks; every track
  // begins and ends at the unchanged album/standby RGB. This neither powers
  // the Nanoleaf controller off nor writes to the saved album or preferences.
  // delayRing = graph distance from the pressed tile (ON) or reverse (OFF).
  // Nanoleaf custom-effect transition times are 100 ms ticks.
  inline bool playHueTouchRipple(const String base[7],const uint8_t delayRing[7],
                                bool brightening){
    if(!configured()){lastMessage="Panel mapping/token incomplete";return false;}
    String animData;
    if(!animData.reserve(950)){lastMessage="Not enough RAM for Hue touch ripple";return false;}
    animData="7";
    for(int i=0;i<7;i++){
      unsigned r=0,g=0,b=0;
      if(sscanf(base[i].c_str(),"#%02x%02x%02x",&r,&g,&b)!=3){
        lastMessage="Invalid ripple RGB colour";return false;
      }
      // Brightness-only modulation keeps the RGB ratios; channels at 255
      // cannot be made brighter (physical saturation / API RGB limit).
      const float factor=brightening?1.55f:0.47f;
      const unsigned pr=(unsigned)min(255.0f,r*factor+0.5f);
      const unsigned pg=(unsigned)min(255.0f,g*factor+0.5f);
      const unsigned pb=(unsigned)min(255.0f,b*factor+0.5f);
      const uint8_t delay=delayRing[i]>6?6:delayRing[i];
      // No negative-time or black preload frames: a gentle baseline hold,
      // a 200ms peak/trough and a 300ms return to the exact original RGB.
      animData+=" "+String(NANOLEAF_PANEL_IDS[i])+" 3";
      animData+=" "+String(r)+" "+String(g)+" "+String(b)+" 0 "+String(1+2*delay);
      animData+=" "+String(pr)+" "+String(pg)+" "+String(pb)+" 0 2";
      animData+=" "+String(r)+" "+String(g)+" "+String(b)+" 0 3";
    }
    JsonDocument d;
    JsonObject w=d["write"].to<JsonObject>();
    w["command"]="display";
    w["animType"]="custom";
    w["animData"]=animData;
    w["loop"]=false;
    w["colorType"]="HSB";
    w["palette"].to<JsonArray>();
    String json;serializeJson(d,json);
    const int code=request("PUT","/effects",json);
    if(code>=200&&code<300){
      lastMessage=String("Hue ")+(brightening?"enable":"disable")+
        " Nanoleaf brightness ripple accepted (HTTP "+String(code)+")";
      return true;
    }
    return false;
  }

  // Seven source colours circulate smoothly, without altering album data.
  // 7 frames per panel x 1.8 s per shift = 12.6 s seamless cycle.
  inline bool playPaletteCarousel(const String colors[7],const uint8_t* maximum=nullptr){
    if(!configured()){lastMessage="Nanoleaf not configured";return false;}
    String animData="7";
    if(!animData.reserve(1800)){lastMessage="Carousel allocation failed";return false;}
    for(int panel=0;panel<7;panel++){
      animData+=" "+String(NANOLEAF_PANEL_IDS[panel])+" 7";
      for(int step=0;step<7;step++){
        const String c=maximum?brightnessScaledHex(colors[(panel-step+7)%7],maximum[panel]):colors[(panel-step+7)%7];
        unsigned r=0,g=0,b=0;
        if(sscanf(c.c_str(),"#%02x%02x%02x",&r,&g,&b)!=3)return false;
        animData+=" "+String(r)+" "+String(g)+" "+String(b)+" 0 18";
      }
    }
    JsonDocument d;JsonObject w=d["write"].to<JsonObject>();
    w["command"]="display";w["animType"]="custom";w["animData"]=animData;
    w["loop"]=true;w["colorType"]="HSB";w["palette"].to<JsonArray>();
    String json;serializeJson(d,json);
    const int code=request("PUT","/effects",json);
    if(code>=200 && code<300){lastMode="carousel";lastMessage="Palette Carousel running";return true;}
    return false;
  }

  inline String brightnessScaledHex(const String &hex,uint8_t pct){
    unsigned r=0,g=0,b=0;
    if(sscanf(hex.c_str(),"#%02x%02x%02x",&r,&g,&b)!=3)return hex;
    char out[8];
    const float v=constrain((int)pct,1,100)/100.0f;
    snprintf(out,sizeof(out),"#%02X%02X%02X",
      (unsigned)lroundf(r*v),(unsigned)lroundf(g*v),(unsigned)lroundf(b*v));
    return String(out);
  }
  inline bool applyMood(const String colors[7],const uint8_t brightness[7],
                        const String modes[7],const uint8_t periods[7],const uint8_t mins[7]){
    if(!configured())return false;
    bool animated=false;
    String animData="7";
    for(int i=0;i<7;i++){
      unsigned r=0,g=0,b=0;
      if(sscanf(colors[i].c_str(),"#%02x%02x%02x",&r,&g,&b)!=3)return false;
      const float level=constrain((int)brightness[i],1,100)*0.01f;
      const bool breath=modes[i]=="pulse";
      animated|=breath;
      animData+=" "+String(NANOLEAF_PANEL_IDS[i]);
      if(breath){
        animData+=" "+String(OrganicPulse::FRAME_COUNT);
        const int secs=constrain((int)periods[i],2,16);
        const int ticks=OrganicPulse::frameTicks(secs);
        for(int f=1;f<=OrganicPulse::FRAME_COUNT;f++){
          const float t=f*ticks*0.1f;
          const float v=level*OrganicPulse::multiplier(i,secs,mins[i],t);
          animData+=" "+String((int)lroundf(r*v))+" "+String((int)lroundf(g*v))+
            " "+String((int)lroundf(b*v))+" 0 "+String(ticks);
        }
      }else{
        animData+=" 1 "+String((int)lroundf(r*level))+" "+
          String((int)lroundf(g*level))+" "+String((int)lroundf(b*level))+" 0 10";
      }
    }
    JsonDocument d;JsonObject w=d["write"].to<JsonObject>();
    w["command"]="display";w["animType"]=animated?"custom":"static";
    w["animData"]=animData;w["loop"]=animated;
    if(animated)w["colorType"]="HSB";w["palette"].to<JsonArray>();
    String json;if(!json.reserve(animData.length()+180))return false;
    serializeJson(d,json);
    int code=request("PUT","/effects",json);
    if(code>=200 && code<300){lastMode=animated?"mood-pulse":"mood-static";return true;}
    return false;
  }
  inline bool applyCandlelightMood(){
    return ensurePoweredOn() && applyMood(CandlelightStore::nano,
      CandlelightStore::nanoBrightness,CandlelightStore::nanoModes,
      CandlelightStore::nanoPeriods,CandlelightStore::nanoMins);
  }
  inline bool setIdle(){return ensurePoweredOn() && applyMood(StandbyStore::nano,
    StandbyStore::nanoBrightness,StandbyStore::nanoModes,
    StandbyStore::nanoPeriods,StandbyStore::nanoMins);}
  inline bool pulse(const String colors[7], int cycleSeconds=8, int dimPercent=55,
                    const uint8_t* maximum=nullptr,const uint8_t* minimum=nullptr) {
    if(!configured()){lastMessage="Panel mapping/token incomplete";return false;}
    // Controller-side animation: one timeline, 48 frames per panel.
    // Fast settings use 0.5s fades / 24s loop; slow use 1s / 48s loop.
    // Distinct phases, independent pulse rates and intensity ranges produce
    // the unsynchronized effect. All 7 tracks loop seamlessly every 48s.
    // Sending ONE /effects request avoids continuous Wi-Fi traffic.
    cycleSeconds=constrain(cycleSeconds,2,16);
    dimPercent=constrain(dimPercent,30,85);
    String animData;
    if(!animData.reserve(11000)){
      lastMessage="Not enough RAM for Organic Pulse animation";
      return false;
    }
    animData="7";
    for(int i=0;i<7;i++){
      unsigned r=0,g=0,b=0;
      if(sscanf(colors[i].c_str(),"#%02x%02x%02x",&r,&g,&b)!=3){
        lastMessage="Invalid album RGB colour";return false;
      }
      animData+=" "+String(NANOLEAF_PANEL_IDS[i])+" "+String(OrganicPulse::FRAME_COUNT);
      for(int frame=1;frame<=OrganicPulse::FRAME_COUNT;frame++){
        const float frameTime=(float)frame*OrganicPulse::frameTicks(cycleSeconds)*0.1f;
        const float multiplier=(maximum&&minimum)?
          ((float)minimum[i]+((float)maximum[i]-(float)minimum[i])*
           (0.5f-0.5f*cosf(OrganicPulse::VLS_TWO_PI*(
              OrganicPulse::cycles(i,cycleSeconds)*frameTime/
              OrganicPulse::timelineSeconds(cycleSeconds)+OrganicPulse::PHASES[i]))))/100.0f:
          OrganicPulse::multiplier(i,cycleSeconds,dimPercent,frameTime);
        const int red=(int)lroundf(r*multiplier);
        const int green=(int)lroundf(g*multiplier);
        const int blue=(int)lroundf(b*multiplier);
        animData+=" "+String(red)+" "+String(green)+" "+String(blue)+" 0 "+String(OrganicPulse::frameTicks(cycleSeconds));
      }
    }
    JsonDocument d;
    JsonObject w=d["write"].to<JsonObject>();
    w["command"]="display";
    w["animType"]="custom";
    w["animData"]=animData;
    w["loop"]=true;
    w["colorType"]="HSB";
    w["palette"].to<JsonArray>();
    String json;
    if(!json.reserve(animData.length()+170)){
      lastMessage="Not enough RAM for Nanoleaf JSON";
      return false;
    }
    serializeJson(d,json);
    int code=request("PUT","/effects",json);
    if(code>=200&&code<300){
      lastMode="pulse";
      lastMessage="Organic Pulse accepted by Nanoleaf (HTTP "+String(code)+")";
      return true;
    }
    return false;
  }
  inline bool applyAlbum(int idx){
    if(!AlbumStore::validIndex(idx))return false;
    if(!ensurePoweredOn())return false;
    const AlbumStore::Record &r=AlbumStore::albums[idx];
    if(r.mode=="pulse" || r.mode=="rhythm") {
      if(pulse(r.colors,r.pulsePeriod,r.pulseMinPercent,r.nanoMax,r.nanoMin))return true;
      const String prior=lastMessage;
      const int rejectedCode=lastHttpCode;
      const bool fallback=apply(r.colors,r.nanoMax);
      lastMessage=prior+" (custom HTTP "+String(rejectedCode)+")"+(fallback?"; using static fallback":"; static fallback failed");
      return fallback;
    }
    return apply(r.colors,r.nanoMax);
  }
  inline int getLayout(String *out){return request("GET","/panelLayout/layout","",out);}
  inline int getEffectsList(String *out){return request("GET","/effects/effectsList","",out);}
  inline int getSelectedEffect(String *out){return request("GET","/effects/select","",out);}
}
