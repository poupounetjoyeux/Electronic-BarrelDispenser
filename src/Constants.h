#ifndef HEADER_CONSTANTS
#define HEADER_CONSTANTS

#define MQTT_PORT 1883

#define WIFI_SSID "Mariage"
#define WIFI_PASS "MorganeQuentin73"

#define DEVICE_NAME "Barrel2"
#define INIT_TOPIC DEVICE_NAME"/init"
#define NFC_SCANNED_TOPIC DEVICE_NAME"/nfc_scanned"
#define ERROR_TOPIC DEVICE_NAME"/error"

#define INIT_PAYLOAD "{\"DeviceType\":\"Barrel\"}"

#define INEBIATOR_DELAY 10000

// NFC pins
#define PN532_SCK  D2
#define PN532_MOSI D4
#define PN532_SS   D6
#define PN532_MISO D5

// Pump pin
#define PUMP_PIN D1

// LED pin
#define LED_PIN D7

#endif