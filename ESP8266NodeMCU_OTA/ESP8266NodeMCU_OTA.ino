#include <Arduino.h>
#include "secrets.h"

#define FIRMWARE_VERSION "1.1.0"
#include "OTA.h"

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println(F("Starting ESP8266 NodeMCU OTA dashboard"));
  Serial.printf("Firmware: %s\n", FIRMWARE_VERSION);
  Serial.printf("Reset reason: %s\n", ESP.getResetReason().c_str());

  NodeMCUOTA::begin(DEVICE_NAME_PREFIX,
                    FIRMWARE_VERSION,
                    WIFI_SSID,
                    WIFI_PASSWORD,
                    OTA_PASSWORD,
                    PROVISIONING_AP_PASSWORD,
                    DASHBOARD_USER,
                    DASHBOARD_PASSWORD);
}

void loop() {
  // Must run frequently. Keep application work non-blocking for reliable OTA.
  NodeMCUOTA::handle();

  // Add application work here; avoid long delays and blocking loops.
  delay(1);
}
