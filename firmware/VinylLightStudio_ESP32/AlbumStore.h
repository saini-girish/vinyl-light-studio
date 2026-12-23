#pragma once
#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "AlbumDatabase.h"

// A safe overlay library: Example albums + writable per-album overrides.
// Saving an album never changes the factory database baked into firmware.
namespace AlbumStore {
  static constexpr int BASE_COUNT = (int)VLS_ALBUM_COUNT;
  static constexpr int MAX_ALBUMS = 96;
  static constexpr int SPOTIFY_SCENE_INDEX = MAX_ALBUMS - 1;
  static constexpr int MAX_TAGS = 8;
  static constexpr int ALTERNATE_SLOTS = 2;
  struct Record {
    String id, title, artist, uid, mode, rhythmScene, colors[7];
    // `uid` stays for backward compatibility; `uids` is the authoritative list.
    String uids[MAX_TAGS];
    uint8_t uidCount=0;
    struct AlternatePalette {
      bool enabled=false;
      String nanoleaf[7], kitchen[2], bedroom[3];
      uint8_t nanoMax[7],nanoMin[7],kitchenMax[2],kitchenMin[2],bedroomMax[3],bedroomMin[3];
    } alternatives[ALTERNATE_SLOTS];
    int pulsePeriod=8, pulseMinPercent=55;
    uint8_t nanoMax[7]={100,100,100,100,100,100,100};
    uint8_t nanoMin[7]={55,55,55,55,55,55,55};
    uint8_t hueMax[2]={75,75},hueMin[2]={41,41};
    uint8_t bedroomMax[3]={75,75,75},bedroomMin[3]={41,41};
    String hueColors[2], hueModes[2]; // order: Kitchen lightstrip, floor lamp
    int huePulsePeriods[2]={8,8}, huePulseMins[2]={55,55};
    String bedroomColors[3], bedroomModes[3]; // left desk, right desk, floor
    int bedroomPulsePeriods[3]={8,8,8}, bedroomPulseMins[3]={55,55,55};
    bool deleted = false;
  };
  static Record albums[MAX_ALBUMS];
  static int count = BASE_COUNT;
  static bool mounted = false;
  static String lastError;

  inline String path(int i) { return "/a_" + String(i) + ".json"; }
  inline String coverPath(int i) { return "/c_" + String(i) + ".jpg"; }
  inline bool validIndex(int i) { return (i >= 0 && i < count && !albums[i].deleted) || i == SPOTIFY_SCENE_INDEX; }
  inline bool validColour(const String &s) {
    if (s.length()!=7 || s[0]!='#') return false;
    for (int i=1;i<7;i++) if (!isxdigit((unsigned char)s[i])) return false;
    return true;
  }
  inline String normalizeUID(String s) {
    s.trim();s.toUpperCase();s.replace(":","");s.replace("-","");s.replace(" ","");
    return s;
  }
  // Two-rename replacement with a rollback copy. Files survive interrupted
  // writes; the original is not destroyed before the new file is ready.
  inline void recoverFile(const String &name) {
    if(!mounted)return;
    const String bak=name+".bak";
    if(!LittleFS.exists(name)&&LittleFS.exists(bak)) LittleFS.rename(bak,name);
    if(LittleFS.exists(name)&&LittleFS.exists(bak))LittleFS.remove(bak);
    LittleFS.remove(name+".tmp");
  }
  inline bool replacePrepared(const String &name,const String &tmp) {
    const String bak=name+".bak";
    LittleFS.remove(bak);
    bool had=LittleFS.exists(name);
    if(had && !LittleFS.rename(name,bak)){
      lastError="Unable to back up existing file";LittleFS.remove(tmp);return false;
    }
    if(!LittleFS.rename(tmp,name)){
      if(had)LittleFS.rename(bak,name);
      LittleFS.remove(tmp);lastError="Unable to commit file";return false;
    }
    if(had)LittleFS.remove(bak);
    return true;
  }
  inline bool atomicSave(const String &name,const String &data) {
    if (!mounted) { lastError="LittleFS unavailable"; return false; }
    String tmp=name+".tmp";
    File f=LittleFS.open(tmp,"w");
    if(!f){lastError="Cannot open writable file (storage full?)";return false;}
    bool ok=f.print(data)==data.length();f.flush();f.close();
    if(!ok){LittleFS.remove(tmp);lastError="Storage write incomplete";return false;}
    return replacePrepared(name,tmp);
  }
  inline void suggestedHue(Record &r) {
    // Same two complementary saved Nanoleaf colours used by v0.6 aesthetic:
    // top-central panel #4 for countertop, panel #2 for floor lamp.
    r.hueColors[0]=r.colors[3];r.hueColors[1]=r.colors[1];
    for(int k=0;k<2;k++){
      r.hueModes[k]=r.mode=="pulse"?"pulse":"static";
      r.huePulsePeriods[k]=r.pulsePeriod;
      r.huePulseMins[k]=r.pulseMinPercent;
    }
  }
  inline void suggestedBedroom(Record &r) {
    // Distinct, harmonious defaults from existing physical Nanoleaf palette.
    const int source[3]={2,4,1};
    for(int k=0;k<3;k++){
      r.bedroomColors[k]=r.colors[source[k]];
      r.bedroomModes[k]=r.mode=="pulse"?"pulse":"static";
      r.bedroomPulsePeriods[k]=r.pulsePeriod;
      r.bedroomPulseMins[k]=r.pulseMinPercent;
    }
  }
  // 1..100 is the physical light percentage. Minimum is an absolute level,
  // not a percentage of maximum. Legacy records retain approximately their
  // previous breathing envelope until the user edits and saves new limits.
  inline uint8_t level(JsonVariantConst v,int fallback){
    if(v.is<int>()){int x=v.as<int>();if(x>=1&&x<=100)return (uint8_t)x;}
    return (uint8_t)constrain(fallback,1,100);
  }
  inline bool validRange(uint8_t maximum,uint8_t minimum){
    return maximum>=1&&maximum<=100&&minimum>=1&&minimum<=maximum;
  }
  inline void fromJson(Record &r, JsonVariantConst v) {
    r.id=String(v["id"] | "");r.title=String(v["title"] | "");r.artist=String(v["artist"] | "");
    r.uid=normalizeUID(String(v["uid"] | ""));r.mode=String(v["mode"] | "static");
    r.rhythmScene=String(v["rhythmScene"] | "");r.deleted=v["deleted"] | false;
    // Older 26 records had 'rhythm' as a placeholder for animation.
    // In v0.4 they default to sound-independent Slow Pulse.
    if(r.mode=="rhythm")r.mode="pulse";
    r.pulsePeriod=v["pulsePeriod"] | 8;
    r.pulseMinPercent=v["pulseMinPercent"] | 55;
    for (int j=0;j<7;j++) r.colors[j]=String(v["colors"][j] | "#DCCCB7");
    suggestedHue(r);
    suggestedBedroom(r);
    // Preserve the exact existing v0.9.8 per-panel breathing envelope when
    // loading a legacy album that lacks independent brightness arrays.
    static const int LEGACY_TOP[7]={99,94,100,92,97,100,95};
    static const int LEGACY_BOTTOM_OFFSET[7]={-9,9,-4,5,-12,3,-6};
    for(int k=0;k<7;k++){
      const bool oldPulse=r.mode=="pulse";
      const int oldPeak=oldPulse?LEGACY_TOP[k]:100;
      const int oldFloor=oldPulse?constrain(r.pulseMinPercent+LEGACY_BOTTOM_OFFSET[k],20,80):r.pulseMinPercent;
      r.nanoMax[k]=level(v["nanoMax"][k],oldPeak);
      r.nanoMin[k]=level(v["nanoMin"][k],min((int)r.nanoMax[k],oldFloor));
    }
    for(int k=0;k<2;k++){
      r.hueMax[k]=level(v["hueMax"][k],75);
      r.hueMin[k]=level(v["hueMin"][k],min((int)r.hueMax[k],(75*r.huePulseMins[k]+50)/100));
    }
    for(int k=0;k<3;k++){
      r.bedroomMax[k]=level(v["bedroomMax"][k],75);
      r.bedroomMin[k]=level(v["bedroomMin"][k],min((int)r.bedroomMax[k],(75*r.bedroomPulseMins[k]+50)/100));
    }
    r.uidCount=0;
    for(int k=0;k<MAX_TAGS;k++)r.uids[k]="";
    if(v["uids"].is<JsonArrayConst>()){
      for(JsonVariantConst entry:v["uids"].as<JsonArrayConst>()){
        if(r.uidCount<MAX_TAGS)r.uids[r.uidCount++]=normalizeUID(entry.as<String>());
        else break; // oversized legacy record: safely ignore extra UIDs
      }
    }else if(r.uid.length()){
      r.uids[0]=r.uid;r.uidCount=1;
    }
    r.uid=r.uidCount?r.uids[0]:"";
    for(int slot=0;slot<ALTERNATE_SLOTS;slot++){
      auto &alt=r.alternatives[slot];
      for(int k=0;k<7;k++)alt.nanoleaf[k]=r.colors[k];
      for(int k=0;k<2;k++)alt.kitchen[k]=r.hueColors[k];
      for(int k=0;k<3;k++)alt.bedroom[k]=r.bedroomColors[k];
      const JsonVariantConst a=v["alternatives"][slot];
      alt.enabled=a["enabled"] | false;
      for(int k=0;k<7;k++)if(a["nanoleaf"][k].is<const char*>())alt.nanoleaf[k]=a["nanoleaf"][k].as<String>();
      for(int k=0;k<2;k++)if(a["kitchen"][k].is<const char*>())alt.kitchen[k]=a["kitchen"][k].as<String>();
      for(int k=0;k<3;k++)if(a["bedroom"][k].is<const char*>())alt.bedroom[k]=a["bedroom"][k].as<String>();
      for(int k=0;k<7;k++){
        alt.nanoMax[k]=level(a["nanoMax"][k],r.nanoMax[k]);
        alt.nanoMin[k]=level(a["nanoMin"][k],min((int)alt.nanoMax[k],(int)r.nanoMin[k]));
      }
      for(int k=0;k<2;k++){
        alt.kitchenMax[k]=level(a["kitchenMax"][k],r.hueMax[k]);
        alt.kitchenMin[k]=level(a["kitchenMin"][k],min((int)alt.kitchenMax[k],(int)r.hueMin[k]));
      }
      for(int k=0;k<3;k++){
        alt.bedroomMax[k]=level(a["bedroomMax"][k],r.bedroomMax[k]);
        alt.bedroomMin[k]=level(a["bedroomMin"][k],min((int)alt.bedroomMax[k],(int)r.bedroomMin[k]));
      }
    }
    for(int k=0;k<3;k++){
      if(v["bedroomColors"][k].is<const char*>())r.bedroomColors[k]=String(v["bedroomColors"][k].as<const char*>());
      if(v["bedroomModes"][k].is<const char*>())r.bedroomModes[k]=String(v["bedroomModes"][k].as<const char*>());
      r.bedroomPulsePeriods[k]=v["bedroomPulsePeriods"][k] | r.bedroomPulsePeriods[k];
      r.bedroomPulseMins[k]=v["bedroomPulseMins"][k] | r.bedroomPulseMins[k];
      if(v["bedroomMin"][k].isNull())r.bedroomMin[k]=min((int)r.bedroomMax[k],(75*r.bedroomPulseMins[k]+50)/100);
    }
    for(int k=0;k<2;k++){
      if(v["hueColors"][k].is<const char*>())r.hueColors[k]=String(v["hueColors"][k].as<const char*>());
      if(v["hueModes"][k].is<const char*>())r.hueModes[k]=String(v["hueModes"][k].as<const char*>());
      r.huePulsePeriods[k]=v["huePulsePeriods"][k] | r.huePulsePeriods[k];
      r.huePulseMins[k]=v["huePulseMins"][k] | r.huePulseMins[k];
      if(v["hueMin"][k].isNull())r.hueMin[k]=min((int)r.hueMax[k],(75*r.huePulseMins[k]+50)/100);
    }
    for(int slot=0;slot<ALTERNATE_SLOTS;slot++){
      const JsonVariantConst a=v["alternatives"][slot];
      for(int k=0;k<2;k++)if(a["kitchenMin"][k].isNull())
        r.alternatives[slot].kitchenMin[k]=min((int)r.alternatives[slot].kitchenMax[k],(int)r.hueMin[k]);
      for(int k=0;k<3;k++)if(a["bedroomMin"][k].isNull())
        r.alternatives[slot].bedroomMin[k]=min((int)r.alternatives[slot].bedroomMax[k],(int)r.bedroomMin[k]);
    }
  }
  inline void toJson(JsonObject v, const Record &r, int i) {
    v["index"]=i;v["id"]=r.id;v["title"]=r.title;v["artist"]=r.artist;
    v["uid"]=r.uid;v["mode"]=r.mode;v["rhythmScene"]=r.rhythmScene;
    JsonArray tags=v["uids"].to<JsonArray>();
    for(int k=0;k<r.uidCount&&k<MAX_TAGS;k++)tags.add(r.uids[k]);
    JsonArray alts=v["alternatives"].to<JsonArray>();
    for(int slot=0;slot<ALTERNATE_SLOTS;slot++){
      const auto &alt=r.alternatives[slot];
      JsonObject obj=alts.add<JsonObject>();obj["enabled"]=alt.enabled;
      if(!alt.enabled)continue;
      JsonArray nano=obj["nanoleaf"].to<JsonArray>();for(int k=0;k<7;k++)nano.add(alt.nanoleaf[k]);
      JsonArray kit=obj["kitchen"].to<JsonArray>();for(int k=0;k<2;k++)kit.add(alt.kitchen[k]);
      JsonArray bed=obj["bedroom"].to<JsonArray>();for(int k=0;k<3;k++)bed.add(alt.bedroom[k]);
      JsonArray nm=obj["nanoMax"].to<JsonArray>(),nn=obj["nanoMin"].to<JsonArray>();
      for(int k=0;k<7;k++){nm.add(alt.nanoMax[k]);nn.add(alt.nanoMin[k]);}
      JsonArray km=obj["kitchenMax"].to<JsonArray>(),kn=obj["kitchenMin"].to<JsonArray>();
      for(int k=0;k<2;k++){km.add(alt.kitchenMax[k]);kn.add(alt.kitchenMin[k]);}
      JsonArray bm=obj["bedroomMax"].to<JsonArray>(),bn=obj["bedroomMin"].to<JsonArray>();
      for(int k=0;k<3;k++){bm.add(alt.bedroomMax[k]);bn.add(alt.bedroomMin[k]);}
    }
    v["pulsePeriod"]=r.pulsePeriod;v["pulseMinPercent"]=r.pulseMinPercent;
    JsonArray nm=v["nanoMax"].to<JsonArray>(),nn=v["nanoMin"].to<JsonArray>();
    for(int k=0;k<7;k++){nm.add(r.nanoMax[k]);nn.add(r.nanoMin[k]);}
    JsonArray km=v["hueMax"].to<JsonArray>(),kn=v["hueMin"].to<JsonArray>();
    for(int k=0;k<2;k++){km.add(r.hueMax[k]);kn.add(r.hueMin[k]);}
    JsonArray bm=v["bedroomMax"].to<JsonArray>(),bn=v["bedroomMin"].to<JsonArray>();
    for(int k=0;k<3;k++){bm.add(r.bedroomMax[k]);bn.add(r.bedroomMin[k]);}
    v["deleted"]=r.deleted;
    JsonArray c=v["colors"].to<JsonArray>();for (int j=0;j<7;j++) c.add(r.colors[j]);
    JsonArray hc=v["hueColors"].to<JsonArray>(),hm=v["hueModes"].to<JsonArray>();
    JsonArray hp=v["huePulsePeriods"].to<JsonArray>(),hd=v["huePulseMins"].to<JsonArray>();
    for(int k=0;k<2;k++){hc.add(r.hueColors[k]);hm.add(r.hueModes[k]);hp.add(r.huePulsePeriods[k]);hd.add(r.huePulseMins[k]);}
    JsonArray bc=v["bedroomColors"].to<JsonArray>(),bModes=v["bedroomModes"].to<JsonArray>();
    JsonArray bp=v["bedroomPulsePeriods"].to<JsonArray>(),bd=v["bedroomPulseMins"].to<JsonArray>();
    for(int k=0;k<3;k++){bc.add(r.bedroomColors[k]);bModes.add(r.bedroomModes[k]);bp.add(r.bedroomPulsePeriods[k]);bd.add(r.bedroomPulseMins[k]);}
  }
  inline String jsonString(const Record &r,int idx) {
    JsonDocument doc;toJson(doc.to<JsonObject>(),r,idx);String s;serializeJson(doc,s);return s;
  }
  inline bool begin(bool allowFilesystemMount=true) {
    static const int legacyTop[7]={99,94,100,92,97,100,95};
    static const int legacyOffsets[7]={-9,9,-4,5,-12,3,-6};
    for (int i=0;i<BASE_COUNT;i++) {
      const VlsAlbum &b=VLS_ALBUMS[i];
      Record &r=albums[i];r.id=b.id;r.title=b.title;r.artist=b.artist;r.uid=b.uid;
      r.mode=(String(b.mode)=="rhythm")?"pulse":String(b.mode);
      r.rhythmScene=b.rhythmScene;r.pulsePeriod=8;r.pulseMinPercent=55;r.deleted=false;
      for(int j=0;j<7;j++){
        r.colors[j]=b.colors[j];
        r.nanoMax[j]=r.mode=="pulse"?legacyTop[j]:100;
        r.nanoMin[j]=r.mode=="pulse"?
          constrain(r.pulseMinPercent+legacyOffsets[j],20,80):r.pulseMinPercent;
      }
      suggestedHue(r);
      suggestedBedroom(r);
      r.uidCount=r.uid.length()?1:0;
      if(r.uidCount)r.uids[0]=normalizeUID(r.uid);
      for(int slot=0;slot<ALTERNATE_SLOTS;slot++){
        auto &a=r.alternatives[slot];a.enabled=false;
        for(int k=0;k<7;k++)a.nanoleaf[k]=r.colors[k];
        for(int k=0;k<2;k++)a.kitchen[k]=r.hueColors[k];
        for(int k=0;k<3;k++)a.bedroom[k]=r.bedroomColors[k];
        for(int k=0;k<7;k++){a.nanoMax[k]=r.nanoMax[k];a.nanoMin[k]=r.nanoMin[k];}
        for(int k=0;k<2;k++){a.kitchenMax[k]=r.hueMax[k];a.kitchenMin[k]=r.hueMin[k];}
        for(int k=0;k<3;k++){a.bedroomMax[k]=r.bedroomMax[k];a.bedroomMin[k]=r.bedroomMin[k];}
      }
    }
    if(!allowFilesystemMount){
      mounted=false;
      lastError="Incompatible old LittleFS size: startup mount disabled until explicit OTA migration";
      Serial.println(lastError);
      return false;
    }
    // First use creates the filesystem. IMPORTANT: a later incompatible partition
    // change may reformat it; export a backup before changing flash layout.
    mounted=LittleFS.begin(false);
    if(!mounted){lastError="LittleFS could not mount; NOT reformatted to protect album data";Serial.println(lastError);return false;}
    recoverFile("/count.txt");
    if (LittleFS.exists("/count.txt")) {
      File f=LittleFS.open("/count.txt","r");
      if (f) {int n=f.readString().toInt();f.close();if(n>=BASE_COUNT&&n<=SPOTIFY_SCENE_INDEX)count=n;}
    }
    // Recover a freshly created album if power was lost between its record
    // commit and the count update.
    while(count<SPOTIFY_SCENE_INDEX && LittleFS.exists(path(count)))count++;
    for (int i=0;i<count;i++) {
      recoverFile(path(i));recoverFile(coverPath(i));
      if (i>=BASE_COUNT) albums[i].deleted=true;
      File f=LittleFS.open(path(i),"r");
      if (!f) continue;
      JsonDocument d;
      auto e=deserializeJson(d,f);f.close();
      if(!e && d.is<JsonObject>()) fromJson(albums[i],d.as<JsonVariantConst>());
      else Serial.printf("Ignoring corrupted album override %d\n",i);
    }
    Serial.printf("AlbumStore: %d indexed albums, LittleFS %lu/%lu bytes\n",count,
      (unsigned long)LittleFS.usedBytes(),(unsigned long)LittleFS.totalBytes());
    return true;
  }
  inline String asJson() {
    // Legacy endpoint retained for older clients. The v0.9.9b website uses
    // asJsonPage() instead to avoid serializing all 52+ albums in one response.
    JsonDocument doc;JsonArray list=doc.to<JsonArray>();
    for(int i=0;i<count;i++) if(!albums[i].deleted)toJson(list.add<JsonObject>(),albums[i],i);
    String s;serializeJson(doc,s);return s;
  }
  inline String asJsonPage(int offset, int limit) {
    // A small bounded JSON document avoids excessive temporary heap use.
    // Cursor counts physical indices, including deleted albums, so pages are stable.
    offset=constrain(offset,0,count);
    limit=constrain(limit,1,8);
    const int end=min(count,offset+limit);
    JsonDocument doc;
    JsonObject out=doc.to<JsonObject>();
    JsonArray items=out["albums"].to<JsonArray>();
    for(int i=offset;i<end;i++)if(!albums[i].deleted)
      toJson(items.add<JsonObject>(),albums[i],i);
    out["nextOffset"]=end;
    out["complete"]=(end>=count);
    out["totalIndexed"]=count;
    String json;serializeJson(doc,json);
    return json;
  }
  inline bool validate(Record &r,int replacing) {
    r.title.trim();r.artist.trim();r.rhythmScene.trim();r.uid=normalizeUID(r.uid);
    if(!r.title.length()||!r.artist.length()||r.title.length()>140||r.artist.length()>140) {
      lastError="Title and artist required (maximum 140 characters)";return false;
    }
    if(r.uidCount>MAX_TAGS){lastError="Maximum 8 NFC tags per album";return false;}
    for(int k=0;k<r.uidCount;k++){
      r.uids[k]=normalizeUID(r.uids[k]);
      const String &tag=r.uids[k];
      if(tag.length()<8||tag.length()>20 || (tag.length()&1)){
        lastError="NFC UID must be 8–20 hexadecimal characters (whole bytes)";return false;
      }
      for(unsigned j=0;j<tag.length();j++)if(!isxdigit((unsigned char)tag[j])){
        lastError="NFC UID must contain only hexadecimal characters";return false;
      }
      for(int n=0;n<k;n++)if(tag==r.uids[n]){
        lastError="Duplicate NFC tag on this album";return false;
      }
      for(int i=0;i<count;i++)if(i!=replacing&&!albums[i].deleted){
        for(int n=0;n<albums[i].uidCount;n++)if(tag==albums[i].uids[n]){
          lastError="NFC UID already assigned to another album";return false;
        }
      }
    }
    r.uid=r.uidCount?r.uids[0]:"";
    for(int slot=0;slot<ALTERNATE_SLOTS;slot++){
      const auto &alt=r.alternatives[slot];
      if(!alt.enabled)continue;
      for(int k=0;k<7;k++)if(!validColour(alt.nanoleaf[k])){
        lastError="Invalid alternate Nanoleaf colour";return false;
      }
      for(int k=0;k<2;k++)if(!validColour(alt.kitchen[k])){
        lastError="Invalid alternate Kitchen colour";return false;
      }
      for(int k=0;k<3;k++)if(!validColour(alt.bedroom[k])){
        lastError="Invalid alternate Bedroom colour";return false;
      }
      for(int k=0;k<7;k++)if(!validRange(alt.nanoMax[k],alt.nanoMin[k])){
        lastError="Alternate Nanoleaf: minimum must be at most maximum";return false;
      }
      for(int k=0;k<2;k++)if(!validRange(alt.kitchenMax[k],alt.kitchenMin[k])){
        lastError="Alternate Kitchen: minimum must be at most maximum";return false;
      }
      for(int k=0;k<3;k++)if(!validRange(alt.bedroomMax[k],alt.bedroomMin[k])){
        lastError="Alternate Bedroom: minimum must be at most maximum";return false;
      }
    }
    if(r.mode!="static" && r.mode!="pulse"){
      lastError="Mode must be static or pulse";return false;
    }
    if(r.pulsePeriod<2||r.pulsePeriod>20||r.pulseMinPercent<30||r.pulseMinPercent>85){
      lastError="Pulse settings out of range";return false;
    }
    for(int k=0;k<7;k++)if(!validRange(r.nanoMax[k],r.nanoMin[k])){
      lastError="Nanoleaf minimum brightness exceeds maximum";return false;
    }
    for(int k=0;k<2;k++)if(!validRange(r.hueMax[k],r.hueMin[k])){
      lastError="Kitchen minimum brightness exceeds maximum";return false;
    }
    for(int k=0;k<3;k++)if(!validRange(r.bedroomMax[k],r.bedroomMin[k])){
      lastError="Bedroom minimum brightness exceeds maximum";return false;
    }
    if(r.rhythmScene.length()>100){lastError="Rhythm scene name too long";return false;}
    for(int j=0;j<7;j++)if(!validColour(r.colors[j])){lastError="Invalid #RRGGBB colour";return false;}
    for(int k=0;k<2;k++){
      if(!validColour(r.hueColors[k])){lastError="Invalid Kitchen Hue colour";return false;}
      if(r.hueModes[k]!="static"&&r.hueModes[k]!="pulse"){
        lastError="Kitchen Hue mode must be static or pulse";return false;
      }
      if(r.huePulsePeriods[k]<2||r.huePulsePeriods[k]>16||r.huePulseMins[k]<30||r.huePulseMins[k]>85){
        lastError="Kitchen Hue pulse setting out of range";return false;
      }
    }
    for(int k=0;k<3;k++){
      if(!validColour(r.bedroomColors[k])){lastError="Invalid Bedroom Hue colour";return false;}
      if(r.bedroomModes[k]!="static" && r.bedroomModes[k]!="pulse"){
        lastError="Bedroom Hue mode must be static or pulse";return false;
      }
      if(r.bedroomPulsePeriods[k]<2||r.bedroomPulsePeriods[k]>16||r.bedroomPulseMins[k]<30||r.bedroomPulseMins[k]>85){
        lastError="Bedroom Hue pulse setting out of range";return false;
      }
    }
    return true;
  }
  inline bool saveJson(const String &raw,int &outIndex) {
    JsonDocument d;auto err=deserializeJson(d,raw);
    if(err||!d.is<JsonObject>()){lastError="Invalid JSON album record";return false;}
    if(d["uids"].is<JsonArray>() && d["uids"].size()>MAX_TAGS){
      lastError="Maximum 8 NFC tags per album";return false;
    }
    if(d["alternatives"].is<JsonArray>() && d["alternatives"].size()>ALTERNATE_SLOTS){
      lastError="Maximum 2 alternate colour schemes per album";return false;
    }
    int idx=d["index"] | -1;
    bool add=(idx==-1);
    // A v8 backup can restore a factory album that was previously hidden.
    // The original factory ID identifies its stable slot.
    String incomingID=String(d["id"] | "");
    if(add&&incomingID.length()){
      for(int i=0;i<count;i++)if(albums[i].id==incomingID){idx=i;add=false;break;}
    }
    if(add){if(count>=SPOTIFY_SCENE_INDEX){lastError="Album limit reached";return false;}idx=count;}
    else if(idx<0||idx>=count){lastError="Invalid album index";return false;}
    Record next;
    fromJson(next,d.as<JsonVariantConst>());
    next.deleted=false;
    if(!add){
      next.id=albums[idx].id;
      // Old saved clients which omit new brightness fields retain the last settings.
      if(!d["nanoMax"].is<JsonArray>())for(int k=0;k<7;k++){
        next.nanoMax[k]=albums[idx].nanoMax[k];next.nanoMin[k]=albums[idx].nanoMin[k];
      }
      if(!d["hueMax"].is<JsonArray>())for(int k=0;k<2;k++){
        next.hueMax[k]=albums[idx].hueMax[k];next.hueMin[k]=albums[idx].hueMin[k];
      }
      if(!d["bedroomMax"].is<JsonArray>())for(int k=0;k<3;k++){
        next.bedroomMax[k]=albums[idx].bedroomMax[k];next.bedroomMin[k]=albums[idx].bedroomMin[k];
      }
      // Legacy clients lacking the new fields retain tags and alternative palettes.
      if(!d["uids"].is<JsonArray>()){
        next.uidCount=albums[idx].uidCount;
        for(int k=0;k<next.uidCount;k++)next.uids[k]=albums[idx].uids[k];
        if(d["uid"].is<const char*>() && normalizeUID(String(d["uid"].as<const char*>()))!=albums[idx].uid){
          if(next.uidCount)next.uids[0]=normalizeUID(String(d["uid"].as<const char*>()));
          else if(next.uid.length()){next.uids[0]=next.uid;next.uidCount=1;}
        }
      }
      if(!d["alternatives"].is<JsonArray>())for(int k=0;k<ALTERNATE_SLOTS;k++)
        next.alternatives[k]=albums[idx].alternatives[k];
      // Older clients/backups preserve the per-album Bedroom choices.
      if(!d["bedroomColors"].is<JsonArray>())for(int k=0;k<3;k++){
        next.bedroomColors[k]=albums[idx].bedroomColors[k];
        next.bedroomModes[k]=albums[idx].bedroomModes[k];
        next.bedroomPulsePeriods[k]=albums[idx].bedroomPulsePeriods[k];
        next.bedroomPulseMins[k]=albums[idx].bedroomPulseMins[k];
      }
      // Backwards-compatible old-format edits don't silently reset Hue preferences.
      if(!d["hueColors"].is<JsonArray>())for(int k=0;k<2;k++){
        next.hueColors[k]=albums[idx].hueColors[k];
        next.hueModes[k]=albums[idx].hueModes[k];
        next.huePulsePeriods[k]=albums[idx].huePulsePeriods[k];
        next.huePulseMins[k]=albums[idx].huePulseMins[k];
      }
    }
    else next.id="esp32-"+String((uint32_t)millis())+"-"+String(idx);
    if(!validate(next,idx))return false;
    if(!atomicSave(path(idx),jsonString(next,idx)))return false;
    albums[idx]=next;
    if(add){
      count++;
      // New index file is already committed; count commit follows. It is
      // recoverable from /a_<index>.json in a future maintenance release.
      if(!atomicSave("/count.txt",String(count))){
        lastError="Album saved but count commit failed; retry save";return false;
      }
    }
    outIndex=idx;return true;
  }
  inline bool remove(int idx){
    if(!validIndex(idx)){lastError="Invalid album index";return false;}
    Record next=albums[idx];next.deleted=true;
    if(!atomicSave(path(idx),jsonString(next,idx)))return false;
    albums[idx]=next;
    if(mounted)LittleFS.remove(coverPath(idx));
    return true;
  }
  inline int byUID(const String &input) {
    const String u=normalizeUID(input);if(!u.length())return -1;
    for(int i=0;i<count;i++)if(!albums[i].deleted)
      for(int k=0;k<albums[i].uidCount;k++)if(albums[i].uids[k]==u)return i;
    return -1;
  }
}
