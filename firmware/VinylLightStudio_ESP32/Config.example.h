#pragma once
// Copy to Config.local.h. Enter your settings there and keep that file private.
static const char* WIFI_SSID = "";
static const char* WIFI_PASSWORD = "";
static const char* VLS_AP_PASSWORD = "change-this-ap-password";
static const char* NANOLEAF_IP = "";
static const char* NANOLEAF_AUTH_TOKEN = "";
static const uint16_t NANOLEAF_PANEL_IDS[7] = {0, 0, 0, 0, 0, 0, 0};

static const char* HUE_BRIDGE_IP = "";
static const char* HUE_APPLICATION_KEY = "";
static const char* HUE_KITCHEN_GROUP_ID = "";
static const char* HUE_LIGHT_IDS[2] = {"", ""};
static const uint16_t VLS_HUE_TOGGLE_PANEL_ID = 0;
static const uint16_t VLS_BEDROOM_TOGGLE_PANEL_ID = 0;

#define VLS_ENABLE_PN532 1
#define VLS_PN532_SCK 12
#define VLS_PN532_MISO 13
#define VLS_PN532_MOSI 11
#define VLS_PN532_SS 10
#define VLS_NFC_REMOVAL_DELAY_MS 2200

static const char* VLS_OTA_PASSWORD = "CHANGE_ME";
