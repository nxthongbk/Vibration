#ifndef _MQTT_H_
#define _MQTT_H_

#if MQTT == 1

#include "board.h"
#include "sensor_comms.h"
#include <WiFiClient.h>
#include <PubSubClient.h>

#define MQTT_PORT   1883
#define MQTT_TOPIC  "v1/devices/%s/telemetry"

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