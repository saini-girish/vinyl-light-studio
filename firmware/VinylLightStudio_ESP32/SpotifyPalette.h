#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include "JPEGDEC.h"
#include "OutboundTlsGate.h"

// Per-track public artwork is sampled in the network worker. It never touches
// AlbumStore or sends lighting requests; those belong to Arduino's loop task.
namespace SpotifyPalette {
struct Scene { bool ok=false; String nano[7], kitchen[2], bedroom[3]; };
struct Bin { uint32_t r=0,g=0,b=0,count=0; };
// Artwork histogram lives in PSRAM only while extracting a new cover.
// Keeping 8 KB in the internal heap permanently starved TLS and the web UI.
static Bin* bins=nullptr;
static JPEGDEC decoder;
static uint32_t pixels=0;
static int draw(JPEGDRAW *d) {
  for(int y=0;y<d->iHeight;y++)for(int x=0;x<d->iWidthUsed;x++){
    uint16_t v=d->pPixels[y*d->iWidth+x];
    uint8_t r=((v>>11)&31)*255/31,g=((v>>5)&63)*255/63,b=(v&31)*255/31;
    // Avoid choosing black backgrounds as dominant colours.
    if((uint16_t)r*3+(uint16_t)g*6+(uint16_t)b < 380)continue;
    int k=((r>>5)<<6)|((g>>5)<<3)|(b>>5);
    bins[k].r+=r;bins[k].g+=g;bins[k].b+=b;bins[k].count++;pixels++;
  }
  return 1;
}
static String color(int r,int g,int b){
  // Keep each emitted light distinguishable on dark artwork.
  float lum=.299f*r+.587f*g+.114f*b;
  if(lum<110){float f=(110-lum)/(255-lum);r+=int((255-r)*f);g+=int((255-g)*f);b+=int((255-b)*f);}
  char s[8];snprintf(s,sizeof(s),"#%02X%02X%02X",constrain(r,0,255),constrain(g,0,255),constrain(b,0,255));return String(s);
}
static bool extract(const String& url,Scene& out){
  out=Scene();if(!url.startsWith("https://i.scdn.co/"))return false;
  OutboundTlsGate::Guard tlsGate(500);
  if(!tlsGate||!OutboundTlsGate::memoryReady(40000,16000))return false;
  WiFiClientSecure tls;tls.setInsecure();tls.setTimeout(5);
  HTTPClient http;http.useHTTP10(true);http.setConnectTimeout(3500);http.setTimeout(5000);
  if(!http.begin(tls,url))return false;
  int code=http.GET(),size=http.getSize();
  if(code!=200||size<64||size>65536){http.end();return false;}
  uint8_t *data=(uint8_t*)heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!data){http.end();return false;}
  int got=http.getStreamPtr()->readBytes(data,size);http.end();
  if(got!=size){heap_caps_free(data);return false;}
  bins=(Bin*)heap_caps_calloc(512,sizeof(Bin),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!bins){heap_caps_free(data);return false;}
  pixels=0;
  bool valid=decoder.openRAM(data,size,draw)!=0;
  if(valid)valid=decoder.decode(0,0,0)!=0;
  decoder.close();heap_caps_free(data);
  if(!valid||pixels==0){heap_caps_free(bins);bins=nullptr;return false;}
  int best=-1,second=-1;
  for(int i=0;i<512;i++){
    if(bins[i].count==0)continue;
    if(best<0||bins[i].count>bins[best].count){second=best;best=i;}
    else if(second<0||bins[i].count>bins[second].count)second=i;
  }
  if(second<0)second=best;
  int a[3]={int(bins[best].r/bins[best].count),int(bins[best].g/bins[best].count),int(bins[best].b/bins[best].count)};
  int b[3]={int(bins[second].r/bins[second].count),int(bins[second].g/bins[second].count),int(bins[second].b/bins[second].count)};
  for(int i=0;i<7;i++){
    int t=(i*100)/6;
    out.nano[i]=color((a[0]*(100-t)+b[0]*t)/100,(a[1]*(100-t)+b[1]*t)/100,(a[2]*(100-t)+b[2]*t)/100);
  }
  out.kitchen[0]=out.nano[3];out.kitchen[1]=out.nano[1];
  out.bedroom[0]=out.nano[2];out.bedroom[1]=out.nano[4];out.bedroom[2]=out.nano[1];
  heap_caps_free(bins);bins=nullptr;
  out.ok=true;return true;
}
}
