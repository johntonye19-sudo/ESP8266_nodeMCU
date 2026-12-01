#include <Arduino.h>
#include "secrets.h"
#include "OTA.h"

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println(F("Starting NodeMCU OTA example"));

  if (!NodeMCUOTA::begin("NodeMCU", WIFI_SSID, WIFI_PASSWORD, OTA_PASSWORD)) {
    Serial.println(F("OTA setup failed. Check secrets.h and restart."));
  }
}

void loop() {
  // Service OTA frequently. Keep application work non-blocking.
  NodeMCUOTA::handle();

  // Add application code here. Avoid long blocking work or delays.
  delay(1);
}
