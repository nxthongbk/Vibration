#ifndef _NETWORK_H
#define _NETWORK_H

#if WIFI_MODE == 1

#include "board.h"
#include <WiFiManager.h>

void saveParamCallback();
void char_to_u16(const char* str, uint16_t* result, uint16_t default_value=INTERVAL_DEFAULT);

class Network
{
public:
    Network();
    ~Network();

    void checkWifiConnection();
    void configuration();
    static void startAPCallback(WiFiManager *wm);

    WiFiManagerParameter *custom_device_id = nullptr;
    WiFiManagerParameter *custom_client_id = nullptr;
    WiFiManagerParameter *custom_broker = nullptr;
    WiFiManagerParameter *custom_user = nullptr;
    WiFiManagerParameter *custom_pw = nullptr;
    WiFiManagerParameter *custom_interval = nullptr;
    WiFiManagerParameter *custom_authen = nullptr;

    char buffer[6];

private:
    WiFiManager wm;
};

extern class Network SvNetwork;

#endif // WIFI_MODE

#endif // _NETWORK_H