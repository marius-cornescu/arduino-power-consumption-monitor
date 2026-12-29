/*
  PIN CONNECTIONS
  -------------------------------
  -------------------------------
  -------------------------------
  -------------------------------
  Variables and constants in RAM (global, static), used 30004 / 80192 bytes (37%)
  Instruction RAM (IRAM_ATTR, ICACHE_RAM_ATTR), used 61115 / 65536 bytes (93%)
  Code in flash (default, ICACHE_FLASH_ATTR), used 253464 / 1048576 bytes (24%)
  -------------------------------
*/
//= DEFINES ========================================================================================
//
#define MQTT_BASE_TOPIC "home/pcm/unit-A"
#define PUBLISH_PORT_TOPIC MQTT_BASE_TOPIC "/port/"
#define PUBLISH_STATUS_TOPIC MQTT_BASE_TOPIC "/status"
#define SUBSCRIBE_TOPIC MQTT_BASE_TOPIC "/command/+"

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//#define DEBUG
//#define DEBUG_V
//#define DEBUG_MQTT
#define UseCOMMPro

//= INCLUDES =======================================================================================
#include "Common.h"
#include "CommCommon.h"
#include "Secrets.h"
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>

//= CONSTANTS ======================================================================================
const byte LED_INDICATOR_PIN = LED_BUILTIN;  // onboard LED
const byte LED_ON_LEVEL = LOW;
const byte LED_OFF_LEVEL = HIGH;
//------------------------------------------------

//= VARIABLES ======================================================================================
WiFiClient espClient;

static unsigned int voltage[ANALOG_PIN_COUNT];

unsigned int voltage_supply;

//##################################################################################################
//==================================================================================================
//**************************************************************************************************
void setup() {
#ifdef DEBUG
  // Open serial communications and wait for port to open:
  Serial.begin(115200);
  while (!Serial) { ; }
#endif
  debugPrintln(F("START-UP >>>>>>>>>>>>>>>"));
  //..............................
  // initialize digital pin LED_INDICATOR_PIN as an output.
  pinMode(LED_INDICATOR_PIN, OUTPUT);
  digitalWrite(LED_INDICATOR_PIN, LED_OFF_LEVEL);
  //..............................
  //
  wifi_Setup();
  //
  mqtt_Setup();
  //
  comm_Setup();
  //..............................
  debugPrintln(F("START-UP <<<<<<<<<<<<<<<"));
}
//**************************************************************************************************
//OOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOO
void loop() {
  wifi_MaintainConnection();
  mqtt_MaintainConnection();
  //
  if (comm_ActIfReceivedMessage() && mqtt_ShouldPublish()) {
    publishVoltageDataToMqtt();
    publishStatusDataToMqtt();
  }
  //
  delay(100 * TIME_TICK);
}
//OOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOO
//==================================================================================================
void publishVoltageDataToMqtt() {
  _printVoltageData();

  digitalWrite(LED_INDICATOR_PIN, LED_ON_LEVEL);
  //
  for (byte pinId = 0; pinId < ANALOG_PIN_COUNT; pinId++) {
    char port_topic[] = PUBLISH_PORT_TOPIC;
    port_topic[21] = pinId + byte('0');
    port_topic[22] = '\0';
#ifdef DEBUG_MQTT
    Serial.print(port_topic);
    Serial.print(" => ");
    Serial.println(voltage[pinId]);
#endif
    mqtt_PublishInt(port_topic, voltage[pinId]);
  }
  //
  char statusReport[4];
  utoa((unsigned)voltage_supply, statusReport, 10);
  mqtt_PublishString(PUBLISH_STATUS_TOPIC, statusReport);
  //
  digitalWrite(LED_INDICATOR_PIN, LED_OFF_LEVEL);
}
//==================================================================================================
void publishStatusDataToMqtt() {
  digitalWrite(LED_INDICATOR_PIN, LED_ON_LEVEL);
  //
  // could print sw version; params like PUBLISH_COLLDOWN_TIME
  //
  char statusReport[4];
  utoa((unsigned)voltage_supply, statusReport, 10);
  mqtt_PublishString(PUBLISH_STATUS_TOPIC, statusReport);
  //
  digitalWrite(LED_INDICATOR_PIN, LED_OFF_LEVEL);
}
//==================================================================================================
//==================================================================================================
void _printVoltageData() {
#ifdef DEBUG_V
  Serial.println("");
  Serial.println("---------------------------------------");
  for (byte pinId = 0; pinId < ANALOG_PIN_COUNT; pinId++) {
    Serial.print("Pin [A");
    Serial.print(pinId);
    Serial.print("] = ");
    Serial.print(voltage[pinId]);
    Serial.print(" mV | ");
  }
  Serial.print("Vcc = ");
  Serial.print(voltage_supply);
  Serial.print(" mV");
  Serial.println();
  Serial.println("---------------------------------------");
#endif
}
//==================================================================================================