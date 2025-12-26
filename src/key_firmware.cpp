#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <EEPROM.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include <ESP8266httpUpdate.h>
#include <ESPAsyncWebServer.h>
#include <WebSocketsClient.h>
#include <MQTTPubSubClient.h>

#define RAINBOW_DELAY_TIME 15

#define LED_COUNT 2
char k_type[8] = "s2";
unsigned long lastTime = 0;
unsigned long lastTimePost = 0;
unsigned long timerDelaypost = 2000;
unsigned long lastTouchTime1 = 0;
unsigned long lastTouchTime2 = 0;
unsigned long lastTouchTime3 = 0;
const long debounceTime = 150;
unsigned long reset_pressedTime = 0;
unsigned long reset_releasedTime = 0;
unsigned long reset_last_time = 0;
unsigned long last_triggered_relay = 0;
unsigned long relay_trigger_delay = 500;
unsigned long reconnect_mqtt = 0;
const char *PARAM_MESSAGE = "message";
const int LONG_PRESS_TIME = 10000;
const int reset_time = 180000;
const int EEPROM_SIZE = 512;
const int BUFFER_LARGE = 512;
const int BUFFER_MEDIUM = 256;
const int BUFFER_SMALL = 128;
const int BUFFER_TINY = 64;
const int MQTT_RECONNECT_INTERVAL = 10000;
const int WEBSOCKET_RECONNECT_INTERVAL = 10000;
const int SIGNUP_RETRY_DELAY = 5000;
const int FIRMWARE_UPDATE_DELAY = 2000;
const int WATCHDOG_TIMEOUT_MS = 8000; // 8 second watchdog timeout
const int HTTP_TIMEOUT_MS = 10000; // 10 second HTTP request timeout
bool save_reset = false;
bool run_mqtt_connection = false;
bool connecting = false;
bool MQTT_Connected = false;
bool is_internet_available = false;
bool subscribed = false;
unsigned long last_internet_check = 0;
const int INTERNET_CHECK_INTERVAL = 30000; // Check every 30 seconds when disconnected
unsigned long test_mode_wifi_start = 0;
const int TEST_MODE_WIFI_TIMEOUT = 20000; // 20 second timeout for test mode WiFi connection
unsigned long wifi_connection_start = 0;
const int WIFI_CONNECTION_TIMEOUT = 30000; // 30 second timeout for WiFi connection
bool ConnectToWifi = false;
bool update_os = false;
bool run_signup = false;
bool send_ver = false;
bool wifi_scan_requested = false;
uint8_t reset_lastState = LOW;
uint8_t reset_currentState;
int signup_status = -1;
int eepromOffset = 0;
int addr = 0;
int new_relay3_state = -1;
int new_relay2_state = -1;
int new_relay1_state = -1;
uint8_t SENSOR_PIN1 = 12;
uint8_t SENSOR_PIN2 = 5;
uint8_t SENSOR_PIN3 = 4;
uint8_t relay1 = 16;
uint8_t relay2 = 14;
uint8_t relay3 = 13;
uint8_t rgb_pin = 15;
uint8_t CurrentRGB = 0;
uint8_t reset_pin;
uint8_t lastState1 = HIGH;
uint8_t currentState1;
uint8_t lastState2 = HIGH;
uint8_t currentState2;
uint8_t lastState3 = HIGH;
uint8_t currentState3;
uint8_t ledstate1 = LOW;
uint8_t ledstate2 = LOW;
uint8_t ledstate3 = LOW;
uint8_t post = LOW;
int scanResult;
char signup_response[256];
const char* firmware = "1.0.0";
char wifi_mac[32];
char snumber[64];
char user[64];
char client_id[16];
char topic[128];
char pass[128];
const char* serverName = "https://api.oxxa.ir/devapi/";
char color1[32] = "255,69,0,128,0,128";
char color2[32] = "255,69,0,128,0,128";
char color3[32] = "255,69,0,128,0,128";
char lock[2] = "0";
char mqtt_request[256];
char brightness[8] = "50";
char brightness_level[8] = "100";
char* wifilist = nullptr; // Dynamic allocation to save memory
const int WIFILIST_SIZE = 1024;
char condition[16];
char winame[64];
char code[32];
char wipass[128];
const char* ap_ssid = "OxxaProduct";
const char* ap_password = "123456789";
const char* wifi_ssid_test_mode = "Lacasa";
const char* wifi_password_test_mode = "388677600";
char update_url[256];
char k1_led_test_mode_color[8] = "red";
char k2_led_test_mode_color[8] = "red";
char k3_led_test_mode_color[8] = "red";
Adafruit_NeoPixel strip(LED_COUNT, 15, NEO_GRB + NEO_KHZ800);

unsigned long pixelInterval = 100; // Pixel Interval (ms)
unsigned long current_millis = 0;  // Pixel Interval (ms)

int pixelCycle = 0;               // Pattern Pixel Cycle
uint16_t pixelNumber = LED_COUNT; // Total Number of Pixels
unsigned long pixelPrevious = 0;  // Previous Pixel Millis
IPAddress local_IP(192, 168, 4, 22);
IPAddress gateway(192, 168, 4, 22);
IPAddress subnet(255, 255, 255, 0);
AsyncWebServer server(3000);
HTTPClient https;
WebSocketsClient websocketclient;
MQTTPubSub::PubSubClient<256> mqtt;
WiFiClientSecure client;
JsonDocument doc;
bool is_showing_lock_animation = false;
static unsigned long lastLockAnimationUpdate = 0;
static unsigned long lastNotConnectedToWifiAnimationUpdate = 0;
static int lockAnimationStep = 0;
int notConnectedToWifiAnimationFadeAmount = 5;
int notConnectedToWifiAnimationBrightness = 50; // Separate variable for animation

// Forward declarations
void updateLEDs();

void touchSwitchLockAnimation() {
  if (current_millis - lastLockAnimationUpdate >= 100) {
    lastLockAnimationUpdate = current_millis;
    if (lockAnimationStep % 2 == 0) {
      strip.setBrightness((0.5 * atoi(brightness)));
    } else {
      strip.setBrightness(atoi(brightness));
    }
    strip.show();
    lockAnimationStep++;
    if (lockAnimationStep >= 4) {
      is_showing_lock_animation = false;
      lockAnimationStep = 0;
    }
  }
}
void notConnectedToWifiAnimation() {
  if (current_millis - lastNotConnectedToWifiAnimationUpdate >= 10) {
    lastNotConnectedToWifiAnimationUpdate = current_millis;

  notConnectedToWifiAnimationBrightness += notConnectedToWifiAnimationFadeAmount;
  if (notConnectedToWifiAnimationBrightness <= 10 || notConnectedToWifiAnimationBrightness >= 100) {
    notConnectedToWifiAnimationFadeAmount = -notConnectedToWifiAnimationFadeAmount;
  }
  strip.setBrightness(notConnectedToWifiAnimationBrightness);
  strip.show();
  }
}
// Helper function to cycle LED colors for test mode
void cycleLEDTestColor(char* colorVar, int pixelIndex) {
  if (strcmp(colorVar, "red") == 0) {
    strcpy(colorVar, "blue");
    strip.setPixelColor(pixelIndex, strip.Color(0, 0, 255));
  } else if (strcmp(colorVar, "blue") == 0) {
    strcpy(colorVar, "green");
    strip.setPixelColor(pixelIndex, strip.Color(0, 255, 0));
  } else if (strcmp(colorVar, "green") == 0) {
    strcpy(colorVar, "red");
    strip.setPixelColor(pixelIndex, strip.Color(255, 0, 0));
  }
  strip.show();
}

// Helper function to toggle relay and LED state
void toggleRelayAndLED(uint8_t* ledstate, int* relay_state) {
  if (strcmp(lock, "1") == 0 && !is_showing_lock_animation) {
    is_showing_lock_animation = true;
  } else if (strcmp(lock, "0") == 0) {
    if (*ledstate == LOW) {
      *relay_state = HIGH;
      *ledstate = HIGH;
    } else {
      *relay_state = LOW;
      *ledstate = LOW;
    }
    updateLEDs();
    post = HIGH;
    lastTimePost = millis();
  }
}

void updateRelays() {
  if (new_relay1_state != -1 || new_relay2_state != -1 ||
      new_relay3_state != -1) {
    if (millis() - last_triggered_relay > relay_trigger_delay) {
      bool updated = false;

      if (strcmp(k_type, "s3") == 0) {
        // Update all pending relays at once for s3 type
        if (new_relay1_state != -1 &&
            (new_relay1_state == 0 || new_relay1_state == 1)) {
          digitalWrite(relay1, new_relay1_state);
          new_relay1_state = -1;
          updated = true;
        }
        if (new_relay2_state != -1 &&
            (new_relay2_state == 0 || new_relay2_state == 1)) {
          digitalWrite(relay2, new_relay2_state);
          new_relay2_state = -1;
          updated = true;
        }
        if (new_relay3_state != -1 &&
            (new_relay3_state == 0 || new_relay3_state == 1)) {
          digitalWrite(relay3, new_relay3_state);
          new_relay3_state = -1;
          updated = true;
        }
      } else if (strcmp(k_type, "s2") == 0) {
        // s2 type only uses relay1 and relay3
        new_relay2_state = -1;
        if (new_relay1_state != -1 &&
            (new_relay1_state == 0 || new_relay1_state == 1)) {
          digitalWrite(relay1, new_relay1_state);
          new_relay1_state = -1;
          updated = true;
        }
        if (new_relay3_state != -1 &&
            (new_relay3_state == 0 || new_relay3_state == 1)) {
          digitalWrite(relay3, new_relay3_state);
          new_relay3_state = -1;
          updated = true;
        }
      } else if (strcmp(k_type, "s1") == 0) {
        // s1 type only uses relay2
        new_relay1_state = -1;
        new_relay3_state = -1;
        if (new_relay2_state != -1 &&
            (new_relay2_state == 0 || new_relay2_state == 1)) {
          digitalWrite(relay2, new_relay2_state);
          new_relay2_state = -1;
          updated = true;
        }
      }

      if (updated) {
        last_triggered_relay = millis();
      }
    }
  }
}

void testHandlerFunction() {
  currentState1 = digitalRead(SENSOR_PIN1);
  currentState2 = digitalRead(SENSOR_PIN2);
  currentState3 = digitalRead(SENSOR_PIN3);

  if (strcmp(k_type, "s3") == 0) {
    if (currentState1 == LOW && lastState1 == HIGH) {
      new_relay1_state = random(0, 2);
      updateRelays();
      cycleLEDTestColor(k1_led_test_mode_color, 0);
    }
    if (currentState2 == LOW && lastState2 == HIGH) {
      new_relay2_state = random(0, 2);
      updateRelays();
      cycleLEDTestColor(k2_led_test_mode_color, 1);
    }
    if (currentState3 == LOW && lastState3 == HIGH) {
      new_relay3_state = random(0, 2);
      updateRelays();
      cycleLEDTestColor(k3_led_test_mode_color, 2);
    }
  } else if (strcmp(k_type, "s2") == 0) {
    if (currentState1 == LOW && lastState1 == HIGH) {
      new_relay1_state = random(0, 2);
      updateRelays();
      cycleLEDTestColor(k1_led_test_mode_color, 0);
    }
    if (currentState3 == LOW && lastState3 == HIGH) {
      new_relay3_state = random(0, 2);
      updateRelays();
      cycleLEDTestColor(k3_led_test_mode_color, 1);
    }
  } else if (strcmp(k_type, "s1") == 0) {
    if (currentState2 == LOW && lastState2 == HIGH) {
      new_relay2_state = random(0, 2);
      updateRelays();
      cycleLEDTestColor(k2_led_test_mode_color, 0);
    }
  }

  lastState1 = currentState1;
  lastState2 = currentState2;
  lastState3 = currentState3;
}

int readStringFromEEPROM(int addrOffset, char *strToRead, size_t maxLen) {
  int newStrLen = EEPROM.read(addrOffset);
  if (newStrLen >= (int)maxLen) newStrLen = maxLen - 1;
  for (int i = 0; i < newStrLen; i++) {
    strToRead[i] = EEPROM.read(addrOffset + 1 + i);
  }
  strToRead[newStrLen] = '\0';
  return addrOffset + 1 + EEPROM.read(addrOffset);
}

int writeStringToEEPROM(int addrOffset, const char *strToWrite) {
  byte len = strlen(strToWrite);
  EEPROM.write(addrOffset, len);
  for (int i = 0; i < len; i++) {
    EEPROM.write(addrOffset + 1 + i, strToWrite[i]);
  }
  EEPROM.commit();
  return addrOffset + 1 + len;
}

void colorWipe(const char* color, const char* led_num, const char* k) {
  int R, G, B, R_off, G_off, B_off;

  // Parse all 6 comma-separated integers efficiently with sscanf
  // Format: "R,G,B,R_off,G_off,B_off"
  int parsed = sscanf(color, "%d,%d,%d,%d,%d,%d", &R, &G, &B, &R_off, &G_off, &B_off);

  // Only proceed if all 6 values were successfully parsed
  if (parsed == 6) {
    if (strcmp(k, "1") == 0) {
      strip.setPixelColor(atoi(led_num), strip.Color(R, G, B));
    } else {
      strip.setPixelColor(atoi(led_num), strip.Color(R_off, G_off, B_off));
    }
    strip.show();
  }
}

void updateLEDs() {
  char ledstate_str[4]; // Large enough for any single digit + null terminator
  switch (LED_COUNT) {
  case 1:
    snprintf(ledstate_str, sizeof(ledstate_str), "%d", ledstate2);
    colorWipe(color2, "0", ledstate_str);
    break;
  case 2:
    snprintf(ledstate_str, sizeof(ledstate_str), "%d", ledstate1);
    colorWipe(color1, "0", ledstate_str);
    snprintf(ledstate_str, sizeof(ledstate_str), "%d", ledstate3);
    colorWipe(color3, "1", ledstate_str);
    break;
  case 3:
    snprintf(ledstate_str, sizeof(ledstate_str), "%d", ledstate1);
    colorWipe(color1, "0", ledstate_str);
    snprintf(ledstate_str, sizeof(ledstate_str), "%d", ledstate2);
    colorWipe(color2, "1", ledstate_str);
    snprintf(ledstate_str, sizeof(ledstate_str), "%d", ledstate3);
    colorWipe(color3, "2", ledstate_str);
    break;
  }
}

uint32_t Wheel(byte WheelPos) {
  WheelPos = 255 - WheelPos;
  if (WheelPos < 85) {
    return strip.Color(255 - WheelPos * 3, 0, WheelPos * 3);
  }
  if (WheelPos < 170) {
    WheelPos -= 85;
    return strip.Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
  WheelPos -= 170;
  return strip.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}

void rainbow() {
  static uint16_t j = 0;          // Position in the color wheel
  static uint32_t lastUpdate = 0; // Last time the strip was updated

  // Check if it's time to update the LEDs
  if (millis() - lastUpdate > RAINBOW_DELAY_TIME) {
    lastUpdate = millis(); // Save the current time

    for (uint16_t i = 0; i < strip.numPixels(); i++) {
      strip.setPixelColor(i, Wheel((i + j) & 255));
    }
    strip.show();

    j++; // Increment position in the color wheel
    if (j >= 256) {
      j = 0; // Reset after one cycle
    }
  }
}

void rainbowCycle() {
  static uint16_t j = 0;          // Position in the color wheel
  static uint32_t lastUpdate = 0; // Last time the strip was updated

  // Check if it's time to update the LEDs
  if (millis() - lastUpdate > RAINBOW_DELAY_TIME) {
    lastUpdate = millis(); // Save the current time

    for (uint16_t i = 0; i < strip.numPixels(); i++) {
      strip.setPixelColor(i, Wheel(((i * 256 / strip.numPixels()) + j) & 255));
    }
    strip.show();

    j++; // Increment position in the color wheel
    if (j >= 256 * 5) {
      j = 0; // Reset after one cycle
    }
  }
}

void wifiScan(int n) {
  // Ensure wifilist is allocated
  if (!wifilist) {
    wifilist = (char*)malloc(WIFILIST_SIZE);
    if (!wifilist) {
      return; // Allocation failed
    }
  }

  int32_t rssi;
  uint8_t encryptionType;
  int32_t w_channel;
  bool hidden;
  char temp[256];
  char ssid[33];  // Max SSID length is 32 + null terminator
  char bssid[18]; // MAC address format XX:XX:XX:XX:XX:XX + null

  strcpy(wifilist, "[");
  size_t wifilist_len = 1; // Track current length

  for (int8_t i = 0; i < n; i++) {
    // Get SSID safely - avoid String to prevent heap fragmentation
    const char* ssid_cstr = WiFi.SSID(i).c_str();
    strncpy(ssid, ssid_cstr, sizeof(ssid) - 1);
    ssid[sizeof(ssid) - 1] = '\0';

    // Get BSSID safely - avoid String to prevent heap fragmentation
    const char* bssid_cstr = WiFi.BSSIDstr(i).c_str();
    strncpy(bssid, bssid_cstr, sizeof(bssid) - 1);
    bssid[sizeof(bssid) - 1] = '\0';

    encryptionType = WiFi.encryptionType(i);
    rssi = WiFi.RSSI(i);
    hidden = WiFi.isHidden(i);
    w_channel = WiFi.channel(i);

    if (i != 0) {
      // Check if we have space for comma
      if (wifilist_len + 1 >= WIFILIST_SIZE) break;
      strcat(wifilist, ",");
      wifilist_len++;
    }

    snprintf(temp, sizeof(temp), "{\"ssid\":\"%s\",\"encryptionType\":\"%d\",\"rssi\":\"%d\",\"hidden\":\"%d\",\"w_channel\":\"%d\",\"bssid\":\"%s\"}",
             ssid, encryptionType, rssi, hidden, w_channel, bssid);

    // Check if we have space for this entry + closing bracket
    if (wifilist_len + strlen(temp) + 2 >= WIFILIST_SIZE) break;

    strcat(wifilist, temp);
    wifilist_len += strlen(temp);
  }
  strcat(wifilist, "]");
}

void stript_brightness(int num) {
  snprintf(brightness, sizeof(brightness), "%d", num);
  for (int i = 0; i < LED_COUNT; i++) {
    strip.setBrightness(num);
    strip.show();
    updateLEDs();
  }
}

void updatingFirmwareLED(const char* state) {
  if (strcmp(state, "update") == 0) {
    for (int i = 0; i < LED_COUNT; i++) {
      if (i == CurrentRGB)
        strip.setPixelColor(i, strip.Color(66, 255, 160));
      else
        strip.setPixelColor(i, strip.Color(0, 0, 0));
    }
    // Cycle through LED indices correctly (0 to LED_COUNT-1)
    CurrentRGB = (CurrentRGB + 1) % LED_COUNT;
    strip.show();

  } else if (strcmp(state, "error") == 0) {
    CurrentRGB = 0;
    for (int i = 0; i < LED_COUNT; i++)
      strip.setPixelColor(i, strip.Color(255, 255, 0));
    strip.show();
    delay(2000);
  } else if (strcmp(state, "done") == 0) {
    CurrentRGB = 0;
    for (int i = 0; i < LED_COUNT; i++)
      strip.setPixelColor(i, strip.Color(204, 0, 204));
    strip.show();
    delay(2000);
  }
}

void ap_mode_data_reciver() {
  // Allocate wifilist buffer for setup mode
  if (!wifilist) {
    wifilist = (char*)malloc(WIFILIST_SIZE);
    if (!wifilist) {
      return; // Allocation failed - cannot proceed
    }
    strcpy(wifilist, "0"); // Initialize
  }

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ap_ssid, ap_password);

  server.onRequestBody([](AsyncWebServerRequest *request, uint8_t *message,
                          size_t len, size_t index, size_t total) {
    if (request->url() == "/getwifiscan/") {
      // Trigger scan only when requested
      if (!wifi_scan_requested) {
        wifi_scan_requested = true;
        if (WiFi.status() == WL_CONNECTED)
          WiFi.disconnect();
        if (wifilist) strcpy(wifilist, "0"); // Reset list
      }

      if (!wifilist) {
        request->send(500, "application/json", "{\"data\":\"memory allocation error\"}");
      } else if (strcmp(wifilist, "-1") == 0)
        request->send(503, "application/json",
                      "{\"data\":\"error happened while searching wifi\"}");
      else if (strcmp(wifilist, "0") == 0)
        request->send(202, "application/json",
                      "{\"data\":\"scanning in progress\"}");
      else {
        request->send(200, "application/json", wifilist);
        wifi_scan_requested = false; // Reset after successful retrieval
      }
    }
    if (request->url() == "/wificonnection/") {
      if (WiFi.status() != WL_CONNECTED)
        request->send(400, "application/json",
                      "{\"data\":\"can not connect to wifi\"}");
      else {
        char response[64];
        snprintf(response, sizeof(response), "{\"k\":\"%d\"}", signup_status);
        request->send(200, "application/json", response);
        if (signup_status == 201)
          save_reset = true;
      }
    }
    if (request->url() == "/getdata/") {
      if (!index) {
        // Only process if the payload is reasonable size
        if (len > BUFFER_LARGE) {
          request->send(413, "application/json", "{\"data\":\"payload too large\"}");
          return;
        }

        char data[BUFFER_LARGE];
        size_t data_idx = 0;
        // Copy with bounds checking (already present, but now with size validation)
        for (size_t i = 0; i < len && data_idx < sizeof(data) - 1; i++) {
          data[data_idx++] = (char)message[i];
        }
        data[data_idx] = '\0';

        DeserializationError error = deserializeJson(doc, data);
        if (error) {
          Serial.print("deserializeJson() failed: ");
          Serial.println(error.c_str());
          request->send(400, "application/json", "{\"data\":\"invalid json\"}");
          return;
        }

        strncpy(winame, doc["a"] | "", sizeof(winame) - 1);
        winame[sizeof(winame) - 1] = '\0';
        strncpy(wipass, doc["b"] | "", sizeof(wipass) - 1);
        wipass[sizeof(wipass) - 1] = '\0';
        strncpy(code, doc["k"] | "", sizeof(code) - 1);
        code[sizeof(code) - 1] = '\0';
        if (strcmp(winame, "null") != 0 && strcmp(wipass, "null") != 0 && strcmp(code, "null") != 0) {
          ConnectToWifi = true;
          char response[64];
          snprintf(response, sizeof(response), "{\"data\":\"%s\"}", k_type);
          request->send(200, "application/json", response);
        } else {
          request->send(400, "application/json", "{\"data\":\"wrong data\"}");
        }
      }
    }
  });

  server.begin();
}

void resetData() {
  reset_currentState = digitalRead(reset_pin);
  // Only allow reset within first 180 seconds after boot
  if (millis() < reset_time) {
    if (reset_lastState == HIGH && reset_currentState == LOW) {
      reset_pressedTime = millis();
    }
    if (reset_currentState == LOW) {
      long pressDuration = millis() - reset_pressedTime;
      if (pressDuration > LONG_PRESS_TIME) {
        reset_pressedTime = millis();
        for (int i = 0; i < EEPROM_SIZE; i++) {
          EEPROM.write(i, 0);
        }
        EEPROM.commit();
        strcpy(brightness, brightness_level);
        int str1AddrOffset = writeStringToEEPROM(eepromOffset, "setup");
        int str2AddrOffset = writeStringToEEPROM(str1AddrOffset, pass);
        int str3AddrOffset = writeStringToEEPROM(str2AddrOffset, topic);
        int str4AddrOffset = writeStringToEEPROM(str3AddrOffset, winame);
        writeStringToEEPROM(str4AddrOffset, wipass);
        strip.clear();
        strip.show();
        ESP.restart();
      }
    }
    reset_lastState = reset_currentState;
  }
}

void mqttMessageHandler(const char* payload) {
  DeserializationError error = deserializeJson(doc, payload);
  if (error) {
    return;
  }
  const char* req = doc["req"] | "null";
  char snumber_key[6];
  strncpy(snumber_key, snumber, 5);
  snumber_key[5] = '\0';
  const char* updatefirmware = doc[snumber_key] | "null";
  const char* k1 = doc["k1"] | "null";
  const char* k2 = doc["k2"] | "null";
  const char* k3 = doc["k3"] | "null";
  const char* k1_color = doc["k1_color"] | "null";
  const char* k2_color = doc["k2_color"] | "null";
  const char* k3_color = doc["k3_color"] | "null";
  const char* brightness1 = doc["brightness"] | "null";
  const char* child_lock = doc["child_lock"] | "null";
  if (strcmp(updatefirmware, "null") != 0) {
    strncpy(update_url, updatefirmware, sizeof(update_url) - 1);
    update_url[sizeof(update_url) - 1] = '\0';
    // Remove quotes
    char* p = update_url;
    while (*p) {
      if (*p == '\"') {
        memmove(p, p + 1, strlen(p));
      } else {
        p++;
      }
    }
    update_os = true;
  }
  if (strcmp(req, "null") != 0)
    if (strcmp(req, "ver") == 0)
      send_ver = true;
  if (strcmp(child_lock, "null") != 0)
    strncpy(lock, child_lock, sizeof(lock) - 1);
  if (strcmp(k1_color, "null") != 0 && strcmp(color1, k1_color) != 0) {
    strncpy(color1, k1_color, sizeof(color1) - 1);
    color1[sizeof(color1) - 1] = '\0';
    updateLEDs();
  }
  if (strcmp(k2_color, "null") != 0 && strcmp(color2, k2_color) != 0) {
    strncpy(color2, k2_color, sizeof(color2) - 1);
    color2[sizeof(color2) - 1] = '\0';
    updateLEDs();
  }
  if (strcmp(k3_color, "null") != 0 && strcmp(color3, k3_color) != 0) {
    strncpy(color3, k3_color, sizeof(color3) - 1);
    color3[sizeof(color3) - 1] = '\0';
    updateLEDs();
  }
  if ((strcmp(k1, "0") == 0 && ledstate1 == HIGH) || (strcmp(k1, "1") == 0 && ledstate1 == LOW)) {
    ledstate1 = atoi(k1);
    new_relay1_state = ledstate1;
    updateLEDs();
  }
  if ((strcmp(k2, "0") == 0 && ledstate2 == HIGH) || (strcmp(k2, "1") == 0 && ledstate2 == LOW)) {
    ledstate2 = atoi(k2);
    new_relay2_state = ledstate2;
    updateLEDs();
  }
  if ((strcmp(k3, "0") == 0 && ledstate3 == HIGH) || (strcmp(k3, "1") == 0 && ledstate3 == LOW)) {
    ledstate3 = atoi(k3);
    new_relay3_state = ledstate3;
    updateLEDs();
  }
  if (strcmp(brightness1, "null") != 0 && strcmp(brightness, brightness1) != 0) {
    strncpy(brightness, brightness1, sizeof(brightness) - 1);
    brightness[sizeof(brightness) - 1] = '\0';
    stript_brightness(atoi(brightness));
  }
}

void MQTT_Message_Publisher() {
  if (post == HIGH && websocketclient.isConnected() && is_internet_available) {
    if (mqtt.isConnected()) {
      char msg[128];
      snprintf(msg, sizeof(msg), "{\"k1\":\"%d\",\"k2\":\"%d\",\"k3\":\"%d\"}",
               ledstate1, ledstate2, ledstate3);
      mqtt.publish(topic, msg);
    }
    post = LOW;
  } else {
    lastTimePost = millis();
  }
}

void MQTT_Subscriber() {
  if (websocketclient.isConnected() && is_internet_available) {
    if (mqtt.isConnected()) {
      mqtt.subscribe(topic, [](const String &payload, const size_t size) {
        mqttMessageHandler(payload.c_str());
      });
      subscribed = true;
    }
  }
}

void Check_Internet() {
  // First check WiFi status - fast and efficient
  if (WiFi.status() != WL_CONNECTED) {
    is_internet_available = false;
    last_internet_check = millis();
    return;
  }

  // WiFi connected - try to verify actual internet connectivity
  // Only do HTTP check if WebSocket is not connected (otherwise we know internet works)
  if (websocketclient.isConnected()) {
    is_internet_available = true;
    last_internet_check = millis();
    return;
  }

  // WebSocket disconnected - verify internet with lightweight check
  https.begin(client, "https://emox.oxxa.ir/");
  https.setTimeout(HTTP_TIMEOUT_MS);
  https.setReuse(true); // Enable connection reuse
  int http_code = https.GET();
  https.end();

  if (http_code == 404 || http_code == 200) {
    is_internet_available = true;
    // Only reinitialize WebSocket if not already connected
    if (!websocketclient.isConnected()) {
      websocketclient.setReconnectInterval(WEBSOCKET_RECONNECT_INTERVAL);
      websocketclient.beginSSL("emox.oxxa.ir", 443, "/mqtt", NULL, "mqtt");
      mqtt.setOptions(10, true, 15000);
      mqtt.begin(websocketclient);
    }
  } else {
    is_internet_available = false;
  }
  last_internet_check = millis();
}

void MQTT_Initialize() {
  if (WiFi.status() == WL_CONNECTED) {
    websocketclient.setReconnectInterval(WEBSOCKET_RECONNECT_INTERVAL);
    websocketclient.beginSSL("emox.oxxa.ir", 443, "/mqtt", NULL, "mqtt");
    mqtt.setOptions(10, true, 15000);
    mqtt.begin(websocketclient);
  }
}

void MQTT_LOOP() {
  if (!websocketclient.isConnected()) {
    if (is_internet_available) {
      websocketclient.loop();
      delay(10);
      subscribed = false;
    }

    // Check internet connectivity periodically when WebSocket is disconnected
    if (WiFi.status() == WL_CONNECTED &&
        (millis() - last_internet_check) > INTERNET_CHECK_INTERVAL) {
      Check_Internet();
    }
  } else {
    // WebSocket connected - handle MQTT
    if (!mqtt.isConnected()) {
      if ((millis() - reconnect_mqtt) > MQTT_RECONNECT_INTERVAL) {
        MQTT_Connected = false;
        mqtt.setTimeout(MQTT_RECONNECT_INTERVAL);
        mqtt.connect(client_id, user, pass);
        subscribed = false;
        reconnect_mqtt = millis();
      }
    } else {
      mqtt.update();
      MQTT_Connected = true;
      if (send_ver) {
        char ver_msg[128];
        snprintf(ver_msg, sizeof(ver_msg), "{\"version\":\"%s\"}", firmware);
        mqtt.publish(topic, ver_msg);
        send_ver = false;
      }
      if (!subscribed)
        MQTT_Subscriber();
    }
  }
}

void update_started() {
  CurrentRGB = 0;
}

void update_finished() {
  update_os = false;
  updatingFirmwareLED("done");
}

void update_progress(int cur, int total) {
  (void)cur;   // Mark as intentionally unused
  (void)total; // Mark as intentionally unused
  updatingFirmwareLED("update");
}

void update_error(int err) {
  ESPhttpUpdate.getLastErrorString().c_str();
  updatingFirmwareLED("error");
  update_os = false;
}

void update_firmware() {
  if (update_os) {
    mqtt.disconnect();
    websocketclient.disconnect();
    while (websocketclient.isConnected() || mqtt.isConnected()) {
      ESP.wdtFeed(); // Feed watchdog during blocking wait
      delay(10);
    }
    WiFiClientSecure update_client;
    update_client.setInsecure();
    ESPhttpUpdate.onStart(update_started);
    ESPhttpUpdate.onEnd(update_finished);
    ESPhttpUpdate.onProgress(update_progress);
    ESPhttpUpdate.onError(update_error);
    ESPhttpUpdate.rebootOnUpdate(true);
    char update_full_url[BUFFER_LARGE];
    snprintf(update_full_url, sizeof(update_full_url), "%supdate/%s/", serverName, update_url);
    ESPhttpUpdate.update(update_client, update_full_url);
  }
}

void reset_data_test_mode() {
  reset_currentState = digitalRead(reset_pin);
  if (reset_lastState == HIGH && reset_currentState == LOW) {
    Serial.println("pressed");
    reset_pressedTime = millis();
  }
  if (reset_currentState == LOW) {
    long pressDuration = millis() - reset_pressedTime;
    if (pressDuration > LONG_PRESS_TIME) {
      reset_pressedTime = millis();
      Serial.println(pressDuration);
      for (int i = 0; i < EEPROM_SIZE; i++) {
        EEPROM.write(i, 0);
      }
      EEPROM.commit();
      strcpy(brightness, brightness_level);
      int str1AddrOffset = writeStringToEEPROM(eepromOffset, "setup");
      int str2AddrOffset = writeStringToEEPROM(str1AddrOffset, pass);
      int str3AddrOffset = writeStringToEEPROM(str2AddrOffset, topic);
      int str4AddrOffset = writeStringToEEPROM(str3AddrOffset, winame);
      writeStringToEEPROM(str4AddrOffset, wipass);
      strip.clear();
      strip.show();

      ESP.restart();
    }
  }
  reset_lastState = reset_currentState;
}

void cleanup_wifilist() {
  // Free wifilist memory when no longer needed
  if (wifilist) {
    free(wifilist);
    wifilist = nullptr;
  }
}

void save_reset_EEROM() {
  cleanup_wifilist(); // Free memory before restart
  for (int i = 0; i < EEPROM_SIZE; i++) {
    EEPROM.write(i, 0);
  }
  EEPROM.commit();
  strcpy(brightness, brightness_level);
  int str1AddrOffset = writeStringToEEPROM(eepromOffset, "nor");
  int str2AddrOffset = writeStringToEEPROM(str1AddrOffset, pass);
  int str3AddrOffset = writeStringToEEPROM(str2AddrOffset, topic);
  int str4AddrOffset = writeStringToEEPROM(str3AddrOffset, winame);
  writeStringToEEPROM(str4AddrOffset, wipass);
  ESP.restart();
}

void getter() {
  int newStr1AddrOffset = readStringFromEEPROM(eepromOffset, condition, sizeof(condition));
  int newStr2AddrOffset = readStringFromEEPROM(newStr1AddrOffset, pass, sizeof(pass));
  int newStr3AddrOffset = readStringFromEEPROM(newStr2AddrOffset, topic, sizeof(topic));
  int newStr4AddrOffset = readStringFromEEPROM(newStr3AddrOffset, winame, sizeof(winame));
  readStringFromEEPROM(newStr4AddrOffset, wipass, sizeof(wipass));
  if (strcmp(condition, "nor") == 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(winame, wipass);
    strcpy(brightness_level, brightness);
    strip.setBrightness(atoi(brightness_level));

    updateLEDs();
    MQTT_Initialize();
  } else if (strcmp(condition, "setup") == 0) {
    strip.setBrightness(100);
    strip.show();

    ap_mode_data_reciver();
  } else {
    strip.setBrightness(100);
    strip.show();

    strip.setPixelColor(0, strip.Color(255, 105, 180));
    strip.setPixelColor(1, strip.Color(255, 105, 180));
    strip.setPixelColor(2, strip.Color(255, 105, 180));
    strip.show();

    WiFi.mode(WIFI_STA);
    WiFi.begin(wifi_ssid_test_mode, wifi_password_test_mode);
    test_mode_wifi_start = millis();
    // Connection will be checked in loop() - non-blocking
  }
}

void signup_key() {
  char signup_url[256];
  snprintf(signup_url, sizeof(signup_url), "%ssignup/", serverName);
  https.begin(client, signup_url);
  https.setTimeout(HTTP_TIMEOUT_MS);
  https.setReuse(true); // Enable connection reuse
  https.addHeader("Content-Type", "application/json");
  int httpResponseCode;

  // Remove colons from wifi_mac
  char* src = wifi_mac;
  char* dst = wifi_mac;
  while (*src) {
    if (*src != ':') {
      *dst++ = *src;
    }
    src++;
  }
  *dst = '\0';

  char post_data[BUFFER_LARGE];
  snprintf(post_data, sizeof(post_data),
           "{\"chip_id\":\"%u\",\"flash_id\":\"%u\",\"k_type\":\"%s\",\"mac\":\"%s\",\"code\":\"%s\"}",
           ESP.getChipId(), ESP.getFlashChipId(), k_type, wifi_mac, code);
  httpResponseCode = https.POST(post_data);

  if (httpResponseCode == 201) {
    // Get response directly to buffer - avoid String to prevent heap fragmentation
    int len = https.getSize();
    if (len > 0 && len < (int)sizeof(signup_response)) {
      https.getString().toCharArray(signup_response, sizeof(signup_response));
    }
    DeserializationError error = deserializeJson(doc, signup_response);
    if (error) {
      return;
    }
    strncpy(topic, doc["t"] | "", sizeof(topic) - 1);
    topic[sizeof(topic) - 1] = '\0';
    strncpy(pass, doc["p"] | "", sizeof(pass) - 1);
    pass[sizeof(pass) - 1] = '\0';
    run_signup = false;
  } else {
    // Get error response - avoid String to prevent heap fragmentation
    const char* resp_cstr = https.getString().c_str();
    strncpy(signup_response, resp_cstr, sizeof(signup_response) - 1);
    signup_response[sizeof(signup_response) - 1] = '\0';
  }
  signup_status = httpResponseCode;
  https.end();
}

void setup() {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  strip.begin(); // Initialize the NeoPixel strip
  strip.show();  // Ensure all LEDs are turned off
  strip.setBrightness(50);
  pinMode(relay1, OUTPUT);
  pinMode(relay2, OUTPUT);
  pinMode(relay3, OUTPUT);
  digitalWrite(relay1, LOW);
  digitalWrite(relay2, LOW);
  digitalWrite(relay3, LOW);

  // Initialize wifi_mac - avoid String to prevent heap fragmentation
  const char* mac_cstr = WiFi.macAddress().c_str();
  strncpy(wifi_mac, mac_cstr, sizeof(wifi_mac) - 1);
  wifi_mac[sizeof(wifi_mac) - 1] = '\0';

  // Initialize snumber - avoid String to prevent heap fragmentation
  snprintf(snumber, sizeof(snumber), "%s%u%u",
           wifi_mac, ESP.getChipId(), ESP.getFlashChipId());

  // Remove colons from wifi_mac
  char* src = wifi_mac;
  char* dst = wifi_mac;
  while (*src) {
    if (*src != ':') {
      *dst++ = *src;
    }
    src++;
  }
  *dst = '\0';

  // Initialize user (first 5 chars of wifi_mac + flash_id)
  snprintf(user, sizeof(user), "%.5s%u", wifi_mac, ESP.getFlashChipId());

  // Remove colons from snumber
  src = snumber;
  dst = snumber;
  while (*src) {
    if (*src != ':') {
      *dst++ = *src;
    }
    src++;
  }
  *dst = '\0';

  // Initialize client_id
  snprintf(client_id, sizeof(client_id), "%u", ESP.getChipId());

  WiFi.softAPConfig(local_IP, gateway, subnet);
  pinMode(SENSOR_PIN1, INPUT);
  pinMode(SENSOR_PIN2, INPUT);
  pinMode(SENSOR_PIN3, INPUT);
  EEPROM.begin(EEPROM_SIZE);
  if (strcmp(k_type, "s3") == 0)
    reset_pin = SENSOR_PIN2;
  else if (strcmp(k_type, "s2") == 0)
    reset_pin = SENSOR_PIN1;
  else if (strcmp(k_type, "s1") == 0)
    reset_pin = SENSOR_PIN2;
  Serial.begin(9600);
  client.setInsecure();

  // Enable watchdog timer for protection against hangs
  ESP.wdtEnable(WATCHDOG_TIMEOUT_MS);

  getter();
}

void loop() {
  // Feed watchdog timer to prevent system reset
  ESP.wdtFeed();

  current_millis = millis();
  if (strcmp(lock, "1") == 0 && is_showing_lock_animation)
    touchSwitchLockAnimation();

  updateRelays();
  if (strcmp(condition, "nor") == 0) {
    resetData();

    if (WiFi.status() == WL_CONNECTED) {
      update_firmware();
      MQTT_LOOP();
      MQTT_Message_Publisher();
    } else {
      notConnectedToWifiAnimation();
      if (strcmp(lock, "1") == 0)
        strcpy(lock, "0");

      // WiFi auto-reconnect and sleep mode already configured in setup()
    }

    currentState1 = digitalRead(SENSOR_PIN1);
    currentState2 = digitalRead(SENSOR_PIN2);
    currentState3 = digitalRead(SENSOR_PIN3);

    // Touch input 1 with debouncing
    if (lastState1 == HIGH && currentState1 == LOW) {
      if (current_millis - lastTouchTime1 > debounceTime) {
        lastTouchTime1 = current_millis;
        toggleRelayAndLED(&ledstate1, &new_relay1_state);
      }
    }

    // Touch input 2 with debouncing
    if (lastState2 == HIGH && currentState2 == LOW) {
      if (current_millis - lastTouchTime2 > debounceTime) {
        lastTouchTime2 = current_millis;
        toggleRelayAndLED(&ledstate2, &new_relay2_state);
      }
    }

    // Touch input 3 with debouncing
    if (lastState3 == HIGH && currentState3 == LOW) {
      if (current_millis - lastTouchTime3 > debounceTime) {
        lastTouchTime3 = current_millis;
        toggleRelayAndLED(&ledstate3, &new_relay3_state);
      }
    }

    lastState1 = currentState1;
    lastState2 = currentState2;
    lastState3 = currentState3;

  } else if (strcmp(condition, "setup") == 0) {
    rainbow();
    if (WiFi.status() == WL_CONNECTED && run_signup &&
        (millis() - lastTime) > SIGNUP_RETRY_DELAY) {
      signup_key();
      lastTime = millis();
    }
    if (ConnectToWifi) {
      WiFi.begin(winame, wipass);
      wifi_connection_start = millis();
      esp_yield();
      ConnectToWifi = false;
      if (signup_status == 201 || signup_status == 400 || signup_status == 403)
        run_signup = false;
      else {
        run_signup = true;
      }
    }
    // Check for WiFi connection timeout
    if (wifi_connection_start > 0 && WiFi.status() != WL_CONNECTED &&
        (millis() - wifi_connection_start) > WIFI_CONNECTION_TIMEOUT) {
      // Connection timeout - reset and allow retry
      WiFi.disconnect();
      wifi_connection_start = 0;
      run_signup = false;
    } else if (wifi_connection_start > 0 && WiFi.status() == WL_CONNECTED) {
      // Successfully connected - reset timer
      wifi_connection_start = 0;
    }
    // Only scan when explicitly requested via API
    if (wifi_scan_requested && WiFi.status() != WL_CONNECTED) {
      WiFi.scanNetworksAsync(wifiScan);
    }
    if (save_reset)
      save_reset_EEROM();
  } else {
    // Test mode - handle WiFi connection non-blocking
    if (WiFi.status() == WL_CONNECTED) {
      // Connected - show red LEDs
      strip.setPixelColor(0, strip.Color(255, 0, 0));
      strip.setPixelColor(1, strip.Color(255, 0, 0));
      strip.setPixelColor(2, strip.Color(255, 0, 0));
      strip.show();
    } else if (test_mode_wifi_start > 0 &&
               (millis() - test_mode_wifi_start) > TEST_MODE_WIFI_TIMEOUT) {
      // Timeout reached - retry connection
      WiFi.begin(wifi_ssid_test_mode, wifi_password_test_mode);
      test_mode_wifi_start = millis();
    }

    testHandlerFunction();
    reset_data_test_mode();
  }
}
