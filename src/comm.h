#pragma once
#include <HTTPClient.h>
#include <Wifi.h>
#include <PubSubClient.h>
#include <M5Stack.h>

class Comm
{
public:
    Comm(const char *ssid, const char *pass, const char *mqttServer, uint16_t port, const char *clientId);

    void begin();
    void loop();
    bool connected();
    bool publish(const char *topic, const char *payload);
    bool subscribe(const char *topic);
    void setCallback(MQTT_CALLBACK_SIGNATURE);

private:
    const char *_ssid;
    const char *_pass;
    const char *_mqttServer;
    uint16_t _port;
    const char *_clientId;

    WiFiClient _wifiClient;
    PubSubClient _mqttClient;

    void reconnect();
};
