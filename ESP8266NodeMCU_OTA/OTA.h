#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>

namespace NodeMCUOTA {

static constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000UL;
static bool otaStarted = false;
static uint32_t lastReconnectAttempt = 0;

inline void configureOTA(const char* hostname, const char* otaPassword) {
  ArduinoOTA.setHostname(hostname);
  ArduinoOTA.setPassword(otaPassword);

  ArduinoOTA.onStart([]() {
    Serial.println(F("OTA update starting"));
  });

  ArduinoOTA.onEnd([]() {
    Serial.println();
    Serial.println(F("OTA update finished"));
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    if (total == 0) {
      return;
    }

    const unsigned int percent = static_cast<unsigned int>(
        (static_cast<uint64_t>(progress) * 100ULL) / total);
    Serial.printf("OTA progress: %u%%\r", percent);
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("\nOTA error: %u", static_cast<unsigned int>(error));

    switch (error) {
      case OTA_AUTH_ERROR:
        Serial.println(F(" (authentication failed)"));
        break;
      case OTA_BEGIN_ERROR:
        Serial.println(F(" (begin failed)"));
        break;
      case OTA_CONNECT_ERROR:
        Serial.println(F(" (connection failed)"));
        break;
      case OTA_RECEIVE_ERROR:
        Serial.println(F(" (receive failed)"));
        break;
      case OTA_END_ERROR:
        Serial.println(F(" (finalization failed)"));
        break;
      default:
        Serial.println();
        break;
    }
  });
}

/** Start station Wi-Fi and configure OTA. */
inline bool begin(const char* hostnamePrefix,
                  const char* ssid,
                  const char* wifiPassword,
                  const char* otaPassword) {
  if (hostnamePrefix == nullptr || hostnamePrefix[0] == '\0' ||
      ssid == nullptr || ssid[0] == '\0' ||
      otaPassword == nullptr || otaPassword[0] == '\0') {
    Serial.println(F("OTA requires a hostname, Wi-Fi SSID, and OTA password."));
    return false;
  }

  // Include the chip ID to avoid hostname collisions. Keep within a safe mDNS
  // hostname length; 24 prefix chars + '-' + 6 hex digits = 31 chars.
  char hostname[32];
  snprintf(hostname, sizeof(hostname), "%.24s-%06X", hostnamePrefix,
           static_cast<unsigned int>(ESP.getChipId()));

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.hostname(hostname);
  configureOTA(hostname, otaPassword);

  Serial.printf("Connecting to Wi-Fi: %s\n", ssid);
  WiFi.begin(ssid, wifiPassword != nullptr ? wifiPassword : "");
  lastReconnectAttempt = millis();
  return true;
}

/** Call frequently from loop(). */
inline void handle() {
  if (WiFi.status() != WL_CONNECTED) {
    const uint32_t now = millis();
    if (static_cast<uint32_t>(now - lastReconnectAttempt) >=
        WIFI_RETRY_INTERVAL_MS) {
      lastReconnectAttempt = now;
      Serial.println(F("Wi-Fi disconnected; requesting reconnect"));
      WiFi.reconnect();
    }
    return;
  }

  if (!otaStarted) {
    ArduinoOTA.begin();
    otaStarted = true;
    Serial.println(F("OTA ready"));
    Serial.print(F("IP address: "));
    Serial.println(WiFi.localIP());
  }

  ArduinoOTA.handle();
}

}  // namespace NodeMCUOTA
