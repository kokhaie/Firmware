# Oxxa Smart Switch Firmware (`ESP8266`)

Arduino/PlatformIO firmware for **ESP8266 (`esp12e`)** 1-, 2-, and 3-gang Wi-Fi smart wall switches (`s1`, `s2`, `s3`), built to integrate with the [IoT-Platform-API](https://github.com/kokhaie/IoT-Platform-API) backend and an EMQX MQTT broker.

## Features

- **Multi-Gang Relay & Touch Control:** Supports 1-gang (`s1`), 2-gang (`s2`), and 3-gang (`s3`) hardware variants with debounced physical touch inputs and relay trigger cooldown protection.
- **Addressable RGB Status LEDs:** Uses `Adafruit_NeoPixel` to render per-switch ON/OFF colors, adjustable brightness, provisioning rainbow feedback, and OTA update progress/error states.
- **AP-Mode Provisioning & Device Signup:**
  - Starts a SoftAP (`AsyncWebServer` on port `3000`) with `/getwifiscan/`, `/getdata/`, and `/wificonnection/` endpoints for mobile app onboarding.
  - Registers the device (`chip_id`, `flash_id`, `mac`, `k_type`, pairing code) against the backend `/devapi/signup/` endpoint to obtain its MQTT topic and credentials, persisting state in `EEPROM`.
- **MQTT over Secure WebSocket (WSS):** Connects to the EMQX broker over TLS WebSocket (`/mqtt` on port `443`) for real-time remote switching, LED/brightness customization, child lock (`child_lock`), and firmware version reporting.
- **OTA Firmware Updates:** Supports remote HTTPS firmware updates via `ESP8266httpUpdate` triggered over MQTT.
- **Factory Reset & Production Test Mode:** Supports long-press reset back to AP setup mode as well as a dedicated hardware test mode for verifying touch sensors, relays, and RGB LEDs.

## Tech Stack & Dependencies

- **Platform:** Espressif 8266 (`esp12e`), Arduino framework via [PlatformIO](https://platformio.org/)
- **Key Libraries:** `ESPAsyncWebServer`, `WebSocketsClient`, `MQTTPubSubClient`, `ArduinoJson`, `Adafruit_NeoPixel`, `ESP8266WiFi`, `ESP8266HTTPClient`, `ESP8266httpUpdate`

## Project Structure

```text
Firmware/
├── platformio.ini          # PlatformIO configuration (esp12e, 115200 baud monitor)
├── src/
│   └── key_firmware.cpp    # Main switch firmware (provisioning, MQTT, relays, LEDs, OTA)
├── include/
├── lib/
└── test/
```

## Build & Flash

1. Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation.html) or the PlatformIO IDE extension.
2. Review hardware/endpoint constants at the top of `src/key_firmware.cpp` (`k_type`, `serverName`, MQTT host, and test credentials).
3. Build and upload:
   ```bash
   pio run -t upload
   pio device monitor -b 115200
   ```
