#include <Arduino.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Arduino_JSON.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include <WiFiClient.h>
#include <WebSocketsClient.h>
#include <MQTTPubSubClient.h>
#define FASTLED_ALLOW_INTERRUPTS 0
#include <FastLED.h>
#define LED_COUNT 3
String k_type = "s3";
unsigned long lastTime = 0;
unsigned long lastTimePost = 0;
unsigned long timerDelaypost = 2000;
unsigned long reset_pressedTime = 0;
unsigned long reset_releasedTime = 0;
unsigned long reset_last_time = 0;
unsigned long timea = 0;
unsigned long last_triggered_relay = 0;
unsigned long relay_trigger_delay = 500;
unsigned long reconnect_websocket = 0;
unsigned long reconnect_mqtt = 0;
const char *PARAM_MESSAGE = "message";
const int LONG_PRESS_TIME = 10000;
const int reset_time = 180000;
bool save_reset = false;
bool run_mqtt_connection = false;
bool connecting = false;
bool MQTT_Connected = false;
bool is_checking_internet_connection = false;
bool is_checked_internet_connection = false;
bool is_internet_available = false;
bool subscribed = false;
bool ConnectToWifi = false;
bool update_os = false;
bool run_signup = false;
bool send_ver = false;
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
String signup_response;
String firmware = "1.0.0";
String wifi_mac = WiFi.macAddress();
String snumber = WiFi.macAddress() + ESP.getChipId() + ESP.getFlashChipId();
String user = "";
String client_id = String(ESP.getChipId());
String topic = "";
String pass = "";
String serverName = "https://api.oxxa.ir/devapi/";
String color1 = "153,255,255,255,153,255";
String color2 = "153,255,255,255,153,255";
String color3 = "153,255,255,255,153,255";
String lock = "0";
String mqtt_request = "";
String brightness = "50";
String brightness_level = "100";
String wifilist = "";
String condition;
String winame;
String code;
String wipass;
String ap_ssid = "OxxaProduct";
String ap_password = "123456789";
String wifi_ssid_test_mode = "Lacasa";
String wifi_password_test_mode = "388677600";
String update_url = "";
String k1_led_test_mode_color = "red";
String k2_led_test_mode_color = "red";
String k3_led_test_mode_color = "red";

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
MQTTPubSubClient mqtt;
CRGB leds[LED_COUNT];
CRGBPalette16 currentPalette;
WiFiClientSecure client;
void update_relays()
{
    if (new_relay1_state != -1 || new_relay2_state != -1 || new_relay3_state != -1)
    {

        if (millis() - last_triggered_relay > relay_trigger_delay)
        {
            if (k_type == "s3")
            {

                if (new_relay1_state != -1 && (new_relay1_state == 0 || new_relay1_state == 1))
                {
                    digitalWrite(relay1, new_relay1_state);
                    new_relay1_state = -1;
                    last_triggered_relay = millis();

                    return;
                }
                else if (new_relay2_state != -1 && (new_relay2_state == 0 || new_relay2_state == 1))
                {
                    digitalWrite(relay2, new_relay2_state);
                    new_relay2_state = -1;
                    last_triggered_relay = millis();

                    return;
                }
                else if (new_relay3_state != -1 && (new_relay3_state == 0 || new_relay3_state == 1))
                {
                    digitalWrite(relay3, new_relay3_state);
                    new_relay3_state = -1;
                    last_triggered_relay = millis();

                    return;
                }
            }
            else if (k_type == "s2")
            {
                new_relay2_state != -1;
                if (new_relay1_state != -1 && new_relay1_state == 0 || new_relay1_state == 1)
                {
                    digitalWrite(relay1, new_relay1_state);
                    new_relay1_state = -1;
                    last_triggered_relay = millis();

                    return;
                }
                else if (new_relay3_state != -1 && new_relay3_state == 0 || new_relay3_state == 1)
                {
                    digitalWrite(relay3, new_relay3_state);
                    new_relay3_state = -1;
                    last_triggered_relay = millis();

                    return;
                }
            }
            else if (k_type == "s1")
            {
                new_relay1_state != -1;
                new_relay3_state != -1;

                if (new_relay2_state != -1 && new_relay2_state == 0 || new_relay2_state == 1)
                {
                    digitalWrite(relay2, new_relay2_state);
                    new_relay2_state = -1;
                    last_triggered_relay = millis();

                    return;
                }
            }
        }
    }
}
void test_handler_function()
{
    currentState1 = digitalRead(SENSOR_PIN1);
    currentState2 = digitalRead(SENSOR_PIN2);
    currentState3 = digitalRead(SENSOR_PIN3);
    if (k_type == "s3")
    {

        if ((currentState1 == LOW && lastState1 == HIGH))
        {
            new_relay1_state = random(0, 2);

            update_relays();

            if (k1_led_test_mode_color == "red")
            {

                k1_led_test_mode_color = "blue";
                leds[0] = CRGB::Blue;
                FastLED.show();
            }
            else if (k1_led_test_mode_color == "blue")
            {
                k1_led_test_mode_color = "green";
                leds[0] = CRGB::Green;
                FastLED.show();
            }
            else if (k1_led_test_mode_color == "green")
            {
                k1_led_test_mode_color = "red";
                leds[0] = CRGB::Red;
                FastLED.show();
            }
        }
        if ((currentState2 == LOW && lastState2 == HIGH))
        {

            new_relay2_state = random(0, 2);
            update_relays();
            if (k2_led_test_mode_color == "red")
            {

                k2_led_test_mode_color = "blue";
                leds[1] = CRGB::Blue;
                FastLED.show();
            }
            else if (k2_led_test_mode_color == "blue")
            {
                k2_led_test_mode_color = "green";
                leds[1] = CRGB::Green;
                FastLED.show();
            }
            else if (k2_led_test_mode_color == "green")
            {
                k2_led_test_mode_color = "red";
                leds[1] = CRGB::Red;
                FastLED.show();
            }
        }
        if ((currentState3 == LOW && lastState3 == HIGH))
        {

            new_relay3_state = random(0, 2);
            update_relays();

            if (k3_led_test_mode_color == "red")
            {

                k3_led_test_mode_color = "blue";
                leds[2] = CRGB::Blue;
                FastLED.show();
            }
            else if (k3_led_test_mode_color == "blue")
            {
                k3_led_test_mode_color = "green";
                leds[2] = CRGB::Green;
                FastLED.show();
            }
            else if (k3_led_test_mode_color == "green")
            {
                k3_led_test_mode_color = "red";
                leds[2] = CRGB::Red;
                FastLED.show();
            }
        }
    }
    else if (k_type == "s2")
    {

        if ((currentState1 == LOW && lastState1 == HIGH))
        {
            new_relay1_state = random(0, 2);

            update_relays();

            if (k1_led_test_mode_color == "red")
            {

                k1_led_test_mode_color = "blue";
                leds[0] = CRGB::Blue;
                FastLED.show();
            }
            else if (k1_led_test_mode_color == "blue")
            {
                k1_led_test_mode_color = "green";
                leds[0] = CRGB::Green;
                FastLED.show();
            }
            else if (k1_led_test_mode_color == "green")
            {
                k1_led_test_mode_color = "red";
                leds[0] = CRGB::Red;
                FastLED.show();
            }
        }

        if ((currentState3 == LOW && lastState3 == HIGH))
        {

            new_relay3_state = random(0, 2);
            update_relays();

            if (k3_led_test_mode_color == "red")
            {

                k3_led_test_mode_color = "blue";
                leds[2] = CRGB::Blue;
                FastLED.show();
            }
            else if (k3_led_test_mode_color == "blue")
            {
                k3_led_test_mode_color = "green";
                leds[2] = CRGB::Green;
                FastLED.show();
            }
            else if (k3_led_test_mode_color == "green")
            {
                k3_led_test_mode_color = "red";
                leds[2] = CRGB::Red;
                FastLED.show();
            }
        }
    }
    else if (k_type == "s1")
    {

        if ((currentState2 == LOW && lastState2 == HIGH))
        {

            new_relay2_state = random(0, 2);
            update_relays();
            if (k2_led_test_mode_color == "red")
            {

                k2_led_test_mode_color = "blue";
                leds[1] = CRGB::Blue;
                FastLED.show();
            }
            else if (k2_led_test_mode_color == "blue")
            {
                k2_led_test_mode_color = "green";
                leds[1] = CRGB::Green;
                FastLED.show();
            }
            else if (k2_led_test_mode_color == "green")
            {
                k2_led_test_mode_color = "red";
                leds[1] = CRGB::Red;
                FastLED.show();
            }
        }
        }
    lastState1 = currentState1;
    lastState2 = currentState2;
    lastState3 = currentState3;
}
int readStringFromEEPROM(int addrOffset, String *strToRead)
{
    int newStrLen = EEPROM.read(addrOffset);
    char data[newStrLen + 1];
    for (int i = 0; i < newStrLen; i++)
    {
        data[i] = EEPROM.read(addrOffset + 1 + i);
    }
    data[newStrLen] = '\0'; //
    *strToRead = String(data);
    return addrOffset + 1 + newStrLen;
}

int writeStringToEEPROM(int addrOffset, const String &strToWrite)
{
    byte len = strToWrite.length();
    EEPROM.write(addrOffset, len);
    for (int i = 0; i < len; i++)
    {
        EEPROM.write(addrOffset + 1 + i, strToWrite[i]);
    }
    EEPROM.commit();
    return addrOffset + 1 + len;
}

void colorWipe(String color, String led_num, String k)
{
    // leds[0] = CRGB::Red;
    // leds[0].addToRGB(20);
    String R = "";
    String G = "";
    String B = "";
    String R_off = "";
    String G_off = "";
    String B_off = "";
    String Turn = "R";
    for (unsigned int i = 0; i < color.length(); i++)
    {
        if (color[i] != ',')
        {
            if (Turn == "R")
            {
                R += color[i];
            }
            else if (Turn == "G")
            {
                G += color[i];
            }
            else if (Turn == "B")
            {
                B += color[i];
            }
            else if (Turn == "R_off")
            {
                R_off += color[i];
            }
            else if (Turn == "G_off")
            {
                G_off += color[i];
            }
            else
            {
                B_off += color[i];
            }
        }
        else
        {
            if (Turn == "R")
            {
                Turn = "G";
            }
            else if (Turn == "G")
            {
                Turn = "B";
            }
            else if (Turn == "B")
            {
                Turn = "R_off";
            }
            else if (Turn == "R_off")
            {
                Turn = "G_off";
            }
            else
            {
                Turn = "B_off";
            }
        }
    }

    if (R != "" && G != "" && B != "" && R_off != "" && G_off != "" && B_off != "")
    {
        if (k == "1")
        {
            // strip.setPixelColor(led_num.toInt(), strip.Color(R.toInt(), G.toInt(), B.toInt()));
            leds[led_num.toInt()].setRGB(R.toInt(), G.toInt(), B.toInt());
            FastLED.show();
            // yield();
        }
        else
        {
            // strip.setPixelColor(led_num.toInt(), strip.Color(R_off.toInt(), G_off.toInt(), B_off.toInt()));
            leds[led_num.toInt()].setRGB(R_off.toInt(), G_off.toInt(), B_off.toInt());
            FastLED.show();
            // yield();
        }
    }
}
void update_leds()
{
    switch (LED_COUNT)
    {

    case 1:
        colorWipe(color2, "1", String(ledstate2));
        break;

    case 2:
        colorWipe(color1, "0", String(ledstate1));
        colorWipe(color3, "2", String(ledstate3));

        break;

    case 3:
        colorWipe(color1, "0", String(ledstate1));
        colorWipe(color2, "1", String(ledstate2));
        colorWipe(color3, "2", String(ledstate3));
        break;
    }
}
CRGB Scroll(int pos)
{
    CRGB color(0, 0, 0);
    if (pos < 85)
    {
        color.g = 0;
        color.r = ((float)pos / 85.0f) * 255.0f;
        color.b = 255 - color.r;
    }
    else if (pos < 170)
    {
        color.g = ((float)(pos - 85) / 85.0f) * 255.0f;
        color.r = 255 - color.g;
        color.b = 0;
    }
    else if (pos < 256)
    {
        color.b = ((float)(pos - 170) / 85.0f) * 255.0f;
        color.g = 255 - color.b;
        color.r = 1;
    }
    return color;
}
void FillLEDsFromPaletteColors(uint8_t colorIndex)
{
    uint8_t brightness = 255;

    for (int i = 0; i < LED_COUNT; ++i)
    {
        // leds[i] = ColorFromPalette(RainbowColors_p, colorIndex, brightness, LINEARBLEND);
        leds[i] = ColorFromPalette(RainbowStripeColors_p, colorIndex, brightness, LINEARBLEND);
        colorIndex += 3;
    }
    FastLED.show();
}

void WifiScan(int n)
{
    String ssid;
    int32_t rssi;
    uint8_t encryptionType;
    String bssid;
    int32_t w_channel;
    bool hidden;
    String list = "";
    // int n = WiFi.scanComplete();

    // if (n >= 0)
    // {
    for (int8_t i = 0; i < n; i++)
    {
        ssid = WiFi.SSID(i);
        encryptionType = WiFi.encryptionType(i);
        rssi = WiFi.RSSI(i);
        hidden = WiFi.isHidden(i);
        w_channel = WiFi.channel(i);
        bssid = WiFi.BSSIDstr(i);
        if (i != 0)
        {
            list += ",";
        }

        list += "{\"ssid\":\"" + ssid + "\",\"encryptionType\":\"" + encryptionType + "\",\"rssi\":\"" + rssi + "\",\"hidden\":\"" + hidden + "\",\"w_channel\":\"" + w_channel + "\",\"bssid\":\"" + bssid + "\"}";

        // yield();
    }
    list = "[" + list + "]";
    wifilist = list;
}

void stript_brightness(int num)
{
    // for (int i = 0; i < 512; i++)
    // {
    //     EEPROM.write(i, 0);
    // }
    // EEPROM.commit();
    brightness = num;
    for (int i = 0; i < LED_COUNT; i++)
    {
        // leds[i].maximizeBrightness(num);
        FastLED.setBrightness(num);
        FastLED.show();
        update_leds();
    }
}
void updating_firmware_led(String state)
{
    //    strip.clear();
    if (state == "update")
    {
        for (int i = 0; i < LED_COUNT; i++)
        {
            if (i == CurrentRGB)
                leds[i].setRGB(66, 255, 160);
            // strip.setPixelColor(i, strip.Color(66, 255, 160));
            else
                leds[i].setRGB(0, 0, 0);
            // strip.setPixelColor(i, strip.Color(0, 0, 0));
        }
        if (CurrentRGB == LED_COUNT)
            CurrentRGB = 0;
        else
            CurrentRGB++;
        // strip.show();
        FastLED.show();
    }
    else if (state == "error")
    {

        CurrentRGB = 0;

        for (int i = 0; i < LED_COUNT; i++)
            leds[i].setRGB(255, 255, 0);

        FastLED.show();
        delay(2000);
    }

    else if (state == "done")
    {
        CurrentRGB = 0;

        for (int i = 0; i < LED_COUNT; i++)
            // strip.setPixelColor(i, strip.Color(204, 0, 204));
            leds[i].setRGB(204, 0, 204);
        // strip.show();
        FastLED.show();
        delay(2000);

        //    exit
    }
}
void ap_mode_data_reciver(bool resetwifi)
{
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(ap_ssid, ap_password);
    if (resetwifi == false)

        server.onRequestBody([](AsyncWebServerRequest *request, uint8_t *message, size_t len, size_t index, size_t total)
                             {
          if (request->url() == "/getwifiscan/")
                                 {
                                     if (WiFi.status() == WL_CONNECTED)
                                         WiFi.disconnect();
                                     if (wifilist == "-1")
                                         request->send(503, "application/json", "{\"data\":\"error happened while searching wifi\"}");

                                     else if (wifilist == "0")
                                         request->send(404, "application/json", "{\"data\":\"can not connect to wifi\"}");

                                     else
                                     {

                                         request->send(200, "application/json", wifilist);
                                     }
                                 }
                                 if (request->url() == "/wificonnection/")
                                 {

                                     if (WiFi.status() != WL_CONNECTED)
                                     
                                         request->send(400, "application/json", "{\"data\":\"can not connect to wifi\"}");
                                     

                                     else
                                     {
                                         request->send(200, "application/json", "{\"k\":\"" + String(signup_status) + "\"}");

                                         if (signup_status == 201)
                                         
                                             save_reset = true;
                                         
                                     }
                                 }
                                 if (request->url() == "/getdata/")
                                 {
                                     if (!index)
                                     {
                                         String data;
                                         for (size_t i = 0; i < len; i++)
                                         {
                                             data += (char)message[i];
                                         }
                                         JSONVar myObject = JSON.parse(data);
                                         winame = JSON.stringify(myObject["a"]);
                                         winame.replace("\"", "");
                                         wipass = JSON.stringify(myObject["b"]);
                                         wipass.replace("\"", "");
                                         code = JSON.stringify(myObject["k"]);
                                         code.replace("\"", "");
                                         if (winame != "null" && wipass != "null" && code != "null")
                                         {
                                             ConnectToWifi = true;
                                             request->send(200, "application/json", "{\"data\":\"" + k_type + "\"}");
                                         }

                                         else
                                         {
                                             request->send(400, "application/json", "{\"data\":\"wrong data\"}");
                                         }
                                     }
                                 } });

    else
    {
        server.onRequestBody([](AsyncWebServerRequest *request, uint8_t *message, size_t len, size_t index, size_t total)
                             {

      if (request->url() == "/getwifiscan/") {
        if (wifilist == "-1")
          request->send(503, "application/json", "{\"data\":\"error happened while searching wifi\"}");

        else if (wifilist == "0")
          request->send(404, "application/json", "{\"data\":\"can not connect to wifi\"}");

        else
          request->send(200, "application/json", wifilist);
      }
      if (request->url() == "/getdata/") {

        if (!index) {

          String data;
          for (size_t i = 0; i < len; i++) {
            data += (char)message[i];
          }

          JSONVar myObject = JSON.parse(data);
          winame = JSON.stringify(myObject["a"]);
          winame.replace("\"", "");
          wipass = JSON.stringify(myObject["b"]);
          wipass.replace("\"", "");


          if (winame != "null" && wipass != "null") {
            //            run_signup = false;

            ConnectToWifi = true;
            request->send(200, "application/json", "{\"data\":\"" + k_type + "\"}");

          }
          else {

            request->send(400, "application/json", "{\"data\":\"wrong data\"}");

          }

        }
      }

      if (request->url() == "/wificonnection/") {
        if (WiFi.status() != WL_CONNECTED) {
          request->send(400, "application/json",  "{\"data\":\"can not connect to wifi\"}");

        }
        else {
          request->send(200, "application/json",  "{\"data\":\"ok\"}");
          save_reset = true;
        }
      } });
    }
    server.begin();
}
void reset_data()
{

    reset_currentState = digitalRead(reset_pin);

    if ((millis() + reset_last_time) / 2 < reset_time)
    {

        if (reset_lastState == HIGH && reset_currentState == LOW)
        {
            Serial.println("pressed");

            reset_pressedTime = millis();
        }
        if (reset_currentState == LOW)
        {
            long pressDuration = millis() - reset_pressedTime;

            if (pressDuration > LONG_PRESS_TIME)
            {

                reset_pressedTime = millis();
                Serial.println(pressDuration);

                for (int i = 0; i < 512; i++)
                {
                    EEPROM.write(i, 0);
                }
                EEPROM.commit();
                brightness = brightness_level;
                int str1AddrOffset = writeStringToEEPROM(eepromOffset, "");
                int str2AddrOffset = writeStringToEEPROM(str1AddrOffset, pass);
                int str3AddrOffset = writeStringToEEPROM(str2AddrOffset, topic);
                int str4AddrOffset = writeStringToEEPROM(str3AddrOffset, winame);
                writeStringToEEPROM(str4AddrOffset, wipass);
                FastLED.clear();
                FastLED.show();
                ESP.restart();
            }
        }

        // }

        reset_last_time = millis();
        reset_lastState = reset_currentState;
    }
}

void MQTT_Message_Handler(String payload)
{
    JSONVar myObject = JSON.parse(payload);
    String req = JSON.stringify(myObject["req"]);
    String updatefirmware = JSON.stringify(myObject[snumber.substring(0, 5)]);
    String k1 = JSON.stringify(myObject["k1"]);
    String k2 = JSON.stringify(myObject["k2"]);
    String k3 = JSON.stringify(myObject["k3"]);
    String k1_color = JSON.stringify(myObject["k1_color"]);
    String k2_color = JSON.stringify(myObject["k2_color"]);
    String k3_color = JSON.stringify(myObject["k3_color"]);
    String brightness1 = JSON.stringify(myObject["brightness"]);
    String child_lock = JSON.stringify(myObject["child_lock"]);
    req.replace("\"", "");
    k1.replace("\"", "");
    k2.replace("\"", "");
    k3.replace("\"", "");
    k1_color.replace("\"", "");
    k2_color.replace("\"", "");
    k3_color.replace("\"", "");
    brightness1.replace("\"", "");
    child_lock.replace("\"", "");

    if (updatefirmware != "null")
    {
        updatefirmware.replace("\"", "");

        update_url = updatefirmware;
        update_os = true;
    }
    if (req != "null")
        if (req == "ver")
            send_ver = true;

    if (child_lock != "null")
        lock = child_lock;

    if (k1_color != "null" && color1 != k1_color)
    {
        color1 = k1_color;
        update_leds();
    }
    if (k2_color != "null" && color2 != k2_color)
    {
        color2 = k2_color;
        update_leds();
    }
    if (k3_color != "null" && color3 != k3_color)
    {
        color3 = k3_color;
        update_leds();
    }

    if ((k1 == "0" && ledstate1 == HIGH) || (k1 == "1" && ledstate1 == LOW))
    {
        ledstate1 = k1.toInt();
        new_relay1_state = ledstate1;
        update_leds();
    }
    if ((k2 == "0" && ledstate2 == HIGH) || (k2 == "1" && ledstate2 == LOW))
    {
        ledstate2 = k2.toInt();
        new_relay2_state = ledstate2;
        update_leds();
    }
    if ((k3 == "0" && ledstate3 == HIGH) || (k3 == "1" && ledstate3 == LOW))
    {
        ledstate3 = k3.toInt();
        new_relay3_state = ledstate3;
        update_leds();
    }
    if (brightness1 != "null" && brightness != brightness1)
    {
        brightness = brightness1;
        stript_brightness(brightness.toInt());
    }
}
void MQTT_Message_Publisher()
{

    if (post == HIGH && websocketclient.isConnected() && !is_checking_internet_connection && is_internet_available)
    {
        if (mqtt.isConnected())
            mqtt.publish(topic, "{\"k1\":\"" + String(ledstate1) + "\",\"k2\":\"" + String(ledstate2) + "\",\"k3\":\"" + String(ledstate3) + "\"}");
        post = LOW;
    }
    else
    {
        lastTimePost = millis();
    }
}
void MQTT_Subscriber()
{
    // bool subscribe(const String& topic, const uint8_t qos, const topic_callback_t& cb) {
    if (websocketclient.isConnected() && !is_checking_internet_connection && is_internet_available)
    {

        if (mqtt.isConnected())
        {

            mqtt.subscribe(topic, [](const String &payload, const size_t size)
                           { MQTT_Message_Handler(payload); });
            subscribed = true;
        }
    }
}
void Check_Internet()
{
    if (!is_checked_internet_connection)
    {
        is_checking_internet_connection = true;

        https.begin(client, "https://emox.oxxa.ir/");
        int http_code = https.GET();
        Serial.println(http_code);
        https.end();
        client.stopAll();
        websocketclient.beginSSL("emox.oxxa.ir", 443, "/mqtt", NULL, "mqtt"); // "mqtt" is required

        if (http_code == 404)
        {

            is_internet_available = true;
            is_checked_internet_connection = true;
            mqtt.setOptions(10, true, 3000);
            mqtt.begin(websocketclient);
        }

        is_checking_internet_connection = false;
    }
}
void MQTT_Initialize()
{
    if (WiFi.status() == WL_CONNECTED)
    {

        // if (http_code == 404 && client.status() == CLOSED)
        // {
        //     websocketclient.setReconnectInterval(2000);
        // WebSocketsClient websocketclient;
        // MQTTPubSubClient mqtt;
        websocketclient.beginSSL("emox.oxxa.ir", 443, "/mqtt", NULL, "mqtt"); // "mqtt" is required
                                                                              //     websocketclient.setExtraHeaders("");
        //     // mqtt.setOptions(keep_alive_sec, clean_season, time_out_mili_sec);
        mqtt.setOptions(10, true, 3000);
        mqtt.begin(websocketclient);
    }
}
void MQTT_LOOP()
{

    if (!websocketclient.isConnected())
    {
        if (!is_checking_internet_connection)
        {
            if (is_internet_available)
            {
                websocketclient.loop();
                delay(10);
                subscribed = false;
            }

            if (!is_checked_internet_connection)
            {
                is_internet_available = false;
            }
            if (WiFi.status() == WL_CONNECTED && !is_internet_available && (millis() - reconnect_websocket) > 10000)
            {
                reconnect_websocket = millis();
                Check_Internet();
            }
        }
    }
    else
    {
        is_checked_internet_connection = false;
        // should be called

        //   // initialize mqtt websocketclient
        //   mqtt.begin(websocketclient);
        //   mqtt.connect(client_id, user, pass);
        // }
        if (!mqtt.isConnected())
        {
            // mqtt.connect(client_id, user, pass);

            if ((millis() - reconnect_mqtt) > 10000)
            {
                Serial.println("reconnecting mqtt...");
                MQTT_Connected = false;

                // mqtt.setTimeout(500);
                mqtt.connect(client_id, user, pass);
                subscribed = false;
                reconnect_mqtt = millis();
            }
        }
        else
        {
            mqtt.update();
            MQTT_Connected = true;
            if (send_ver)
            {
                mqtt.publish(topic, "{\"version\":\"" + firmware + "\"}");
                send_ver = false;
            }
            //    // sub agin
            //    connecting = false;
            if (!subscribed)
                MQTT_Subscriber();
            //    // publish message
            //    // static uint32_t prev_ms = millis();
            //    // if (millis() > prev_ms + 1000)
            //    // {
            //    //   prev_ms = millis();
            //    //   //        mqtt.publish("/hello", "world");
            //    //   Serial.println(client.isConnected());
            //    // }
            //
        }
    }
}

void update_started()
{
    CurrentRGB = 0;
    Serial.println("CALLBACK:  HTTP update process started");
}
void update_finished()
{
    Serial.println("CALLBACK:  HTTP update process finished");
    update_os = false;
    updating_firmware_led("done");
}
void update_progress(int cur, int total)
{
    int precent = int((cur * 100) / total);
    Serial.printf("CALLBACK:  HTTP update process at %d \n", precent);
    updating_firmware_led("update");
}
void update_error(int err)
{
    ESPhttpUpdate.getLastErrorString().c_str();
    Serial.printf("CALLBACK:  HTTP update fatal error code %d\n", err);
    updating_firmware_led("error");
    update_os = false;
}
void update_firmware()
{
    if (update_os)
    {
        mqtt.disconnect();
        websocketclient.disconnect();
        while (websocketclient.isConnected() || mqtt.isConnected())
        {
            Serial.print("Oo");
        }
        // https.begin(client, serverName + "signup/");

        WiFiClientSecure update_client;
        update_client.setInsecure();
        ESPhttpUpdate.onStart(update_started);
        ESPhttpUpdate.onEnd(update_finished);
        ESPhttpUpdate.onProgress(update_progress);
        ESPhttpUpdate.onError(update_error);
        ESPhttpUpdate.rebootOnUpdate(true);

        // t_httpUpdate_return ret = ESPhttpUpdate.update(update_client, serverName + "/" + update_url + "/");
        ESPhttpUpdate.update(update_client, serverName + "update/" + update_url + "/");
        Serial.println(serverName + "/update/" + update_url + "/");
    }
}
void reset_data_test_mode()
{

    reset_currentState = digitalRead(reset_pin);

    if (reset_lastState == HIGH && reset_currentState == LOW)
    {
        Serial.println("pressed");

        reset_pressedTime = millis();
    }
    if (reset_currentState == LOW)
    {
        long pressDuration = millis() - reset_pressedTime;

        if (pressDuration > LONG_PRESS_TIME)
        {

            reset_pressedTime = millis();
            Serial.println(pressDuration);

            for (int i = 0; i < 512; i++)
            {
                EEPROM.write(i, 0);
            }
            EEPROM.commit();
            brightness = brightness_level;
            int str1AddrOffset = writeStringToEEPROM(eepromOffset, "setup");
            int str2AddrOffset = writeStringToEEPROM(str1AddrOffset, "pass");
            int str3AddrOffset = writeStringToEEPROM(str2AddrOffset, "topic");
            int str4AddrOffset = writeStringToEEPROM(str3AddrOffset, "winame");
            writeStringToEEPROM(str4AddrOffset, "wipass");
            FastLED.clear();
            FastLED.show();
            ESP.restart();
        }
    }
    reset_lastState = reset_currentState;
}
void save_reset_EEROM()
{

    for (int i = 0; i < 512; i++)
    {
        EEPROM.write(i, 0);
    }
    EEPROM.commit();
    brightness = brightness_level;
    int str1AddrOffset = writeStringToEEPROM(eepromOffset, "nor");
    int str2AddrOffset = writeStringToEEPROM(str1AddrOffset, pass);
    int str3AddrOffset = writeStringToEEPROM(str2AddrOffset, topic);
    // int str4AddrOffset = writeStringToEEPROM(str3AddrOffset, brightness);
    int str4AddrOffset = writeStringToEEPROM(str3AddrOffset, winame);
    writeStringToEEPROM(str4AddrOffset, wipass);
    ESP.restart();
}
void getter()

{

    int newStr1AddrOffset = readStringFromEEPROM(eepromOffset, &condition);
    int newStr2AddrOffset = readStringFromEEPROM(newStr1AddrOffset, &pass);
    int newStr3AddrOffset = readStringFromEEPROM(newStr2AddrOffset, &topic);
    // int newStr4AddrOffset = readStringFromEEPROM(newStr3AddrOffset, &brightness);
    int newStr4AddrOffset = readStringFromEEPROM(newStr3AddrOffset, &winame);
    readStringFromEEPROM(newStr4AddrOffset, &wipass);
    // Serial.println(condition);
    // Serial.println(pass);
    // Serial.println(topic);
    // Serial.println(brightness);
    // Serial.println(wipass);

    if (condition == "nor")
    {
        WiFi.mode(WIFI_STA);
        WiFi.begin(winame, wipass);
        // while (WiFi.status() != WL_CONNECTED)
        // {
        //     delay(500);
        // }
        brightness_level = brightness;
        FastLED.setBrightness(brightness_level.toInt());
        FastLED.show();
        // strip.begin();
        // strip.setBrightness(brightness_level.toInt());
        // strip.show();
        //    colorWipe("0,0,0,0,0,0", "0", "0");
        update_leds();

        // colorWipe("153,255,255,255,153,255", "0", "0");
        // colorWipe("153,255,255,255,153,255", "1", "0");
        // colorWipe("153,255,255,255,153,255", "2", "0");
        MQTT_Initialize();
    }
    else if (condition == "reset")
    {
        // strip.begin();
        // strip.setBrightness(80);
        // strip.show();
        FastLED.setBrightness(100);
        FastLED.show();
        ap_mode_data_reciver(true);
    }
    else if (condition == "setup")
    {
        // strip.begin();
        // strip.setBrightness(80);
        // strip.show();
        FastLED.setBrightness(100);
        FastLED.show();
        ap_mode_data_reciver(false);
    }
    // entering test mode
    else
    {

        FastLED.setBrightness(100);
        FastLED.show();

        // change leds color before connecting to wifi
        leds[0] = CRGB::Pink;
        leds[1] = CRGB::Pink;
        leds[2] = CRGB::Pink;
        FastLED.show();

        WiFi.mode(WIFI_STA);
        WiFi.begin(wifi_ssid_test_mode, wifi_password_test_mode);
        while (WiFi.status() != WL_CONNECTED)
        {
            delay(100);
        }

        // change leds color after connecting to wifi
        delay(30);
        leds[0] = CRGB::Red;
        leds[1] = CRGB::Red;
        leds[2] = CRGB::Red;
        FastLED.show();
    }
}

void signup_key()
{
    client.setInsecure();
    https.begin(client, serverName + "signup/");
    https.addHeader("Content-Type", "application/json");

    int httpResponseCode;
    wifi_mac.replace(":", "");
    httpResponseCode = https.POST("{\"chip_id\":\"" + String(ESP.getChipId()) + "\" ,\"flash_id\":\"" + String(ESP.getFlashChipId()) + "\",\"k_type\":\"" + k_type + "\",\"mac\":\"" + wifi_mac + "\" ,\"code\":\"" + code + "\"}");
    if (httpResponseCode == 201)
    {
        const String &payload = https.getString();
        JSONVar myObject = JSON.parse(payload);

        topic = JSON.stringify(myObject["t"]);
        topic.replace("\"", "");
        pass = JSON.stringify(myObject["p"]);
        pass.replace("\"", "");
        run_signup = false;
    }
    signup_response = https.getString();

    signup_status = httpResponseCode;
    https.end();
}

void setup()
{
    pinMode(relay1, OUTPUT);
    pinMode(relay2, OUTPUT);
    pinMode(relay3, OUTPUT);
    digitalWrite(relay1, LOW);
    digitalWrite(relay2, LOW);
    digitalWrite(relay3, LOW);

    wifi_mac.replace(":", "");
    user = wifi_mac.substring(0, 5) + ESP.getFlashChipId();
    FastLED.addLeds<WS2812B, 15, GRB>(leds, LED_COUNT);
    // FastLED.setMaxRefreshRate(10);
    user.replace(":", "");
    snumber.replace(":", "");
    WiFi.softAPConfig(local_IP, gateway, subnet);
    pinMode(SENSOR_PIN1, INPUT);
    pinMode(SENSOR_PIN2, INPUT);
    pinMode(SENSOR_PIN3, INPUT);

    EEPROM.begin(512);
    if (k_type == "s3")
        reset_pin = SENSOR_PIN2;
    else if (k_type == "s2")
        reset_pin = SENSOR_PIN1;
    else if (k_type == "s1")
        reset_pin = SENSOR_PIN2;

    Serial.begin(115200);
    // Serial.setDebugOutput(true);
    client.setInsecure();
    // client.setNoDelay(true);

    // client.setInsecure();

    getter();
}
void loop()
{
    current_millis = millis();
    update_relays();

    // reset_data();

    // if (WiFi.status() == WL_CONNECTED)
    // {
    //     if (run_mqtt_connection)
    //         MQTT_Initialize();
    //     MQTT_LOOP();
    // }

    if (condition == "nor")
    {
        reset_data();
        if (WiFi.status() == WL_CONNECTED)
        {
            update_firmware();
            MQTT_LOOP();
            MQTT_Message_Publisher();
        }

        if (lock == "0")
        {

            currentState1 = digitalRead(SENSOR_PIN1);
            currentState2 = digitalRead(SENSOR_PIN2);
            currentState3 = digitalRead(SENSOR_PIN3);
            if (lastState1 == HIGH && currentState1 == LOW)
            {
                if (ledstate1 == LOW)
                {
                    new_relay1_state = HIGH;
                    ledstate1 = HIGH;
                    update_leds();
                }
                else
                {

                    new_relay1_state = LOW;
                    ledstate1 = LOW;
                    update_leds();
                }
                post = HIGH;
                lastTimePost = millis();
            }
            if (lastState2 == HIGH && currentState2 == LOW)
            {
                if (ledstate2 == LOW)
                {
                    new_relay2_state = HIGH;
                    ledstate2 = HIGH;
                    update_leds();
                }
                else
                {
                    new_relay2_state = LOW;
                    ledstate2 = LOW;
                    update_leds();
                }
                post = HIGH;
                lastTimePost = millis();
            }
            if (lastState3 == HIGH && currentState3 == LOW)
            {
                if (ledstate3 == LOW)
                {
                    new_relay3_state = HIGH;
                    ledstate3 = HIGH;
                    update_leds();
                }
                else
                {
                    new_relay3_state = LOW;
                    ledstate3 = LOW;
                    update_leds();
                }
                post = HIGH;
                lastTimePost = millis();
            }
            lastState1 = currentState1;
            lastState2 = currentState2;
            lastState3 = currentState3;
        }

        // if ((current_millis - timea) > 2000 && client.status() == CLOSED)
        // {
        //     // https.begin(client, "https://emox.oxxa.ir/");
        //     // int http_code = https.GET();
        //     // https.end();

        //     // Serial.println(http_code);

        //     Serial.println("WIFI CONNECTED: " + String(WiFi.isConnected()));
        //     Serial.println("WEBSOCKET CONNECTED: " + String(websocketclient.isConnected()));
        //     Serial.println("MQTT CONNECTED: " + String(mqtt.isConnected()));
        //     timea = millis();
        // }
    }
    else if (condition == "reset" || condition == "setup")
    {
        // static uint8_t startIndex = 0;
        if (current_millis - pixelPrevious > pixelInterval)
        {
            // startIndex. = startIndex + 1; /* motion speed */

            // FillLEDsFromPaletteColors(startIndex);
            for (int j = 0; j < 256; j++)
            {
                for (int i = 0; i < LED_COUNT; i++)
                {
                    leds[i] = Scroll((i * 256 / LED_COUNT + j) % 256);
                }

                FastLED.show();
                // FastLED.delay(10);
                yield();
                // esp_yield();
            }
            pixelPrevious = millis();
        }

        if (WiFi.status() == WL_CONNECTED && run_signup && (millis() - lastTime) > 5000)
        {
            signup_key();
            lastTime = millis();
        }

        if (ConnectToWifi)
        {

            // WiFi.disconnect();
            WiFi.begin(winame, wipass);
            esp_yield();
            ConnectToWifi = false;
            if (signup_status == 201 || signup_status == 400 || signup_status == 403)
                run_signup = false;
            else
            {

                run_signup = true;
            }
        }

        if ((current_millis - lastTime) > 10000 && WiFi.status() != WL_CONNECTED)
        {
            lastTime = millis();
            // for (int i = 0; i < LED_COUNT; i++)
            //     leds[i]=CRGB::Black;
            // FastLED.show();
            WiFi.scanNetworksAsync(WifiScan);
        }

        if (save_reset)
            save_reset_EEROM();
    }
    else
    {

        test_handler_function();
        reset_data_test_mode();
    }
}
