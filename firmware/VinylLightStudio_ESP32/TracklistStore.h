#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "AlbumStore.h"
// Per-album track sides live in small LittleFS sidecars. This avoids touching
// existing colour/NFC records, and the album index never gets recycled.
namespace TracklistStore {
  static constexpr size_t MAX_JSON_BYTES=24000;
  static constexpr int MAX_SIDES=8,MAX_SONGS_PER_SIDE=40;
  static String lastError;
  inline String path(int idx){return "/t_"+String(idx)+".json";}
  inline String empty(){return "{\"sides\":[]}";}
  inline String read(int idx){
    if(!AlbumStore::mounted||!AlbumStore::validIndex(idx))return empty();
    const String p=path(idx);AlbumStore::recoverFile(p);
    File f=LittleFS.open(p,"r");if(!f)return empty();
    if(f.size()>MAX_JSON_BYTES){f.close();return empty();}
    String body=f.readString();f.close();return body.length()?body:empty();
  }
  inline bool write(int idx,const String &json){
    lastError="";
    if(!AlbumStore::mounted||!AlbumStore::validIndex(idx)){lastError="Album not found or storage unavailable";return false;}
    if(json.length()>MAX_JSON_BYTES){lastError="Tracklist exceeds 24 KB";return false;}
    JsonDocument doc;
    if(deserializeJson(doc,json)||!doc["sides"].is<JsonArray>()){
      lastError="Invalid sides JSON";return false;
    }
    JsonArray sides=doc["sides"].as<JsonArray>();
    if(sides.size()>MAX_SIDES){lastError="Maximum 8 vinyl sides";return false;}
    for(JsonVariant side:sides){
      if(!side.is<JsonObject>()||!side["name"].is<const char*>()||!side["songs"].is<JsonArray>()){
        lastError="Each side needs a name and songs array";return false;
      }
      String name=side["name"].as<String>();name.trim();
      if(name.isEmpty()||name.length()>48){lastError="Side name must be 1–48 characters";return false;}
      JsonArray songs=side["songs"].as<JsonArray>();
      if(songs.size()>MAX_SONGS_PER_SIDE){lastError="Maximum 40 tracks per side";return false;}
      for(JsonVariant song:songs){
        if(!song.is<JsonObject>()||!song["title"].is<const char*>()||!song["durationSec"].is<int>()){
          lastError="Each song needs a title and durationSec";return false;
        }
        String title=song["title"].as<String>();title.trim();
        int seconds=song["durationSec"].as<int>();
        if(title.isEmpty()||title.length()>140||seconds<1||seconds>5999){
          lastError="Track needs a title (1–140 characters) and 00:01–99:59 duration";return false;
        }
      }
    }
    String compact;serializeJson(doc,compact);
    if(compact.length()>MAX_JSON_BYTES){lastError="Tracklist exceeds 24 KB";return false;}
    if(!AlbumStore::atomicSave(path(idx),compact)){
      lastError=AlbumStore::lastError;return false;
    }
    return true;
  }
  inline void remove(int idx){if(AlbumStore::mounted)LittleFS.remove(path(idx));}
}
