#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <time.h>
#include <mbedtls/sha256.h>
#include <esp_heap_caps.h>
#include "SpotifyRoot.h"
#include "SpotifyAccountsRoot.h"
#include "SpotifyPalette.h"
#include "OutboundTlsGate.h"
#include "TracklistStore.h"

// Spotify Web API is metadata-only. No Spotify audio or cover-image analysis.
// Provision refresh token through native USB serial only; never over local HTTP.
namespace SpotifyBridge {
struct SpiRamAllocator : ArduinoJson::Allocator {
  void* allocate(size_t size) override {return heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
  void deallocate(void* ptr) override {heap_caps_free(ptr);}
  void* reallocate(void* ptr,size_t size) override {return heap_caps_realloc(ptr,size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
};
static SpiRamAllocator jsonAllocator;
static SemaphoreHandle_t lock = nullptr;
static std::atomic<bool> homeGateEnabled{false};
static std::atomic<bool> homePresent{false};
static TaskHandle_t worker=nullptr;
static String clientId,refreshToken,accessToken;
static String track,artist,album,art,link,trackId,errorText="Not paired";
static String queueJson="[]",queueMessage="Not loaded",queueTrackId="";
static int queueHttpCode=0;
static SpotifyPalette::Scene scene,pendingScene;
static String sceneTrack;
static bool sceneReady=false,pendingPlaying=false,pendingOk=false,scenePlaying=false;
static int sceneMatchedAlbum=-1,pendingMatchedAlbum=-1;
static bool sceneMatchChecked=false;
static uint32_t palettePublishedMs=0;
static int pulseSeconds=8,pulseMinimum=55,pulseMaximum=85;
static String kitchenMode="auto",bedroomMode="auto";
static bool validRoomMode(const String &mode){return mode=="auto"||mode=="static"||mode=="pulse";}
static void publishScene(bool active,bool ok,const SpotifyPalette::Scene &palette,int matched=-1){
  if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){
    if(homeGateEnabled.load()&&!homePresent.load()){active=false;ok=false;matched=-1;scenePlaying=false;}
    pendingScene=palette;pendingPlaying=active;pendingOk=ok;pendingMatchedAlbum=matched;sceneReady=true;
    scene=active&&ok?palette:SpotifyPalette::Scene();
    sceneMatchedAlbum=active&&ok?matched:-1;
    if(active&&ok)palettePublishedMs=millis();
    xSemaphoreGive(lock);
  }
}
static bool takeScene(SpotifyPalette::Scene &palette,bool &active,bool &ok,int &period,int &minimum,int &maximum,int &matched){
  if(!lock||xSemaphoreTake(lock,pdMS_TO_TICKS(10))!=pdTRUE)return false;
  bool ready=sceneReady;
  if(ready){palette=pendingScene;active=pendingPlaying;ok=pendingOk;matched=pendingMatchedAlbum;sceneReady=false;}
  period=pulseSeconds;minimum=pulseMinimum;maximum=pulseMaximum;
  xSemaphoreGive(lock);return ready;
}
static int currentSceneIndex(){
  if(homeGateEnabled.load()&&!homePresent.load())return -1;
  if(!lock||xSemaphoreTake(lock,pdMS_TO_TICKS(20))!=pdTRUE)return -1;
  int idx=-1;
  if(scenePlaying&&scene.ok)idx=AlbumStore::SPOTIFY_SCENE_INDEX;
  xSemaphoreGive(lock);return idx;
}
static void requestReapply(){
  if(homeGateEnabled.load()&&!homePresent.load())return;
  if(lock&&xSemaphoreTake(lock,pdMS_TO_TICKS(20))==pdTRUE){
    if(scenePlaying&&scene.ok){pendingScene=scene;pendingPlaying=true;pendingOk=true;pendingMatchedAlbum=sceneMatchedAlbum;sceneReady=true;}
    xSemaphoreGive(lock);
  }
}
static void settings(JsonDocument &d){
  if(lock&&xSemaphoreTake(lock,pdMS_TO_TICKS(200))==pdTRUE){
    d["periodSeconds"]=pulseSeconds;d["minimumPercent"]=pulseMinimum;d["maximumPercent"]=pulseMaximum;
    d["kitchenMode"]=kitchenMode;d["bedroomMode"]=bedroomMode;
    xSemaphoreGive(lock);
  }
}
static bool saveSettings(int period,int minimum,int maximum,const String &kitchen,const String &bedroom){
  if(!lock)return false;
  if(period<2||period>16||minimum<20||minimum>80||maximum<40||maximum>100||minimum>=maximum||!validRoomMode(kitchen)||!validRoomMode(bedroom))return false;
  Preferences p;if(!p.begin("vls_spulse",false))return false;
  bool saved=p.putUInt("period",period)>0 && p.putUInt("minimum",minimum)>0 && p.putUInt("maximum",maximum)>0 && p.putString("kitchen",kitchen)>0 && p.putString("bedroom",bedroom)>0;p.end();
  if(!saved)return false;
  if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){
    pulseSeconds=period;pulseMinimum=minimum;pulseMaximum=maximum;kitchenMode=kitchen;bedroomMode=bedroom;
    if(scenePlaying&&scene.ok){pendingScene=scene;pendingPlaying=true;pendingOk=true;pendingMatchedAlbum=sceneMatchedAlbum;sceneReady=true;}
    xSemaphoreGive(lock);
  }
  return true;
}
static uint32_t lastQueueMs=0;
static uint32_t lastArtworkAttemptMs=0;
static uint8_t paletteAttempts=0;
static String paletteMessage="Waiting for artwork";
static bool playing=false,paired=false,needsPairing=false;
static int lastHttpCode=0;
static uint32_t lastRequestMs=0,lastPlaybackAttemptMs=0;
static uint32_t nextPoll=0;
static uint32_t accessExpiresAt=0;
static const uint32_t POLL_MS=5000UL;
static const uint32_t QUEUE_REFRESH_MS=45000UL;
static uint32_t queueRetryAt=0;
// Short fingerprints let Mac and ESP32 compare high-entropy credentials
// and exact form bodies without revealing the token or client ID.
static String fingerprint(const String &value){
  unsigned char digest[32]={0};
  if(mbedtls_sha256((const unsigned char*)value.c_str(),value.length(),digest,0)!=0)return "hash-error";
  char out[17];for(int i=0;i<8;i++)snprintf(out+i*2,3,"%02x",digest[i]);
  out[16]='\0';return String(out);
}
static String storedFingerprint,outgoingFingerprint,bodyFingerprint;
static uint32_t credentialGeneration=0;
static String enc(const String &s) {
  String o;char hx[4];
  for(size_t i=0;i<s.length();++i){uint8_t c=(uint8_t)s[i];
    if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')o+=(char)c;
    else{snprintf(hx,sizeof(hx),"%%%02X",c);o+=hx;}}
  return o;
}
static String normalizeMusic(const String &s){
  String out;out.reserve(s.length());
  for(size_t i=0;i<s.length();i++){
    unsigned char c=(unsigned char)s[i];
    if(c>='A'&&c<='Z')c+=('a'-'A');
    if((c>='a'&&c<='z')||(c>='0'&&c<='9'))out+=(char)c;
  }
  return out;
}
static bool artistMatches(const String &spotifyArtists,const String &savedArtist){
  String wanted=normalizeMusic(savedArtist),actual=normalizeMusic(spotifyArtists);
  return wanted.length()>=3 && actual.indexOf(wanted)>=0;
}
// Called only for a new Spotify track, after its playback HTTPS request ends.
// Read tracklist sidecars as streams into PSRAM, avoiding 24 KB Strings in TLS RAM.
static int savedPaletteMatch(const String &song,const String &albumName,const String &artists){
  if(!AlbumStore::mounted)return -1;
  const String wantedAlbum=normalizeMusic(albumName),wantedSong=normalizeMusic(song);
  if(wantedAlbum.length()>=3)for(int i=0;i<AlbumStore::count;i++){
    const auto &r=AlbumStore::albums[i];
    if(!r.deleted && artistMatches(artists,r.artist) && normalizeMusic(r.title)==wantedAlbum)return i;
  }
  int songMatch=-1;
  for(int i=0;i<AlbumStore::count;i++){
    if((i&7)==7)vTaskDelay(1);
    const auto &r=AlbumStore::albums[i];
    if(r.deleted||!artistMatches(artists,r.artist))continue;
    if(wantedSong.length()<3)continue;
    File file=LittleFS.open(TracklistStore::path(i),"r");
    if(!file)continue;
    if(file.size()>TracklistStore::MAX_JSON_BYTES){file.close();continue;}
    JsonDocument doc(&jsonAllocator);
    auto err=deserializeJson(doc,file);file.close();
    if(err)continue;
    for(JsonVariant side:doc["sides"].as<JsonArray>()){
      for(JsonVariant entry:side["songs"].as<JsonArray>()){
        if(normalizeMusic(entry["title"].as<String>())==wantedSong){
          if(songMatch>=0 && songMatch!=i)return -1;
          songMatch=i;
        }
      }
    }
  }
  return songMatch;
}
static SpotifyPalette::Scene savedScene(int idx){
  SpotifyPalette::Scene palette;
  const auto &r=AlbumStore::albums[idx];
  for(int i=0;i<7;i++)palette.nano[i]=r.colors[i];
  for(int i=0;i<2;i++)palette.kitchen[i]=r.hueColors[i];
  for(int i=0;i<3;i++)palette.bedroom[i]=r.bedroomColors[i];
  palette.ok=true;return palette;
}
static void setError(const String& s,int code){
  if(lock&&xSemaphoreTake(lock,pdMS_TO_TICKS(300))==pdTRUE){errorText=s;lastHttpCode=code;xSemaphoreGive(lock);}
}
static void setQueueError(const String& s,int code,const String& trackForRequest){
  if(lock&&xSemaphoreTake(lock,pdMS_TO_TICKS(300))==pdTRUE){
    queueJson="[]";queueMessage=s;queueHttpCode=code;queueTrackId=trackForRequest;lastQueueMs=millis();
    xSemaphoreGive(lock);
  }
}
static String transportError(HTTPClient &http,WiFiClientSecure &ssl,int status){
  char tlsDetail[120]={};
  int tlsCode=ssl.lastError(tlsDetail,sizeof(tlsDetail));
  String result=http.errorToString(status)+"; TLS "+String(tlsCode);
  if(tlsDetail[0])result+=" ("+String(tlsDetail)+")";
  result+="; internal "+String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  result+="/"+String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  return result;
}
static bool persistPair(const String &id,const String &refresh){
  if(!lock || xSemaphoreTake(lock,portMAX_DELAY)!=pdTRUE)return false;
  Preferences p;
  if(!p.begin("vls_spotify",false)){xSemaphoreGive(lock);return false;}
  const bool written=p.putString("client",id)==id.length() && p.putString("refresh",refresh)==refresh.length();
  const bool ok=written && p.getString("client","")==id && p.getString("refresh","")==refresh;
  p.end();
  if(ok){
    ++credentialGeneration;
    clientId=id;refreshToken=refresh;storedFingerprint=fingerprint(refresh);
    outgoingFingerprint="";bodyFingerprint="";accessToken="";accessExpiresAt=0;paired=true;needsPairing=false;
    errorText="Waiting for Spotify";track="";artist="";album="";art="";link="";trackId="";playing=false;
    nextPoll=0;queueRetryAt=0;lastHttpCode=0;queueHttpCode=0;queueTrackId="";queueJson="[]";queueMessage="Waiting for playback";lastQueueMs=0;lastArtworkAttemptMs=0;paletteAttempts=0;palettePublishedMs=0;paletteMessage="Waiting for artwork";sceneTrack="";scenePlaying=false;sceneReady=false;sceneMatchChecked=false;sceneMatchedAlbum=-1;pendingMatchedAlbum=-1;scene=SpotifyPalette::Scene();
  }
  xSemaphoreGive(lock);
  return ok;
}
static void forget(){
  Preferences p;if(p.begin("vls_spotify",false)){p.clear();p.end();}
  if(lock&&xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){
    ++credentialGeneration;
    clientId="";refreshToken="";accessToken="";paired=false;needsPairing=false;playing=false;
    track="";artist="";album="";art="";link="";trackId="";
    accessExpiresAt=0;errorText="Not paired";nextPoll=0;queueRetryAt=0;queueTrackId="";queueHttpCode=0;queueJson="[]";queueMessage="Not paired";lastQueueMs=0;lastArtworkAttemptMs=0;paletteAttempts=0;palettePublishedMs=0;paletteMessage="Waiting for artwork";sceneTrack="";scenePlaying=false;sceneReady=false;sceneMatchChecked=false;sceneMatchedAlbum=-1;pendingMatchedAlbum=-1;scene=SpotifyPalette::Scene();
    xSemaphoreGive(lock);
  }
}
// A local home-presence controller can gate Spotify without touching OAuth.
// After the first signal, boot fails closed until a fresh home signal arrives.
static bool setHomePresent(bool present){
  if(!lock)return false;
  Preferences p;if(!p.begin("vls_home",false))return false;
  const bool saved=p.putBool("gated",true)>0;p.end();
  if(!saved)return false;
  homeGateEnabled.store(true);
  homePresent.store(present);
  if(xSemaphoreTake(lock,pdMS_TO_TICKS(1000))!=pdTRUE)return false;
  if(!present){
    playing=false;track="";artist="";album="";art="";link="";trackId="";
    queueJson="[]";queueMessage="Away from home";queueTrackId="";lastQueueMs=0;
    scene=SpotifyPalette::Scene();scenePlaying=false;sceneTrack="";
    pendingScene=SpotifyPalette::Scene();pendingPlaying=false;pendingOk=false;pendingMatchedAlbum=-1;sceneReady=true;
    paletteMessage="Away from home";errorText="Spotify paused away from home";
  }else{
    nextPoll=0;lastQueueMs=0;queueTrackId="";queueMessage="Waiting for playback";
    errorText="Waiting for Spotify at home";
  }
  xSemaphoreGive(lock);
  return true;
}
// Never echo these serial messages or tokens into debug/status output.
static String incoming;
static void serialLoop(){
  for(int k=0;k<96 && Serial.available();++k){
    const char c=Serial.read();
    if(c=='\n'){
      if(incoming.startsWith("SPOTIFY_PAIR|")){
        const int pivot=incoming.indexOf('|',13);
        if(pivot>13){String id=incoming.substring(13,pivot),ref=incoming.substring(pivot+1);
          id.trim();ref.trim();
          const bool valid=id.length()>=16&&id.length()<=100&&ref.length()>=20&&ref.length()<=1200 &&
            id.indexOf(' ')<0&&ref.indexOf(' ')<0;
          if(valid && persistPair(id,ref)){
            // The script checks this board's actual NVS value and IP before
            // claiming the website is paired. Never echo the credential.
            Serial.println(String("SPOTIFY_PAIR_OK|")+fingerprint(ref)+"|"+WiFi.localIP().toString());
          }else Serial.println("SPOTIFY_PAIR_FAILED");
        }else Serial.println("SPOTIFY_PAIR_FAILED");
      }else if(incoming=="SPOTIFY_FORGET"){
        forget();Serial.println("SPOTIFY_FORGOT_OK");
      }
      incoming="";
    }else if(c!='\r' && incoming.length()<1500) incoming+=c;
    else if(incoming.length()>=1500)incoming="";
  }
}
static bool refreshAccess(){
  // This firmware's HTTPS, artwork decode and queue need the board's OPI RAM.
  // Without it, repeated TLS allocations can exhaust internal memory.
  if(!psramFound()){setError("Spotify needs OPI PSRAM enabled in Arduino Tools",-1);return false;}
  String id,rt;uint32_t generation;
  if(xSemaphoreTake(lock,pdMS_TO_TICKS(1000))!=pdTRUE)return false;
  id=clientId;rt=refreshToken;generation=credentialGeneration;xSemaphoreGive(lock);
  if(id.isEmpty()||rt.isEmpty())return false;
  OutboundTlsGate::Guard tlsGate;
  if(!tlsGate){setError("Spotify HTTPS busy; retrying",-1);return false;}
  if(!OutboundTlsGate::memoryReady(40000,16000)){setError("Spotify HTTPS deferred: internal memory low",-1);return false;}
  WiFiClientSecure ssl;ssl.setCACert(VLS_SPOTIFY_ACCOUNTS_CA);ssl.setTimeout(12);ssl.setHandshakeTimeout(12);
  HTTPClient http;http.setConnectTimeout(7000);http.setTimeout(14000);
  if(!http.begin(ssl,"https://accounts.spotify.com/api/token")){setError("Spotify TLS connect failed",-1);return false;}
  http.addHeader("Content-Type","application/x-www-form-urlencoded");
  String body="grant_type=refresh_token&refresh_token="+enc(rt)+"&client_id="+enc(id);
  if(xSemaphoreTake(lock,pdMS_TO_TICKS(500))==pdTRUE){
    if(credentialGeneration==generation){outgoingFingerprint=fingerprint(rt);bodyFingerprint=fingerprint(body);}
    xSemaphoreGive(lock);
  }
  int status=http.POST(body);
  // Spotify's OAuth error body is needed to distinguish a revoked/expired
  // refresh token from a malformed request. Never expose token values or
  // echo the untrusted error_description in the website or Serial Monitor.
  String payload=(status==200 || status==400 || status==401)?http.getString():"";
  String failure=status<0?transportError(http,ssl,status):"";http.end();
  if(status!=200){
    String code;
    if(status==400 || status==401){
      JsonDocument errorDoc;
      if(!deserializeJson(errorDoc,payload)){
        String candidate=errorDoc["error"].as<String>();
        if(candidate=="invalid_grant" || candidate=="invalid_client" ||
           candidate=="invalid_request" || candidate=="unsupported_grant_type")code=candidate;
      }
    }
    String reason=String("Spotify token refresh failed: HTTP ")+status;
    if(code.length())reason+="; "+code;
    if(code=="invalid_grant"){
      if(xSemaphoreTake(lock,pdMS_TO_TICKS(500))==pdTRUE){
        if(credentialGeneration==generation){needsPairing=true;reason+="; run USB pairing again";}
        xSemaphoreGive(lock);
      }
    }
    if(failure.length())reason+="; "+failure;
    if(xSemaphoreTake(lock,pdMS_TO_TICKS(500))==pdTRUE){
      if(credentialGeneration==generation){errorText=reason;lastHttpCode=status;Serial.println(reason);}
      xSemaphoreGive(lock);
    }
    return false;
  }
  JsonDocument doc;if(deserializeJson(doc,payload)){setError("Malformed token response",status);return false;}
  String token=doc["access_token"].as<String>();
  // ArduinoJson's String conversion of a missing/null value can yield the
  // literal text "null". Spotify is allowed to omit refresh_token; in that
  // case the existing token MUST be retained, never replaced with "null".
  String newRefresh;
  if(doc["refresh_token"].is<const char*>())newRefresh=doc["refresh_token"].as<String>();
  uint32_t seconds=doc["expires_in"]|3600;
  if(token.isEmpty()){setError("Missing access token",status);return false;}
  bool applied=false;
  if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){
    if(credentialGeneration==generation && clientId==id){
      applied=true;
      if(!newRefresh.isEmpty()&&newRefresh!="null"&&newRefresh!=rt){
        Preferences p;
        if(p.begin("vls_spotify",false)){
          if(p.putString("refresh",newRefresh)==newRefresh.length() && p.getString("refresh","")==newRefresh){
            refreshToken=newRefresh;storedFingerprint=fingerprint(newRefresh);
          }
          p.end();
        }
      }
      accessToken=token;accessExpiresAt=millis()+((seconds>3600U?3600U:seconds)*1000UL) - 60000UL;
      errorText="";
    }
    xSemaphoreGive(lock);
  }
  return applied;
}
static void poll(){
  lastPlaybackAttemptMs=millis();
  String token;
  if(xSemaphoreTake(lock,pdMS_TO_TICKS(700))!=pdTRUE)return;
  token=accessToken;xSemaphoreGive(lock);
  if(token.isEmpty())return;
  OutboundTlsGate::Guard tlsGate(500);
  if(!tlsGate){setError("Spotify HTTPS busy; retrying",-1);return;}
  if(!OutboundTlsGate::memoryReady(40000,16000)){setError("Spotify HTTPS deferred: internal memory low",-1);return;}
  WiFiClientSecure ssl;ssl.setCACert(VLS_SPOTIFY_ROOT_CA);ssl.setTimeout(12);ssl.setHandshakeTimeout(12);
  HTTPClient http;http.useHTTP10(true);http.setConnectTimeout(7000);http.setTimeout(12000);
  const char* trackedHeaders[]={"Retry-After"};http.collectHeaders(trackedHeaders,1);
  if(!http.begin(ssl,"https://api.spotify.com/v1/me/player/currently-playing")){
    setError("Spotify playback TLS connect failed",-1);return;
  }
  http.addHeader("Authorization","Bearer "+token);
  int status=http.GET();
  // Parse directly from the HTTP stream into PSRAM. A full response String
  // and an internal-RAM JsonDocument previously fragmented the TLS heap.
  JsonDocument doc(&jsonAllocator);bool parsed=false;
  if(status==200)parsed=!deserializeJson(doc,http.getStream());
  String retryAfter=(status==429)?http.header("Retry-After"):"";
  String failure=status<0?transportError(http,ssl,status):"";http.end();
  ssl.stop();tlsGate.release(); // Artwork extraction may make its own HTTPS request.
  if(homeGateEnabled.load()&&!homePresent.load())return;
  if(status==401){if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){accessToken="";accessExpiresAt=0;xSemaphoreGive(lock);}setError("Spotify authorization expired; refreshing",401);return;}
  if(status==204){
    bool stop=false;
    if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){
      stop=scenePlaying;scenePlaying=false;sceneTrack="";
      playing=false;track="";artist="";album="";art="";link="";trackId="";paletteAttempts=0;sceneMatchChecked=false;paletteMessage="Waiting for playback";
      lastHttpCode=204;errorText="No active track";lastRequestMs=millis();queueJson="[]";queueMessage="No active track";queueHttpCode=204;queueTrackId="";
      xSemaphoreGive(lock);
    }
    if(stop)publishScene(false,false,SpotifyPalette::Scene());
    return;
  }
  if(status==429){uint32_t seconds=constrain(retryAfter.toInt(),5L,120L);nextPoll=millis()+seconds*1000UL;}
  if(status!=200){setError(String("Spotify playback HTTP ")+status+(failure.length()?"; "+failure:""),status);return;}
  if(!parsed){setError("Malformed Spotify playback response",status);return;}
  JsonVariant item=doc["item"];
  String name=item["name"].as<String>();
  String alb=item["album"]["name"].as<String>();
  String artistList="";
  for(JsonVariant a:item["artists"].as<JsonArray>()){
    if(artistList.length())artistList+=", ";artistList+=a["name"].as<String>();
  }
  JsonArray images=item["album"]["images"].as<JsonArray>();
  String artwork=images.size()?images[0]["url"].as<String>():"";
  String smallArt=artwork;int smallest=2147483647;
  // Spotify normally supplies 640, 300 and 64 px images. Send the 300 px
  // version to screens so new covers download promptly on the LAN and Roku;
  // the 64 px version remains reserved for palette extraction.
  int displayWidth=2147483647;
  for(JsonVariant image:images){
    int width=image["width"]|0;
    if(width>0&&width<smallest){smallest=width;smallArt=image["url"].as<String>();}
    if(width>=300&&width<displayWidth){displayWidth=width;artwork=image["url"].as<String>();}
  }
  String spotifyUrl=item["external_urls"]["spotify"].as<String>();
  String spotifyId=item["id"].as<String>();
  bool isPlaying=doc["is_playing"]|false;
  if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){
    playing=isPlaying;track=name;artist=artistList;album=alb;art=artwork;
    link=spotifyUrl;trackId=spotifyId;lastHttpCode=200;
    lastRequestMs=millis();errorText="";xSemaphoreGive(lock);
  }
  // Decode only on a new track or transition from pause; the network worker
  // never calls any lighting driver or mutates album records.
  if(!isPlaying){
    bool stop=false;
    if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){stop=scenePlaying;scenePlaying=false;sceneTrack="";sceneMatchChecked=false;paletteAttempts=0;paletteMessage="Paused";xSemaphoreGive(lock);}
    if(stop)publishScene(false,false,SpotifyPalette::Scene());
  }else{
    bool changed=false,checkMatch=false;
    if(xSemaphoreTake(lock,portMAX_DELAY)==pdTRUE){
      bool newTrack=sceneTrack!=spotifyId;
      changed=!scenePlaying||newTrack ||
        (!scene.ok && (uint32_t)(millis()-lastArtworkAttemptMs)>=8000UL);
      if(newTrack){
        // Do not publish the previous track's palette beside the new cover.
        scene=SpotifyPalette::Scene();sceneReady=false;sceneMatchChecked=false;sceneMatchedAlbum=-1;pendingMatchedAlbum=-1;paletteAttempts=0;palettePublishedMs=0;
        paletteMessage="Loading artwork palette";
        queueTrackId="";queueJson="[]";queueMessage="Loading Spotify queue";lastQueueMs=0;
      }
      checkMatch=changed&&!sceneMatchChecked;
      if(checkMatch)sceneMatchChecked=true;
      scenePlaying=true;sceneTrack=spotifyId;xSemaphoreGive(lock);
    }
    if(changed){
      lastArtworkAttemptMs=millis();
      int matched=checkMatch?savedPaletteMatch(name,alb,artistList):-1;
      SpotifyPalette::Scene palette;
      bool ok=matched>=0;
      if(ok)palette=savedScene(matched);
      else ok=SpotifyPalette::extract(smallArt,palette);
      publishScene(true,ok,palette,matched);
      if(xSemaphoreTake(lock,pdMS_TO_TICKS(200))==pdTRUE){
        if(paletteAttempts<255)paletteAttempts++;
        paletteMessage=matched>=0?String("Saved vinyl palette: ")+AlbumStore::albums[matched].title:(ok?"Ready":"Artwork palette unavailable; retrying");
        xSemaphoreGive(lock);
      }
    }
  }
}
static void pollQueue(){
  String token,requestedTrack;
  if(!lock||xSemaphoreTake(lock,pdMS_TO_TICKS(600))!=pdTRUE)return;
  token=accessToken;requestedTrack=trackId;xSemaphoreGive(lock);
  if(token.isEmpty())return;
  OutboundTlsGate::Guard tlsGate(500);
  if(!tlsGate){setQueueError("Spotify queue HTTPS busy; retrying",-1,requestedTrack);return;}
  if(!OutboundTlsGate::memoryReady(40000,16000)){setQueueError("Spotify queue deferred: internal memory low",-1,requestedTrack);return;}
  WiFiClientSecure ssl;ssl.setCACert(VLS_SPOTIFY_ROOT_CA);ssl.setTimeout(12);ssl.setHandshakeTimeout(12);
  HTTPClient http;http.useHTTP10(true);http.setConnectTimeout(7000);http.setTimeout(10000);
  const char* trackedHeaders[]={"Retry-After"};http.collectHeaders(trackedHeaders,1);
  if(!http.begin(ssl,"https://api.spotify.com/v1/me/player/queue")){
    setQueueError("Spotify queue connection could not start",-1,requestedTrack);return;
  }
  http.addHeader("Authorization","Bearer "+token);
  int status=http.GET();
  // A queue entry includes full album metadata and market arrays. Keep only
  // the fields needed by the TV and website; the full reply was exhausting
  // the parser and sometimes delaying the next playback poll.
  JsonDocument filter(&jsonAllocator);
  filter["queue"][0]["name"]=true;
  filter["queue"][0]["artists"][0]["name"]=true;
  filter["queue"][0]["duration_ms"]=true;
  filter["queue"][0]["uri"]=true;
  JsonDocument doc(&jsonAllocator);bool parsed=false;String parseMessage;
  if(status==200){auto err=deserializeJson(doc,http.getStream(),DeserializationOption::Filter(filter));parsed=!err;if(err)parseMessage=err.c_str();}
  String retryAfter=(status==429)?http.header("Retry-After"):"";
  http.end();ssl.stop();
  if(status==429){uint32_t seconds=constrain(retryAfter.toInt(),5L,120L);queueRetryAt=millis()+seconds*1000UL;}
  JsonDocument condensed(&jsonAllocator);JsonArray reduced=condensed.to<JsonArray>();
  String msg;
  if(status==200){
    if(!parsed)msg="Queue response could not be parsed ("+parseMessage+")";
    else{
      JsonArray source=doc["queue"].as<JsonArray>();
      int count=0;
      for(JsonVariant entry:source){
        if(count++>=18)break;
        JsonObject t=reduced.add<JsonObject>();
        t["title"]=entry["name"].as<String>();
        String names="";
        for(JsonVariant artist:entry["artists"].as<JsonArray>()){
          if(!names.isEmpty())names+=", ";names+=artist["name"].as<String>();
        }
        t["artist"]=names;
        t["durationMs"]=entry["duration_ms"]|0;
        t["uri"]=entry["uri"].as<String>();
      }
      msg=source.isNull()?"Queue unavailable":(source.size()==0?"Spotify returned an empty queue":"");
    }
  }else if(status==429){msg="Spotify quota/rate limit (HTTP 429)";}
  else{msg="Spotify queue unavailable (HTTP "+String(status)+")";}
  String compact;serializeJson(condensed,compact);
  if(xSemaphoreTake(lock,pdMS_TO_TICKS(600))==pdTRUE){
    queueJson=compact;queueMessage=msg;queueHttpCode=status;queueTrackId=requestedTrack;lastQueueMs=millis();xSemaphoreGive(lock);
  }
}
static String queueStatus(){
  if(homeGateEnabled.load()&&!homePresent.load())return "{\"queue\":[],\"message\":\"Away from home\",\"ageMs\":0}";
  JsonDocument response;JsonArray list=response["queue"].to<JsonArray>();
  String saved,reason;uint32_t age=0;int code=0;
  if(lock&&xSemaphoreTake(lock,pdMS_TO_TICKS(400))==pdTRUE){
    saved=queueJson;reason=queueMessage;age=lastQueueMs?millis()-lastQueueMs:0;code=queueHttpCode;xSemaphoreGive(lock);
  }
  JsonDocument cached;
  if(!deserializeJson(cached,saved)){
    for(JsonVariantConst t:cached.as<JsonArrayConst>()){
      JsonObject row=list.add<JsonObject>();row["title"]=t["title"].as<String>();
      row["artist"]=t["artist"].as<String>();row["durationMs"]=t["durationMs"]|0;
      row["uri"]=t["uri"].as<String>();
    }
  }
  response["message"]=reason;response["ageMs"]=age;response["httpCode"]=code;
  String body;serializeJson(response,body);return body;
}

static void task(void*){
  configTime(0,0,"pool.ntp.org","time.google.com");
  for(;;){
    if(homeGateEnabled.load()&&!homePresent.load()){vTaskDelay(pdMS_TO_TICKS(1000));continue;}
    if(WiFi.status()!=WL_CONNECTED){vTaskDelay(pdMS_TO_TICKS(5000));continue;}
    if(time(nullptr)<1700000000){vTaskDelay(pdMS_TO_TICKS(5000));continue;}
    bool isPaired;bool renew;bool repair;
    if(xSemaphoreTake(lock,pdMS_TO_TICKS(500))!=pdTRUE){vTaskDelay(pdMS_TO_TICKS(1000));continue;}
    isPaired=paired;repair=needsPairing;renew=accessToken.isEmpty() || (int32_t)(millis()-accessExpiresAt)>=0;
    xSemaphoreGive(lock);
    if(!isPaired || repair){vTaskDelay(pdMS_TO_TICKS(4000));continue;}
    if(renew && !refreshAccess()){vTaskDelay(pdMS_TO_TICKS(10000));continue;}
    uint32_t now=millis();
    if((int32_t)(now-nextPoll)>=0){
      nextPoll=now+POLL_MS;
      poll(); // A slow queue/artwork request must not add another full period.
    }
    bool active=false,queueDue=false;
    if(xSemaphoreTake(lock,pdMS_TO_TICKS(500))==pdTRUE){
      active=playing;
      // First give a new cover two chances to establish its palette. A large
      // queue response must not steal the TLS connection during that window.
      queueDue=active && ((scene.ok && palettePublishedMs &&
        (uint32_t)(millis()-palettePublishedMs)>=5000UL) || paletteAttempts>=2) &&
        (queueTrackId!=trackId || !lastQueueMs ||
        (uint32_t)(millis()-lastQueueMs)>=QUEUE_REFRESH_MS);
      xSemaphoreGive(lock);
    }
    if(active&&queueDue&&(int32_t)(millis()-queueRetryAt)>=0)pollQueue();
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
static void begin(){
  if(!lock)lock=xSemaphoreCreateMutex();
  if(!lock){errorText="Spotify mutex unavailable";return;}
  Preferences homeStore;if(homeStore.begin("vls_home",true)){
    homeGateEnabled.store(homeStore.getBool("gated",false));homeStore.end();
  }
  homePresent.store(false);
  Preferences p;
  if(p.begin("vls_spotify",true)){
    clientId=p.getString("client","");refreshToken=p.getString("refresh","");p.end();
    // Recover from earlier builds that persisted the missing JSON value as
    // the text "null". A fresh USB pairing is required for that credential.
    if(refreshToken=="null")refreshToken="";
    storedFingerprint=refreshToken.isEmpty()?String():fingerprint(refreshToken);
    paired=!clientId.isEmpty()&&!refreshToken.isEmpty();
    errorText=paired?(homeGateEnabled.load()?"Spotify paused until home presence is confirmed":"Waiting for playback"):"Spotify needs USB pairing";
  }
  Preferences settingsStore;if(settingsStore.begin("vls_spulse",true)){
    pulseSeconds=constrain((int)settingsStore.getUInt("period",8),2,16);
    pulseMinimum=constrain((int)settingsStore.getUInt("minimum",55),20,80);
    pulseMaximum=constrain((int)settingsStore.getUInt("maximum",85),40,100);
    kitchenMode=settingsStore.getString("kitchen","auto");
    bedroomMode=settingsStore.getString("bedroom","auto");
    if(!validRoomMode(kitchenMode))kitchenMode="auto";
    if(!validRoomMode(bedroomMode))bedroomMode="auto";
    settingsStore.end();
  }
  if(!worker){
    const BaseType_t ok=xTaskCreatePinnedToCore(task,"vls_spotify",16384,nullptr,0,&worker,0);
    if(ok!=pdPASS){worker=nullptr;errorText="Spotify worker could not start";}
  }
}
static void append(JsonDocument& d){
  JsonObject s=d["spotify"].to<JsonObject>();
  s["homeGateEnabled"]=homeGateEnabled.load();s["homePresent"]=homePresent.load();
  if(lock&&xSemaphoreTake(lock,pdMS_TO_TICKS(250))==pdTRUE){
    const bool away=homeGateEnabled.load()&&!homePresent.load();
    s["paired"]=paired;s["playing"]=away?false:playing;s["title"]=away?"":track;s["artist"]=away?"":artist;
    s["album"]=away?"":album;s["artworkUrl"]=away?"":art;s["spotifyUrl"]=away?"":link;s["trackId"]=away?"":trackId;
    if(scene.ok&&!away){
      JsonArray nano=s["colors"].to<JsonArray>();for(int i=0;i<7;i++)nano.add(scene.nano[i]);
      JsonArray kitchen=s["hueColors"].to<JsonArray>();for(int i=0;i<2;i++)kitchen.add(scene.kitchen[i]);
      JsonArray bedroom=s["bedroomColors"].to<JsonArray>();for(int i=0;i<3;i++)bedroom.add(scene.bedroom[i]);
    }
    s["pulseSeconds"]=pulseSeconds;s["pulseMinimum"]=pulseMinimum;s["pulseMaximum"]=pulseMaximum;
    s["lastHttpCode"]=lastHttpCode;s["message"]=away?"Spotify paused away from home":errorText;
    s["storedTokenFingerprint"]=storedFingerprint;
    s["sentTokenFingerprint"]=outgoingFingerprint;
    s["requestBodyFingerprint"]=bodyFingerprint;
    s["lastRequestAgeMs"]=lastRequestMs?(millis()-lastRequestMs):0;
    s["lastPlaybackAttemptAgeMs"]=lastPlaybackAttemptMs?(millis()-lastPlaybackAttemptMs):0;
    s["paletteReady"]=scene.ok;s["paletteAttempts"]=paletteAttempts;
    s["paletteMessage"]=paletteMessage;
    s["matchedVinylIndex"]=sceneMatchedAlbum;
    s["tlsVerified"]=lastHttpCode>0;
    xSemaphoreGive(lock);
  }else{s["paired"]=false;s["message"]="Spotify busy";s["tlsVerified"]=false;}
  // A configured CA is not evidence that a failed request verified a peer.
  s["internalHeapFree"]=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  s["largestInternalBlock"]=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
}
}
