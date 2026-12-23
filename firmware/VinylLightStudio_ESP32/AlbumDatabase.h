#pragma once
#include <Arduino.h>
static constexpr size_t VLS_ALBUM_COUNT = 6;
static const char VLS_ALBUMS_JSON[] PROGMEM = R"VLSDB([{"id":"demo-1","title":"Afterglow","artist":"Signal Harbour","uid":"","mode":"static","rhythmScene":"","colors":["#2d163f","#56365d","#a85177","#d9836e","#f5b47a","#763a64","#493c80"]},{"id":"demo-2","title":"Blue Hour","artist":"June Static","uid":"","mode":"static","rhythmScene":"","colors":["#15244e","#24467c","#396a92","#4a8eaa","#7cbdcc","#989dcc","#52438c"]},{"id":"demo-3","title":"Glass Garden","artist":"Moss Radio","uid":"","mode":"static","rhythmScene":"","colors":["#173b39","#315d4c","#4b7e64","#76a487","#a9b594","#d5cd9c","#63886e"]},{"id":"demo-4","title":"Night Bus","artist":"Soft Circuit","uid":"","mode":"static","rhythmScene":"","colors":["#241634","#453353","#694163","#92526c","#bf776c","#f6a572","#9888c0"]},{"id":"demo-5","title":"Low Sun","artist":"East Meridian","uid":"","mode":"static","rhythmScene":"","colors":["#562c37","#8d473c","#c46f46","#dd975a","#eab872","#a56660","#734457"]},{"id":"demo-6","title":"Orbit Lines","artist":"Paper Antenna","uid":"","mode":"static","rhythmScene":"","colors":["#252643","#44396e","#7967af","#a89bdb","#6bb1bf","#4b889a","#35475e"]}])VLSDB";
struct VlsAlbum {
 const char *id; const char *title; const char *artist; const char *uid; const char *mode; const char *rhythmScene; const char *colors[7];
};
static const VlsAlbum VLS_ALBUMS[VLS_ALBUM_COUNT] = {
  {"demo-1","Afterglow","Signal Harbour","","static","", {"#2d163f","#56365d","#a85177","#d9836e","#f5b47a","#763a64","#493c80"}},
  {"demo-2","Blue Hour","June Static","","static","", {"#15244e","#24467c","#396a92","#4a8eaa","#7cbdcc","#989dcc","#52438c"}},
  {"demo-3","Glass Garden","Moss Radio","","static","", {"#173b39","#315d4c","#4b7e64","#76a487","#a9b594","#d5cd9c","#63886e"}},
  {"demo-4","Night Bus","Soft Circuit","","static","", {"#241634","#453353","#694163","#92526c","#bf776c","#f6a572","#9888c0"}},
  {"demo-5","Low Sun","East Meridian","","static","", {"#562c37","#8d473c","#c46f46","#dd975a","#eab872","#a56660","#734457"}},
  {"demo-6","Orbit Lines","Paper Antenna","","static","", {"#252643","#44396e","#7967af","#a89bdb","#6bb1bf","#4b889a","#35475e"}}
};
