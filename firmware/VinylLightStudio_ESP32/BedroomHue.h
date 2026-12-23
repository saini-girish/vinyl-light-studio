#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "OutboundTlsGate.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "AlbumStore.h"
#include "StandbyStore.h"
#include "CandlelightStore.h"
#include "HueBridge.h"

// Independent Bedroom Hue control; leaves established Kitchen Hue code alone.
namespace BedroomHue {
  static bool enabled=false, idle=true, powerOff=false;
  static int activeAlbum=-1,activeAlt=-1,lastHttpCode=0;
  static String lastMessage="Assign Bedroom lights in the website first";
  static String lightIDs[3]; // left desk, right desk, floor
  static constexpr const char *mappingFile="/bedroom_lights_v077.json";
  static constexpr const char *preferenceFile="/bedroom_enabled_v077.json";
  struct Candidate { String id,name; bool colour=false; };
  static Candidate candidates[16]; static int candidateCount=0;
  static unsigned long pulseNextAt[3]={0,0,0},retryAfter=0;
  static bool pulseLow[3]={false,false,false}; static int pulseCursor=0;
  inline bool networkReady(){return WiFi.status()==WL_CONNECTED && strlen(HUE_BRIDGE_IP)>0 && strlen(HUE_APPLICATION_KEY)>0;}
  inline bool configured(){
    if(!networkReady())return false;
    for(int k=0;k<3;k++){
      if(!HueBridge::validUUID(lightIDs[k].c_str()))return false;
      for(int j=0;j<k;j++)if(lightIDs[j]==lightIDs[k])return false;
    }return true;
  }
  static bool candleActive=false;
  static bool candleDimmed[3]={};
  static unsigned long candleNextAt[3]={};
  static uint8_t candleCursor=0;
  static constexpr float CANDLE_BRIGHTNESS=64.0f;
  static bool standbyActive=false;
  static bool standbyLow[3]={};
  static unsigned long standbyNextAt[3]={};
  static uint8_t standbyCursor=0;

  inline void stopPulse(){
    standbyActive=false;
    candleActive=false;for(int k=0;k<3;k++){pulseNextAt[k]=0;pulseLow[k]=false;}activeAlbum=-1;activeAlt=-1;idle=true;}
  inline bool request(const String &method,const String &path,const String &body,String &reply){
    if(!networkReady()){lastHttpCode=0;lastMessage="Bedroom Hue Bridge unavailable";return false;}
    OutboundTlsGate::Guard tlsGate;
    if(!tlsGate){lastHttpCode=-1;lastMessage="Bedroom HTTPS busy";return false;}
    if(!OutboundTlsGate::memoryReady(40000,16000)){
      lastHttpCode=-1;
      lastMessage="Bedroom Hue HTTPS deferred: internal memory low (free "+
        String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+", block "+
        String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+")";
      return false;
    }
    WiFiClientSecure client;client.setInsecure();client.setTimeout(9); // Local trusted LAN, same as Kitchen.
    HTTPClient http;http.setConnectTimeout(4000);http.setTimeout(8000);
    String url=String("https://")+HUE_BRIDGE_IP+"/clip/v2/resource/"+path;
    if(!http.begin(client,url)){lastMessage="Bedroom HTTPS setup failed";return false;}
    http.addHeader("hue-application-key",HUE_APPLICATION_KEY);
    if(method=="PUT")http.addHeader("Content-Type","application/json");
    lastHttpCode=method=="GET"?http.GET():http.PUT(body);
    reply=http.getString();http.end();
    if(lastHttpCode<200||lastHttpCode>=300){lastMessage="Hue "+path+" HTTP "+String(lastHttpCode);return false;}
    if(method=="PUT"&&!reply.length())return true;
    JsonDocument d;
    if(deserializeJson(d,reply)){lastMessage="Bedroom Hue response malformed";return false;}
    if(d["errors"].is<JsonArray>()&&d["errors"].size()){
      lastMessage=String(d["errors"][0]["description"] | "Hue API error");return false;
    }return true;
  }
  inline bool getCollection(const char* resource,JsonDocument &d){
    String reply;
    if(!request("GET",resource,"",reply))return false;
    if(deserializeJson(d,reply)||!d["data"].is<JsonArray>()){
      lastMessage=String("Invalid Hue collection: ")+resource;return false;
    }return true;
  }
  // GET only; Hue room children -> device services -> colour-capable light IDs.
  inline bool discover(){
    candidateCount=0;
    JsonDocument rooms,devices,lights;
    if(!getCollection("room",rooms)||!getCollection("device",devices)||!getCollection("light",lights))return false;
    String children[32];int childCount=0;bool bedroomFound=false;
    for(JsonObjectConst room:rooms["data"].as<JsonArrayConst>()){
      String label=String(room["metadata"]["name"] | "");label.toLowerCase();
      if(label!="bedroom")continue;
      bedroomFound=true;
      for(JsonObjectConst entry:room["children"].as<JsonArrayConst>())
        if(String(entry["rtype"]|"")=="device"&&childCount<32)children[childCount++]=String(entry["rid"]|"");
    }
    if(!bedroomFound){lastMessage="Hue room named Bedroom not found";return false;}
    for(JsonObjectConst device:devices["data"].as<JsonArrayConst>()){
      String did=String(device["id"]|"");bool inBedroom=false;
      for(int k=0;k<childCount;k++)if(did==children[k]){inBedroom=true;break;}
      if(!inBedroom)continue;
      String name=String(device["metadata"]["name"]|"Bedroom light");
      for(JsonObjectConst service:device["services"].as<JsonArrayConst>()){
        if(String(service["rtype"]|"")!="light")continue;
        String id=String(service["rid"]|"");bool duplicate=false;
        for(int k=0;k<candidateCount;k++)if(candidates[k].id==id)duplicate=true;
        if(!duplicate&&candidateCount<16&&HueBridge::validUUID(id.c_str())){
          Candidate &c=candidates[candidateCount++];c.id=id;c.name=name;c.colour=false;
        }
      }
    }
    for(JsonObjectConst light:lights["data"].as<JsonArrayConst>()){
      String id=String(light["id"]|"");
      for(int k=0;k<candidateCount;k++)if(candidates[k].id==id){
        candidates[k].colour=!light["color"].isNull();
        String label=String(light["metadata"]["name"]|"");
        if(label.length())candidates[k].name=label;
      }
    }
    if(candidateCount<3){lastMessage="Bedroom contains fewer than three Hue lights";return false;}
    lastMessage="Found "+String(candidateCount)+" Bedroom lights";return true;
  }
  inline bool isEligible(const String &id){
    for(int k=0;k<candidateCount;k++)if(candidates[k].id==id&&candidates[k].colour)return true;
    return false;
  }
  inline bool setMapping(const String ids[3]){
    if(enabled){lastMessage="Turn Bedroom Hue OFF before changing mappings";return false;}
    if(!discover())return false;
    for(int k=0;k<3;k++){
      if(!isEligible(ids[k])){lastMessage="Select three colour-capable lights in Bedroom";return false;}
      for(int j=0;j<k;j++)if(ids[k]==ids[j]){lastMessage="Choose three different lights";return false;}
    }
    JsonDocument d;JsonArray a=d["ids"].to<JsonArray>();for(int k=0;k<3;k++)a.add(ids[k]);
    String raw;serializeJson(d,raw);
    if(!AlbumStore::atomicSave(mappingFile,raw)){lastMessage="Bedroom mapping save failed";return false;}
    for(int k=0;k<3;k++)lightIDs[k]=ids[k];
    lastMessage="Bedroom light assignments saved";return true;
  }
  inline bool persist(bool value){
    if(!AlbumStore::atomicSave(preferenceFile,value?"{\"enabled\":true}":"{\"enabled\":false}")){
      lastMessage="Bedroom Hue preference save failed";return false;
    }return true;
  }
  inline void begin(){
    enabled=false;powerOff=false;stopPulse();if(!AlbumStore::mounted)return;
    AlbumStore::recoverFile(mappingFile);AlbumStore::recoverFile(preferenceFile);
    File f=LittleFS.open(mappingFile,"r");
    if(f){JsonDocument d;if(!deserializeJson(d,f)&&d["ids"].is<JsonArray>()&&d["ids"].size()==3)
      for(int k=0;k<3;k++)lightIDs[k]=String(d["ids"][k]|"");f.close();}
    File p=LittleFS.open(preferenceFile,"r");
    if(p){JsonDocument d;if(!deserializeJson(d,p))enabled=d["enabled"]|false;p.close();}
    lastMessage=enabled?"Bedroom Hue enabled; awaiting album":"Bedroom Hue off";
  }
  inline bool put(int k,JsonDocument &d){
    String payload,reply;serializeJson(d,payload);
    return request("PUT","light/"+lightIDs[k],payload,reply);
  }
  inline bool applyColour(int k,const String &hex,float brightness=75.0f,int duration=400){
    float x=0,y=0;
    if(!HueBridge::rgbToXY(hex,x,y)){lastMessage="Invalid Bedroom HEX colour";return false;}
    JsonDocument d;d["on"]["on"]=true;
    d["color"]["xy"]["x"]=x;d["color"]["xy"]["y"]=y;
    d["dimming"]["brightness"]=constrain(brightness,1.0f,100.0f);
    d["dynamics"]["duration"]=duration;
    return put(k,d);
  }
  inline bool applyThree(const String colors[3],int duration,const uint8_t* brightness=nullptr){
    if(powerOff)return true;
    bool ok=true;String errors;
    for(int k=0;k<3;k++)if(!applyColour(k,colors[k],brightness?brightness[k]:75.0f,duration)){
      ok=false;errors+=" "+String(k+1)+": "+lastMessage;
    }
    if(!ok)lastMessage="Bedroom Hue partial failure:"+errors;
    return ok;
  }
  inline bool sendBeige(){
    if(powerOff)return true;
    if(!configured()){lastMessage="Assign Bedroom lights first";return false;}
    stopPulse();String colours[3]={StandbyStore::bedroom[0],StandbyStore::bedroom[1],StandbyStore::bedroom[2]};
    bool ok=true;
    for(int k=0;k<3;k++)if(!applyColour(k,colours[k],StandbyStore::bedroomBrightness[k],450))ok=false;
    standbyActive=ok;
    if(ok){unsigned long now=millis();for(int k=0;k<3;k++){
      standbyLow[k]=false;standbyNextAt[k]=now+(unsigned long)StandbyStore::bedroomPeriods[k]*500UL+k*250UL;
    }}
    if(ok)lastMessage="Three Bedroom lights set to saved standby colours";
    return ok;
  }
  inline bool applyAlbum(int idx){
    if(!enabled||powerOff)return true;
    if(!configured()||!AlbumStore::validIndex(idx)){lastMessage="Bedroom lights or album unavailable";return false;}
    const auto &r=AlbumStore::albums[idx];stopPulse();
    if(!applyThree(r.bedroomColors,350,r.bedroomMax))return false;
    activeAlbum=idx;activeAlt=-1;idle=false;unsigned long now=millis();
    for(int k=0;k<3;k++)if(r.bedroomModes[k]=="pulse")
      pulseNextAt[k]=now+(unsigned long)r.bedroomPulsePeriods[k]*500UL+(unsigned long)k*210UL;
    lastMessage="Bedroom Hue album colours applied";return true;
  }
  inline bool applyAlternative(int idx,int slot){
    if(!enabled||powerOff)return true;
    if(!configured()||!AlbumStore::validIndex(idx)||slot<0||slot>=AlbumStore::ALTERNATE_SLOTS)return false;
    const auto &r=AlbumStore::albums[idx];
    if(!r.alternatives[slot].enabled)return false;
    stopPulse();
    if(!applyThree(r.alternatives[slot].bedroom,350,r.alternatives[slot].bedroomMax))return false;
    activeAlbum=idx;activeAlt=slot;idle=false;
    const unsigned long now=millis();
    for(int k=0;k<3;k++)if(r.bedroomModes[k]=="pulse")
      pulseNextAt[k]=now+(unsigned long)r.bedroomPulsePeriods[k]*500UL+(unsigned long)k*210UL;
    lastMessage="Bedroom Hue alternate palette active";
    return true;
  }
  inline bool setIdle(){return enabled?sendBeige():true;}
  // Momentarily power OFF all mapped Bedroom devices. The saved ON/OFF
  // preference and light assignments remain untouched.
  inline bool sendOff(){
    stopPulse();
    if(!configured()){
      lastMessage="Cannot power off Bedroom Hue: three lights not assigned";
      return false;
    }
    JsonDocument body;body["on"]["on"]=false;
    bool ok=true;String errors;
    for(int k=0;k<3;k++){
      if(!put(k,body)){ok=false;errors+=" "+String(k+1)+": "+lastMessage;}
    }
    lastMessage=ok?"Bedroom Hue physically OFF (preferences unchanged)":
      "Bedroom Hue OFF command incomplete:"+errors;
    return ok;
  }
  inline bool setEnabled(bool next,int idx){
    if(powerOff){
      powerOff=false;
      if(next==enabled)return next && AlbumStore::validIndex(idx)?applyAlbum(idx):sendBeige();
    }
    if(next==enabled){lastMessage=next?"Bedroom already on":"Bedroom already off";return true;}
    if(!configured()){lastMessage="Assign three Bedroom lights first";return false;}
    if(next){
      enabled=true;
      if(!(AlbumStore::validIndex(idx)?applyAlbum(idx):sendBeige())){
        enabled=false;stopPulse();return false;
      }
      if(!persist(true))return false;
      lastMessage="Bedroom Hue ON";return true;
    }
    if(!sendBeige())return false;
    enabled=false;if(!persist(false))return false;
    lastMessage="Bedroom Hue OFF; all three lights in saved standby colours";return true;
  }

  // Temporary mood: never persist or overwrite enabled Hue preferences.
  inline bool applyCandlelight(){
    if(!enabled||powerOff)return true;
    stopPulse();
    bool ok=true;
    for(int k=0;k<3;k++)if(!applyColour(k,CandlelightStore::bedroom[k],CandlelightStore::bedroomBrightness[k],850))ok=false;
    if(ok){
      candleActive=true;
      const unsigned long now=millis();
      for(int k=0;k<3;k++){candleDimmed[k]=false;candleNextAt[k]=now+(unsigned long)CandlelightStore::bedroomPeriods[k]*500UL+(unsigned long)k*250UL;}
      lastMessage="Candlelight colours and slow breathing active";
    }
    return ok;
  }
  inline void stopCandlelight(){candleActive=false;}
  inline bool candlePulseTick(){
    if(!candleActive||!enabled||!configured())return false;
    const unsigned long now=millis();
    for(int o=0;o<3;o++){
      const int k=(candleCursor+o)%3;
      if((int32_t)(now-candleNextAt[k])<0)continue;
      if(CandlelightStore::bedroomModes[k]!="pulse"){
        candleNextAt[k]=now+3000UL;continue;
      }
      const bool dim=!candleDimmed[k];
      const float peak=CandlelightStore::bedroomBrightness[k];
      JsonDocument d;
      d["dimming"]["brightness"]=dim?max(1.0f,peak*CandlelightStore::bedroomMins[k]/100.0f):peak;
      const unsigned long half=(unsigned long)CandlelightStore::bedroomPeriods[k]*500UL;
      d["dynamics"]["duration"]=(int)half;
      if(put(k,d)){candleDimmed[k]=dim;lastMessage="Candlelight breathing active";}
      candleNextAt[k]=millis()+half;
      candleCursor=(k+1)%3;
      break;
    }
    return true;
  }

  inline bool standbyPulseTick(){
    if(!standbyActive || !configured())return false;
    const unsigned long now=millis();
    for(int offset=0;offset<3;offset++){
      const int k=(standbyCursor+offset)%3;
      if((StandbyStore::bedroomModes[k])!="pulse" ||
         (int32_t)(now-standbyNextAt[k])<0)continue;
      const bool low=!standbyLow[k];
      const float peak=StandbyStore::bedroomBrightness[k];
      const unsigned long half=(unsigned long)StandbyStore::bedroomPeriods[k]*500UL;
      JsonDocument d;
      d["dimming"]["brightness"]=low?max(1.0f,peak*StandbyStore::bedroomMins[k]/100.0f):peak;
      d["dynamics"]["duration"]=(int)half;
      if(put(k,d)){standbyLow[k]=low;lastMessage="Standby Organic Pulse active";}
      standbyNextAt[k]=millis()+half;
      standbyCursor=(k+1)%3;break;
    }
    return true; // suppress album pulse while in standby
  }
  inline void loop(){
    if(powerOff)return;
    if(standbyPulseTick())return;
    if(candlePulseTick())return;
    if(!enabled||idle||!configured()||!AlbumStore::validIndex(activeAlbum))return;
    unsigned long now=millis();if((int32_t)(now-retryAfter)<0)return;
    const auto &r=AlbumStore::albums[activeAlbum];
    for(int o=0;o<3;o++){
      int k=(pulseCursor+o)%3;
      if(r.bedroomModes[k]!="pulse"||!pulseNextAt[k]||(int32_t)(now-pulseNextAt[k])<0)continue;
      unsigned long half=(unsigned long)r.bedroomPulsePeriods[k]*500UL;
      bool low=!pulseLow[k];
      const uint8_t peak=activeAlt>=0?r.alternatives[activeAlt].bedroomMax[k]:r.bedroomMax[k];
      const uint8_t floor=activeAlt>=0?r.alternatives[activeAlt].bedroomMin[k]:r.bedroomMin[k];
      JsonDocument d;d["dimming"]["brightness"]=low?floor:peak;
      d["dynamics"]["duration"]=(int)half;
      if(put(k,d)){pulseLow[k]=low;lastMessage="Bedroom Hue Organic Pulse active";}
      else{retryAfter=millis()+8000UL;lastMessage="Bedroom Hue pulse command failed; retrying";}
      pulseNextAt[k]=millis()+half;pulseCursor=(k+1)%3;break;
    }
  }
  inline void writeStatus(JsonDocument &d){
    d["bedroomEnabled"]=enabled;d["bedroomConfigured"]=configured();
    d["bedroomMessage"]=lastMessage;d["bedroomHttpCode"]=lastHttpCode;
    d["bedroomPulseActive"]=enabled&&!idle;
  }
  inline void writeMapping(JsonDocument &d){
    JsonArray mapped=d["mapped"].to<JsonArray>();for(int k=0;k<3;k++)mapped.add(lightIDs[k]);
    d["configured"]=configured();JsonArray a=d["lights"].to<JsonArray>();
    for(int k=0;k<candidateCount;k++){
      JsonObject row=a.add<JsonObject>();row["id"]=candidates[k].id;row["name"]=candidates[k].name;row["color"]=candidates[k].colour;
    }d["message"]=lastMessage;
  }
}
