#ifndef _MQTT_H_
#define _MQTT_H_

#if MQTT == 1

#include "board.h"
#include "sensor_comms.h"
#include <WiFiClient.h>
#include <PubSubClient.h>

#define MQTT_PORT   1883

// const IPAddress Server(11, 11, 7, 171);
// const IPAddress Server(20, 247, 220, 82);

// #define TOPIC       "v1/devices/31bdb5d0-fe7f-44a5-b985-e97341de02d8/telemetry"

class MQTTClient
{
public:
    MQTTClient();
    ~MQTTClient();

    WiFiClient espClient;
    PubSubClient client;

    void setup();
    void publishRawData(DataInfor *info);
    void connect();
    void reconnect();

private:
    const uint16_t max_bf_size = 40000;
    const uint16_t min_bf_size = 256;

    float round_to_n_decimal(float value, int n);
};

extern class MQTTClient SvMQTT;

#endif //MQTT

#endif //_MQTT_H_