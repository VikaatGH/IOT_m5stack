#include <M5Stack.h>
#include "comm.h"
#include <InfluxDbClient.h>
#include <InfluxDbCloud.h>

// InfluxDB Cloud settings
#define INFLUXDB_URL "https://eu-central-1-1.aws.cloud2.influxdata.com"
#define INFLUXDB_ORG "ctu"
#define INFLUXDB_TOKEN "bHikT_ZOvxZVMRi9KVBFFH7Njt7dYgcIBHF4-2k1008C1cnUzPI-ZISlWfdcQUxM9hjci1fLkDbveSH2HWxUOA=="
#define INFLUXDB_BUCKET "m5stack_sensors"
#define TZ_INFO "CET-1CEST,M3.5.0,M10.5.0/3"

// InfluxDB points for two sensors
Point sensorAPoint("sensorA");
Point sensorBPoint("sensorB");

// InfluxDB client instance with preconfigured InfluxCloud certificate
InfluxDBClient client(INFLUXDB_URL, INFLUXDB_ORG, INFLUXDB_BUCKET, INFLUXDB_TOKEN, InfluxDbCloud2CACert);

// MQTT topics array for sensor data
const char *dataTopics[] = {"sensor/data1", "sensor/data2", "sensor/data3"};
const int numTopics = sizeof(dataTopics) / sizeof(dataTopics[0]);
int currentTopicIndex = 0;

const char *controlTopic = "gateway/control";

// States of FSM, each state tells sensornode which input to except
enum class State
{
    BOTH,   // Accept both alpha and digit
    DIGIT,  // Only digits
    ALPHA   // Only alphabetic
};

State state = State::BOTH;

// WiFi credentials
const char *wifiSSID = "O2-Internet-024";
const char *wifiPass = "JLBARBEU8P";

// MQTT server configuration
const char *mqttServer = "10.0.0.10";
uint16_t mqttServerPort = 1883;

// Comm instance for WiFi MQTT communication
Comm gatewaynode(wifiSSID, wifiPass, mqttServer, mqttServerPort, "gatewayClient");

void mqttcallback(char *topic, byte *message, unsigned int length)
{
    bool red = 0;
    bool blue = 0;
    M5.Lcd.print("Message arrived on topic: ");
    M5.Lcd.print(topic);
    M5.Lcd.print(". Message: ");
    String messageStr = "";

    for (int i = 0; i < length; i++)
    {
        messageStr += (char)message[i];
    }
    M5.Lcd.println(messageStr);

    if (messageStr == "Red pressed")
    {
        if (state == State::BOTH)
        {
            gatewaynode.publish(controlTopic, "digit");
            state = State::DIGIT;
            red = 1;
        }
        if (state == State::ALPHA)
        {
            gatewaynode.publish(controlTopic, "both");
            state = State::BOTH;
        }
    }
    else if (messageStr == "Blue pressed")
    {
        blue = 1;
        if (state == State::BOTH)
        {
            gatewaynode.publish(controlTopic, "alpha");
            state = State::ALPHA;
        }
        if (state == State::DIGIT)
        {
            gatewaynode.publish(controlTopic, "both");
            state = State::BOTH;
        }
    }

    // If Red or Blue pressed, write sensorA point to InfluxDB
    if (red || blue)
    {
        sensorAPoint.clearFields();
        sensorAPoint.clearTags();
        sensorAPoint.addTag("device", "sensorA");
        if (red)
            sensorAPoint.addTag("button", "red");
        else
            sensorAPoint.addTag("button", "blue");
        sensorAPoint.addField("pressed", 1);

        if (!client.writePoint(sensorAPoint))
        {
            M5.Lcd.println("Failed to write sensorA point");
            M5.Lcd.println(client.getLastErrorMessage());
        }
        return;
    }
    else
    {
        sensorBPoint.clearFields();
        sensorBPoint.clearTags();
        sensorBPoint.addTag("device", "sensorB");
        sensorBPoint.addField("buffer", messageStr); // celý buffer jako text
        if (!client.writePoint(sensorBPoint))
        {
            M5.Lcd.println("Failed to write sensorB point");
            M5.Lcd.println(client.getLastErrorMessage());
        }
    }
}

void setup()
{
    M5.begin();
    gatewaynode.begin();

    if (client.validateConnection())
    {
        M5.Lcd.print("Connected to InfluxDB: ");
        M5.Lcd.println(client.getServerUrl());
    }
    else
    {
        M5.Lcd.print("InfluxDB connection failed: ");
        M5.Lcd.println(client.getLastErrorMessage());
    }

    gatewaynode.setCallback(mqttcallback);
}

// Check M5Stack buttons for changing active data topic
void checkButtons()
{
    if (M5.BtnC.wasPressed())
    {
        // Next topic
        currentTopicIndex = (currentTopicIndex + 1) % numTopics;
        gatewaynode.publish(controlTopic, dataTopics[currentTopicIndex]);
        M5.Lcd.print("Switched to topic: ");
        M5.Lcd.println(dataTopics[currentTopicIndex]);
    }

    if (M5.BtnA.wasPressed())
    {
        // Previous topic
        currentTopicIndex--;
        if (currentTopicIndex < 0)
            currentTopicIndex = numTopics - 1;

        gatewaynode.publish(controlTopic, dataTopics[currentTopicIndex]);
        M5.Lcd.print("Switched to topic: ");
        M5.Lcd.println(dataTopics[currentTopicIndex]);
    }
}

void loop()
{
    M5.update();

    gatewaynode.loop();
    static bool subscribed = false;
    if (gatewaynode.connected() && !subscribed)
    {
        if (gatewaynode.subscribe(dataTopics[currentTopicIndex]))
        {
            M5.Lcd.printf("Subscribed %s\n", dataTopics[currentTopicIndex]);
            subscribed = true;
        }
        else
            M5.Lcd.printf("Failed to subscribe %s\n", dataTopics[currentTopicIndex]);
    }

    checkButtons();
    delay(5);
}