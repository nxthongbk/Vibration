#ifndef _CONFIG_H_
#define _CONFIG_H_

#include <Arduino.h>
#include <stdint.h>

#include "esp_system.h"
#include "nvs_flash.h"
#include "nvs.h"

class Config
{
public:
    Config(uint32_t baseAddress = 0);
    ~Config();

    uint16_t intervalSend;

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

    // mqtt
    char deviceID[21] = {0};
    char broker[21] = {0};
    char user[21] = {0};
    char passw[21] = {0};
    bool authen;

    // sensor
    int16_t accelX;
    int16_t accelY;
    int16_t accelZ;

    void begin();
    void configuration();
    void storeAcceleration();
    void loadFlash();

private:
    uint32_t base_addr;
    nvs_handle_t nvs_handler;
    esp_err_t inter_err;
    bool nvs_ready;

    void _nvs_init();
    void _nvs_open();
    void _nvs_close();

    void _nvs_write_accel();
    void _nvs_read_accel();

    void _nvs_write_lora_config();
    void _nvs_read_lora_config();

    void show_all_config();
};

extern class Config SvConfig;

#endif /* _CONFIG_H_ */
