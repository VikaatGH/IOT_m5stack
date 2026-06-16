#include <M5Stack.h>
#include "sensors.h"
#include "comm.h"

// Pin definitions for buttons
#define BUTTON_RED_PIN 26
#define BUTTON_BLUE_PIN 36

// Button objects
UnitButton RedB(BUTTON_RED_PIN);
UnitButton BlueB(BUTTON_BLUE_PIN);

// I2C address for the keyboard
#define CARDKB_ADDR 0x5F
// Keyboard object
CardKB keyboard(CARDKB_ADDR);

#define BUFFER_SIZE 10

#define DATATOPIC_SIZE 50
char dataTopic[DATATOPIC_SIZE];
const char *controlTopic = "gateway/control";

// Flags for input mode
bool alpha = 0;
bool digit = 0;

// Buffer for storing typed keys
char keyBuf[BUFFER_SIZE + 1];
uint8_t keyIndex = 0;

// WiFi credentials
const char *wifiSSID = "O2-Internet-024";
const char *wifiPass = "JLBARBEU8P";

// MQTT server settings
const char *mqttServer = "10.0.0.10";
uint16_t mqttServerPort = 1883;

// Create Comm object for WiFi MQTT communication
Comm sensornode(wifiSSID, wifiPass, mqttServer, mqttServerPort, "sensorClient");

long lastMQTTMsg = 0;


void mqttcallback(char *topic, byte *message, unsigned int length)
{
  M5.Lcd.print("Message arrived on topic: ");
  M5.Lcd.print(topic);
  M5.Lcd.print(". Message: ");
  String messageStr = "";

  for (int i = 0; i < length; i++)
  {
    messageStr += (char)message[i];
  }
  M5.Lcd.println(messageStr);

  if (messageStr == "alpha")
  {
    alpha = 1;
    digit = 0;
    keyIndex = 0;
  }
  else if (messageStr == "digit")
  {
    digit = 1;
    alpha = 0;
    keyIndex = 0;
  }
  else if (messageStr == "both")
  {
    digit = 0;
    alpha = 0;
    keyIndex = 0;
  }
  else
  {
    messageStr.toCharArray(dataTopic, DATATOPIC_SIZE);
    M5.Lcd.print("New data topic: ");
    M5.Lcd.println(dataTopic);
  }
}

void setup()
{
  M5.begin();
  Wire.begin();
  RedB.setup();
  BlueB.setup();

  sensornode.begin();
  sensornode.setCallback(mqttcallback);

  strncpy(dataTopic, "sensor/data1", DATATOPIC_SIZE);
  dataTopic[DATATOPIC_SIZE - 1] = '\0';
}

void loop()
{
  M5.update();

  sensornode.loop();
  static bool subscribed = false;
  if (sensornode.connected() && !subscribed)
  {
    if (sensornode.subscribe(controlTopic))
    {
      M5.Lcd.printf("Subscribed %s\n", controlTopic);
      subscribed = true;
    }
    else
      M5.Lcd.println("Failed to subscribe gateway/control");
  }

  if (RedB.wasPressed())
  {
    if (sensornode.publish(dataTopic, "Red pressed"))
      M5.Lcd.println("Red pressed");
  }

  if (BlueB.wasPressed())
  {
    if (sensornode.publish(dataTopic, "Blue pressed"))
      M5.Lcd.println("Blue pressed");
  }

  char c = keyboard.readKey();
  if (c != 0)
  {
    if (!alpha && !digit)
      keyBuf[keyIndex++] = c;
    else if (alpha)
    {
      if (isAlpha(c))
        keyBuf[keyIndex++] = c;
    }
    else if (digit)
    {
      if (isDigit(c))
        keyBuf[keyIndex++] = c;
    }
    if (keyIndex == BUFFER_SIZE)
    {
      keyBuf[keyIndex] = '\0';
      if (sensornode.publish(dataTopic, keyBuf))
        M5.Lcd.printf("Published %s\n", keyBuf);
      keyIndex = 0;
    }
  }
}
