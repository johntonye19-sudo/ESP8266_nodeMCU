# ESP8266 NodeMCU OTA + Diagnostics

A password-protected OTA and local diagnostics example for the LOLIN/WEMOS NodeMCU V3 in the supplied board photos (ESP-12-series module). Features include Wi-Fi captive-portal provisioning, reconnect backoff, ArduinoOTA, an authenticated local status dashboard, health diagnostics, and onboard LED feedback.

> **Security:** ArduinoOTA password authentication does not encrypt firmware transfer. The dashboard uses HTTP Basic authentication, which also is not encrypted. Use only on a trusted local network; do not port-forward these services or expose them to the internet. This project does not implement signed firmware verification.

## Features

- **First-boot Wi-Fi provisioning:** if saved Wi-Fi credentials do not connect, WiFiManager starts a password-protected captive portal for up to three minutes.
- **Persistent Wi-Fi credentials:** WiFiManager stores the chosen network configuration in ESP8266 flash; credentials are not compiled into public source when you use a private local `secrets.h`.
- **Reconnect with exponential backoff:** reconnection attempts ramp from 5 to 60 seconds. If initial provisioning timed out, the device reopens the setup portal periodically.
- **Password-protected ArduinoOTA:** OTA starts after Wi-Fi comes up. `NodeMCUOTA::handle()` is serviced frequently from `loop()`.
- **Authenticated dashboard:** open `http://<device-ip>/` and enter the dashboard username/password. The page refreshes status every five seconds and offers a Wi-Fi reconfiguration action.
- **Diagnostics:** firmware version, hostname, IP address, Wi-Fi signal strength, uptime, free heap, free OTA sketch space, and chip ID are shown on the dashboard. Reset reason and firmware version are also printed on Serial at boot.
- **Onboard LED feedback:** on the pictured LOLIN/WEMOS NodeMCU V3 the built-in LED is expected on GPIO2 and active-low. The sketch uses `LED_BUILTIN` with an active-low fallback. Slow flashes indicate Wi-Fi is disconnected, a short pulse every five seconds indicates connected/idle, rapid flashes indicate OTA, and solid on indicates startup/provisioning.
- **No ESP32 code:** the sketch is specifically for the ESP8266 Arduino core.

## Hardware and software

- LOLIN/WEMOS NodeMCU V3 / ESP8266 ESP-12 module. The board in the photo is marked `LOLIN` and `new NodeMcu V3`.
- Arduino IDE 2.x (recommended for the steps below).
- ESP8266 Arduino core from ESP8266 Community.
- WiFiManager library by tzapu (install from Library Manager).
- 2.4 GHz Wi-Fi. ESP8266 cannot use a 5 GHz-only network.
- A strong, unique OTA password, provisioning AP password, and dashboard password.

The LED pin/polarity can vary on clones. `LED_BUILTIN` generally maps to GPIO2 on NodeMCU variants; if your board uses another pin or polarity, adjust `STATUS_LED_PIN`, `LED_ON`, and `LED_OFF` near the top of `OTA.h`. Do not use boot-strap pins for other hardware without understanding ESP8266 boot requirements.

## Arduino IDE: complete setup

### 1. Download and extract

1. Download this repository using **Code → Download ZIP** and extract it.
2. Open the extracted `ESP8266NodeMCU_OTA` directory.
3. Keep `ESP8266NodeMCU_OTA.ino`, `OTA.h`, and your local `secrets.h` together in this folder.

### 2. Install the ESP8266 board package

1. In Arduino IDE, open **File → Preferences**.
2. Add this URL to **Additional boards manager URLs**:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Click **OK**, open **Tools → Board → Boards Manager**, search for `esp8266`, and install **ESP8266 by ESP8266 Community**.

### 3. Install WiFiManager

1. Open **Sketch → Include Library → Manage Libraries**.
2. Search for **WiFiManager**.
3. Install **WiFiManager by tzapu** (and accept any dependency prompt).
4. Restart Arduino IDE if it still reports `WiFiManager.h: No such file or directory`.

### 4. Create local secrets file

1. Copy `secrets.h.example` in the sketch folder.
2. Rename the copy exactly `secrets.h` (not `secrets.h.txt`).
3. Edit it and use different, unique passwords for OTA, the setup access point, and the dashboard. The setup AP and OTA passwords must each be at least 8 characters.
4. Save the file. The repository `.gitignore` excludes `ESP8266NodeMCU_OTA/secrets.h`; do not share or commit your populated file.

Example format (replace the values locally):

```cpp
#pragma once
#define WIFI_SSID "your-2.4GHz-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"
#define OTA_PASSWORD "unique-ota-password-minimum-8"
#define PROVISIONING_AP_PASSWORD "different-setup-password"
#define DASHBOARD_USER "admin"
#define DASHBOARD_PASSWORD "different-dashboard-password"
#define DEVICE_NAME_PREFIX "NodeMCU"
```

If you intentionally use an open Wi-Fi network, set `WIFI_PASSWORD` to an empty string. Do not leave any other secret blank.

### 5. Select the board and upload by USB

1. Connect the NodeMCU with a USB data cable.
2. Select **Tools → Board → ESP8266 Boards → LOLIN(WEMOS) D1 R2 & mini** or **NodeMCU 1.0 (ESP-12E Module)**. Both are commonly suitable for ESP-12 NodeMCU-style boards; try the NodeMCU option first. The photo shows a LOLIN NodeMCU V3 but clones vary.
3. Select the device under **Tools → Port**.
4. Keep default flash settings unless your specific module requires a different setting. OTA requires a flash layout with enough room for two sketch slots; choose an appropriate 4 MB OTA-capable layout if the board menu offers one.
5. Open `ESP8266NodeMCU_OTA.ino`, click **Verify**, then click **Upload**. First upload must be over USB.
6. Open **Tools → Serial Monitor** at **115200 baud** and reset the board.

### 6. Connect Wi-Fi on first boot

- If valid saved Wi-Fi credentials exist, the device joins that network and prints its hostname and IP address.
- Otherwise, it creates a setup Wi-Fi network named `NodeMCU-<chip-id>-Setup` (prefix follows `DEVICE_NAME_PREFIX`). Connect a phone/computer to it using `PROVISIONING_AP_PASSWORD` from your local `secrets.h`.
- A captive portal should open automatically. If it does not, visit `http://192.168.4.1/` while connected to the setup AP.
- Select your 2.4 GHz Wi-Fi, enter its password, and save. The device joins the network; check Serial Monitor for the assigned IP.
- The setup portal times out after three minutes. If it times out, the device retries provisioning periodically. Rebooting also starts the initial connection/provisioning flow again.

### 7. Open and use the dashboard

1. Find the IP printed in Serial Monitor. On the same trusted LAN, open `http://<IP-address>/` in a browser.
2. Sign in with `DASHBOARD_USER` and `DASHBOARD_PASSWORD` from `secrets.h`.
3. Review firmware version, hostname, IP, RSSI, uptime, free heap, free OTA space, and chip ID.
4. To change Wi-Fi, click **Open Wi-Fi setup** and confirm. The device temporarily disconnects and opens the protected setup AP. Join it with the provisioning AP password and enter new Wi-Fi details.

If mDNS works, the device may also resolve as `http://<hostname>.local/`; this depends on the client OS/network. The printed IP is the dependable method.

### 8. Perform OTA update

1. Keep the NodeMCU and computer on the same local network.
2. In Arduino IDE, refresh **Tools → Port** and select the network port named after the device hostname. Network discovery relies on mDNS and may be blocked by some routers/firewalls.
3. Click **Upload** and provide `OTA_PASSWORD` when prompted.
4. Watch Serial Monitor for progress and the OTA completion/reboot. After reboot, verify the dashboard reports the expected firmware version.

Keep `FIRMWARE_VERSION` in the `.ino` updated before building new firmware. Keep the same OTA password unless you intentionally change it; changing the password requires uploading a build that contains the new password.

## Optional Arduino CLI compile check

After installing Arduino CLI, run:

```sh
arduino-cli config init --overwrite
arduino-cli config add board_manager.additional_urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
arduino-cli core install esp8266:esp8266
arduino-cli lib install WiFiManager
cp ESP8266NodeMCU_OTA/secrets.h.example ESP8266NodeMCU_OTA/secrets.h
```

Edit the copied `secrets.h` with valid local values, then compile:

```sh
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 ESP8266NodeMCU_OTA
```

On Windows, copy the example using File Explorer or PowerShell:

```powershell
Copy-Item ESP8266NodeMCU_OTA\secrets.h.example ESP8266NodeMCU_OTA\secrets.h
```

## LED patterns

- **Solid on during startup/provisioning:** connecting or portal active.
- **Slow flash while disconnected:** no Wi-Fi connection; reconnect/provisioning retries continue.
- **Brief pulse every five seconds:** Wi-Fi connected and idle.
- **Rapid flash:** OTA transfer in progress.

The board's blue onboard LED is commonly active-low. The initial bootloader/serial activity can also flash LEDs; application patterns begin after the sketch starts.

## Troubleshooting

- **`secrets.h` not found:** copy the example into the sketch folder and ensure the filename is exactly `secrets.h`.
- **`WiFiManager.h` not found:** install **WiFiManager by tzapu** with Library Manager.
- **Build errors for board:** select an ESP8266 board, not ESP32. Try **NodeMCU 1.0 (ESP-12E Module)**.
- **Setup AP missing:** verify the AP password is at least 8 characters and check Serial at 115200 baud. Re-upload over USB if local configuration is invalid.
- **Captive portal does not open:** manually visit `http://192.168.4.1/`; disconnect mobile data/VPN temporarily if the phone refuses the no-internet network.
- **Cannot join home Wi-Fi:** use 2.4 GHz, check SSID/password and router client isolation. The device retries and may reopen provisioning.
- **Dashboard does not load:** use the IP printed on Serial, ensure browser and board share a LAN, and enter dashboard credentials. HTTP Basic credentials are not encrypted; use a trusted network.
- **OTA network port missing:** allow Arduino IDE through the host firewall and check router mDNS/multicast support. Confirm the dashboard/Serial says the device is online. USB remains recovery path.
- **OTA password prompt/authorization fails:** enter the exact `OTA_PASSWORD`; upload over USB if it was changed.
- **OTA upload fails for insufficient space:** select an OTA-capable flash layout and confirm the application leaves enough free sketch space. The dashboard's `Free OTA space` is a useful diagnostic.
- **LED pattern is inverted or absent:** check whether your clone maps `LED_BUILTIN` to GPIO2 and active-low; adjust the three LED constants in `OTA.h`.

## Security and reliability notes

- OTA password authentication does not encrypt the OTA data channel. Do not expose OTA, the setup AP, or the dashboard to the public internet. Avoid port forwarding.
- Dashboard HTTP Basic authentication is not encrypted; use a trusted LAN. The dashboard is read-only except the authenticated Wi-Fi provisioning action.
- **Signed firmware verification is not implemented.** A password-protected ArduinoOTA upload is not equivalent to cryptographic signature verification. Do not describe this example as secure against a malicious device on the local network.
- A power loss or network interruption can interrupt an update. Use a stable supply and retain USB access for recovery.
- The provisioning portal and reconfiguration operation are blocking while the user configures Wi-Fi; OTA/dashboard requests pause during that operation.
- ESP8266 has limited RAM and no dual-slot rollback guarantee like modern OTA platforms. Test changes on a spare board before deploying unattended devices.

## Verification status

The source was reviewed for the earlier hostname buffer and preprocessor issues and updated for ESP8266-only APIs. The code has not been compiled in this editing environment or tested on physical hardware. Verify using the Arduino IDE or CLI steps above. Then test first boot provisioning, authenticated dashboard/API, invalid dashboard login, Wi-Fi loss/recovery, LED states, OTA upload/password behavior, and USB recovery on the actual board. Clone LED wiring and flash size can vary.

## License

No license has been specified for this repository. Add a license if you intend to grant others permission to reuse or distribute the code.
