#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "OutboundTlsGate.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <math.h>
#include "Config.h"
#include "AlbumStore.h"
#include "StandbyStore.h"
#include "CandlelightStore.h"

// v0.7.2 — TWO INDIVIDUAL Hue lights, no state snapshots.
// ON = saved per-album colours and optional, music-independent brightness pulse.
// OFF = both lamps ON in #DCCCB7 at fixed 75% brightness.
// Nanoleaf panel 7 double-tap and website toggle use the same setEnabled().
// Old v0.7 /hue_overlay_v07.json is intentionally IGNORED, not deleted;
// this firmware does not read or restore previous Hue states.
namespace HueBridge {
  static bool enabled=false;
  static bool powerOff=false; // Temporary physical power override from Roku.
  static int lastHttpCode=0;
  static String lastMessage="Kitchen Hue off · beige standby";
  static constexpr const char* preferenceFile="/hue_enabled_v072.json";
  static constexpr float MAX_BRIGHTNESS=75.0f;
  static int activeAlbum=-1,activeAlt=-1;
  static bool currentlyIdle=true;
  static bool pulseLow[2]={false,false};
  static unsigned long nextPulseAt[2]={0,0};
  static unsigned long retryAfter=0;
  static int pulseNext=0;

  inline bool validUUID(const char *v){
    if(!v||strlen(v)!=36)return false;
    for(int i=0;i<36;i++){
      if(i==8||i==13||i==18||i==23){if(v[i]!='-')return false;}
      else if(!isxdigit((unsigned char)v[i]))return false;
    }
    return true;
  }
  inline bool configured(){
    return strlen(HUE_BRIDGE_IP)>0 && strlen(HUE_APPLICATION_KEY)>0 &&
      validUUID(HUE_LIGHT_IDS[0])&&validUUID(HUE_LIGHT_IDS[1])&&
      String(HUE_LIGHT_IDS[0])!=String(HUE_LIGHT_IDS[1]);
  }
  inline bool ready(){return configured() && WiFi.status()==WL_CONNECTED;}
  static bool candleActive=false;
  static bool candleDimmed[2]={};
  static unsigned long candleNextAt[2]={};
  static uint8_t candleCursor=0;
  static constexpr float CANDLE_BRIGHTNESS=64.0f;
  static bool standbyActive=false;
  static bool standbyLow[2]={};
  static unsigned long standbyNextAt[2]={};
  static uint8_t standbyCursor=0;

  inline void stopPulse(){
    standbyActive=false;
    candleActive=false;
    nextPulseAt[0]=nextPulseAt[1]=0;
    pulseLow[0]=pulseLow[1]=false;
    activeAlbum=-1;activeAlt=-1;currentlyIdle=true;
  }
  // Hue v2 local API. An empty ID means the /light collection endpoint.
  inline bool request(const String &method,const String &lightID,const String &payload,String &response){
    if(!ready()){
      lastHttpCode=0;lastMessage="Hue Wi-Fi, application key, or individual light IDs missing/invalid";
      return false;
    }
    OutboundTlsGate::Guard tlsGate;
    if(!tlsGate){lastHttpCode=-1;lastMessage="Hue HTTPS busy";return false;}
    // Spotify succeeds with 40 KB free / 16 KB contiguous on this ESP32-S3.
    // The older 48 KB / 24 KB preflight rejected Hue requests from the web
    // handler before TLS was even attempted. The local bridge needs no CA chain.
    if(!OutboundTlsGate::memoryReady(40000,16000)){
      lastHttpCode=-1;
      lastMessage="Hue HTTPS deferred: internal memory low (free "+
        String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+", block "+
        String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+")";
      return false;
    }
    WiFiClientSecure client;
    // Local prototype only. Certificate is not authenticated; trusted LAN required.
    client.setInsecure();client.setTimeout(12);
    HTTPClient http;http.setConnectTimeout(5000);http.setTimeout(10000);
    String url=String("https://")+HUE_BRIDGE_IP+"/clip/v2/resource/light";
    if(lightID.length())url+="/"+lightID;
    if(!http.begin(client,url)){lastHttpCode=-1;lastMessage="Hue HTTPS setup failed";return false;}
    http.addHeader("hue-application-key",HUE_APPLICATION_KEY);
    if(method=="PUT")http.addHeader("Content-Type","application/json");
    lastHttpCode=(method=="GET")?http.GET():http.PUT(payload);
    response=http.getString();http.end();
    if(lastHttpCode<200||lastHttpCode>=300){
      lastMessage="Hue "+method+" "+(lightID.length()?"individual light":"collection")+
        " failed (HTTP "+String(lastHttpCode)+")";
      return false;
    }
    if(!response.length()){
      if(method=="PUT")return true; // Some firmware acknowledges successful writes with HTTP 204.
      lastMessage="Hue GET returned an empty response";return false;
    }
    JsonDocument d;
    if(deserializeJson(d,response)){
      lastMessage="Hue "+method+" response was not valid JSON";return false;
    }
    if(d["errors"].is<JsonArray>()&&d["errors"].size()>0){
      lastMessage=String(d["errors"][0]["description"] | "Hue API reported an error");
      return false;
    }
    return true;
  }
  inline bool put(int k,JsonDocument &d){
    String json,reply;serializeJson(d,json);
    return request("PUT",HUE_LIGHT_IDS[k],json,reply);
  }
  inline bool rgbToXY(const String &hex,float &x,float &y){
    unsigned r=0,g=0,b=0;
    if(sscanf(hex.c_str(),"#%02x%02x%02x",&r,&g,&b)!=3)return false;
    auto linear=[](float v)->float{
      v/=255.0f;return v<=0.04045f?v/12.92f:powf((v+0.055f)/1.055f,2.4f);
    };
    const float R=linear(r),G=linear(g),B=linear(b);
    const float X=.4124564f*R+.3575761f*G+.1804375f*B;
    const float Y=.2126729f*R+.7151522f*G+.0721750f*B;
    const float Z=.0193339f*R+.1191920f*G+.9503041f*B;
    const float sum=X+Y+Z;
    x=sum>0.00001f?constrain(X/sum,0.0f,1.0f):.3127f;
    y=sum>0.00001f?constrain(Y/sum,0.0f,1.0f):.3290f;
    return true;
  }
  inline bool applyColour(int k,const String &hex,float brightness=MAX_BRIGHTNESS,int duration=400){
    float x=0,y=0;
    if(!rgbToXY(hex,x,y)){lastMessage="Invalid Hue colour";return false;}
    JsonDocument body;
    body["on"]["on"]=true;
    body["color"]["xy"]["x"]=x;
    body["color"]["xy"]["y"]=y;
    body["dimming"]["brightness"]=constrain(brightness,1.0f,100.0f);
    body["dynamics"]["duration"]=duration;
    return put(k,body);
  }
  // Individual requests are attempted for both lamps, even if one fails.
  inline bool applyPair(const String &strip,const String &floor,int duration,const uint8_t* brightness=nullptr){
    if(powerOff)return true;
    const bool a=applyColour(0,strip,brightness?brightness[0]:MAX_BRIGHTNESS,duration);
    const String firstError=a?String(""):lastMessage;
    const bool b=applyColour(1,floor,brightness?brightness[1]:MAX_BRIGHTNESS,duration);
    const String secondError=b?String(""):lastMessage;
    if(!a||!b){
      lastMessage="Kitchen Hue "+String(!a&&!b?"both lights":"one light")+
        " failed: "+(!a?"strip: "+firstError:"floor: "+secondError);
      return false;
    }
    return true;
  }
  inline bool persist(bool next){
    if(!AlbumStore::mounted){lastMessage="LittleFS unavailable: Hue preference not saved";return false;}
    const String data=next?"{\"version\":72,\"enabled\":true}":
      "{\"version\":72,\"enabled\":false}";
    if(!AlbumStore::atomicSave(preferenceFile,data)){
      lastMessage="Hue preference save failed: "+AlbumStore::lastError;return false;
    }
    return true;
  }
  inline void begin(){
    enabled=false;powerOff=false;stopPulse();
    if(!AlbumStore::mounted)return;
    AlbumStore::recoverFile(preferenceFile);
    File f=LittleFS.open(preferenceFile,"r");
    if(!f)return;
    JsonDocument d;auto err=deserializeJson(d,f);f.close();
    if(!err && (d["version"]|0)==72)enabled=d["enabled"]|false;
    lastMessage=enabled?"Hue following enabled; awaiting album or beige standby":"Hue off · beige standby";
  }
  inline bool applyAlbum(int idx){
    if(!enabled||powerOff)return true;
    if(!AlbumStore::validIndex(idx))return false;
    const auto &r=AlbumStore::albums[idx];
    stopPulse();
    if(!applyPair(r.hueColors[0],r.hueColors[1],300,r.hueMax))return false;
    activeAlbum=idx;activeAlt=-1;currentlyIdle=false;
    const unsigned long now=millis();
    for(int k=0;k<2;k++){
      if(r.hueModes[k]=="pulse"){
        const unsigned long extra=k==0?0UL:(unsigned long)r.huePulsePeriods[k]*125UL;
        nextPulseAt[k]=now+(unsigned long)r.huePulsePeriods[k]*500UL+extra;
      }
    }
    lastMessage="Kitchen Hue album colours applied";
    return true;
  }
  // Temporary alternate palette: no album database or Hue preference edits.
  // Pulse schedule remains the original album's schedule; only RGB changes.
  inline bool applyAlternative(int idx,int slot){
    if(!enabled||powerOff)return true;
    if(!AlbumStore::validIndex(idx)||slot<0||slot>=AlbumStore::ALTERNATE_SLOTS)return false;
    const auto &r=AlbumStore::albums[idx];
    if(!r.alternatives[slot].enabled)return false;
    stopPulse();
    if(!applyPair(r.alternatives[slot].kitchen[0],r.alternatives[slot].kitchen[1],300,r.alternatives[slot].kitchenMax))return false;
    activeAlbum=idx;activeAlt=slot;currentlyIdle=false;
    const unsigned long now=millis();
    for(int k=0;k<2;k++)if(r.hueModes[k]=="pulse")
      nextPulseAt[k]=now+(unsigned long)r.huePulsePeriods[k]*500UL+(k?(unsigned long)r.huePulsePeriods[k]*125UL:0UL);
    lastMessage="Kitchen Hue alternate palette active";
    return true;
  }
  // No state restore. Beige can be sent even with enabled=false.
  inline bool sendBeige(){
    if(powerOff)return true;
    stopPulse();
    bool ok=true;
    for(int k=0;k<2;k++)if(!applyColour(k,StandbyStore::kitchen[k],
       StandbyStore::kitchenBrightness[k],450))ok=false;
    standbyActive=ok;
    if(ok){unsigned long now=millis();for(int k=0;k<2;k++){
      standbyLow[k]=false;standbyNextAt[k]=now+(unsigned long)StandbyStore::kitchenPeriods[k]*500UL+k*250UL;
    }}
    lastMessage=ok?"Both Kitchen lights set to saved standby colours":lastMessage;
    return ok;
  }
  inline bool setIdle(){
    if(!enabled)return true;
    return sendBeige();
  }
  // Physical OFF without changing the website's saved Hue switch preference.
  // Stop all recurrent pulse writes first so they cannot turn the lights back
  // on or dim stale output after tile 2 / tile 5 double-taps.
  inline bool sendOff(){
    stopPulse();
    if(!configured()){
      lastMessage="Cannot power off Kitchen Hue: bridge/lights not configured";
      return false;
    }
    JsonDocument body;body["on"]["on"]=false;
    const bool a=put(0,body);
    const String errA=a?String(""):lastMessage;
    const bool b=put(1,body);
    const String errB=b?String(""):lastMessage;
    if(!a||!b){
      lastMessage="Kitchen Hue OFF command incomplete: "+
        (!a?"strip "+errA+" ":"")+(!b?"floor "+errB:"");
      return false;
    }
    lastMessage="Kitchen Hue physically OFF (preferences unchanged)";
    return true;
  }
  // Shared entry for the website and Nanoleaf tile 7 double-tap.
  // Failed OFF keeps enabled=true and pulse stopped so OFF can be retried.
  inline bool setEnabled(bool next,int albumIndex){
    if(powerOff){
      powerOff=false;
      if(next==enabled)return next && AlbumStore::validIndex(albumIndex)?applyAlbum(albumIndex):sendBeige();
    }
    if(next==enabled){
      lastMessage=next?"Kitchen Hue already enabled":"Kitchen Hue already off (beige)";
      return true;
    }
    if(next){
      if(!ready()){
        lastMessage="Hue Bridge not ready (check Wi-Fi, key, and two light UUIDs)";
        return false;
      }
      enabled=true;
      const bool ok=AlbumStore::validIndex(albumIndex)?applyAlbum(albumIndex):sendBeige();
      if(!ok){
        stopPulse();
        enabled=false; // Leave the request retryable if TLS or one light failed.
        lastMessage+="; Hue ON incomplete; retry ON";
        return false;
      }
      if(!persist(true))return false;
      lastMessage=AlbumStore::validIndex(albumIndex)?
        "Kitchen Hue ON — two saved album colours":"Kitchen Hue ON — beige standby";
      return true;
    }
    // Transition to OFF: always turn BOTH bulbs on at a steady beige.
    if(!sendBeige()){
      lastMessage+="; retry OFF when the Bridge is reachable";
      return false;
    }
    enabled=false;
    if(!persist(false))return false;
    lastMessage="Kitchen Hue OFF — both lamps steady standby colours";
    return true;
  }
  // Non-mutating identification diagnostic (never required for activation).
  inline bool checkBoth(){
    String reply;
    if(!request("GET","","",reply))return false;
    JsonDocument d;
    if(deserializeJson(d,reply)||!d["data"].is<JsonArray>()){
      lastMessage="Hue light collection response invalid";return false;
    }
    bool present[2]={false,false};
    for(JsonVariantConst row:d["data"].as<JsonArrayConst>()){
      const String id=String(row["id"] | "");
      for(int k=0;k<2;k++)if(id==String(HUE_LIGHT_IDS[k]))present[k]=true;
    }
    if(!present[0]||!present[1]){
      lastMessage="Hue collection is missing "+String(!present[0]?"countertop lightstrip":"floor lamp")+
        " (check Config.h UUID)";
      return false;
    }
    lastMessage="Both Kitchen lights identified in Hue collection";
    return true;
  }
  inline const AlbumStore::Record* activeRecord(){
    return AlbumStore::validIndex(activeAlbum)?&AlbumStore::albums[activeAlbum]:nullptr;
  }

  // Temporary mood: never persist or overwrite enabled Hue preferences.
  inline bool applyCandlelight(){
    if(!enabled||powerOff)return true;
    stopPulse();
    bool ok=true;
    for(int k=0;k<2;k++)if(!applyColour(k,CandlelightStore::kitchen[k],CandlelightStore::kitchenBrightness[k],850))ok=false;
    if(ok){
      candleActive=true;
      const unsigned long now=millis();
      for(int k=0;k<2;k++){candleDimmed[k]=false;candleNextAt[k]=now+(unsigned long)CandlelightStore::kitchenPeriods[k]*500UL+(unsigned long)k*250UL;}
      lastMessage="Candlelight colours and slow breathing active";
    }
    return ok;
  }
  inline void stopCandlelight(){candleActive=false;}
  inline bool candlePulseTick(){
    if(!candleActive||!enabled||!configured())return false;
    const unsigned long now=millis();
    for(int o=0;o<2;o++){
      const int k=(candleCursor+o)%2;
      if((int32_t)(now-candleNextAt[k])<0)continue;
      if(CandlelightStore::kitchenModes[k]!="pulse"){
        candleNextAt[k]=now+3000UL;continue;
      }
      const bool dim=!candleDimmed[k];
      const float peak=CandlelightStore::kitchenBrightness[k];
      JsonDocument d;
      d["dimming"]["brightness"]=dim?max(1.0f,peak*CandlelightStore::kitchenMins[k]/100.0f):peak;
      const unsigned long half=(unsigned long)CandlelightStore::kitchenPeriods[k]*500UL;
      d["dynamics"]["duration"]=(int)half;
      if(put(k,d)){candleDimmed[k]=dim;lastMessage="Candlelight breathing active";}
      candleNextAt[k]=millis()+half;
      candleCursor=(k+1)%2;
      break;
    }
    return true;
  }

  inline bool standbyPulseTick(){
    if(!standbyActive || !configured())return false;
    const unsigned long now=millis();
    for(int offset=0;offset<2;offset++){
      const int k=(standbyCursor+offset)%2;
      if((StandbyStore::kitchenModes[k])!="pulse" ||
         (int32_t)(now-standbyNextAt[k])<0)continue;
      const bool low=!standbyLow[k];
      const float peak=StandbyStore::kitchenBrightness[k];
      const unsigned long half=(unsigned long)StandbyStore::kitchenPeriods[k]*500UL;
      JsonDocument d;
      d["dimming"]["brightness"]=low?max(1.0f,peak*StandbyStore::kitchenMins[k]/100.0f):peak;
      d["dynamics"]["duration"]=(int)half;
      if(put(k,d)){standbyLow[k]=low;lastMessage="Standby Organic Pulse active";}
      standbyNextAt[k]=millis()+half;
      standbyCursor=(k+1)%2;break;
    }
    return true; // suppress album pulse while in standby
  }
  inline void loop(){
    if(powerOff)return;
    if(standbyPulseTick())return;
    if(candlePulseTick())return;
    if(!enabled||currentlyIdle||!ready()||!activeRecord())return;
    unsigned long now=millis();
    if((int32_t)(now-retryAfter)<0)return;
    const auto &r=*activeRecord();
    for(int offset=0;offset<2;offset++){
      int k=(pulseNext+offset)%2;
      if(r.hueModes[k]!="pulse"||!nextPulseAt[k]||(int32_t)(now-nextPulseAt[k])<0)continue;
      const unsigned long half=(unsigned long)r.huePulsePeriods[k]*500UL;
      const bool low=!pulseLow[k];
      const uint8_t peak=activeAlt>=0?r.alternatives[activeAlt].kitchenMax[k]:r.hueMax[k];
      const uint8_t floor=activeAlt>=0?r.alternatives[activeAlt].kitchenMin[k]:r.hueMin[k];
      const float target=low?floor:peak;
      JsonDocument body;body["dimming"]["brightness"]=constrain(target,1.0f,100.0f);
      body["dynamics"]["duration"]=(int)half;
      const bool ok=put(k,body);
      if(!ok){retryAfter=millis()+8000UL;lastMessage="Hue pulse write failed; retry in 8 seconds";}
      else {pulseLow[k]=low;lastMessage="Kitchen Hue Organic Pulse active";}
      nextPulseAt[k]=millis()+half;
      pulseNext=(k+1)%2;
      break;
    }
  }
}
