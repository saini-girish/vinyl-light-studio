#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "AlbumStore.h"
#include "Config.h"

// v0.8.5 - Dedicated, persistent, per-light candlelight colours.
// These are NOT album colours and never affect genuine power-off actions.
// Individual defaults preserve the prior #DCCCB7 standby appearance.
namespace CandlelightStore {
  static constexpr const char *path="/candlelight_colours_v092.json";
  static String nano[7],kitchen[2],bedroom[3];
  static uint8_t nanoBrightness[7],kitchenBrightness[2],bedroomBrightness[3];
  static String nanoModes[7],kitchenModes[2],bedroomModes[3];
  static uint8_t nanoPeriods[7],kitchenPeriods[2],bedroomPeriods[3];
  static uint8_t nanoMins[7],kitchenMins[2],bedroomMins[3];
  static String lastError;
  inline bool validNumberArray(JsonVariantConst arr,int n,int lo,int hi){
    if(!arr.is<JsonArrayConst>()||arr.size()!=n)return false;
    for(int i=0;i<n;i++)if(!arr[i].is<int>()||arr[i].as<int>()<lo||arr[i].as<int>()>hi)return false;
    return true;
  }
  inline bool validModes(JsonVariantConst arr,int n){
    if(!arr.is<JsonArrayConst>()||arr.size()!=n)return false;
    for(int i=0;i<n;i++){
      if(!arr[i].is<const char*>())return false;
      const String v=arr[i].as<String>();if(v!="static"&&v!="pulse")return false;
    }
    return true;
  }
  inline bool validExtras(JsonDocument &d){
    const int counts[3]={7,2,3};
    const char* pref[3]={"nanoleaf","kitchen","bedroom"};
    for(int g=0;g<3;g++){
      String b=String(pref[g])+"Brightness",m=String(pref[g])+"Modes";
      String p=String(pref[g])+"Periods",v=String(pref[g])+"Mins";
      if(!d[b].isNull()&&!validNumberArray(d[b],counts[g],1,100))return false;
      if(!d[m].isNull()&&!validModes(d[m],counts[g]))return false;
      if(!d[p].isNull()&&!validNumberArray(d[p],counts[g],2,16))return false;
      if(!d[v].isNull()&&!validNumberArray(d[v],counts[g],20,100))return false;
    }return true;
  }
  inline void copyExtras(JsonDocument &d){
    const int counts[3]={7,2,3};
    const char* pref[3]={"nanoleaf","kitchen","bedroom"};
    uint8_t* bs[3]={nanoBrightness,kitchenBrightness,bedroomBrightness};
    String* ms[3]={nanoModes,kitchenModes,bedroomModes};
    uint8_t* ps[3]={nanoPeriods,kitchenPeriods,bedroomPeriods};
    uint8_t* vs[3]={nanoMins,kitchenMins,bedroomMins};
    for(int g=0;g<3;g++){
      String b=String(pref[g])+"Brightness",m=String(pref[g])+"Modes";
      String p=String(pref[g])+"Periods",v=String(pref[g])+"Mins";
      for(int i=0;i<counts[g];i++){
        if(!d[b].isNull())bs[g][i]=d[b][i].as<uint8_t>();
        if(!d[m].isNull())ms[g][i]=d[m][i].as<String>();
        if(!d[p].isNull())ps[g][i]=d[p][i].as<uint8_t>();
        if(!d[v].isNull())vs[g][i]=d[v][i].as<uint8_t>();
      }
    }
  }
  inline void writeExtras(JsonDocument &d){
    const int counts[3]={7,2,3};
    const char* pref[3]={"nanoleaf","kitchen","bedroom"};
    uint8_t* bs[3]={nanoBrightness,kitchenBrightness,bedroomBrightness};
    String* ms[3]={nanoModes,kitchenModes,bedroomModes};
    uint8_t* ps[3]={nanoPeriods,kitchenPeriods,bedroomPeriods};
    uint8_t* vs[3]={nanoMins,kitchenMins,bedroomMins};
    for(int g=0;g<3;g++){
      String b=String(pref[g])+"Brightness",m=String(pref[g])+"Modes";
      String p=String(pref[g])+"Periods",v=String(pref[g])+"Mins";
      JsonArray ba=d[b].to<JsonArray>(),ma=d[m].to<JsonArray>();
      JsonArray pa=d[p].to<JsonArray>(),va=d[v].to<JsonArray>();
      for(int i=0;i<counts[g];i++){
        ba.add(bs[g][i]);ma.add(ms[g][i]);pa.add(ps[g][i]);va.add(vs[g][i]);
      }
    }
  }
  inline void defaults(){
    for(int i=0;i<7;i++){nanoBrightness[i]=100;nanoModes[i]="pulse";nanoPeriods[i]=16;nanoMins[i]=70;}
    for(int i=0;i<2;i++){kitchenBrightness[i]=64;kitchenModes[i]="pulse";kitchenPeriods[i]=8;kitchenMins[i]=68;}
    for(int i=0;i<3;i++){bedroomBrightness[i]=64;bedroomModes[i]="pulse";bedroomPeriods[i]=8;bedroomMins[i]=68;}
    const char* warmN[7]={"#BA5A1A","#D78328","#9C4317","#F3A43C","#BF6C23","#E6A45A","#8E3C19"};
    const char* warmK[2]={"#DA8534","#C56A2B"};
    const char* warmB[3]={"#C26828","#E5A45B","#A44C1F"};
    for(int i=0;i<7;i++)nano[i]=warmN[i];
    for(int i=0;i<2;i++)kitchen[i]=warmK[i];
    for(int i=0;i<3;i++)bedroom[i]=warmB[i];
  }
  inline void write(JsonDocument &d){
    d["version"]=2;
    JsonArray a=d["nanoleaf"].to<JsonArray>();for(int i=0;i<7;i++)a.add(nano[i]);
    JsonArray b=d["kitchen"].to<JsonArray>();for(int i=0;i<2;i++)b.add(kitchen[i]);
    JsonArray c=d["bedroom"].to<JsonArray>();for(int i=0;i<3;i++)c.add(bedroom[i]);
    writeExtras(d);
  }
  inline String json(){JsonDocument d;write(d);String out;serializeJson(d,out);return out;}
  inline bool validArray(JsonVariantConst arr,int n){
    if(!arr.is<JsonArrayConst>()||arr.size()!=n)return false;
    for(int i=0;i<n;i++)if(!arr[i].is<const char*>()||!AlbumStore::validColour(String(arr[i].as<const char*>())))return false;
    return true;
  }
  inline bool valid(JsonDocument &d){
    return validArray(d["nanoleaf"],7)&&validArray(d["kitchen"],2)&&validArray(d["bedroom"],3)&&validExtras(d);
  }
  inline bool assign(JsonDocument &d){
    if(!valid(d)){lastError="Provide exactly 7 Nanoleaf, 2 Kitchen and 3 Bedroom HEX colours (#RRGGBB)";return false;}
    for(int i=0;i<7;i++)nano[i]=String(d["nanoleaf"][i].as<const char*>());
    for(int i=0;i<2;i++)kitchen[i]=String(d["kitchen"][i].as<const char*>());
    for(int i=0;i<3;i++)bedroom[i]=String(d["bedroom"][i].as<const char*>());
    copyExtras(d);
    return true;
  }
  inline void begin(){
    defaults();
    if(!AlbumStore::mounted){lastError="LittleFS unavailable; using default candlelight";return;}
    AlbumStore::recoverFile(path);
    File f=LittleFS.open(path,"r");if(!f)return;
    JsonDocument d;DeserializationError err=deserializeJson(d,f);f.close();
    if(err || !assign(d)){defaults();lastError="Invalid saved candlelight colours; using default candlelight";}
  }
  inline bool update(const String &raw){
    if(!AlbumStore::mounted){lastError="LittleFS unavailable";return false;}
    if(raw.length()>4096){lastError="Candlelight palette too large";return false;}
    JsonDocument d;
    if(deserializeJson(d,raw)){lastError="Invalid candlelight colour JSON";return false;}
    if(!valid(d)){lastError="Expected 7 Nanoleaf, 2 Kitchen and 3 Bedroom HEX colours";return false;}
    // Work from a snapshot so a failed flash write cannot mutate live settings.
    String previous=json();
    if(!assign(d))return false;
    String saved;
    {JsonDocument canon;write(canon);
     serializeJson(canon,saved);
    }
    // Persist first: on failure the current in-memory palette remains intact.
    if(!AlbumStore::atomicSave(path,saved)){
      String why=AlbumStore::lastError;JsonDocument rollback;
      if(!deserializeJson(rollback,previous))assign(rollback);
      lastError=why;return false;
    }
    lastError="";return true;
  }
}
