#pragma once
#include <Arduino.h>
#include "Config.h"
#include <atomic>
#if VLS_ENABLE_PN532
  #include <Adafruit_PN532.h>
  #include <freertos/FreeRTOS.h>
  #include <freertos/task.h>
  // Same tested four-pin SOFTWARE SPI wiring as PN532_SPI_UID_Test.ino.
  static Adafruit_PN532 vlsNfc(VLS_PN532_SCK,VLS_PN532_MISO,VLS_PN532_MOSI,VLS_PN532_SS);
#endif

namespace NfcBridge {
  static std::atomic<bool> initialized{false};
  static std::atomic<bool> workerRunning{false};
  static std::atomic<uint32_t> reads{0},detections{0};
  static char lastUID[15]="";  // 7-byte ISO14443A UID = 14 uppercase hex characters.
  static uint32_t lastDetectedAt=0;
  static portMUX_TYPE stateLock=portMUX_INITIALIZER_UNLOCKED;

  struct Snapshot {
    String uid;
    uint32_t lastAt=0;
    uint32_t reads=0,detections=0;
    bool detectedRecently=false;
  };

  inline Snapshot snapshot(){
    Snapshot s;
    char copy[15];uint32_t time;
    portENTER_CRITICAL(&stateLock);
    memcpy(copy,lastUID,sizeof(copy));time=lastDetectedAt;
    portEXIT_CRITICAL(&stateLock);
    s.uid=String(copy);s.lastAt=time;
    s.reads=reads.load();s.detections=detections.load();
    // Polls normally repeat every ~100-300ms. A wider grace interval
    // prevents one missed read from misreporting tag removal.
    s.detectedRecently=s.uid.length()>0 && (uint32_t)(millis()-time)<850;
    return s;
  }

  #if VLS_ENABLE_PN532
  static void worker(void*){
    workerRunning.store(true);
    for(;;){
      uint8_t uid[7]={0},len=0;
      bool found=vlsNfc.readPassiveTargetID(PN532_MIFARE_ISO14443A,uid,&len,220);
      reads.fetch_add(1);
      if(found&&(len==4||len==7)){
        char value[15]={0};
        const char* hex="0123456789ABCDEF";
        for(uint8_t i=0;i<len;i++){value[2*i]=hex[uid[i]>>4];value[2*i+1]=hex[uid[i]&15];}
        value[2*len]=0;
        portENTER_CRITICAL(&stateLock);
        memcpy(lastUID,value,sizeof(lastUID));lastDetectedAt=millis();
        portEXIT_CRITICAL(&stateLock);
        detections.fetch_add(1);
      }
      vTaskDelay(pdMS_TO_TICKS(85));
    }
  }
  #endif

  inline bool begin(){
    #if VLS_ENABLE_PN532
      vlsNfc.begin();
      uint32_t firmware=vlsNfc.getFirmwareVersion();
      if(!firmware){Serial.println("PN532 SPI not detected; web/lights continue normally");return false;}
      if(!vlsNfc.SAMConfig()){Serial.println("PN532 SAMConfig failed; web/lights continue normally");return false;}
      // Critical: unlimited passive activation retries can stall forever.
      if(!vlsNfc.setPassiveActivationRetries(0x05))
        Serial.println("Warning: PN532 finite activation retries not confirmed");
      initialized.store(true);
      BaseType_t ok=xTaskCreatePinnedToCore(worker,"vls_nfc_spi",8192,nullptr,1,nullptr,0);
      if(ok!=pdPASS){initialized.store(false);Serial.println("NFC worker creation failed");return false;}
      Serial.printf("PN532 SPI ready (firmware %u.%u); asynchronous UID polling enabled\n",
        (unsigned)((firmware>>16)&255),(unsigned)((firmware>>8)&255));
      return true;
    #else
      Serial.println("NFC disabled in Config.h; other lighting controls unaffected");
      return false;
    #endif
  }
}
