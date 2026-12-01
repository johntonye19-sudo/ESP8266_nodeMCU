# ESP8266 NodeMCU OTA Example

A small Arduino sketch demonstrating password-protected over-the-air (OTA) firmware uploads to an ESP8266 NodeMCU. It uses the ESP8266 Arduino core's built-in `ArduinoOTA` support and does not require an external OTA library.

## What is included

- `ESP8266NodeMCU_OTA/ESP8266NodeMCU_OTA.ino` — example application sketch.
- `ESP8266NodeMCU_OTA/OTA.h` — Wi-Fi connection, OTA setup, reconnect handling, and event logging.
- `ESP8266NodeMCU_OTA/secrets.h.example` — credentials template. Copy it to `secrets.h` and edit it locally.

## Requirements

- ESP8266-based NodeMCU board (ESP-12E/ESP-12F modules are common).
- USB data cable and a computer with Arduino IDE 2.x or Arduino CLI.
- ESP8266 Arduino core. This project targets the `NodeMCU 1.0 (ESP-12E Module)` board (`esp8266:esp8266:nodemcuv2`).
- A 2.4 GHz Wi-Fi network. ESP8266 devices do not connect to 5 GHz-only networks.
- A strong OTA password. Keep the device and OTA service on a trusted network.

> OTA password authentication does not encrypt the firmware transfer. Do not expose OTA to the public internet or an untrusted network.

## Step-by-step: Arduino IDE

1. **Install Arduino IDE 2.x** if it is not already installed.
2. **Install the ESP8266 board package.** In Arduino IDE, open **File → Preferences** and add this URL to **Additional boards manager URLs**:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
   If there are already URLs in the field, separate entries with commas.
3. Open **Tools → Board → Boards Manager**, search for **esp8266**, and install **ESP8266 by ESP8266 Community**.
4. **Create your local credentials file.** In the `ESP8266NodeMCU_OTA` folder, copy `secrets.h.example` to a new file named `secrets.h`. Edit it with your Wi-Fi name, Wi-Fi password, and a unique OTA password. Do not commit `secrets.h`.
5. In Arduino IDE, open `ESP8266NodeMCU_OTA/ESP8266NodeMCU_OTA.ino`. Keep the `.ino`, `OTA.h`, and `secrets.h` together in that sketch folder.
6. Connect the NodeMCU over USB. Select **Tools → Board → ESP8266 Boards → NodeMCU 1.0 (ESP-12E Module)** and select the serial port under **Tools → Port**.
7. Check the board's flash settings under **Tools**. The defaults for NodeMCU 1.0 are normally suitable; leave the filesystem setting unchanged unless your application needs a filesystem.
8. Click **Verify**. Resolve any missing-board-package or credentials-file errors before uploading.
9. Click **Upload** over USB for the first firmware installation. Open **Tools → Serial Monitor**, set it to **115200 baud**, and reset the board if needed. Wait for `OTA ready` and note the printed IP address.
10. To test OTA, keep the board powered and connected to the same local network as your computer. Reopen or refresh **Tools → Port** and select the network/OTA port named like `NodeMCU-ABC123`. Click **Upload**. Enter the OTA password when prompted.
11. Confirm upload progress in the IDE and `OTA update finished` in the serial monitor. If no network port appears, consult [Troubleshooting](#troubleshooting).

The network port is normally discovered through mDNS. Some routers, guest networks, VLANs, or firewalls block multicast discovery; in that case, discovery may fail even when the device is online.

## Step-by-step: Arduino CLI (optional)

Install Arduino CLI, then install the ESP8266 platform and select the NodeMCU FQBN:

```sh
arduino-cli core update-index --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core install esp8266:esp8266 --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
```

Create `ESP8266NodeMCU_OTA/secrets.h` from the example, then compile:

```sh
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 ESP8266NodeMCU_OTA
```

For the first upload, identify the serial port with `arduino-cli board list` and upload over USB:

```sh
arduino-cli upload --fqbn esp8266:esp8266:nodemcuv2 --port <SERIAL_PORT> ESP8266NodeMCU_OTA
```

Replace `<SERIAL_PORT>` with the port reported on your system (for example, `COM4` on Windows or `/dev/ttyUSB0` on Linux). Arduino CLI's network-port discovery and upload options vary by CLI version; the Arduino IDE steps above are the recommended OTA workflow for this example.

## Configuration and behavior

- Edit only your local `secrets.h`; do not put real credentials in the sketch or commit them.
- `WIFI_SSID` and `OTA_PASSWORD` must be non-empty. An empty `WIFI_PASSWORD` is allowed for an intentionally open Wi-Fi network, though open networks are not recommended.
- The advertised hostname is `NodeMCU-<chip-id>` by default. Change the prefix passed to `NodeMCUOTA::begin()` in the sketch if desired.
- `NodeMCUOTA::handle()` must be called frequently from `loop()`. Avoid long blocking operations; they can interrupt OTA servicing.
- Wi-Fi is started once and retried periodically if disconnected. The sketch does not deliberately reboot on connection failure.
- The OTA password is set using the ESP8266 Arduino core's `ArduinoOTA.setPassword()` support.

## Troubleshooting

- **`secrets.h` not found:** Make a copy of `secrets.h.example` named exactly `secrets.h` in the sketch folder. Check that the OS did not append `.txt`.
- **Cannot connect to Wi-Fi:** Verify the SSID and password, use a 2.4 GHz network, and check that the router allows client-to-client traffic. Check serial output at 115200 baud.
- **OTA/network port is missing:** Confirm the computer and NodeMCU are on the same LAN; disable client/AP isolation; allow Arduino IDE through the computer firewall; and check that the router passes mDNS multicast. Try the printed IP address and serial monitor to verify connectivity.
- **OTA authentication fails:** Enter the exact `OTA_PASSWORD` value from the installed firmware. If it was changed, upload a new firmware over USB first.
- **Build cannot find ESP8266 headers:** Confirm the ESP8266 board platform is installed and the selected board is NodeMCU 1.0, not an ESP32 board.
- **OTA update is interrupted:** Keep `NodeMCUOTA::handle()` running frequently, remove long `delay()` calls and blocking loops, and use a stable power supply and Wi-Fi signal.
- **Device becomes unreachable after a failed upload:** Connect over USB and re-upload. OTA requires a working application image and network connection.

## Verification status

The source was reviewed for the earlier hostname buffer off-by-one and invalid `#ifdef defined(...)` issues; this ESP8266-only version avoids both and does not include ESP32 FreeRTOS code. It has not been compiled or exercised on physical hardware in this repository update. Before deployment, compile with the ESP8266 core and test USB upload, Wi-Fi reconnection, OTA password handling, and a network OTA upload on the intended board and router.

## License

No license has been specified for this repository. Add a license if you intend to grant others permission to reuse or distribute the code.
