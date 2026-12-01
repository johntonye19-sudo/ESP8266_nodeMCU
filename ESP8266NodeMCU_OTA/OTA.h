#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoOTA.h>
#include <WiFiManager.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

namespace NodeMCUOTA {

// The LOLIN/WEMOS NodeMCU V3 in the supplied photo uses an ESP-12 module.
// Its onboard blue LED is normally connected to GPIO2 and active-low.
static constexpr uint8_t STATUS_LED_PIN = LED_BUILTIN;
static constexpr uint8_t LED_ON = LOW;
static constexpr uint8_t LED_OFF = HIGH;
static constexpr uint32_t PORTAL_TIMEOUT_SECONDS = 180;
static constexpr uint32_t RECONNECT_INITIAL_MS = 5000UL;
static constexpr uint32_t RECONNECT_MAX_MS = 60000UL;
static constexpr uint32_t PROVISION_RETRY_MS = 300000UL;

static ESP8266WebServer webServer(80);
static WiFiManager wifiManager;
static char deviceHostname[32] = {0};
static char provisioningAP[33] = {0};
static const char* firmwareVersion = "unknown";
static const char* dashboardUser = nullptr;
static const char* dashboardPassword = nullptr;
static const char* provisioningPassword = nullptr;
static bool otaStarted = false;
static bool webStarted = false;
static bool servicesConfigured = false;
static bool provisioningNeeded = false;
static bool otaInProgress = false;
static bool previousWiFiConnected = false;
static uint32_t lastReconnectAttempt = 0;
static uint32_t reconnectDelayMs = RECONNECT_INITIAL_MS;
static uint32_t lastProvisionAttempt = 0;
static uint32_t lastLedUpdate = 0;
static uint32_t ledCycleStart = 0;
static bool ledState = false;

static const char DASHBOARD_HTML[] PROGMEM = R"HTML(
<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>NodeMCU status</title><style>
body{font:16px system-ui,sans-serif;max-width:760px;margin:2rem auto;padding:0 1rem;background:#f4f6f8;color:#18212b}
main{background:white;border-radius:12px;padding:1.25rem 1.5rem;box-shadow:0 2px 12px #0001}
h1{font-size:1.5rem}.grid{display:grid;grid-template-columns:1fr 1fr;gap:.7rem}
.item{padding:.75rem;background:#f4f6f8;border-radius:8px}.label{color:#596675;font-size:.85rem}
.value{font-weight:600;overflow-wrap:anywhere}button{padding:.7rem 1rem;border:0;border-radius:7px;background:#a32626;color:white;font-size:1rem}
@media(max-width:520px){.grid{grid-template-columns:1fr}}
</style></head><body><main><h1>ESP8266 NodeMCU status</h1>
<p id="state">Loading device status…</p><div class="grid" id="data"></div>
<h2>Wi-Fi setup</h2><p>To change Wi-Fi credentials, open the protected provisioning portal. The device temporarily disconnects while the portal is active.</p>
<button id="reconfigure">Open Wi-Fi setup</button><p id="message" role="status"></p>
</main><script>
const fields=[['Firmware','firmware'],['Hostname','hostname'],['IP address','ip'],['Signal','rssi'],['Uptime','uptime'],['Free heap','freeHeap'],['Free OTA space','freeSketchSpace'],['Chip ID','chipId']];
async function refresh(){try{const r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error(r.status);const d=await r.json();document.querySelector('#state').textContent=d.connected?'Wi-Fi connected':'Wi-Fi disconnected';document.querySelector('#data').replaceChildren(...fields.map(([label,key])=>{const box=document.createElement('div');box.className='item';const l=document.createElement('div');l.className='label';l.textContent=label;const v=document.createElement('div');v.className='value';v.textContent=d[key];box.append(l,v);return box;}));}catch(e){document.querySelector('#state').textContent='Unable to load status. Refresh and sign in if prompted.';}}
document.querySelector('#reconfigure').addEventListener('click',async()=>{if(!confirm('Start Wi-Fi setup? The device will temporarily leave the current network.'))return;document.querySelector('#message').textContent='Starting setup portal…';try{await fetch('/reconfigure',{method:'POST'});}catch(e){}document.querySelector('#message').textContent='Connect to the device setup Wi-Fi access point and follow its captive portal.';});
refresh();setInterval(refresh,5000);
</script></body></html>
)HTML";

inline bool hasValue(const char* value) {
  return value != nullptr && value[0] != '\0';
}

inline bool authorizeRequest() {
  if (webServer.authenticate(dashboardUser, dashboardPassword)) {
    return true;
  }
  webServer.requestAuthentication(BASIC_AUTH, "NodeMCU dashboard");
  return false;
}

inline void setLed(bool on) {
  const bool active = on != ledState;
  if (active) {
    ledState = on;
    digitalWrite(STATUS_LED_PIN, on ? LED_ON : LED_OFF);
  }
}

// Non-blocking LED feedback: offline = slow flash, OTA = rapid flash,
// connected = short heartbeat pulse every five seconds.
inline void updateStatusLed(uint32_t now) {
  if (otaInProgress) {
    setLed(((now / 120UL) % 2UL) == 0UL);
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    setLed((now % 2000UL) < 100UL);
    return;
  }
  const uint32_t phase = now % 5000UL;
  setLed(phase < 70UL);
}

inline void configureOTA() {
  ArduinoOTA.setHostname(deviceHostname);
  ArduinoOTA.setPassword(provisioningPassword); // OTA secret is separate from dashboard auth.

  ArduinoOTA.onStart([]() {
    otaInProgress = true;
    Serial.println(F("OTA update starting"));
  });
  ArduinoOTA.onEnd([]() {
    otaInProgress = false;
    Serial.println();
    Serial.println(F("OTA update finished; rebooting"));
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    if (total == 0) return;
    const unsigned int percent = static_cast<unsigned int>(
        (static_cast<uint64_t>(progress) * 100ULL) / total);
    Serial.printf("OTA progress: %u%%\r", percent);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    otaInProgress = false;
    Serial.printf("\nOTA error: %u", static_cast<unsigned int>(error));
    switch (error) {
      case OTA_AUTH_ERROR: Serial.println(F(" (authentication failed)")); break;
      case OTA_BEGIN_ERROR: Serial.println(F(" (begin failed)")); break;
      case OTA_CONNECT_ERROR: Serial.println(F(" (connection failed)")); break;
      case OTA_RECEIVE_ERROR: Serial.println(F(" (receive failed)")); break;
      case OTA_END_ERROR: Serial.println(F(" (finalization failed)")); break;
      default: Serial.println(); break;
    }
  });
  servicesConfigured = true;
}

inline void startProvisioningPortal() {
  Serial.printf("Starting protected Wi-Fi setup AP: %s\n", provisioningAP);
  setLed(true);
  const bool connected = wifiManager.startConfigPortal(provisioningAP,
                                                        provisioningPassword);
  if (connected) {
    Serial.println(F("Wi-Fi credentials updated; restarting"));
  } else {
    Serial.println(F("Wi-Fi setup portal timed out"));
  }
  delay(100);
  ESP.restart();
}

inline void configureDashboard() {
  webServer.on("/", HTTP_GET, []() {
    if (!authorizeRequest()) return;
    webServer.send_P(200, PSTR("text/html; charset=utf-8"), DASHBOARD_HTML);
  });

  webServer.on("/api/status", HTTP_GET, []() {
    if (!authorizeRequest()) return;
    const bool connected = WiFi.status() == WL_CONNECTED;
    const String ip = connected ? WiFi.localIP().toString() : String("unavailable");
    const String chipId = String(ESP.getChipId(), HEX);
    const long rssi = connected ? WiFi.RSSI() : 0;
    char json[384];
    snprintf(json, sizeof(json),
             "{\"connected\":%s,\"firmware\":\"%s\",\"hostname\":\"%s\","
             "\"ip\":\"%s\",\"rssi\":\"%s%ld dBm\",\"uptime\":\"%lu s\","
             "\"freeHeap\":\"%u bytes\",\"freeSketchSpace\":\"%u bytes\","
             "\"chipId\":\"%s\"}",
             connected ? "true" : "false", firmwareVersion, deviceHostname,
             ip.c_str(), connected ? "" : "", rssi,
             static_cast<unsigned long>(millis() / 1000UL), ESP.getFreeHeap(),
             ESP.getFreeSketchSpace(), chipId.c_str());
    webServer.sendHeader(F("Cache-Control"), F("no-store"));
    webServer.send(200, F("application/json; charset=utf-8"), json);
  });

  webServer.on("/reconfigure", HTTP_POST, []() {
    if (!authorizeRequest()) return;
    webServer.send(200, F("text/plain; charset=utf-8"),
                   F("Starting protected Wi-Fi setup. Join the device setup access point."));
    delay(100);
    startProvisioningPortal();
  });

  webServer.onNotFound([]() {
    if (!authorizeRequest()) return;
    webServer.send(404, F("text/plain; charset=utf-8"), F("Not found"));
  });
  webServer.begin();
  webStarted = true;
  Serial.println(F("Status dashboard started on port 80 (HTTP Basic authentication)"));
}

inline void startNetworkServices() {
  if (!servicesConfigured) configureOTA();
  if (!otaStarted) {
    ArduinoOTA.begin();
    otaStarted = true;
    Serial.println(F("OTA service ready"));
  }
  if (!webStarted) configureDashboard();
  Serial.printf("Hostname: %s\n", deviceHostname);
  Serial.print(F("IP address: "));
  Serial.println(WiFi.localIP());
}

/** Start protected provisioning, OTA, status dashboard, and diagnostics. */
inline bool begin(const char* hostnamePrefix,
                  const char* version,
                  const char* ssid,
                  const char* wifiPassword,
                  const char* otaPassword,
                  const char* portalPassword,
                  const char* webUser,
                  const char* webPassword) {
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LED_OFF);
  ledState = false;

  if (!hasValue(hostnamePrefix) || !hasValue(version) || !hasValue(ssid) ||
      !hasValue(otaPassword) || !hasValue(portalPassword) ||
      strlen(portalPassword) < 8 || !hasValue(webUser) || !hasValue(webPassword)) {
    Serial.println(F("Configuration invalid: check secrets.h; portal password must be at least 8 characters."));
    return false;
  }

  firmwareVersion = version;
  provisioningPassword = portalPassword;
  dashboardUser = webUser;
  dashboardPassword = webPassword;

  snprintf(deviceHostname, sizeof(deviceHostname), "%.24s-%06X", hostnamePrefix,
           static_cast<unsigned int>(ESP.getChipId()));
  snprintf(provisioningAP, sizeof(provisioningAP), "%.24s-Setup", hostnamePrefix);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.hostname(deviceHostname);
  wifiManager.setDebugOutput(false);
  wifiManager.setConnectTimeout(20);
  wifiManager.setConfigPortalTimeout(PORTAL_TIMEOUT_SECONDS);

  Serial.printf("Connecting to configured Wi-Fi; setup AP name: %s\n", provisioningAP);
  Serial.printf("If needed, join that AP with the password in secrets.h. Portal timeout: %lu seconds.\n",
                static_cast<unsigned long>(PORTAL_TIMEOUT_SECONDS));

  // On first boot or when saved Wi-Fi is unavailable, WiFiManager starts the
  // password-protected captive portal. Credentials are persisted by WiFiManager.
  setLed(true);
  const bool connected = wifiManager.autoConnect(provisioningAP, portalPassword);
  setLed(false);
  if (connected) {
    provisioningNeeded = false;
    previousWiFiConnected = true;
    reconnectDelayMs = RECONNECT_INITIAL_MS;
    configureOTA();
    startNetworkServices();
    return true;
  }

  Serial.println(F("Provisioning portal timed out; device will retry and reopen setup later."));
  provisioningNeeded = true;
  lastProvisionAttempt = millis();
  lastReconnectAttempt = millis();
  return true; // Keep running so reconnect/provisioning can be retried.
}

/** Call frequently from loop(); all ordinary status/LED/retry work is non-blocking. */
inline void handle() {
  const uint32_t now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;

  if (connected && !previousWiFiConnected) {
    Serial.printf("Wi-Fi connected; IP: %s, RSSI: %ld dBm\n",
                  WiFi.localIP().toString().c_str(), static_cast<long>(WiFi.RSSI()));
    reconnectDelayMs = RECONNECT_INITIAL_MS;
    provisioningNeeded = false;
    startNetworkServices();
  } else if (!connected && previousWiFiConnected) {
    Serial.println(F("Wi-Fi connection lost"));
  }
  previousWiFiConnected = connected;

  if (!connected && static_cast<uint32_t>(now - lastReconnectAttempt) >= reconnectDelayMs) {
    lastReconnectAttempt = now;
    Serial.printf("Wi-Fi reconnect attempt; next backoff %lu ms\n",
                  static_cast<unsigned long>(reconnectDelayMs));
    WiFi.reconnect();
    reconnectDelayMs = reconnectDelayMs < (RECONNECT_MAX_MS / 2UL)
                           ? reconnectDelayMs * 2UL
                           : RECONNECT_MAX_MS;
  }

  if (!connected && provisioningNeeded &&
      static_cast<uint32_t>(now - lastProvisionAttempt) >= PROVISION_RETRY_MS) {
    lastProvisionAttempt = now;
    Serial.println(F("Retrying Wi-Fi provisioning portal"));
    wifiManager.setConfigPortalTimeout(PORTAL_TIMEOUT_SECONDS);
    setLed(true);
    const bool provisioned = wifiManager.startConfigPortal(provisioningAP,
                                                            provisioningPassword);
    setLed(false);
    if (provisioned) {
      ESP.restart();
    }
  }

  if (connected) {
    if (otaStarted) ArduinoOTA.handle();
    if (webStarted) webServer.handleClient();
  }
  updateStatusLed(now);
  yield();
}

} // namespace NodeMCUOTA
