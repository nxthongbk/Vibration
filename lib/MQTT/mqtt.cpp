#if MQTT == 1

#include "mqtt.h"
#include "config.h"
#include <ArduinoJson.h>

MQTTClient::~MQTTClient() {}

MQTTClient::MQTTClient() : client(espClient) {}

void MQTTClient::setup()
{
    IPAddress Server;
    if (Server.fromString(SvConfig.broker))
    {
        client.setServer(Server, MQTT_PORT);
    }
    else
    {
        client.setServer(SvConfig.broker, MQTT_PORT);
    }

    client.setKeepAlive(30);
    connect();
}

void MQTTClient::publishRawData(DataInfor *info)
{
    DEBUG_SERIAL("Max alloc heap = %u", ESP.getMaxAllocHeap());
    // Allocate the JSON buffer
    JsonDocument jsonBuffer;

    // Create arrays for each key
    JsonArray fft_x = jsonBuffer["FFT_x"].to<JsonArray>();
    JsonArray fft_y = jsonBuffer["FFT_y"].to<JsonArray>();
    JsonArray fft_z = jsonBuffer["FFT_z"].to<JsonArray>();

    // Add values to each array
    for (uint16_t i = 0; i < NUM_SAMPLE; i++)
    {
        fft_x.add(round_to_n_decimal(info->Ax_raw[i], 3)); // roundf(info->Ax_raw[i] * 1000) / 1000)
        fft_y.add(round_to_n_decimal(info->Ay_raw[i], 3)); // roundf(info->Ay_raw[i] * 1000) / 1000)
        fft_z.add(round_to_n_decimal(info->Az_raw[i], 3)); // roundf(info->Az_raw[i] * 1000) / 1000)
    }

    jsonBuffer["temperature"]       = round_to_n_decimal(info->temp, 2); // roundf(info->temp * 100) / 100
    jsonBuffer["humidity"]          = round_to_n_decimal(info->hum, 2);  // roundf(info->hum * 100) / 100

    jsonBuffer["velocity_x"]        = round_to_n_decimal(info->Vx_rms, 3); // roundf(info->Vx * 1000) / 1000
    jsonBuffer["velocity_y"]        = round_to_n_decimal(info->Vy_rms, 3); // roundf(info->Vy * 1000) / 1000
    jsonBuffer["velocity_z"]        = round_to_n_decimal(info->Vz_rms, 3); // roundf(info->Vz * 1000) / 1000

    jsonBuffer["acceleration_x"]    = round_to_n_decimal(info->Ax_rms, 3); // roundf(info->Ax * 1000) / 1000
    jsonBuffer["acceleration_y"]    = round_to_n_decimal(info->Ay_rms, 3); // roundf(info->Ay * 1000) / 1000
    jsonBuffer["acceleration_z"]    = round_to_n_decimal(info->Az_rms, 3); // roundf(info->Az * 1000) / 1000

    jsonBuffer["x_freq"]            = round_to_n_decimal(info->xFreq, 1); // roundf(info->xFreq * 10) / 10
    jsonBuffer["y_freq"]            = round_to_n_decimal(info->yFreq, 1); // roundf(info->yFreq * 10) / 10
    jsonBuffer["z_freq"]            = round_to_n_decimal(info->zFreq, 1); // roundf(info->zFreq * 10) / 10

    jsonBuffer["battery"]           = (float)(info->vbat / 1000.0f);
    jsonBuffer["percent"]           = round_to_n_decimal(info->bat_percent, 1);

    jsonBuffer.shrinkToFit();
    size_t data_size = measureJson(jsonBuffer);
    data_size += 128;

    char *payload = (char *)calloc(data_size, sizeof(char));
    if (!payload)
    {
        DEBUG_SERIAL("Failed to allocate memory for payload!");
        return;
    }

    size_t len = serializeJson(jsonBuffer, payload, data_size * sizeof(char));
    if (len == 0)
    {
        DEBUG_SERIAL("Failed to serialize JSON!");
        free(payload);
        return;
    }

    jsonBuffer.clear();

    uint16_t bf_size = strlen(payload) + 128;
    client.setBufferSize(bf_size);
    if (!client.connected())
    {
        reconnect();
    }

    // Publish message
    char topic[64];
    snprintf(topic, sizeof(topic), "incoming/data/%s/values", SvConfig.deviceID);
    if (client.publish(topic, payload, true))
    {
        DEBUG_SERIAL("Raw data published successfully!");
    }
    else
    {
        DEBUG_SERIAL("Failed to publish raw data!");
    }
    free(payload);
    client.setBufferSize(min_bf_size);
}

void MQTTClient::reconnect()
{
    while (!client.connected())
    {
        DEBUG_SERIAL("Connecting to MQTT...");

        bool connected = false;

        if (SvConfig.authen)
        {
            connected = client.connect(SvConfig.deviceID, SvConfig.user, SvConfig.passw);
        }
        else
        {
            connected = client.connect(SvConfig.deviceID);
        }

        if (connected)
        {
            DEBUG_SERIAL("===> connected");
        }
        else
        {
            DEBUG_SERIAL("===> failed, ret=%d try again in 5 seconds", client.state());
            my_delay_ms(5000);
        }
    }
}


void MQTTClient::connect()
{
    if (!client.connected())
    {
        reconnect();
    }

    client.loop();
}

float MQTTClient::round_to_n_decimal(float value, int n)
{
    float factor = pow(10.0f, n);
    return roundf(value * factor) / factor;
}

class MQTTClient SvMQTT;

#endif //MQTT