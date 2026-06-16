#include "comm.h"
#include <M5Stack.h>

Comm::Comm(const char *ssid, const char *pass, const char *mqttServer, uint16_t port, const char *clientId)
    : _ssid(ssid), _pass(pass), _mqttServer(mqttServer), _port(port), _clientId(clientId), _mqttClient(_wifiClient) {}

void Comm::begin()
{
    // Connect to WiFi
    WiFi.begin(_ssid, _pass);
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        M5.Lcd.print(".");
    }
    M5.Lcd.println();
    M5.Lcd.print("WiFi IP: ");
    M5.Lcd.println(WiFi.localIP());

    // Setup MQTT server and port
    _mqttClient.setServer(_mqttServer, _port);
}

// Function to be called in the main loop()
// Keeps MQTT connection alive
void Comm::loop()
{
    if (!_mqttClient.connected())
    {
        reconnect();
    }
    _mqttClient.loop();
}

bool Comm::connected()
{
    return _mqttClient.connected();
}

// Publish a message to a specific MQTT topic
bool Comm::publish(const char *topic, const char *payload)
{
    if (_mqttClient.connected())
        return _mqttClient.publish(topic, payload);
    return false;
}

// Subscribe to a specific MQTT topic
bool Comm::subscribe(const char *topic)
{
    if (_mqttClient.connected())
        return _mqttClient.subscribe(topic);
    return false;
}

void Comm::setCallback(MQTT_CALLBACK_SIGNATURE)
{
    _mqttClient.setCallback(callback);
}

void Comm::reconnect()
{
    while (!_mqttClient.connected())
    {
        M5.Lcd.print("Attempting MQTT connection...");
        // Attempt to connect
        if (_mqttClient.connect(_clientId))
        {
            M5.Lcd.println("connected");
        }
        else
        {
            M5.Lcd.print("failed, rc=");
            M5.Lcd.print(_mqttClient.state());
            M5.Lcd.println(" try again in 5 seconds");
            // Wait 5 seconds before retrying
            delay(5000);
        }
    }
}