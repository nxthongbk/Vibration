#ifndef _CONFIG_H_
#define _CONFIG_H_

#include <Arduino.h>
#include <stdint.h>

class Config
{
public:
    Config();
    ~Config();

    uint16_t intervalSend;

#if LORA_MODE == 1
    // lora
    char nwJoinMode[5];
    char devAddr[9];
    char appSKey[33];
    char nwkSKey[33];
    char appKey[33];
    char devEui[17];
    char loraClass[2];
    bool abpMode;
    bool nwJoinModeFlag;
    uint8_t band;
    uint8_t dataRate;
    uint8_t adaptiveRate;

#elif WIFI_MODE == 1
    // wifi
    String ssid = String();
    String password = String();

    // mqtt
    char deviceID[21] = {0};
    char clientID[51] = {0};
    char broker[65] = {0};
    char user[21] = {0};
    char passw[21] = {0};
    bool authen;
#endif

    // sensor
    int16_t accelX;
    int16_t accelY;
    int16_t accelZ;

    void storeAcceleration();
    void getAcceleration();

#if LORA_MODE == 1
    void configuration();
    void getLoraConfiguration();
#elif WIFI_MODE == 1
    bool getParameters();
    void putParamaters();
    void putWiFiCredentials();
#endif

private:

    void write_accel();
    void read_accel();

#if LORA_MODE == 1
    void write_lora_config();
    void read_lora_config();
    void show_all_config();
#endif
};

extern class Config SvConfig;

#endif /* _CONFIG_H_ */
