#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>

// The Hue and Spotify workers share the small internal heap used by TLS.
// Hold this gate through HTTPClient::end() and the client's destruction.
namespace OutboundTlsGate {
static SemaphoreHandle_t mutex=nullptr;
static void begin(){if(!mutex)mutex=xSemaphoreCreateMutex();}
class Guard {
  bool held=false;
public:
  explicit Guard(uint32_t timeoutMs=15000){
    if(mutex)held=xSemaphoreTake(mutex,pdMS_TO_TICKS(timeoutMs))==pdTRUE;
  }
  void release(){if(held){xSemaphoreGive(mutex);held=false;}}
  ~Guard(){release();}
  explicit operator bool() const{return held;}
  Guard(const Guard&)=delete;
  Guard& operator=(const Guard&)=delete;
};
// Reserve internal RAM for the network stack and other workers. The board's
// observed steady-state largest internal block is ~31 KB with OPI PSRAM on.
// Larger TLS allocations can use PSRAM; the former 48 KB block requirement
// prevented every Hue and Spotify request on this hardware.
static bool memoryReady(uint32_t minimumFree=48000,uint32_t minimumBlock=24000){
  return heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=minimumFree &&
    heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=minimumBlock;
}
}
