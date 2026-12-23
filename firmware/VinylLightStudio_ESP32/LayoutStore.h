#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <math.h>
#include "AlbumStore.h"
#include "AlbumDatabase.h"

// v8 seven-panel honeycomb editor state, global to every album.
// This file ONLY stores the visual arrangement; the real physical Nanoleaf
// controller panel IDs and order are kept intact in Config.h.
namespace LayoutStore {
  static constexpr const char* FILE_PATH = "/panel_layout.json";
  struct Cell { int8_t q; int8_t r; };
  static Cell cells[7];
  static int orientation = VLS_PANEL_ORIENTATION_DEG;
  static float offsetX = VLS_GRID_OFFSET_X;
  static float offsetY = VLS_GRID_OFFSET_Y;
  static String lastError;
  static void defaults() {
    for (int i=0;i<7;i++) {cells[i].q=VLS_LAYOUT_QR[i][0];cells[i].r=VLS_LAYOUT_QR[i][1];}
    orientation=VLS_PANEL_ORIENTATION_DEG;
    offsetX=VLS_GRID_OFFSET_X;
    offsetY=VLS_GRID_OFFSET_Y;
  }
  static bool adjacent(const Cell &a, const Cell &b) {
    int dq=(int)b.q-(int)a.q,dr=(int)b.r-(int)a.r;
    return (dq==1&&dr==0)||(dq==-1&&dr==0)||(dq==0&&dr==1)||
      (dq==0&&dr==-1)||(dq==1&&dr==-1)||(dq==-1&&dr==1);
  }
  static bool connected(const Cell (&positions)[7]) {
    for(int i=0;i<7;i++)for(int j=i+1;j<7;j++)
      if(positions[i].q==positions[j].q&&positions[i].r==positions[j].r)return false;
    bool seen[7]={true,false,false,false,false,false,false};
    for(int k=0;k<7;k++){
      bool progress=false;
      for(int i=0;i<7;i++)if(seen[i])for(int j=0;j<7;j++)
        if(!seen[j]&&adjacent(positions[i],positions[j])){seen[j]=true;progress=true;}
      if(!progress)break;
    }
    for(bool item:seen)if(!item)return false;
    return true;
  }
  static bool parse(JsonVariantConst doc, Cell (&next)[7], int &rot,float &x,float &y) {
    if(!doc.is<JsonObjectConst>()) {lastError="Layout settings must be a JSON object";return false;}
    JsonArrayConst arr=doc["layout"].as<JsonArrayConst>();
    if(arr.isNull()||arr.size()!=7){lastError="Layout requires seven positions";return false;}
    for(int i=0;i<7;i++){
      JsonVariantConst q=arr[i]["q"],r=arr[i]["r"];
      if(!q.is<int>()||!r.is<int>()) {lastError="Layout coordinates must be integers";return false;}
      int qi=q.as<int>(),ri=r.as<int>();
      if(qi<-12||qi>12||ri<-12||ri>12||abs(qi+ri)>18){lastError="Layout cell out of bounds";return false;}
      next[i]={static_cast<int8_t>(qi),static_cast<int8_t>(ri)};
    }
    if(!connected(next)){lastError="Seven panels must remain unique and edge-connected";return false;}
    JsonVariantConst p=doc["panelOrientation"];
    if(!(p.is<int>()&&(p.as<int>()==0||p.as<int>()==30))) {lastError="Panel orientation must be 0 or 30";return false;}
    rot=p.as<int>();
    JsonVariantConst ox=doc["gridOffset"]["x"],oy=doc["gridOffset"]["y"];
    if(!(ox.is<float>()||ox.is<double>()||ox.is<int>()) ||
       !(oy.is<float>()||oy.is<double>()||oy.is<int>())){
      lastError="Invalid grid position";return false;
    }
    x=ox.as<float>();y=oy.as<float>();
    if(!isfinite(x)||!isfinite(y)||fabsf(x)>700.0f||fabsf(y)>700.0f){
      lastError="Grid position outside permitted range";return false;
    }
    return true;
  }
  static void begin(){
    defaults();
    if(!AlbumStore::mounted)return;
    AlbumStore::recoverFile(FILE_PATH);
    File f=LittleFS.open(FILE_PATH,"r");
    if(!f)return;
    JsonDocument doc;
    DeserializationError error=deserializeJson(doc,f);
    f.close();
    if(error){lastError="Saved layout JSON invalid; using original v8 arrangement";return;}
    Cell incoming[7];int nextRot;float x,y;
    if(!parse(doc.as<JsonVariantConst>(),incoming,nextRot,x,y))return;
    for(int i=0;i<7;i++)cells[i]=incoming[i];
    orientation=nextRot;offsetX=x;offsetY=y;
  }
  static void addTo(JsonObject d) {
    JsonArray a=d["layout"].to<JsonArray>();
    for(int i=0;i<7;i++){
      JsonObject p=a.add<JsonObject>();p["q"]=(int)cells[i].q;p["r"]=(int)cells[i].r;
    }
    d["panelOrientation"]=orientation;
    JsonObject ofs=d["gridOffset"].to<JsonObject>();ofs["x"]=offsetX;ofs["y"]=offsetY;
  }
  static String json(){JsonDocument d;addTo(d.to<JsonObject>());String s;serializeJson(d,s);return s;}
  static bool update(const String &raw){
    if(!AlbumStore::mounted){lastError="LittleFS unavailable";return false;}
    if(raw.length()>850){lastError="Layout request too large";return false;}
    JsonDocument doc;
    if(deserializeJson(doc,raw)){lastError="Invalid layout JSON";return false;}
    Cell incoming[7];int nextRot;float x,y;
    if(!parse(doc.as<JsonVariantConst>(),incoming,nextRot,x,y))return false;
    // Persist first; a failed save must not change the visible live state.
    if(!AlbumStore::atomicSave(FILE_PATH,raw)){lastError=AlbumStore::lastError;return false;}
    for(int i=0;i<7;i++)cells[i]=incoming[i];
    orientation=nextRot;offsetX=x;offsetY=y;
    return true;
  }
}
