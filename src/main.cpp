#include "Arduino.h"
#include <PubSubClient.h>
#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_PN532.h>
#include <Adafruit_NeoPixel.h>
#include "Constants.h"

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
JsonDocument jsonPayload;
Adafruit_PN532 nfcReader(PN532_SCK, PN532_MISO, PN532_MOSI, PN532_SS);
Adafruit_NeoPixel led(1, LED_PIN, NEO_GRB);

uint8_t uid[] = { 0, 0, 0, 0, 0, 0, 0 };
uint8_t uidLength;
bool canScan = true;
bool errored = false;
uint32_t startedMillis;

void connectWifi() {
  delay(10);
  Serial.printf("Connecting to %s\n", WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nWiFi connected with IP address: ");
  Serial.println(WiFi.localIP());
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);
}

void connectMqtt() {
  while (!mqttClient.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (mqttClient.connect(DEVICE_NAME)) {
      Serial.println("MQTT connected");
      mqttClient.subscribe(ERROR_TOPIC);
      Serial.printf("Topic %s subscribed\n", ERROR_TOPIC);
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" try again in 3 seconds");   // Wait 5 seconds before retrying
      delay(3000);
    }
  }
}

void callback(char* topicP, byte* payload, unsigned int length) {
  String topic(topicP);
  if(topic == ERROR_TOPIC) {
    Serial.printf("Received an error event");
    deserializeJson(jsonPayload, payload);
    String error = jsonPayload["Error"].as<String>();
    if(error == "Reset")
    {
        led.clear();
        led.show();
        errored = false;
    }
    else if(error == "Warning")
    {
        led.setPixelColor(0, Adafruit_NeoPixel::Color(255, 128, 0));
        led.show();
        errored = false;
    }
    else if(error == "Error")
    {
        led.setPixelColor(0, Adafruit_NeoPixel::Color(255, 0, 0));
        led.show();
        errored = true;
    }
    else 
    {
      Serial.print("Received an unknown error ");
      Serial.println(error);
    }
  } else {
    Serial.print("Received an unknown topic ");
    Serial.println(topic);
  }
}

void initLed() {
  led.begin();
  led.setPixelColor(0, Adafruit_NeoPixel::Color(0, 0, 255));
  led.show();
  delay(3000);
  led.clear();
  led.show();
}

void startInebriator() {
  startedMillis = millis();
  canScan = false;
  digitalWrite(PUMP_PIN, HIGH);
}

void stopInebriatorIfNeeded() {
  if(millis() - startedMillis < INEBIATOR_DELAY)
  {
    return;
  }
  digitalWrite(PUMP_PIN, LOW);
  canScan = true;
}

void setupNfcReader() {
  Serial.println("Setupping NFC");
  nfcReader.begin();

  uint32_t versiondata = nfcReader.getFirmwareVersion();
  if (! versiondata) {
    Serial.print("Didn't find PN53x board");
    while (1); // halt
  }

  // Got ok data, print it out!
  Serial.print("Found chip PN5"); Serial.println((versiondata>>24) & 0xFF, HEX);
  Serial.print("Firmware ver. "); Serial.print((versiondata>>16) & 0xFF, DEC);
  Serial.print('.'); Serial.println((versiondata>>8) & 0xFF, DEC);
}

void setup()
{
    Serial.begin(115200);
    while (!Serial){
        delay(1);
    }
    Serial.println();

    Serial.println("Setupping pump");
    pinMode(PUMP_PIN, OUTPUT);
    digitalWrite(PUMP_PIN, LOW);
    Serial.println("Pump setupped");

    setupNfcReader();
    connectWifi();

    mqttClient.setServer(WiFi.gatewayIP(), MQTT_PORT);
    mqttClient.setCallback(callback);
    connectMqtt();

    Serial.println("Setupping LED");
    initLed();
    Serial.println("LED setuped");

    mqttClient.publish(INIT_TOPIC, INIT_PAYLOAD);
    Serial.println("Device setupped");
}

void loop()
{
    if(!mqttClient.connected())
    {
        connectMqtt();
    }
    mqttClient.loop();
    if(!errored && canScan && nfcReader.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 100)) {
      char payload[35];
      sprintf(payload, "{\"NfcUid\":\"%02x%02x%02x%02x%02x%02x%02x\"}", uid[0], uid[1], uid[2], uid[3], uid[4], uid[5], uid[6]);
      mqttClient.publish(NFC_SCANNED_TOPIC, payload);
      Serial.println("Nfc scanned and message published");
      startInebriator();
    } else {
      stopInebriatorIfNeeded();
    }
}