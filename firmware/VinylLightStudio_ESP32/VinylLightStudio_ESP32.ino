/*
 Vinyl Light Studio • ESP32-S3 firmware v1.0b — multi-tag NFC and alternative album palettes, single-touch tiles 1/2/3/4/5/6/7 with background Hue pulse task
 Freenove FNK0099K Board Lite | Arduino IDE 2 | ArduinoJson 7 library

 Example albums stay embedded as a permanent fallback. Album edits,
 additional albums and updated cover JPEGs are saved to LittleFS.
 Nanoleaf: individual seven-colour static effects OR per-panel custom
 asynchronous organic breathing animation, with no microphone or music detection.
 PN532 scans over software SPI on a dedicated FreeRTOS task.

 SECURITY: this is a private trusted LAN controller without web login.
 Do not port-forward or place on untrusted/public Wi-Fi. Never publish Config.h.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <esp_partition.h>
extern "C" {
#include <esp_littlefs.h>
}
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <Update.h>
#include <ArduinoJson.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include "Config.h"
#include "AlbumDatabase.h"
#include "CoverData.h"
#include "AlbumStore.h"
#include "TracklistStore.h"
#include "LayoutStore.h"
#include "StandbyStore.h"
#include "CandlelightStore.h"
#include "WebPage.h"
#include "NanoleafBridge.h"
#include "HueBridge.h"
#include "BedroomHue.h"
#include "NfcBridge.h"
#include "StorageMigrationPage.h"
#include "OtaPage.h"
#include "NanoleafTouch.h"
#include "SpotifyBridge.h"
#include "OutboundTlsGate.h"

// Backward compatibility: an older private Config.h may not yet define this
// NFC removal-debounce setting. Use 2.2 s unless explicitly configured.
#ifndef VLS_NFC_REMOVAL_DELAY_MS
#define VLS_NFC_REMOVAL_DELAY_MS 2200UL
#endif

static WebServer web(80);
// OTA9 first-boot guard: changing a 12MiB LittleFS partition to 9MiB
// invalidates the on-flash geometry. NEVER mount the older volume here.
// This independent NVS marker is set only after the user manually formats
// and successfully mounts the new filesystem in /storage-migration.
static bool vlsStorageMigrationPending = false;
static bool vlsOtaStorageInitialized(){
  Preferences p;
  if(!p.begin("vls_ota9", true))return false;
  const bool initialized=p.getBool("fs9_ready",false);
  p.end();
  return initialized;
}
static bool vlsMarkOtaStorageInitialized(){
  Preferences p;
  if(!p.begin("vls_ota9", false))return false;
  const bool saved=p.putBool("fs9_ready",true);
  p.end();
  return saved;
}

// Dual-slot OTA state; firmware changes do not write to LittleFS.
static bool otaUploading=false;
static bool otaUploadFailed=false;
static bool otaUploadComplete=false;
static size_t otaBytesReceived=0;
static size_t otaMaxBytes=0;
static String otaLastError="";
static uint32_t otaRestartAt=0;
static constexpr uint32_t VLS_OTA_SLOT_SIZE=0x300000;
static bool otaPasswordConfigured(){
  const String pass=String(VLS_OTA_PASSWORD);
  return pass.length()>=16 && pass!="CHANGE_THIS_TO_A_LONG_UNIQUE_PASSWORD";
}
static bool otaLayoutGood(){
  const esp_partition_t* a=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,nullptr);
  const esp_partition_t* b=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_1,nullptr);
  const esp_partition_t* fs=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
  return ESP.getFlashChipSize()==16777216UL && a && b && fs &&
         a->address==0x10000 && a->size==VLS_OTA_SLOT_SIZE &&
         b->address==0xD00000 && b->size==VLS_OTA_SLOT_SIZE &&
         fs->address==0x400000 && fs->size==0x900000;
}
static bool otaAuth(){return otaPasswordConfigured() && web.authenticate("ota",VLS_OTA_PASSWORD);}

static int currentIndex=-1;
// Explicit standby and physical OFF take priority over changing Spotify songs.
static bool spotifyStandby=false;
static void setSpotifyStandby(bool enabled){
  spotifyStandby=enabled;
  Preferences p;if(p.begin("vls_smanual",false)){p.putBool("hold",enabled);p.end();}
}
static int activeLightingIndex(){return currentIndex>=0?currentIndex:(spotifyStandby?-1:SpotifyBridge::currentSceneIndex());}
static bool stationMode=false;
static String apSSID;
// NFC selection is deliberately independent of manual website/touch actions.
// It changes only when a different confirmed tag appears, or the active tag
// has genuinely disappeared for the full removal-debounce interval.
static String nfcActiveUID,nfcCandidateUID;
static uint32_t nfcCandidateSince=0,nfcLastConfirmedAt=0;
static uint32_t nfcAlbumActivations=0,nfcRemovalStandbys=0;
static int nfcActiveAlbum=-1;
static bool nfcHuePending=false;
static unsigned long nfcHueNotBefore=0;
static int nfcHueAlbum=-1;
static uint32_t nfcTransitionGeneration=0;
static uint32_t nfcLastProcessAt=0;
// Global commands do NOT change saved Hue switch preferences.
// Keep a separate record of the most recently selected album: physicalOff()
// intentionally sets currentIndex=-1, so tile 5 needs independent history.
// This is RAM-only, not a LittleFS write or a database change.
static const char* lastGlobalGesture="none";
static int lastChosenAlbumIndex=-1;
static bool daddyHomeActive=false;
static int daddyRestoreIndex=-1;

// -1: original album colours; 0: hold 6; 1: hold 7.
static int activeAlternateSlot=-1;
static uint32_t alternateActivations=0;

// v0.7.9: Keep recurring Hue HTTPS traffic off the Arduino loopTask that
// serves HTTP clients. Only pulse scheduling moves to a background task.
// The existing HueBridge/BedroomHue algorithms, payloads, transitions,
// album persistence, and physical touch handlers remain unchanged.
//
// Both Hue modules use mutable String state and AlbumStore::albums. Serialize
// *all* Hue module accesses and album mutations with this mutex. Never make
// an HTTP /api/status handler wait for a potentially slow TLS request: it
// sends the latest main-task-owned snapshot instead.
static SemaphoreHandle_t hueStateMutex=nullptr;
static TaskHandle_t huePulseTask=nullptr;
static std::atomic<bool> hueMainWaiting{false};

struct HueStateSnapshot {
  bool kitchenEnabled=false, kitchenConfigured=false, kitchenPulseActive=false, kitchenPowerOff=false;
  String kitchenMessage;
  int kitchenHttpCode=0;
  bool bedroomEnabled=false, bedroomConfigured=false, bedroomPulseActive=false, bedroomPowerOff=false;
  String bedroomMessage;
  int bedroomHttpCode=0;
};
// This snapshot is exclusively read/written on Arduino's main loopTask.
static HueStateSnapshot hueCached;
struct HueToggleJob {
  bool pending=false,target=false,power=false;
  uint32_t nextAttempt=0;
  uint16_t attempts=0;
};
// Only the Arduino loopTask touches these jobs. A web handler can acknowledge
// a toggle promptly, then the loop sends TLS after its request RAM is freed.
static HueToggleJob kitchenToggleJob,bedroomToggleJob;

static void snapshotHueLocked(){
  hueCached.kitchenEnabled=HueBridge::enabled;
  hueCached.kitchenPowerOff=HueBridge::powerOff;
  hueCached.kitchenConfigured=HueBridge::configured();
  hueCached.kitchenPulseActive=HueBridge::enabled&&!HueBridge::currentlyIdle&&!HueBridge::powerOff;
  hueCached.kitchenMessage=HueBridge::lastMessage;
  hueCached.kitchenHttpCode=HueBridge::lastHttpCode;
  hueCached.bedroomEnabled=BedroomHue::enabled;
  hueCached.bedroomPowerOff=BedroomHue::powerOff;
  hueCached.bedroomConfigured=BedroomHue::configured();
  hueCached.bedroomPulseActive=BedroomHue::enabled&&!BedroomHue::idle&&!BedroomHue::powerOff;
  hueCached.bedroomMessage=BedroomHue::lastMessage;
  hueCached.bedroomHttpCode=BedroomHue::lastHttpCode;
}

// Main-task operations take priority after any already-in-flight HTTPS call.
// A main command may still wait for ONE outstanding Hue request, but ordinary
// status and album-cover GETs never need to take this blocking lock.
class HueMainGuard {
  bool locked=false;
public:
  HueMainGuard(){
    if(!hueStateMutex)return; // Safe fallback if task/mutex creation failed.
    hueMainWaiting.store(true, std::memory_order_release);
    locked=xSemaphoreTake(hueStateMutex,portMAX_DELAY)==pdTRUE;
    hueMainWaiting.store(false, std::memory_order_release);
  }
  ~HueMainGuard(){
    if(locked){snapshotHueLocked();xSemaphoreGive(hueStateMutex);}
  }
  HueMainGuard(const HueMainGuard&)=delete;
  HueMainGuard& operator=(const HueMainGuard&)=delete;
};

static void enqueueHueToggle(bool kitchen,bool desired,bool power=false){
  HueToggleJob &job=kitchen?kitchenToggleJob:bedroomToggleJob;
  job.pending=true;job.target=desired;job.power=power;job.attempts=0;
  job.nextAttempt=millis()+250;
}
static bool hueRetryable(const String &message){
  return message.indexOf("memory low")>=0 || message.indexOf("HTTPS busy")>=0;
}

static void huePulseWorker(void*){
  bool kitchenTurn=true;
  for(;;){
    // Alternate rooms: release the mutex between individual Hue HTTPS calls.
    // This prevents five actively pulsing lamps from indefinitely monopolizing
    // the state lock when the user changes albums or toggles a room.
    if(!hueMainWaiting.load(std::memory_order_acquire) &&
       xSemaphoreTake(hueStateMutex,pdMS_TO_TICKS(5))==pdTRUE){
      if(!hueMainWaiting.load(std::memory_order_acquire)){
        if(kitchenTurn)HueBridge::loop();
        else BedroomHue::loop();
        kitchenTurn=!kitchenTurn;
      }
      xSemaphoreGive(hueStateMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(30));
  }
}

static void writeHueStatusNonblocking(JsonDocument &d){
  // The worker may be inside a 10-second HTTPS request. Return cached data
  // immediately rather than delaying /api/status and the entire web server.
  if(hueStateMutex && xSemaphoreTake(hueStateMutex,0)==pdTRUE){
    snapshotHueLocked();
    xSemaphoreGive(hueStateMutex);
  }else if(!hueStateMutex){snapshotHueLocked();}
  d["hueEnabled"]=hueCached.kitchenEnabled;
  d["huePowerOff"]=hueCached.kitchenPowerOff;
  d["hueConfigured"]=hueCached.kitchenConfigured;
  d["hueMessage"]=hueCached.kitchenMessage;
  d["hueHttpCode"]=hueCached.kitchenHttpCode;
  d["hueBeigeOnDisable"]=true;
  d["huePulseActive"]=hueCached.kitchenPulseActive;
  d["bedroomEnabled"]=hueCached.bedroomEnabled;
  d["bedroomPowerOff"]=hueCached.bedroomPowerOff;
  d["bedroomConfigured"]=hueCached.bedroomConfigured;
  d["bedroomMessage"]=hueCached.bedroomMessage;
  d["bedroomHttpCode"]=hueCached.bedroomHttpCode;
  d["bedroomPulseActive"]=hueCached.bedroomPulseActive;
  d["hueTogglePending"]=kitchenToggleJob.pending;
  d["bedroomTogglePending"]=bedroomToggleJob.pending;
  if(kitchenToggleJob.pending)d["hueMessage"]="Kitchen Hue toggle queued; waiting for TLS memory";
  if(bedroomToggleJob.pending)d["bedroomMessage"]="Bedroom Hue toggle queued; waiting for TLS memory";
}

static void sendError(int code,const String &message){
  JsonDocument d;d["error"]=message;String s;serializeJson(d,s);
  web.send(code,"application/json",s);
}
static void sendOK(const String &additional=""){
  web.send(200,"application/json","{\"ok\":true"+additional+"}");
}
static bool getIndex(int &idx){
  String s=web.arg("index");if(!s.length()||s.length()>4)return false;
  for(size_t i=0;i<s.length();i++)if(!isDigit(s[i]))return false;
  idx=s.toInt();return AlbumStore::validIndex(idx);
}
static int uriCoverIndex(){
  String uri=web.uri();if(!uri.startsWith("/covers/")||!uri.endsWith(".jpg"))return -1;
  String n=uri.substring(8,uri.length()-4);
  if(n.length()<1||n.length()>4)return -1;
  for(size_t i=0;i<n.length();i++)if(!isDigit(n[i]))return -1;
  int idx=n.toInt();return AlbumStore::validIndex(idx)?idx:-1;
}
static void handleCover(){
  int i=uriCoverIndex();if(i<0){web.send(404);return;}
  if(AlbumStore::mounted&&LittleFS.exists(AlbumStore::coverPath(i))){
    File f=LittleFS.open(AlbumStore::coverPath(i),"r");
    if(!f){web.send(500);return;}
    // Avoid repeated JPEG transfers across multiple tabs and devices.
    // Uploaded art expires quickly; the uploader also changes the ?v= URL.
    web.sendHeader("Cache-Control","private, max-age=120");
    web.streamFile(f,"image/jpeg");f.close();return;
  }
  if(i<AlbumStore::BASE_COUNT){
    // Factory embedded art never changes; browsers should cache it.
    web.sendHeader("Cache-Control","public, max-age=86400");
    web.send_P(200,"image/jpeg",reinterpret_cast<PGM_P>(VLS_COVERS[i].data),VLS_COVERS[i].length);
    return;
  }
  web.send(404);
}
static bool creativeRipplePending=false;
static bool restoreCreativeAfterHueRipple();
// v0.8.7: one controller-side effect per Nanoleaf sequence.
// The Shapes controller performs ALL seven timed steps autonomously.
// No HTTP request is needed between panel transitions. The deterministic
// numerical-distance order follows the user's existing 1..7 arrangement.
// OFF is visually black (soft-off): this keeps the controller powered,
// eliminates power-cycle flashes, and permits tile 5 to wake from darkness.
namespace NanoSequence {
  enum Kind : uint8_t { NONE=0, OFF=1, STANDBY=2, ALBUM=3, HUE_RIPPLE=4, NFC_ALBUM=5, NFC_STANDBY=6 };
  static Kind kind=NONE;
  static uint8_t order[7]={0,1,2,3,4,5,6};
  static uint8_t pressed=0;
  static unsigned long finishAt=0;
  static unsigned long startedAt=0;
  // Six gaps of 200ms, with a final 100ms transition = <=1.4s of
  // panel motion. The controller, not the ESP32, owns this clock.
  static const unsigned long FINISH_WAIT_MS=1550;
  static int albumIndex=-1;
  static bool dark=false;
  static String shown[7];
  static String target[7];
  static uint32_t failures=0;
  static uint32_t accepted=0;
  static bool initialized=false;
  static uint8_t rippleTile=0;
  static bool rippleBrightening=true;
  static uint32_t rippleAccepted=0;
  static uint32_t rippleSkipped=0;
  static uint8_t rippleRings[7]={0};
  static uint16_t rippleDurationMs=0;


  static void beginCache(){
    if(initialized)return;
    for(int i=0;i<7;i++)shown[i]=NanoleafBridge::brightnessScaledHex(StandbyStore::nano[i],StandbyStore::nanoBrightness[i]);
    initialized=true;
  }
  static void cancel(){kind=NONE;}
  static void noteColors(const String colors[7],const uint8_t* maximum=nullptr){
    beginCache();for(int i=0;i<7;i++)shown[i]=maximum?
      NanoleafBridge::brightnessScaledHex(colors[i],maximum[i]):colors[i];dark=false;
  }
  static void noteOff(){dark=true;}
  static void fillOrder(uint8_t physicalTile,bool turnOn){
    uint8_t n=0;
    const int center=(int)physicalTile-1;
    const int maxDist=max(center,6-center);
    if(turnOn){
      // ON: centre first, then lower-numbered before higher-numbered peer.
      for(int dist=0;dist<=maxDist;dist++){
        int lo=center-dist,hi=center+dist;
        if(lo>=0 && lo<7)order[n++]=(uint8_t)lo;
        if(dist>0 && hi>=0 && hi<7)order[n++]=(uint8_t)hi;
      }
    }else{
      // OFF: farthest first; deterministic ties = lower number first.
      for(int dist=maxDist;dist>=0;dist--){
        int lo=center-dist,hi=center+dist;
        if(lo>=0 && lo<7)order[n++]=(uint8_t)lo;
        if(dist>0 && hi>=0 && hi<7)order[n++]=(uint8_t)hi;
      }
    }
  }
  // NFC-specific fixed reveal order: 1, 7, 6, 2, 5, 4, 3.
  // Reuse v0.8.7's one-request Nanoleaf controller animation.
  static bool startNfc(bool toAlbum,int idx=-1){
    cancel();beginCache();
    const uint8_t nfcOrder[7]={0,6,5,1,4,3,2};
    for(int i=0;i<7;i++)order[i]=nfcOrder[i];
    pressed=0;albumIndex=toAlbum?idx:-1;
    if(toAlbum&&!AlbumStore::validIndex(idx))return false;
    for(int i=0;i<7;i++)target[i]=toAlbum?
      NanoleafBridge::brightnessScaledHex(AlbumStore::albums[idx].colors[i],AlbumStore::albums[idx].nanoMax[i]):
      NanoleafBridge::brightnessScaledHex(StandbyStore::nano[i],StandbyStore::nanoBrightness[i]);
    const bool wasDark=dark;
    if(NanoleafBridge::powerRestoreRequired&&!NanoleafBridge::ensurePoweredOn()){
      failures++;return false;
    }
    if(!NanoleafBridge::playSequencedEffect(shown,target,order,wasDark)){
      failures++;Serial.println("NFC Nanoleaf sequence rejected: "+NanoleafBridge::lastMessage);return false;
    }
    accepted++;kind=toAlbum?NFC_ALBUM:NFC_STANDBY;
    startedAt=millis();finishAt=startedAt+FINISH_WAIT_MS;
    for(int i=0;i<7;i++)shown[i]=target[i];
    dark=false;
    NanoleafBridge::lastMode="sequence";
    Serial.println(toAlbum?"NFC album animation: 1 7 6 2 5 4 3":"NFC standby animation: 1 7 6 2 5 4 3");
    return true;
  }
  // A ripple follows the ACTUAL saved honeycomb connectivity, not simply
  // logical tile numbers. Graph-distance rings automatically track the
  // seven positions in Configure -> Rearrange panels. Equal-distance panels
  // illuminate/dim together, creating a smooth outward/inward wave.
  static bool startHueRipple(uint8_t physicalTile,bool brighten){
    beginCache();
    if(physicalTile<1 || physicalTile>7 || kind!=NONE || dark ||
       NanoleafBridge::powerRestoreRequired || !NanoleafBridge::configured()){
      rippleSkipped++;
      return false;
    }
    const int center=(int)physicalTile-1;
    uint8_t dist[7]={255,255,255,255,255,255,255};
    dist[center]=0;
    // Breadth-first relaxation works for the connected seven-tile graph.
    for(int pass=0;pass<7;pass++){
      bool changed=false;
      for(int i=0;i<7;i++){
        if(dist[i]==255)continue;
        for(int j=0;j<7;j++){
          if(LayoutStore::adjacent(LayoutStore::cells[i],LayoutStore::cells[j]) &&
             dist[j]>dist[i]+1){dist[j]=dist[i]+1;changed=true;}
        }
      }
      if(!changed)break;
    }
    uint8_t maxDist=0;
    for(int i=0;i<7;i++){
      if(dist[i]==255){rippleSkipped++;return false;}
      if(dist[i]>maxDist)maxDist=dist[i];
    }
    for(int i=0;i<7;i++)rippleRings[i]=brighten?dist[i]:maxDist-dist[i];
    if(!NanoleafBridge::playHueTouchRipple(shown,rippleRings,brighten)){
      failures++;
      Serial.println("Hue touch ripple rejected: "+NanoleafBridge::lastMessage);
      return false;
    }
    rippleAccepted++;
    rippleTile=physicalTile;
    rippleBrightening=brighten;
    albumIndex=currentIndex;
    kind=HUE_RIPPLE;
    pressed=physicalTile;
    startedAt=millis();
    // Last ring: (1 + 2 * maxDist) + 2 + 3 ticks, plus buffer.
    rippleDurationMs=(uint16_t)((6+2*maxDist)*100);
    finishAt=startedAt+rippleDurationMs+180;
    Serial.printf("Tile %u Hue %s: Nanoleaf %s brightness ripple, ~%u ms\n",
      physicalTile,brighten?"ON":"OFF",brighten?"outward":"inward",
      (unsigned)rippleDurationMs);
    return true;
  }
  static void start(uint8_t physicalTile,Kind nextKind,int idx=-1){
    cancel();beginCache();
    pressed=physicalTile;albumIndex=idx;
    const bool turnOn=nextKind!=OFF;
    fillOrder(physicalTile,turnOn);
    if(!turnOn && dark){
      // Already visually OFF; do not restart or flash the display.
      return;
    }
    bool hadDark=dark;
    for(int i=0;i<7;i++){
      target[i]=(nextKind==STANDBY || (nextKind==ALBUM&&!AlbumStore::validIndex(idx))) ?
        NanoleafBridge::brightnessScaledHex(StandbyStore::nano[i],StandbyStore::nanoBrightness[i]) :
        (nextKind==ALBUM?
         NanoleafBridge::brightnessScaledHex(AlbumStore::albums[idx].colors[i],AlbumStore::albums[idx].nanoMax[i]):
         String("#000000"));
    }
    // A previous true power OFF from an older firmware may require a one-time
    // wakeup. Normal v0.8.7 operation never cycles power for touch gestures.
    if(turnOn && NanoleafBridge::powerRestoreRequired &&
       !NanoleafBridge::ensurePoweredOn()){
      failures++;return;
    }
    if(!NanoleafBridge::playSequencedEffect(shown,target,order,hadDark)){
      failures++;
      Serial.printf("Nanoleaf sequence rejected: %s\n",NanoleafBridge::lastMessage.c_str());
      return;
    }
    accepted++;
    kind=nextKind;
    startedAt=millis();
    finishAt=startedAt+FINISH_WAIT_MS;
    if(!turnOn){
      dark=true;
      NanoleafBridge::lastMode="off"; // visually black, controller stays ON
    }else{
      dark=false;
      NanoleafBridge::lastMode="sequence";
    }
    // Cache the target without replacing the physical panel animation.
    for(int i=0;i<7;i++)shown[i]=target[i];
    Serial.printf("Nanoleaf fast sequence: tile %u %s; order:",physicalTile,
      nextKind==OFF?"OFF":nextKind==STANDBY?"STANDBY":"ALBUM");
    for(int k=0;k<7;k++)Serial.printf(" %u",(unsigned)order[k]+1);
    Serial.println();
  }
  static void loop(){
    if(kind==NONE || (int32_t)(millis()-finishAt)<0)return;
    const Kind finished=kind;
    kind=NONE; // do not replay sequences; controller ends at target colours
    // Only Organic Pulse needs a new effect. Static, standby and black stay
    // exactly at the final colour without another request or power flash.
    if(finished==HUE_RIPPLE && !creativeRipplePending){
      if(restoreCreativeAfterHueRipple())return;
      // Restoring Organic Pulse requires a fresh effect write. Static and
      // standby need NO write: the ripple's final frame was already the
      // original palette. Avoiding unnecessary writes prevents flicker.
      if(currentIndex==albumIndex && AlbumStore::validIndex(albumIndex)){
        const auto &r=AlbumStore::albums[albumIndex];
        if(r.mode=="pulse" || r.mode=="rhythm"){
          bool ok;
          if(activeAlternateSlot>=0 && activeAlternateSlot<AlbumStore::ALTERNATE_SLOTS &&
             r.alternatives[activeAlternateSlot].enabled){
            ok=NanoleafBridge::pulse(r.alternatives[activeAlternateSlot].nanoleaf,
                                     r.pulsePeriod,r.pulseMinPercent,
                                     r.alternatives[activeAlternateSlot].nanoMax,
                                     r.alternatives[activeAlternateSlot].nanoMin);
          }else ok=NanoleafBridge::applyAlbum(albumIndex);
          if(!ok)failures++;
        }else NanoleafBridge::lastMode="static";
      }else if(currentIndex<0){
        bool pulse=false;
        for(int i=0;i<7;i++)if(StandbyStore::nanoModes[i]=="pulse")pulse=true;
        if(pulse)NanoleafBridge::setIdle();
        else NanoleafBridge::lastMode="standby";
      }
    }else if((finished==ALBUM||finished==NFC_ALBUM) && AlbumStore::validIndex(albumIndex)){
      const auto &r=AlbumStore::albums[albumIndex];
      if(r.mode=="pulse" || r.mode=="rhythm"){
        if(!NanoleafBridge::applyAlbum(albumIndex))failures++;
      }else NanoleafBridge::lastMode="static";
    }else if(finished==STANDBY||finished==NFC_STANDBY){
      // Resume per-panel brightness/pulse settings after the timed reveal.
      bool pulse=false;
      for(int i=0;i<7;i++)if(StandbyStore::nanoModes[i]=="pulse")pulse=true;
      if(pulse && !NanoleafBridge::setIdle())failures++;
      else NanoleafBridge::lastMode="standby";
    }else if(finished==OFF){
      NanoleafBridge::lastMode="off";
    }
  }
  static void writeStatus(JsonDocument &d){
    d["nanoSequenceActive"]=(kind!=NONE);
    d["nanoSequenceTile"]=pressed;
    d["nanoSequenceStep"]=(kind==NONE?7:(uint8_t)min((unsigned long)7,(millis()-startedAt)/200+1));
    d["nanoSequenceFailures"]=failures;
    d["nanoSequenceAccepted"]=accepted;
    d["nanoSequenceSoftOff"]=true;
    d["nanoSequenceDurationMs"]=1400;
    d["nanoSequenceOrderMode"]="fixed";
    d["nanoSequenceVisuallyOff"]=dark;
    d["hueTouchRippleActive"]=(kind==HUE_RIPPLE);
    d["hueTouchRippleLastTile"]=rippleTile;
    d["hueTouchRippleDirection"]=rippleBrightening?"outward-brighten":"inward-dim";
    d["hueTouchRippleAccepted"]=rippleAccepted;
    d["hueTouchRippleSkipped"]=rippleSkipped;
    d["hueTouchRippleDurationMs"]=rippleDurationMs;

    JsonArray a=d["nanoSequenceOrder"].to<JsonArray>();
    for(int i=0;i<7;i++)a.add(order[i]+1);
  }
}

// Reversible, controller-side creative effects. Touch and website share this path.
namespace CreativeMode {
  enum Mode:uint8_t { NORMAL=0, CANDLELIGHT=1, CAROUSEL=2 };
  static Mode mode=NORMAL, pending=NORMAL;
  static bool awaitingRipple=false;
  static unsigned long handoffAt=0;
  static uint32_t activated=0,failed=0;
  static const char* name(){return mode==CANDLELIGHT?"candlelight":mode==CAROUSEL?"carousel":"normal";}
  static void interrupt(){
    mode=NORMAL;pending=NORMAL;awaitingRipple=false;creativeRipplePending=false;
    HueMainGuard guard;
    HueBridge::stopCandlelight();BedroomHue::stopCandlelight();
  }
  static void restoreNormal(){
    const int idx=activeLightingIndex();
    if(AlbumStore::validIndex(idx)){
      NanoleafBridge::applyAlbum(idx);
      NanoSequence::noteColors(AlbumStore::albums[idx].colors,AlbumStore::albums[idx].nanoMax);
    }else{
      NanoleafBridge::setIdle();NanoSequence::noteColors(StandbyStore::nano,StandbyStore::nanoBrightness);
    }
    HueMainGuard guard;
    if(HueBridge::enabled){
      if(AlbumStore::validIndex(idx))HueBridge::applyAlbum(idx);
      else HueBridge::sendBeige();
    }
    if(BedroomHue::enabled){
      if(AlbumStore::validIndex(idx))BedroomHue::applyAlbum(idx);
      else BedroomHue::sendBeige();
    }
  }
  static void applyPending(){
    awaitingRipple=false;creativeRipplePending=false;
    const Mode next=pending;
    pending=NORMAL;
    if(next==NORMAL){mode=NORMAL;restoreNormal();return;}
    bool ok=false;
    if(next==CANDLELIGHT){
      ok=NanoleafBridge::applyCandlelightMood();
      if(ok){NanoSequence::noteColors(CandlelightStore::nano,CandlelightStore::nanoBrightness);
        HueMainGuard guard;
        if(HueBridge::enabled)HueBridge::applyCandlelight();
        if(BedroomHue::enabled)BedroomHue::applyCandlelight();
      }
    }else{
      const int idx=activeLightingIndex();
      String cols[7];
      for(int i=0;i<7;i++)cols[i]=AlbumStore::validIndex(idx)?AlbumStore::albums[idx].colors[i]:StandbyStore::nano[i];
      ok=NanoleafBridge::playPaletteCarousel(cols,AlbumStore::validIndex(idx)?AlbumStore::albums[idx].nanoMax:StandbyStore::nanoBrightness);
      if(ok)NanoSequence::noteColors(cols,AlbumStore::validIndex(idx)?AlbumStore::albums[idx].nanoMax:StandbyStore::nanoBrightness);
    }
    if(ok){
      if(next==CAROUSEL && mode==CANDLELIGHT){
        const int idx=activeLightingIndex();
        // Restore Hue AFTER the Nanoleaf carousel has started; avoid a long
        // HTTPS wait between ripple completion and the visual transition.
        HueMainGuard guard;
        HueBridge::stopCandlelight();BedroomHue::stopCandlelight();
        if(HueBridge::enabled){
          if(AlbumStore::validIndex(idx))HueBridge::applyAlbum(idx);
          else HueBridge::sendBeige();
        }
        if(BedroomHue::enabled){
          if(AlbumStore::validIndex(idx))BedroomHue::applyAlbum(idx);
          else BedroomHue::sendBeige();
        }
      }
      mode=next;activated++;
    }else {failed++;mode=NORMAL;restoreNormal();}
  }
  static bool toggle(Mode requested,uint8_t tile){
    if(!NanoleafBridge::configured())return false;
    // Same brightness ripple as the Hue touch switches, with outward brighten
    // on activation and inward dim on the second press to restore original scene.
    const bool turningOff=(mode==requested && !awaitingRipple);
    // Creative modes deliberately return to the album's original palette.
    activeAlternateSlot=-1;
    pending=turningOff?NORMAL:requested;
    const bool brighten=!turningOff;
    NanoSequence::cancel();
    const bool ripple=NanoSequence::startHueRipple(tile,brighten);
    if(ripple){creativeRipplePending=true;awaitingRipple=true;handoffAt=millis()+NanoSequence::rippleDurationMs+220UL;}
    else {applyPending();}
    return true;
  }
  static void loop(){
    if(awaitingRipple && (int32_t)(millis()-handoffAt)>=0){
      NanoSequence::cancel();
      applyPending();
    }
  }
  static void write(JsonDocument &d){
    d["creativeMode"]=name();d["creativePending"]=awaitingRipple;
    d["creativeModeActivations"]=activated;d["creativeModeFailures"]=failed;
  }
 }
// Reinstall the active creative effect after a tile 6/7 brightness ripple.
static bool restoreCreativeAfterHueRipple(){
  if(CreativeMode::awaitingRipple)return false;
  if(CreativeMode::mode==CreativeMode::CANDLELIGHT){
    const bool ok=NanoleafBridge::applyCandlelightMood();
    if(ok)NanoSequence::noteColors(CandlelightStore::nano,CandlelightStore::nanoBrightness);
    return ok;
  }
  if(CreativeMode::mode==CreativeMode::CAROUSEL){
    const int idx=activeLightingIndex();
    String colors[7];
    for(int i=0;i<7;i++)colors[i]=AlbumStore::validIndex(idx)?AlbumStore::albums[idx].colors[i]:StandbyStore::nano[i];
    const bool ok=NanoleafBridge::playPaletteCarousel(colors,AlbumStore::validIndex(idx)?AlbumStore::albums[idx].nanoMax:StandbyStore::nanoBrightness);
    if(ok)NanoSequence::noteColors(colors,AlbumStore::validIndex(idx)?AlbumStore::albums[idx].nanoMax:StandbyStore::nanoBrightness);
    return ok;
  }
  return false;
}

static bool applyAlternateAlbum(int slot){
  if(!AlbumStore::validIndex(currentIndex)||slot<0||slot>=AlbumStore::ALTERNATE_SLOTS)return false;
  const auto &r=AlbumStore::albums[currentIndex];
  if(!r.alternatives[slot].enabled){
    Serial.printf("Alternate palette for hold tile %d not configured on album %d\n",slot?7:6,currentIndex);
    return false;
  }
  CreativeMode::interrupt();
  NanoSequence::cancel();
  if(!NanoleafBridge::configured())return false;
  if(!NanoleafBridge::ensurePoweredOn())return false;
  const auto &a=r.alternatives[slot];
  const bool ok=r.mode=="pulse"?
    NanoleafBridge::pulse(a.nanoleaf,r.pulsePeriod,r.pulseMinPercent,a.nanoMax,a.nanoMin):
    NanoleafBridge::apply(a.nanoleaf,a.nanoMax);
  if(!ok){Serial.println("Alternate Nanoleaf palette failed: "+NanoleafBridge::lastMessage);return false;}
  NanoSequence::noteColors(a.nanoleaf,a.nanoMax);
  activeAlternateSlot=slot;
  alternateActivations++;
  {
    HueMainGuard guard;
    if(HueBridge::enabled&&!HueBridge::applyAlternative(currentIndex,slot))Serial.println(HueBridge::lastMessage);
    if(BedroomHue::enabled&&!BedroomHue::applyAlternative(currentIndex,slot))Serial.println(BedroomHue::lastMessage);
  }
  Serial.printf("Alternative colour scheme for tile %d active on album %d\n",slot?7:6,currentIndex);
  return true;
}
static bool selectAlbum(int idx,bool applyNanoleaf=true){
  daddyHomeActive=false;
  if(!AlbumStore::validIndex(idx))return false;
  setSpotifyStandby(false);
  activeAlternateSlot=-1;
  nfcHuePending=false; // Manual selection takes priority over NFC's pending Hue handoff.
  CreativeMode::interrupt();
  if(applyNanoleaf)NanoSequence::cancel();
  currentIndex=idx;
  lastChosenAlbumIndex=idx;
  const auto &r=AlbumStore::albums[idx];
  Serial.printf("Selected [%d] %s — %s (%s, pulse=%ds, min=%d%%)\n",
    idx,r.artist.c_str(),r.title.c_str(),r.mode.c_str(),r.pulsePeriod,r.pulseMinPercent);
  if(applyNanoleaf && NanoleafBridge::configured()) {
    const bool accepted=NanoleafBridge::applyAlbum(idx);
    if(accepted)NanoSequence::noteColors(r.colors,r.nanoMax);
    if(!accepted || (r.mode=="pulse" && NanoleafBridge::lastMode!="pulse"))
      Serial.println(NanoleafBridge::lastMessage);
  }
  {
    HueMainGuard guard;
    if(HueBridge::enabled && !HueBridge::applyAlbum(idx))
      Serial.println(HueBridge::lastMessage);
    if(BedroomHue::enabled && !BedroomHue::applyAlbum(idx))
      Serial.println(BedroomHue::lastMessage);
  }
  return true;
}
static void clearAlbum(bool applyNanoleaf=true){
  daddyHomeActive=false;
  activeAlternateSlot=-1;
  nfcHuePending=false;
  CreativeMode::interrupt();
  if(applyNanoleaf)NanoSequence::cancel();
  currentIndex=-1;Serial.println("Standby — saved palette");
  if(applyNanoleaf&&NanoleafBridge::configured()){
    if(!NanoleafBridge::setIdle())Serial.println(NanoleafBridge::lastMessage);
    else NanoSequence::noteColors(StandbyStore::nano,StandbyStore::nanoBrightness);
  }
  {
    HueMainGuard guard;
    if(HueBridge::enabled && !HueBridge::setIdle())
      Serial.println(HueBridge::lastMessage);
    if(BedroomHue::enabled && !BedroomHue::setIdle())
      Serial.println(BedroomHue::lastMessage);
  }
  if(!spotifyStandby)SpotifyBridge::requestReapply();
}
// Touch physical tile 4: OFF means genuine power-off, not the usual
// steady beige. Includes disabled rooms, but never flips Hue preference bits.
// Daddy's Home is a temporary global beige override; no AlbumStore writes.
static void daddyHome(bool enabled){
  if(enabled){
    if(daddyHomeActive)return;
    daddyRestoreIndex=currentIndex;
    daddyHomeActive=true;
    CreativeMode::interrupt();NanoSequence::cancel();nfcHuePending=false;
    currentIndex=-1;
    String beige[7];for(int i=0;i<7;i++)beige[i]="#DCCCB7";
    if(NanoleafBridge::configured()){
      NanoleafBridge::ensurePoweredOn();
      if(!NanoleafBridge::apply(beige))Serial.println("Daddy's Home: Nanoleaf beige request failed");
    }
    {
      HueMainGuard guard;
      const String beige="#DCCCB7";
      if(HueBridge::configured()){
        HueBridge::stopPulse();
        if(!HueBridge::applyPair(beige,beige,450))Serial.println("Daddy's Home: Kitchen beige failed");
      }
      if(BedroomHue::configured()){
        BedroomHue::stopPulse();
        String colors[3]={beige,beige,beige};
        if(!BedroomHue::applyThree(colors,450))Serial.println("Daddy's Home: Bedroom beige failed");
      }
    }
  }else{
    if(!daddyHomeActive)return;
    daddyHomeActive=false;
    if(AlbumStore::validIndex(daddyRestoreIndex))selectAlbum(daddyRestoreIndex);
    else clearAlbum();
    daddyRestoreIndex=-1;
    // A disabled room should resume its usual steady beige state.
    HueMainGuard guard;
    if(!HueBridge::enabled)HueBridge::sendBeige();
    if(!BedroomHue::enabled)BedroomHue::sendBeige();
  }
}
static void physicalOff(bool includeDisabledHue,bool applyNanoleaf=true){
  setSpotifyStandby(true);
  daddyHomeActive=false;
  activeAlternateSlot=-1;
  nfcHuePending=false;
  if(applyNanoleaf)NanoSequence::cancel();
  currentIndex=-1;
  if(applyNanoleaf){
    if(!NanoleafBridge::setPower(false))
      Serial.println("Global gesture: Nanoleaf OFF failed: "+NanoleafBridge::lastMessage);
    else NanoSequence::noteOff();
  }
  {
    HueMainGuard guard;
    if((includeDisabledHue||HueBridge::enabled)&&!HueBridge::sendOff())
      Serial.println("Global gesture: Kitchen Hue OFF failed: "+HueBridge::lastMessage);
    if((includeDisabledHue||BedroomHue::enabled)&&!BedroomHue::sendOff())
      Serial.println("Global gesture: Bedroom Hue OFF failed: "+BedroomHue::lastMessage);
  }
}
// Touch physical tile 5: bring back the last selected album with its
// original static/Organic Pulse colours. Enabled Hue rooms follow the album;
// disabled Hue rooms are restored to their regular powered-ON beige standby
// (they were normally lit beige before the global OFF command). We never
// change the stored switch preferences or modify the saved album database.
static void restoreLastChosenAlbum(bool applyNanoleaf=true){
  const int index=lastChosenAlbumIndex;
  if(AlbumStore::validIndex(index)){
    selectAlbum(index,applyNanoleaf);
    Serial.printf("Tile 5 restore -> album %d and normal Hue room states\n",index);
  }else{
    // No prior album since boot (or the record was deleted): use standby.
    clearAlbum(applyNanoleaf);
    Serial.println("Tile 5 restore -> no previous album, beige standby");
  }
  // selectAlbum()/clearAlbum() act only on enabled Hue rooms. However a
  // disabled room was physically powered off by tile 4 too: re-light it in
  // normal steady beige without turning its Hue preference switch ON.
  {
    HueMainGuard guard;
    if(!HueBridge::enabled && !HueBridge::sendBeige())
      Serial.println("Tile 5 restore: Kitchen beige failed: "+HueBridge::lastMessage);
    if(!BedroomHue::enabled && !BedroomHue::sendBeige())
      Serial.println("Tile 5 restore: Bedroom beige failed: "+BedroomHue::lastMessage);
  }
}
// Stage Nanoleaf first, then Hue only AFTER the seven-panel animation.
// Hue processing uses the same existing main-task guard (worker priority) and
// does not change saved Hue switch positions or album settings.
static void nfcBeginTransition(int album){
  activeAlternateSlot=-1;
  CreativeMode::interrupt();
  nfcHuePending=false;
  ++nfcTransitionGeneration;
  if(album>=0){
    if(!AlbumStore::validIndex(album))return;
    setSpotifyStandby(false);
    currentIndex=album;lastChosenAlbumIndex=album;
  }else currentIndex=-1;
  nfcHueAlbum=album;
  if(!NanoSequence::startNfc(album>=0,album)){
    // Do not make Hue wait indefinitely if Nanoleaf is unavailable.
    Serial.println("NFC sequence failed; Hue will still apply after short delay");
  }
  nfcHueNotBefore=millis()+1650;
  nfcHuePending=true;
}
static void nfcFinishHueIfDue(){
  if(!nfcHuePending||(int32_t)(millis()-nfcHueNotBefore)<0)return;
  nfcHuePending=false;
  const int album=nfcHueAlbum;
  HueMainGuard guard;
  if(album>=0 && AlbumStore::validIndex(album)){
    if(HueBridge::enabled){
      if(!HueBridge::applyAlbum(album))Serial.println(HueBridge::lastMessage);
    }else if(!HueBridge::sendBeige())Serial.println(HueBridge::lastMessage);
    if(BedroomHue::enabled){
      if(!BedroomHue::applyAlbum(album))Serial.println(BedroomHue::lastMessage);
    }else if(!BedroomHue::sendBeige())Serial.println(BedroomHue::lastMessage);
  }else{
    // Standby restores ALL Hue lights to individual saved standby colours;
    // disabled room switches remain disabled (still showing standby colours).
    if(HueBridge::enabled){
      if(!HueBridge::setIdle())Serial.println(HueBridge::lastMessage);
    }else if(!HueBridge::sendBeige())Serial.println(HueBridge::lastMessage);
    if(BedroomHue::enabled){
      if(!BedroomHue::setIdle())Serial.println(BedroomHue::lastMessage);
    }else if(!BedroomHue::sendBeige())Serial.println(BedroomHue::lastMessage);
  }
}
// A fresh UID must remain readable across multiple polls before activation.
// The active tag must be absent for 2.2s before triggering standby.
static void nfcProcess(){
  if(!NfcBridge::initialized.load())return;
  const uint32_t now=millis();
  if((uint32_t)(now-nfcLastProcessAt)<80)return;  // no per-loop String churn
  nfcLastProcessAt=now;
  const auto snap=NfcBridge::snapshot();
  const bool fresh=snap.detectedRecently;
  const String uid=fresh?snap.uid:String();
  if(!uid.length()){
    nfcCandidateUID="";nfcCandidateSince=0;
    if(nfcActiveUID.length() && (uint32_t)(now-nfcLastConfirmedAt)>=VLS_NFC_REMOVAL_DELAY_MS){
      Serial.println("NFC tag removed -> standby sequence");
      nfcActiveUID="";nfcActiveAlbum=-1;
      nfcRemovalStandbys++;
      nfcBeginTransition(-1);
    }
    return;
  }
  if(uid==nfcActiveUID){nfcLastConfirmedAt=snap.lastAt;return;}
  // A different *unassigned* tag may replace a known tag. After the same
  // grace interval, enter standby instead of leaving a stale album active.
  if(nfcActiveUID.length() && (uint32_t)(now-nfcLastConfirmedAt)>=VLS_NFC_REMOVAL_DELAY_MS){
    nfcActiveUID="";nfcActiveAlbum=-1;nfcRemovalStandbys++;
    nfcBeginTransition(-1);
  }
  if(uid!=nfcCandidateUID){nfcCandidateUID=uid;nfcCandidateSince=now;return;}
  if((uint32_t)(now-nfcCandidateSince)<250)return;
  nfcCandidateUID="";nfcCandidateSince=0;
  int album=AlbumStore::byUID(uid);
  if(album<0){
    // Unknown stickers are discoverable in /api/status and the editor, but
    // do not change the current scene until an album UID is assigned.
    return;
  }
  nfcActiveUID=uid;nfcLastConfirmedAt=snap.lastAt;nfcActiveAlbum=album;
  nfcAlbumActivations++;
  Serial.printf("NFC matched album %d -> sequential reveal\n",album);
  nfcBeginTransition(album);
}
static void handleStatus(){
  JsonDocument d;
  d["firmwareVersion"]="1.0u-spotify-theatre";
  d["daddyHomeActive"]=daddyHomeActive;
  d["spotifyStandby"]=spotifyStandby;
  d["selectedIndex"]=currentIndex;d["albumCount"]=AlbumStore::count;
  d["mode"]=stationMode?"station":"access-point";
  d["ip"]=stationMode?WiFi.localIP().toString():WiFi.softAPIP().toString();
  d["network"]=stationMode?String(WIFI_SSID):apSSID;
  d["nanoleafConfigured"]=NanoleafBridge::configured();
  d["lightingMode"]=NanoleafBridge::lastMode;
  d["nanoleafMessage"]=NanoleafBridge::lastMessage;
  writeHueStatusNonblocking(d);
  d["huePulseWorkerActive"]=(huePulseTask!=nullptr);
  d["gestureConnected"]=NanoleafTouch::connected.load();
  d["gestureMessage"]=NanoleafTouch::statusText();
  d["gestureMode"]="single+long";
  d["gestureLongPressThresholdMs"]=NanoleafTouch::LONG_PRESS_MS;
  d["gestureLongPressActions"]=NanoleafTouch::longPressActions.load();
  d["gestureUdpListening"]=NanoleafTouch::udpListening.load();
  d["gestureUdpDownEvents"]=NanoleafTouch::udpDownEvents.load();
  d["gestureUdpHoldEvents"]=NanoleafTouch::udpHoldEvents.load();
  d["gestureUdpUpEvents"]=NanoleafTouch::udpUpEvents.load();
  d["gestureSingleTouchActions"]=NanoleafTouch::singleTouchActions.load();
  d["gestureSuppressedDuplicates"]=NanoleafTouch::suppressedDuplicates.load();
  d["gestureLastUdpPanelId"]=NanoleafTouch::lastUdpPanelId.load();
  d["gestureLastUdpTouchType"]=NanoleafTouch::lastUdpTouchType.load();
  d["gestureCount"]=NanoleafTouch::handled.load();
  d["tile1StandbyCount"]=NanoleafTouch::tile1Handled.load();
  d["tile2OffEnabledCount"]=NanoleafTouch::tile2Handled.load();
  d["tile4OffAllCount"]=NanoleafTouch::tile4Handled.load();
  d["tile3NanoOffCount"]=NanoleafTouch::tile3Handled.load();
  d["tile5RestoreCount"]=NanoleafTouch::tile5RestoreHandled.load();
  d["lastChosenAlbumIndex"]=lastChosenAlbumIndex;
  d["activeAlternateSlot"]=activeAlternateSlot;
  d["alternateActivations"]=alternateActivations;
  d["lastGlobalGesture"]=lastGlobalGesture;
  NanoSequence::writeStatus(d);
  CreativeMode::write(d);
  d["gestureDoubleTouchActions"]=NanoleafTouch::doubleTouchActions.load();
  d["bedroomGestureCount"]=NanoleafTouch::bedroomHandled.load();
  d["gestureEventsReceived"]=NanoleafTouch::sseMessages.load();
  d["gestureLastPanelId"]=NanoleafTouch::lastPanelId.load();
  d["gestureLastType"]=NanoleafTouch::lastGesture.load();
  d["gestureReconnects"]=NanoleafTouch::reconnects.load();
  d["gestureMalformedEvents"]=NanoleafTouch::malformed.load();
  d["gestureSingleTapsSeen"]=NanoleafTouch::singlesSeen.load();
  d["gestureInferredDoubleTaps"]=NanoleafTouch::inferredDoubleTaps.load();
  d["gestureNativeDoubleTaps"]=NanoleafTouch::nativeDoubleTaps.load();
  d["gestureLastSingleGapMs"]=NanoleafTouch::lastSingleGapMs.load();
  d["gesturePairsTooSlow"]=NanoleafTouch::pairsTooSlow.load();
  d["nfcEnabled"]=NfcBridge::initialized.load();
  d["nfcWorkerActive"]=NfcBridge::workerRunning.load();
  const auto nfc=NfcBridge::snapshot();
  d["nfcLastUid"]=nfc.uid;
  d["nfcPresent"]=nfc.detectedRecently;
  d["nfcAgeMs"]=nfc.lastAt?(uint32_t)(millis()-nfc.lastAt):0;
  d["nfcReadCount"]=nfc.reads;
  d["nfcDetectionCount"]=nfc.detections;
  d["nfcActiveUid"]=nfcActiveUID;
  d["nfcActiveAlbumIndex"]=nfcActiveAlbum;
  d["nfcAlbumActivations"]=nfcAlbumActivations;
  d["nfcRemovalStandbys"]=nfcRemovalStandbys;
  d["nfcHuePending"]=nfcHuePending;
  d["nfcSequenceOrder"]="1,7,6,2,5,4,3";
  d["storageReady"]=AlbumStore::mounted;
  d["storageTotal"]=AlbumStore::mounted?LittleFS.totalBytes():0;
  d["storageUsed"]=AlbumStore::mounted?LittleFS.usedBytes():0;
  int assigned=0;for(int i=0;i<AlbumStore::count;i++)
    if(AlbumStore::validIndex(i))assigned+=AlbumStore::albums[i].uidCount;
  d["uidAssignedCount"]=assigned;
  String s;serializeJson(d,s);web.send(200,"application/json",s);
}

// Store an optimized JPEG cover as text/plain data:image/jpeg;base64,...
// The browser downscales to 240px first, keeping RAM/flash consumption bounded.
static int decodeBase64Char(char c){
  if(c>='A'&&c<='Z')return c-'A';if(c>='a'&&c<='z')return c-'a'+26;
  if(c>='0'&&c<='9')return c-'0'+52;if(c=='+')return 62;if(c=='/')return 63;
  return -1;
}
static void handleCoverSave(){
  int idx;if(!getIndex(idx)){sendError(400,"Invalid album index");return;}
  if(!AlbumStore::mounted){sendError(503,"LittleFS not mounted");return;}
  const String &raw=web.arg("plain");
  const String prefix="data:image/jpeg;base64,";
  if(!raw.startsWith(prefix)||raw.length()>70000||raw.length()<prefix.length()+32){
    sendError(400,"Image must be an optimized JPEG under approximately 50 KB");return;
  }
  String name=AlbumStore::coverPath(idx),tmp=name+".tmp";
  File f=LittleFS.open(tmp,"w");
  if(!f){sendError(507,"Storage full or unavailable");return;}
  int acc=0,bits=0,size=0;bool ok=true;
  for(size_t i=prefix.length();i<raw.length();i++){
    char c=raw[i];if(c=='=')break;
    int b=decodeBase64Char(c);
    if(b<0){ok=false;break;}
    acc=((acc & 0xFFFF)<<6)|b;bits+=6;
    if(bits>=8){bits-=8;uint8_t byte=(uint8_t)((acc>>bits)&0xFF);
      if(f.write(&byte,1)!=1){ok=false;break;}
      size++;if(size>48000){ok=false;break;}
    }
  }
  f.flush();f.close();
  if(!ok||size<200){LittleFS.remove(tmp);sendError(400,"Invalid, oversized, or incomplete JPEG");return;}
  if(!AlbumStore::replacePrepared(name,tmp)){sendError(500,AlbumStore::lastError);return;}
  sendOK(",\"bytes\":"+String(size));
}
static void registerRoutes(){
  web.on("/",HTTP_GET,[](){
    web.sendHeader("Cache-Control","no-store");
    if(vlsStorageMigrationPending){
      web.sendHeader("Location","/storage-migration",true);
      web.send(302,"text/plain","Complete migration first");return;
    }
    web.send_P(200,"text/html; charset=utf-8",VLS_WEBPAGE);
  });
  web.on("/api/albums",HTTP_GET,[](){
    // v0.9.9b: the browser requests bounded chunks rather than one huge
    // JsonDocument containing every palette and its 12 brightness ranges.
    if(web.hasArg("offset")){
      const int offset=web.arg("offset").toInt();
      const int limit=web.hasArg("limit")?web.arg("limit").toInt():6;
      if(offset<0 || offset>AlbumStore::count || limit<1 || limit>8){
        sendError(400,"Album page offset or limit invalid");return;
      }
      web.sendHeader("Cache-Control","no-store");
      web.send(200,"application/json",AlbumStore::asJsonPage(offset,limit));
      return;
    }
    // Preserve legacy unsplit API for compatibility with old clients.
    web.send(200,"application/json",AlbumStore::asJson());
  });
  // v1.0b: editable per-album vinyl sides, stored independently of palettes.
  web.on("/api/tracklist",HTTP_GET,[](){
    int idx;if(!getIndex(idx)){sendError(400,"Invalid album index");return;}
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",TracklistStore::read(idx));
  });
  web.on("/api/tracklist/save",HTTP_POST,[](){
    int idx;if(!getIndex(idx)){sendError(400,"Invalid album index");return;}
    if(!TracklistStore::write(idx,web.arg("plain"))){sendError(400,TracklistStore::lastError);return;}
    sendOK();
  });
  web.on("/api/spotify/pulse",HTTP_GET,[](){
    JsonDocument d;SpotifyBridge::settings(d);String body;serializeJson(d,body);
    web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",body);
  });
  web.on("/api/spotify/pulse",HTTP_POST,[](){
    if(!otaAuth()){web.requestAuthentication();return;}
    int period=web.arg("periodSeconds").toInt();
    int minimum=web.arg("minimumPercent").toInt();
    int maximum=web.arg("maximumPercent").toInt();
    if(!SpotifyBridge::saveSettings(period,minimum,maximum,web.arg("kitchenMode"),web.arg("bedroomMode"))){
      sendError(400,"Invalid pulse or Hue room mode (auto, static, pulse)");return;
    }
    JsonDocument d;SpotifyBridge::settings(d);String body;serializeJson(d,body);
    web.send(200,"application/json",body);
  });
  web.on("/api/spotify/queue",HTTP_GET,[](){
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",SpotifyBridge::queueStatus());
  });
  web.on("/api/spotify/presence",HTTP_POST,[](){
    const String home=web.arg("home");
    if(home!="0"&&home!="1"){sendError(400,"Expected home=0 or 1");return;}
    if(!SpotifyBridge::setHomePresent(home=="1")){sendError(503,"Could not save home presence");return;}
    web.send(200,"application/json",String("{\"ok\":true,\"homePresent\":")+
      (home=="1"?"true":"false")+",\"homeGateEnabled\":true}");
  });
  // v8 editor geometry is a separate small LittleFS record, NOT album metadata.
  web.on("/api/layout",HTTP_GET,[](){
    web.send(200,"application/json",LayoutStore::json());
  });
  web.on("/api/layout",HTTP_POST,[](){
    if(!LayoutStore::update(web.arg("plain"))){sendError(400,LayoutStore::lastError);return;}
    web.send(200,"application/json",LayoutStore::json());
  });
  // 16 MB migration: new filesystem is at 0x400000, beyond the original
  // 4 MB map. Old 4 MB filesystem remains untouched for rollback provided
  // Arduino "Erase All Flash Before Sketch Upload" is DISABLED.
  // No automatic filesystem format is ever attempted.
  web.on("/storage-migration",HTTP_GET,[](){
    web.sendHeader("Cache-Control","no-store");
    web.send_P(200,"text/html; charset=utf-8",VLS_STORAGE_MIGRATION_PAGE);
  });
  web.on("/api/storage/migration",HTTP_GET,[](){
    const esp_partition_t* partition=esp_partition_find_first(
      ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
    const bool target=(partition && partition->address==0x400000 &&
      partition->size==0x900000 && ESP.getFlashChipSize()==16777216UL);
    JsonDocument d;
    d["version"]="1.0u-spotify-theatre";
    d["flashBytes"]=ESP.getFlashChipSize();
    d["partitionOffset"]=partition?partition->address:0;
    d["partitionBytes"]=partition?partition->size:0;
    d["targetVerified"]=target&&otaLayoutGood();
    d["storageReady"]=AlbumStore::mounted;
    d["firstBootGuardActive"]=vlsStorageMigrationPending;
    d["migrationConfirmedInNVS"]=vlsOtaStorageInitialized();
    d["canInitialize"]=target&&otaLayoutGood()&&vlsStorageMigrationPending&&!AlbumStore::mounted&&otaPasswordConfigured();
    String body;serializeJson(d,body);
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",body);
  });
  web.on("/api/storage/migration/initialize",HTTP_POST,[](){
    if(!otaAuth()){web.requestAuthentication();return;}
    if(!vlsStorageMigrationPending){sendError(409,"Initial storage migration already completed, refusing destructive reformat");return;}
    const esp_partition_t* partition=esp_partition_find_first(
      ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
    if(web.arg("confirm")!="I_ACCEPT_LOSS_OF_CURRENT_12MB_FILESYSTEM_AND_HAVE_BACKUPS"){
      sendError(403,"Explicit backup confirmation required");return;
    }
    if(!otaLayoutGood() || !partition || partition->address!=0x400000 ||
       partition->size!=0x900000 || ESP.getFlashChipSize()!=16777216UL){
      sendError(409,"16 MB target partition verification failed; nothing changed");return;
    }
    if(AlbumStore::mounted){
      sendError(409,"LittleFS already mounted; refusing to format existing data");return;
    }
    // Only the *new* 'spiffs' partition above the old 4 MB region is erased.
    // This operation does not touch old filesystem bytes at 0x310000.
    Serial.println("Migration: user-confirmed initialization of NEW filesystem at 0x400000");
    const esp_err_t formatErr=esp_littlefs_format("spiffs");
    if(formatErr!=ESP_OK){
      Serial.printf("Migration: LittleFS format failed: 0x%x\n",(unsigned int)formatErr);
      sendError(500,"OTA-compatible 9MB LittleFS format failed; nothing else changed");return;
    }
    if(!LittleFS.begin(false)){
      sendError(500,"9MB LittleFS formatted but mount failed; check partition/core version");return;
    }
    if(!vlsMarkOtaStorageInitialized()){
      // Do not reboot with a missing marker: next boot MUST refuse auto-mount.
      sendError(500,"Filesystem formatted but unable to save NVS migration marker; contact support before restarting");return;
    }
    web.send(200,"application/json","{\"ok\":true,\"message\":\"9MB storage initialized and NVS marker saved; ESP32 restarting\"}");
    delay(500);
    ESP.restart();
  });

  // OTA updater: verifies partition layout, keeps password server-side, and
  // writes to the INACTIVE app slot only. LittleFS is never opened for writes.
  web.on("/update-firmware",HTTP_GET,[](){
    web.sendHeader("Cache-Control","no-store");
    web.send_P(200,"text/html; charset=utf-8",VLS_OTA_PAGE);
  });
  web.on("/api/spotify/status",HTTP_GET,[](){
    JsonDocument d;SpotifyBridge::append(d);
    String json;serializeJson(d,json);web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",json);
  });
  web.on("/api/daddy-home/status",HTTP_GET,[](){
    JsonDocument d;d["active"]=daddyHomeActive;String j;serializeJson(d,j);web.send(200,"application/json",j);
  });
  web.on("/api/daddy-home",HTTP_POST,[](){
    if(!otaAuth()){web.requestAuthentication();return;}
    String enabled=web.arg("enabled");if(enabled!="0"&&enabled!="1"){sendError(400,"Use enabled=0 or enabled=1");return;}
    daddyHome(enabled=="1");JsonDocument d;d["active"]=daddyHomeActive;String j;serializeJson(d,j);web.send(200,"application/json",j);
  });
  web.on("/api/ota/status",HTTP_GET,[](){
    const esp_partition_t* running=esp_ota_get_running_partition();
    const esp_partition_t* next=esp_ota_get_next_update_partition(nullptr);
    JsonDocument d;
    d["firmwareVersion"]="1.0u-spotify-theatre";
    d["flashBytes"]=ESP.getFlashChipSize();
    d["layoutVerified"]=otaLayoutGood();
    d["runningSlot"]=running?String(running->label):String("unknown");
    d["nextSlot"]=next?String(next->label):String("unavailable");
    d["maxBytes"]=next?next->size:0;
    d["storageReady"]=AlbumStore::mounted;
    d["migrationPending"]=vlsStorageMigrationPending;
    d["storageTotal"]=AlbumStore::mounted?LittleFS.totalBytes():0;
    d["passwordConfigured"]=otaPasswordConfigured();
    d["available"]=otaLayoutGood()&&otaPasswordConfigured()&&next&&
      next->size>=VLS_OTA_SLOT_SIZE&&running&&running->address!=next->address&&!otaUploading&&!vlsStorageMigrationPending&&AlbumStore::mounted;
    d["uploadActive"]=otaUploading;
    String body;serializeJson(d,body);
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",body);
  });
  web.on("/api/ota/upload",HTTP_POST,[](){
    if(!otaAuth()){web.requestAuthentication();return;}
    if(!otaLayoutGood()){sendError(409,"Dual-OTA 16MB partition table missing; upload refused");return;}
    if(vlsStorageMigrationPending || !AlbumStore::mounted){sendError(409,"Complete storage migration and restore before OTA upload");return;}
    if(otaUploadFailed || !otaUploadComplete){
      sendError(400,otaLastError.length()?otaLastError:"Firmware upload incomplete");
      otaUploadFailed=false;otaUploadComplete=false;return;
    }
    const size_t bytes=otaBytesReceived;
    otaUploadComplete=false;
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",String("{\"ok\":true,\"bytes\":")+String((unsigned long)bytes)+",\"message\":\"Firmware verified; reboot scheduled\"}");
    otaRestartAt=millis()+1500;
  },[](){
    HTTPUpload &upload=web.upload();
    if(upload.status==UPLOAD_FILE_START){
      otaUploadFailed=false;otaUploadComplete=false;otaBytesReceived=0;otaMaxBytes=0;otaLastError="";
      if(!otaAuth()){otaUploadFailed=true;otaLastError="Unauthorized firmware upload";return;}
      if(!otaLayoutGood()){otaUploadFailed=true;otaLastError="Unexpected OTA partition layout";return;}
      if(vlsStorageMigrationPending||!AlbumStore::mounted){otaUploadFailed=true;otaLastError="Storage migration is incomplete";return;}
      const esp_partition_t* next=esp_ota_get_next_update_partition(nullptr);
      const esp_partition_t* running=esp_ota_get_running_partition();
      if(!next || !running || next->address==running->address || next->size<VLS_OTA_SLOT_SIZE){
        otaUploadFailed=true;otaLastError="No separate inactive 3MB OTA application slot";return;
      }
      otaMaxBytes=next->size;
      if(!upload.filename.endsWith(".bin")){
        otaUploadFailed=true;otaLastError="Only Arduino application .bin files are permitted";return;
      }
      if(!Update.begin(UPDATE_SIZE_UNKNOWN,U_FLASH)){
        otaUploadFailed=true;otaLastError="Firmware update initialization failed";Update.printError(Serial);return;
      }
      otaUploading=true;
      Serial.printf("OTA upload starting -> %s (%lu bytes slot)\n",next->label,(unsigned long)next->size);
    }else if(upload.status==UPLOAD_FILE_WRITE){
      if(otaUploadFailed)return;
      if(!otaUploading || otaBytesReceived+upload.currentSize>otaMaxBytes){
        otaLastError="Firmware image larger than inactive OTA partition";
        otaUploadFailed=true;Update.abort();otaUploading=false;return;
      }
      if(Update.write(upload.buf,upload.currentSize)!=upload.currentSize){
        otaLastError="Flash write failed";
        otaUploadFailed=true;Update.printError(Serial);Update.abort();otaUploading=false;return;
      }
      otaBytesReceived+=upload.currentSize;
    }else if(upload.status==UPLOAD_FILE_END){
      if(otaUploadFailed)return;
      if(!otaUploading || otaBytesReceived<4096 || !Update.end(true)){
        otaLastError="Incomplete/invalid application image; boot slot unchanged";
        otaUploadFailed=true;Update.printError(Serial);Update.abort();otaUploading=false;return;
      }
      otaUploading=false;otaUploadComplete=true;
      Serial.printf("OTA image verified: %lu bytes. Waiting for HTTP response before reboot.\n",(unsigned long)otaBytesReceived);
    }else if(upload.status==UPLOAD_FILE_ABORTED){
      Update.abort();otaUploading=false;otaUploadFailed=true;
      otaLastError="Firmware upload aborted; current boot slot remains active";
      Serial.println(otaLastError);
    }
  });
  web.on("/api/status",HTTP_GET,handleStatus);
  web.on("/api/creative",HTTP_POST,[](){
    const String requested=web.arg("mode");
    CreativeMode::Mode mode;
    if(requested=="candlelight")mode=CreativeMode::CANDLELIGHT;
    else if(requested=="carousel")mode=CreativeMode::CAROUSEL;
    else {sendError(400,"Expected mode=candlelight or carousel");return;}
    if(!CreativeMode::toggle(mode,mode==CreativeMode::CANDLELIGHT?1:5)){
      sendError(503,"Nanoleaf controller unavailable");return;
    }
    sendOK();
  });
  web.on("/api/candlelight",HTTP_GET,[](){web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",CandlelightStore::json());});
  web.on("/api/candlelight",HTTP_POST,[](){
    if(!CandlelightStore::update(web.arg("plain"))){sendError(400,CandlelightStore::lastError);return;}
    web.send(200,"application/json",CandlelightStore::json());
  });
  // Standby palette is independent of album records and touch / Hue preferences.
  // Saving only persists the palette: the NEXT standby command applies it,
  // without unexpectedly altering an active album or powering off/on lamps.
  web.on("/api/standby",HTTP_GET,[](){
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",StandbyStore::json());
  });
  web.on("/api/standby",HTTP_POST,[](){
    if(!StandbyStore::update(web.arg("plain"))){sendError(400,StandbyStore::lastError);return;}
    web.send(200,"application/json",StandbyStore::json());
  });
  // Safe, read-only Hue diagnostic. Does not activate, modify, or persist light states.
  web.on("/api/hue/check",HTTP_GET,[](){
    HueMainGuard guard;
    const bool ok=HueBridge::checkBoth();
    JsonDocument reply;
    reply["ok"]=ok;
    reply["httpCode"]=HueBridge::lastHttpCode;
    reply["message"]=ok?"Both Kitchen light IDs are present in Hue collection":HueBridge::lastMessage;
    String output;serializeJson(reply,output);
    web.send(ok?200:503,"application/json",output);
  });
  // Discovery is read-only and is restricted to Hue's actual Bedroom room.
  web.on("/api/bedroom/discover",HTTP_GET,[](){
    HueMainGuard guard;
    bool ok=BedroomHue::discover();
    JsonDocument d;d["ok"]=ok;BedroomHue::writeMapping(d);
    String s;serializeJson(d,s);web.send(ok?200:503,"application/json",s);
  });
  // Save the three role-to-UUID assignments, only after verifying Hue room membership.
  web.on("/api/bedroom/mapping",HTTP_GET,[](){
    HueMainGuard guard;
    JsonDocument d;d["ok"]=true;BedroomHue::writeMapping(d);
    String output;serializeJson(d,output);web.send(200,"application/json",output);
  });
  web.on("/api/bedroom/mapping",HTTP_POST,[](){
    JsonDocument input;
    if(deserializeJson(input,web.arg("plain"))||!input["ids"].is<JsonArray>()||input["ids"].size()!=3){
      sendError(400,"Expected ids with three Bedroom Hue light UUIDs");return;
    }
    String ids[3];for(int k=0;k<3;k++)ids[k]=String(input["ids"][k]|"");
    HueMainGuard guard;
    if(!BedroomHue::setMapping(ids)){sendError(400,BedroomHue::lastMessage);return;}
    JsonDocument d;d["ok"]=true;BedroomHue::writeMapping(d);
    String s;serializeJson(d,s);web.send(200,"application/json",s);
  });
  web.on("/api/bedroom/toggle",HTTP_POST,[](){
    String setting=web.arg("enabled");
    if(setting!="0"&&setting!="1"){sendError(400,"Expected enabled=0 or 1");return;}
    const bool next=(setting=="1");
    if(!BedroomHue::configured()){sendError(400,"Assign three Bedroom lights first");return;}
    enqueueHueToggle(false,next);
    web.send(202,"application/json","{\"ok\":true,\"pending\":true,\"bedroomEnabled\":"+
      String(BedroomHue::enabled?"true":"false")+",\"bedroomConfigured\":true,\"bedroomMessage\":\"Bedroom Hue toggle queued\"}");
  });
  web.on("/api/bedroom/power",HTTP_POST,[](){
    const String value=web.arg("off");
    if(value!="0"&&value!="1"){sendError(400,"Expected off=0 or 1");return;}
    if(!BedroomHue::configured()){sendError(400,"Assign three Bedroom lights first");return;}
    enqueueHueToggle(false,value=="1",true);
    web.send(202,"application/json","{\"ok\":true,\"pending\":true,\"bedroomPowerOff\":"+
      String(hueCached.bedroomPowerOff?"true":"false")+"}");
  });
  web.on("/api/select",HTTP_POST,[](){
    int idx;if(!getIndex(idx)){sendError(400,"Invalid album index");return;}
    selectAlbum(idx);sendOK(",\"selectedIndex\":"+String(idx));
  });
  web.on("/api/clear",HTTP_POST,[](){setSpotifyStandby(true);clearAlbum();sendOK();});
  web.on("/api/spotify/standby",HTTP_POST,[](){
    if(web.arg("enabled")!="0"){sendError(400,"Expected enabled=0");return;}
    setSpotifyStandby(false);SpotifyBridge::requestReapply();sendOK();
  });
  web.on("/api/hue/toggle",HTTP_POST,[](){
    const String value=web.arg("enabled");
    if(value!="1" && value!="0") {sendError(400,"Expected enabled=0 or 1");return;}
    const bool next=(value=="1");
    if(!HueBridge::configured()){sendError(400,"Kitchen Hue bridge or light IDs not configured");return;}
    enqueueHueToggle(true,next);
    web.send(202,"application/json","{\"ok\":true,\"pending\":true,\"hueEnabled\":"+
      String(HueBridge::enabled?"true":"false")+",\"hueConfigured\":true,\"hueMessage\":\"Kitchen Hue toggle queued\"}");
  });
  web.on("/api/hue/power",HTTP_POST,[](){
    const String value=web.arg("off");
    if(value!="0"&&value!="1"){sendError(400,"Expected off=0 or 1");return;}
    if(!HueBridge::configured()){sendError(400,"Kitchen Hue bridge or light IDs not configured");return;}
    enqueueHueToggle(true,value=="1",true);
    web.send(202,"application/json","{\"ok\":true,\"pending\":true,\"huePowerOff\":"+
      String(hueCached.kitchenPowerOff?"true":"false")+"}");
  });
  web.on("/api/album/save",HTTP_POST,[](){
    if(!AlbumStore::mounted){sendError(503,"LittleFS not available");return;}
    HueMainGuard guard; // A pulse must not read an album while saveJson edits it.
    int idx=-1;
    if(!AlbumStore::saveJson(web.arg("plain"),idx)){sendError(400,AlbumStore::lastError);return;}
    // Edits to the active album should apply immediately.
    if(idx==currentIndex){nfcHuePending=false;activeAlternateSlot=-1;
      CreativeMode::mode=CreativeMode::NORMAL;
      CreativeMode::awaitingRipple=false;
      HueBridge::stopCandlelight();BedroomHue::stopCandlelight();
    }
    if(idx==currentIndex&&NanoleafBridge::configured()){
      NanoSequence::cancel();
      if(NanoleafBridge::applyAlbum(idx))NanoSequence::noteColors(AlbumStore::albums[idx].colors,AlbumStore::albums[idx].nanoMax);
    }
    if(idx==currentIndex&&HueBridge::enabled&&!HueBridge::applyAlbum(idx))
      Serial.println(HueBridge::lastMessage);
    if(idx==currentIndex&&BedroomHue::enabled&&!BedroomHue::applyAlbum(idx))
      Serial.println(BedroomHue::lastMessage);
    sendOK(",\"index\":"+String(idx));
  });
  web.on("/api/album/delete",HTTP_POST,[](){
    int idx;if(!getIndex(idx)){sendError(400,"Invalid album index");return;}
    HueMainGuard guard; // Protect album array during removal.
    NanoSequence::cancel();
    nfcHuePending=false;
    if(!AlbumStore::remove(idx)){sendError(400,AlbumStore::lastError);return;}
    TracklistStore::remove(idx);
    if(lastChosenAlbumIndex==idx)lastChosenAlbumIndex=-1;
    if(currentIndex==idx){
      activeAlternateSlot=-1;
      // The album is already removed. The old behaviour is preserved without
      // recursively acquiring the Hue mutex through clearAlbum().
      currentIndex=-1;Serial.println("Standby — beige palette");
      if(NanoleafBridge::configured()){
        if(!NanoleafBridge::setIdle())Serial.println(NanoleafBridge::lastMessage);
        else NanoSequence::noteColors(StandbyStore::nano,StandbyStore::nanoBrightness);
      }
      if(HueBridge::enabled && !HueBridge::setIdle())
        Serial.println(HueBridge::lastMessage);
      if(BedroomHue::enabled && !BedroomHue::setIdle())
        Serial.println(BedroomHue::lastMessage);
    }
    sendOK();
  });
  web.on("/api/cover/save",HTTP_POST,handleCoverSave);
  web.on("/api/simulate-uid",HTTP_POST,[](){
    int idx=AlbumStore::byUID(web.arg("uid"));
    if(idx<0){sendError(404,"UID does not match any album");return;}
    selectAlbum(idx);sendOK(",\"selectedIndex\":"+String(idx));
  });
  web.on("/api/nano/layout",HTTP_GET,[](){
    String data;int c=NanoleafBridge::getLayout(&data);
    if(c!=200){sendError(503,"Nanoleaf not reachable");return;}
    web.send(200,"application/json",data);
  });
  web.on("/api/nano/effects",HTTP_GET,[](){
    String data;int c=NanoleafBridge::getEffectsList(&data);
    if(c!=200){sendError(503,"Couldn't retrieve Nanoleaf scenes (HTTP "+String(c)+")");return;}
    // Device normally responds with a JSON array of scene names.
    web.send(200,"application/json",data);
  });
  web.onNotFound([](){
    if(web.uri().startsWith("/covers/"))handleCover();
    else sendError(404,"Route not found");
  });
}
static void startNetwork(){
  WiFi.mode(WIFI_STA);
  if(strlen(WIFI_SSID)){
    Serial.print("Connecting to home Wi-Fi");WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
    const unsigned long started=millis();
    while(WiFi.status()!=WL_CONNECTED&&millis()-started<12000){delay(200);Serial.print('.');}
    Serial.println();
  }
  if(WiFi.status()==WL_CONNECTED){
    stationMode=true;Serial.print("Vinyl Light Studio: http://");Serial.println(WiFi.localIP());
    if(MDNS.begin("vinyl-light-studio"))Serial.println("Also try http://vinyl-light-studio.local");
  }else{
    stationMode=false;WiFi.disconnect(true);WiFi.mode(WIFI_AP);
    apSSID="VinylStudio-"+String((uint32_t)(ESP.getEfuseMac()&0xFFFF),HEX);
    apSSID.toUpperCase();
    bool ok=WiFi.softAP(apSSID.c_str(),VLS_AP_PASSWORD);
    Serial.printf("Fallback AP %s (%s)\n",apSSID.c_str(),ok?"started":"FAILED");
    Serial.print("Connect to http://");Serial.println(WiFi.softAPIP());
  }
}
// Spotify's network worker publishes a palette; only this loop-task routine
// may touch AlbumStore and lighting drivers. Vinyl selection always wins.
static void applySpotifyPending(){
  SpotifyPalette::Scene palette;bool active=false,ok=false;
  int period=8,minimum=55,maximum=85,matched=-1;
  if(!SpotifyBridge::takeScene(palette,active,ok,period,minimum,maximum,matched))return;
  if(currentIndex>=0 || daddyHomeActive || spotifyStandby)return;
  if(!active){
    if(NanoleafBridge::configured()&&NanoleafBridge::setIdle())NanoSequence::noteColors(StandbyStore::nano,StandbyStore::nanoBrightness);
    HueMainGuard guard;
    if(HueBridge::enabled)HueBridge::setIdle();
    if(BedroomHue::enabled)BedroomHue::setIdle();
    return;
  }
  if(!ok)return;
  const bool saved=matched>=0 && AlbumStore::validIndex(matched);
  {
    HueMainGuard guard;
    auto &r=AlbumStore::albums[AlbumStore::SPOTIFY_SCENE_INDEX];
    const AlbumStore::Record *vinyl=saved?&AlbumStore::albums[matched]:nullptr;
    r.mode=vinyl?vinyl->mode:"pulse";r.pulsePeriod=vinyl?vinyl->pulsePeriod:period;
    r.pulseMinPercent=vinyl?vinyl->pulseMinPercent:minimum;r.deleted=false;
    for(int i=0;i<7;i++){
      r.colors[i]=vinyl?vinyl->colors[i]:palette.nano[i];
      r.nanoMax[i]=vinyl?vinyl->nanoMax[i]:maximum;r.nanoMin[i]=vinyl?vinyl->nanoMin[i]:minimum;
    }
    for(int i=0;i<2;i++){
      r.hueColors[i]=vinyl?vinyl->hueColors[i]:palette.kitchen[i];
      r.hueModes[i]=SpotifyBridge::kitchenMode=="auto"?(vinyl?vinyl->hueModes[i]:"pulse"):SpotifyBridge::kitchenMode;
      r.huePulsePeriods[i]=SpotifyBridge::kitchenMode=="auto"&&vinyl?vinyl->huePulsePeriods[i]:period;
      r.huePulseMins[i]=SpotifyBridge::kitchenMode=="auto"&&vinyl?vinyl->huePulseMins[i]:minimum;
      r.hueMax[i]=SpotifyBridge::kitchenMode=="auto"&&vinyl?vinyl->hueMax[i]:maximum;
      r.hueMin[i]=SpotifyBridge::kitchenMode=="auto"&&vinyl?vinyl->hueMin[i]:minimum*maximum/100;
    }
    for(int i=0;i<3;i++){
      r.bedroomColors[i]=vinyl?vinyl->bedroomColors[i]:palette.bedroom[i];
      r.bedroomModes[i]=SpotifyBridge::bedroomMode=="auto"?(vinyl?vinyl->bedroomModes[i]:"pulse"):SpotifyBridge::bedroomMode;
      r.bedroomPulsePeriods[i]=SpotifyBridge::bedroomMode=="auto"&&vinyl?vinyl->bedroomPulsePeriods[i]:period;
      r.bedroomPulseMins[i]=SpotifyBridge::bedroomMode=="auto"&&vinyl?vinyl->bedroomPulseMins[i]:minimum;
      r.bedroomMax[i]=SpotifyBridge::bedroomMode=="auto"&&vinyl?vinyl->bedroomMax[i]:maximum;
      r.bedroomMin[i]=SpotifyBridge::bedroomMode=="auto"&&vinyl?vinyl->bedroomMin[i]:minimum*maximum/100;
    }
  }
  if(NanoleafBridge::applyAlbum(AlbumStore::SPOTIFY_SCENE_INDEX)){
    NanoSequence::noteColors(AlbumStore::albums[AlbumStore::SPOTIFY_SCENE_INDEX].colors,AlbumStore::albums[AlbumStore::SPOTIFY_SCENE_INDEX].nanoMax);
    if(CreativeMode::mode==CreativeMode::CAROUSEL)restoreCreativeAfterHueRipple();
  }
  {
    HueMainGuard guard;
    if(HueBridge::enabled)HueBridge::applyAlbum(AlbumStore::SPOTIFY_SCENE_INDEX);
    if(BedroomHue::enabled)BedroomHue::applyAlbum(AlbumStore::SPOTIFY_SCENE_INDEX);
  }
}
static void processHueToggleJobs(){
  HueToggleJob *job=nullptr;
  bool kitchen=false;
  const uint32_t now=millis();
  if(kitchenToggleJob.pending && (int32_t)(now-kitchenToggleJob.nextAttempt)>=0){
    job=&kitchenToggleJob;kitchen=true;
  }else if(bedroomToggleJob.pending && (int32_t)(now-bedroomToggleJob.nextAttempt)>=0){
    job=&bedroomToggleJob;
  }
  if(!job)return;
  // The web handler and JSON response have finished before this runs. Never
  // start TLS on a transiently small heap; keep the request queued instead.
  if(!OutboundTlsGate::memoryReady(40000,16000)){
    job->nextAttempt=now+1000;
    return;
  }
  const int sceneIndex=activeLightingIndex();
  HueMainGuard guard;
  bool ok=false;
  if(job->power){
    if(kitchen){
      if(job->target){
        HueBridge::powerOff=true;
        ok=HueBridge::sendOff();
      }else{
        HueBridge::powerOff=false;
        ok=HueBridge::enabled && CreativeMode::mode==CreativeMode::CANDLELIGHT?HueBridge::applyCandlelight():
          HueBridge::enabled && activeAlternateSlot>=0 && AlbumStore::validIndex(currentIndex)?
            HueBridge::applyAlternative(currentIndex,activeAlternateSlot):
          HueBridge::enabled && AlbumStore::validIndex(sceneIndex)?HueBridge::applyAlbum(sceneIndex):HueBridge::sendBeige();
        if(!ok){HueBridge::powerOff=true;HueBridge::stopPulse();}
      }
    }else{
      if(job->target){
        BedroomHue::powerOff=true;
        ok=BedroomHue::sendOff();
      }else{
        BedroomHue::powerOff=false;
        ok=BedroomHue::enabled && CreativeMode::mode==CreativeMode::CANDLELIGHT?BedroomHue::applyCandlelight():
          BedroomHue::enabled && activeAlternateSlot>=0 && AlbumStore::validIndex(currentIndex)?
            BedroomHue::applyAlternative(currentIndex,activeAlternateSlot):
          BedroomHue::enabled && AlbumStore::validIndex(sceneIndex)?BedroomHue::applyAlbum(sceneIndex):BedroomHue::sendBeige();
        if(!ok){BedroomHue::powerOff=true;BedroomHue::stopPulse();}
      }
    }
  }else if(kitchen){
    ok=HueBridge::setEnabled(job->target,sceneIndex);
    if(ok && job->target && CreativeMode::mode==CreativeMode::CANDLELIGHT)HueBridge::applyCandlelight();
    else if(ok && job->target && activeAlternateSlot>=0 && AlbumStore::validIndex(currentIndex))
      HueBridge::applyAlternative(currentIndex,activeAlternateSlot);
  }else{
    ok=BedroomHue::setEnabled(job->target,sceneIndex);
    if(ok && job->target && CreativeMode::mode==CreativeMode::CANDLELIGHT)BedroomHue::applyCandlelight();
    else if(ok && job->target && activeAlternateSlot>=0 && AlbumStore::validIndex(currentIndex))
      BedroomHue::applyAlternative(currentIndex,activeAlternateSlot);
  }
  if(ok){
    job->pending=false;
    Serial.printf("Deferred %s Hue toggle succeeded\n",kitchen?"Kitchen":"Bedroom");
  }else{
    const String message=kitchen?HueBridge::lastMessage:BedroomHue::lastMessage;
    if(hueRetryable(message)){
      job->attempts++;
      job->nextAttempt=millis()+2000;
      Serial.printf("Deferred %s Hue toggle retry %u: %s\n",kitchen?"Kitchen":"Bedroom",job->attempts,message.c_str());
    }else{
      job->pending=false;
      Serial.printf("Deferred %s Hue toggle failed: %s\n",kitchen?"Kitchen":"Bedroom",message.c_str());
    }
  }
}
void setup(){
  Serial.begin(115200);delay(500);
  Serial.println("\nVinyl Light Studio v1.0u | Spotify carousel, standby, Hue modes");
  Serial.printf("DIAG BOOT reset=%d internalFree=%u largestInternal=%u heapFree=%u psramFree=%u\n",
    (int)esp_reset_reason(),
    (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
    (unsigned)ESP.getFreeHeap(),(unsigned)ESP.getFreePsram());
  Serial.println("BOOT stage 1: checking OTA layout and filesystem migration marker");
  const bool layoutReady=otaLayoutGood();
  const bool fsApproved=vlsOtaStorageInitialized();
  vlsStorageMigrationPending=!(layoutReady&&fsApproved);
  Serial.printf("BOOT stage 2: layout=%d, fsMarker=%d, recovery=%d\n",layoutReady,fsApproved,vlsStorageMigrationPending);
  Serial.flush();
  AlbumStore::begin(!vlsStorageMigrationPending);
  Serial.println("BOOT stage 3: album store configured");
  if(vlsStorageMigrationPending){
    // Minimal-recovery boot: don't start Hue / Nanoleaf / NFC workers or try
    // to access a potentially incompatible filesystem.
    Serial.println("BOOT recovery: no filesystem mounted; bringing up migration page only");
    startNetwork();
    registerRoutes();web.begin();
    Serial.println("BOOT recovery ready: visit /storage-migration; DO NOT import before formatting");
    Serial.flush();
    return;
  }
  LayoutStore::begin();
  StandbyStore::begin();
  CandlelightStore::begin();
  OutboundTlsGate::begin();
  HueBridge::begin();
  BedroomHue::begin();
  startNetwork();
  Preferences standbyPrefs;if(standbyPrefs.begin("vls_smanual",true)){
    spotifyStandby=standbyPrefs.getBool("hold",false);standbyPrefs.end();
  }
  SpotifyBridge::begin();
  NanoleafTouch::begin(); // independent FreeRTOS stream reader; Hue HTTPS cannot block it
  NfcBridge::begin();
  if(HueBridge::enabled && WiFi.status()==WL_CONNECTED){
    if(!HueBridge::sendBeige())Serial.println(HueBridge::lastMessage);
  }
  if(BedroomHue::enabled && WiFi.status()==WL_CONNECTED){
    if(!BedroomHue::sendBeige())Serial.println(BedroomHue::lastMessage);
  }
  // Snapshot initial state before starting concurrent background Hue writes.
  snapshotHueLocked();
  hueStateMutex=xSemaphoreCreateMutex();
  registerRoutes();web.begin();
  if(hueStateMutex){
    const BaseType_t result=xTaskCreatePinnedToCore(
      huePulseWorker,"vls_hue_pulse",12288,nullptr,1,&huePulseTask,0);
    if(result!=pdPASS){
      huePulseTask=nullptr;
      Serial.println("WARNING: Hue worker task unavailable; using original main-loop pulse scheduler");
    }else Serial.println("Hue Organic Pulse scheduler: background task active");
  }else Serial.println("WARNING: Hue mutex unavailable; using original main-loop pulse scheduler");
  Serial.printf("Web server ready. Factory %d, indexed %d.\n",AlbumStore::BASE_COUNT,AlbumStore::count);
  Serial.printf("DIAG READY internalFree=%u largestInternal=%u heapFree=%u psramFree=%u\n",
    (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
    (unsigned)ESP.getFreeHeap(),(unsigned)ESP.getFreePsram());
}
void loop(){
  web.handleClient();
  static uint32_t lastMemoryReport=0;
  if((uint32_t)(millis()-lastMemoryReport)>=5000){
    lastMemoryReport=millis();
    Serial.printf("DIAG LOOP ms=%lu internalFree=%u largestInternal=%u heapFree=%u psramFree=%u\n",
      (unsigned long)lastMemoryReport,
      (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
      (unsigned)ESP.getFreeHeap(),(unsigned)ESP.getFreePsram());
  }
  if(!vlsStorageMigrationPending){SpotifyBridge::serialLoop();processHueToggleJobs();applySpotifyPending();}
  if(otaRestartAt && (int32_t)(millis()-otaRestartAt)>=0){
    Serial.println("OTA: rebooting into verified firmware");delay(100);ESP.restart();
  }
  if(vlsStorageMigrationPending){delay(5);return;}
  if(NanoleafTouch::consumeAlternate6())applyAlternateAlbum(0);
  if(NanoleafTouch::consumeAlternate7())applyAlternateAlbum(1);
  if(NanoleafTouch::consumeCandlelight())CreativeMode::toggle(CreativeMode::CANDLELIGHT,1);
  if(NanoleafTouch::consumePaletteCarousel())CreativeMode::toggle(CreativeMode::CAROUSEL,5);
  // The new commands preserve Hue enabled preferences (switches) and bedroom
  // mapping; no LittleFS writes. A newly selected album restores saved colours.
  if(NanoleafTouch::consumeTile4OffAll()){
    CreativeMode::interrupt();
    lastGlobalGesture="tile4_all_off";
    Serial.println("Tile 4 single touch -> Nanoleaf OFF; all 5 Hue OFF (switches unchanged)");
    NanoSequence::start(4,NanoSequence::OFF);
    physicalOff(true,false);
  }
  if(NanoleafTouch::consumeTile5Restore()){
    CreativeMode::interrupt();
    lastGlobalGesture="tile5_restore_album";
    Serial.println("Tile 5 single touch -> restore previously selected album and normal Hue states");
    NanoSequence::start(5,AlbumStore::validIndex(lastChosenAlbumIndex)?NanoSequence::ALBUM:NanoSequence::STANDBY,lastChosenAlbumIndex);
    restoreLastChosenAlbum(false);
  }
  if(NanoleafTouch::consumeTile1Standby()){
    CreativeMode::interrupt();
    lastGlobalGesture="tile1_beige_standby";
    Serial.println("Tile 1 single touch -> Nanoleaf + enabled Hue to beige standby");
    NanoSequence::start(1,NanoSequence::STANDBY);
    setSpotifyStandby(true);clearAlbum(false);
  }
  if(NanoleafTouch::consumeTile2OffEnabled()){
    CreativeMode::interrupt();
    lastGlobalGesture="tile2_enabled_off";
    Serial.println("Tile 2 single touch -> Nanoleaf OFF; enabled Hue OFF (switches unchanged)");
    NanoSequence::start(2,NanoSequence::OFF);
    physicalOff(false,false);
  }
  if(NanoleafTouch::consumeTile3NanoOff()){
    // Tile 3 must not alter Hue at all: if Candlelight is active, keep its
    // Hue colours/breathing running while the Nanoleaf alone goes dark.
    CreativeMode::awaitingRipple=false;
    creativeRipplePending=false;
    nfcHuePending=false;
    lastGlobalGesture="tile3_nanoleaf_only_off";
    Serial.println("Tile 3 single touch -> Nanoleaf ONLY off (both Hue rooms untouched)");
    NanoSequence::start(3,NanoSequence::OFF);
  }
  if(NanoleafTouch::consumeToggle()){
    nfcHuePending=false;
    // First hand a single timed effect to Nanoleaf. Hue HTTPS writes may
    // take seconds, but the ripple then runs independently on the controller.
    const bool next=!HueBridge::enabled;
    NanoSequence::startHueRipple(7,next);
    HueMainGuard guard;
    bool ok=HueBridge::setEnabled(next,currentIndex);
    if(ok && next && CreativeMode::mode==CreativeMode::CANDLELIGHT)HueBridge::applyCandlelight();
    else if(ok && next && activeAlternateSlot>=0 && AlbumStore::validIndex(currentIndex))
      HueBridge::applyAlternative(currentIndex,activeAlternateSlot);
    Serial.printf("Tile 7 recognized single touch -> Hue %s: %s\n",next?"ON":"BEIGE",HueBridge::lastMessage.c_str());
    if(!ok)Serial.println("Hue tile toggle failed; check Hue API and retry");
  }
  if(NanoleafTouch::consumeBedroomToggle()){
    nfcHuePending=false;
    const bool next=!BedroomHue::enabled;
    NanoSequence::startHueRipple(6,next);
    HueMainGuard guard;
    bool ok=BedroomHue::setEnabled(next,currentIndex);
    if(ok && next && CreativeMode::mode==CreativeMode::CANDLELIGHT)BedroomHue::applyCandlelight();
    else if(ok && next && activeAlternateSlot>=0 && AlbumStore::validIndex(currentIndex))
      BedroomHue::applyAlternative(currentIndex,activeAlternateSlot);
    Serial.printf("Tile 6 single touch -> Bedroom Hue %s: %s\n",next?"ON":"BEIGE",BedroomHue::lastMessage.c_str());
    if(!ok)Serial.println("Bedroom gesture toggle failed; check mapping or Bridge");
  }
  CreativeMode::loop();
  NanoSequence::loop(); // Nanoleaf runs the full sequence internally; only pulse restore remains
  // If task creation failed, retain the prior lighting behaviour as a fallback.
  // Normal operation runs both synchronous HTTPS pulse engines on core 0.
  if(!huePulseTask){HueBridge::loop();BedroomHue::loop();}
  if(!daddyHomeActive)nfcProcess();  // Non-blocking snapshot of asynchronous PN532 SPI worker.
  nfcFinishHueIfDue(); // Only after the fixed Nanoleaf timeline.
  delay(2);
}
