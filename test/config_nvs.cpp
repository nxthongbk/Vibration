#include "config_nvs.h"
#include "board.h"
#include "rak.h"

Config::Config(uint32_t baseAddress) { base_addr = baseAddress; } // Not use for now
Config::~Config() {}

void Config::begin()
{
    _nvs_init();
}

void Config::configuration()
{
    led_indicator(true);
    _nvs_open();
    _nvs_write_lora_config();
    _nvs_close();
    led_indicator(true);

    // End of Serial port connection session
    my_delay_ms(1000);
    Serial.println(F("DONE"));
}

void Config::storeAcceleration()
{
    _nvs_open();
    _nvs_write_accel();
    _nvs_close();
}

void Config::loadFlash()
{
    _nvs_open();
    _nvs_read_accel();
#if LORA_MODE == 1
    _nvs_read_lora_config();
#endif
    _nvs_close();
}

void Config::_nvs_init()
{
    // Initialize NVS
    inter_err = nvs_flash_init();
    if (inter_err == ESP_ERR_NVS_NO_FREE_PAGES ||
        inter_err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        // NVS partition was truncated and needs to be erased
        // Retry nvs_flash_init
        ESP_ERROR_CHECK(nvs_flash_erase());
        inter_err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(inter_err);
    nvs_ready = false;
}

void Config::_nvs_open()
{
    if (nvs_ready)
    {
        _nvs_close();
    }

    DEBUG_SERIAL("Opening Non-Volatile Storage (NVS) handle... ");
    inter_err = nvs_open("storage", NVS_READWRITE, &nvs_handler);
    if (inter_err != ESP_OK)
    {
        DEBUG_SERIAL("Error (%s) opening NVS handle!", esp_err_to_name(inter_err));
        nvs_ready = false;
    }
    else
    {
        DEBUG_SERIAL("Done");
        nvs_ready = true;
    }
}

void Config::_nvs_close()
{
    if (nvs_ready)
    {
        nvs_close(nvs_handler);
        nvs_ready = false;
    }
}

void Config::_nvs_write_accel()
{
    DEBUG_SERIAL("Writting acceleration X...");
    inter_err = nvs_set_i16(nvs_handler, "accelX", accelX);
    DEBUG_SERIAL((inter_err != ESP_OK) ? "Failed!" : "Done");

    DEBUG_SERIAL("Writting acceleration Y...");
    inter_err = nvs_set_i16(nvs_handler, "accelY", accelY);
    DEBUG_SERIAL((inter_err != ESP_OK) ? "Failed!" : "Done");

    DEBUG_SERIAL("Writting acceleration Z...");
    inter_err = nvs_set_i16(nvs_handler, "accelZ", accelZ);
    DEBUG_SERIAL((inter_err != ESP_OK) ? "Failed!" : "Done");

    DEBUG_SERIAL("Committing updates in NVS ... ");
    inter_err = nvs_commit(nvs_handler);
    DEBUG_SERIAL((inter_err != ESP_OK) ? "Failed!" : "Done");
}

void Config::_nvs_read_accel()
{
    DEBUG_SERIAL("Reading accel X from NVS ... ");
    inter_err = nvs_get_i16(nvs_handler, "accelX", &accelX);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("acceleration X: %d mg", accelX);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        accelX = 0;
    }

    DEBUG_SERIAL("Reading accel Y from NVS ... ");
    inter_err = nvs_get_i16(nvs_handler, "accelY", &accelY);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("acceleration Y: %d mg", accelY);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        accelY = 0;
    }

    DEBUG_SERIAL("Reading accel Z from NVS ... ");
    inter_err = nvs_get_i16(nvs_handler, "accelZ", &accelZ);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("acceleration Z: %d mg", accelZ);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        accelZ = 0;
    }
}

void Config::_nvs_write_lora_config()
{
    std::string cmd;
    std::string rcvStr;
    char received;
    nwJoinModeFlag = false;

    unsigned long configStartTime = millis();

    while (millis() - configStartTime < CONFIG_TIME)
    {
        if (!Serial.available()) continue;

        received = Serial.read();

        if (received == '\n')
        {
            size_t colonPos = cmd.find(':');
            if (colonPos != std::string::npos)
            {
                std::string key = cmd.substr(0, colonPos);
                rcvStr = cmd.substr(colonPos + 1);

                if (key == "NWJOINMODE")
                {
                    nwJoinModeFlag = true;
                    std::copy(rcvStr.begin(), rcvStr.end(), nwJoinMode);
                    inter_err = nvs_set_str(nvs_handler, "nwJoinMode", nwJoinMode);
                }
                else if (key == "CLASS")
                {
                    std::copy(rcvStr.begin(), rcvStr.end(), loraClass);
                    inter_err = nvs_set_str(nvs_handler, "loraClass", loraClass);
                }
                else if (key == "BAND")
                {
                    band = std::stoi(rcvStr);
                    inter_err = nvs_set_u8(nvs_handler, "band", band);
                }
                else if (key == "DR")
                {
                    dataRate = std::stoi(rcvStr);
                    inter_err = nvs_set_u8(nvs_handler, "dataRate", dataRate);
                }
                else if (key == "ADR")
                {
                    adaptiveRate = std::stoi(rcvStr);
                    inter_err = nvs_set_u8(nvs_handler, "adaptiveRate", adaptiveRate);
                }
                else if (key == "DEVADDR")
                {
                    std::copy(rcvStr.begin(), rcvStr.end(), devAddr);
                    inter_err = nvs_set_str(nvs_handler, "devAddr", devAddr);
                }
                else if (key == "APPSKEY")
                {
                    std::copy(rcvStr.begin(), rcvStr.end(), appSKey);
                    inter_err = nvs_set_str(nvs_handler, "appSKey", appSKey);
                }
                else if (key == "NWKSKEY")
                {
                    std::copy(rcvStr.begin(), rcvStr.end(), nwkSKey);
                    inter_err = nvs_set_str(nvs_handler, "nwkSKey", nwkSKey);
                }
                else if (key == "APPKEY")
                {
                    std::copy(rcvStr.begin(), rcvStr.end(), appKey);
                    inter_err = nvs_set_str(nvs_handler, "appKey", appKey);
                }
                else if (key == "DEVEUI")
                {
                    std::copy(rcvStr.begin(), rcvStr.end(), devEui);
                    inter_err = nvs_set_str(nvs_handler, "devEui", devEui);
                }
                else if (key == "INTERVAL")
                {
                    intervalSend = std::stoi(rcvStr);
                    inter_err = nvs_set_u16(nvs_handler, "intervalSend", intervalSend);
                }
                else
                {
                    inter_err = ESP_ERR_NOT_FOUND;
                }

                if (inter_err == ESP_OK)
                {
                    Serial.println(F("---EOF---"));
                }
                else if (inter_err == ESP_ERR_NOT_FOUND)
                {
                    Serial.println(F("INVALID CONFIG"));
                }
                else
                {
                    Serial.println(F("ERROR"));
                }
            }
            else if (cmd.find("READALL") != std::string::npos)
            {
                show_all_config();
                Serial.println(F("---EOF---"));
            }
            else if (cmd.find("AT") != std::string::npos)
            {
#if LORA_MODE == 1
                SvRAK.communication(cmd.c_str());
#endif
                Serial.println(F("---EOF---"));
            }
            else if (cmd.find("---EOF---") != std::string::npos)
            {
                Serial.println(F("OK"));
                break;
            }
            else
            {
                Serial.println(F("INVALID COMMAND"));
            }

            cmd.clear();
            rcvStr.clear();
        }
        else
        {
            cmd.push_back(received);
        }
    }

    // Commit written value.
    // After setting any values, nvs_commit() must be called to ensure changes are written
    // to flash storage. Implementations may write to storage at other times,
    // but this is not guaranteed.
    inter_err = nvs_commit(nvs_handler);
}

void Config::_nvs_read_lora_config()
{
    DEBUG_SERIAL("Reading intervalSend from NVS ... ");
    inter_err = nvs_get_u16(nvs_handler, "intervalSend", &intervalSend);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("intervalSend: %ds", intervalSend);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        intervalSend = INTERVAL_DEFAULT; // 15s
    }

    DEBUG_SERIAL("Reading band from NVS ... ");
    inter_err = nvs_get_u8(nvs_handler, "band", &band);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("band: %u", band);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        band = BAND_DEFAULT; //9 - AS923-2
    }

    DEBUG_SERIAL("Reading dataRate from NVS ... ");
    inter_err = nvs_get_u8(nvs_handler, "dataRate", &dataRate);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("dataRate: %u", dataRate);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        dataRate = DATARATE_DEFAULT;
    }

    DEBUG_SERIAL("Reading adaptiveRate from NVS ... ");
    inter_err = nvs_get_u8(nvs_handler, "adaptiveRate", &adaptiveRate);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("adaptiveRate: %u", adaptiveRate);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        adaptiveRate = ADR_DEFAULT;
    }

    size_t outLen = 5;
    DEBUG_SERIAL("Reading nwJoinMode from NVS ... ");
    inter_err = nvs_get_str(nvs_handler, "nwJoinMode", nwJoinMode, &outLen);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("nwJoinMode: %s", nwJoinMode);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        snprintf(nwJoinMode, sizeof(nwJoinMode), "%s", NW_JOIN_MODE_DEFAULT);
    }

    if (nwJoinMode[0] == 'A' && nwJoinMode[1] == 'B' && nwJoinMode[2] == 'P')
    {
        abpMode = true;
        outLen = 9;
        DEBUG_SERIAL("Reading devAddr from NVS ... ");
        inter_err = nvs_get_str(nvs_handler, "devAddr", devAddr, &outLen);
        if (inter_err == ESP_OK)
        {
            DEBUG_SERIAL("devAddr: %s", devAddr);
        }
        else
        {
            DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
            memset(devAddr, '\0', sizeof(devAddr));
        }

        outLen = 33;
        DEBUG_SERIAL("Reading appSKey from NVS ... ");
        inter_err = nvs_get_str(nvs_handler, "appSKey", appSKey, &outLen);
        if (inter_err == ESP_OK)
        {
            DEBUG_SERIAL("appSKey: %s", appSKey);
        }
        else
        {
            DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
            memset(appSKey, '\0', sizeof(appSKey));
        }

        DEBUG_SERIAL("Reading nwkSKey from NVS ... ");
        inter_err = nvs_get_str(nvs_handler, "nwkSKey", nwkSKey, &outLen);
        if (inter_err == ESP_OK)
        {
            DEBUG_SERIAL("nwkSKey: %s", nwkSKey);
        }
        else
        {
            DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
            memset(nwkSKey, '\0', sizeof(nwkSKey));
        }
    }
    else
    {
        abpMode = false;
        outLen = 17;
        DEBUG_SERIAL("Reading devEui from NVS ... ");
        inter_err = nvs_get_str(nvs_handler, "devEui", devEui, &outLen);
        if (inter_err == ESP_OK)
        {
            DEBUG_SERIAL("devEui: %s", devEui);
        }
        else
        {
            DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
            snprintf(devEui, sizeof(devEui), "%s", DEV_EUI_DEFAULT);
        }

        outLen = 33;
        DEBUG_SERIAL("Reading appKey from NVS ... ");
        inter_err = nvs_get_str(nvs_handler, "appKey", appKey, &outLen);
        if (inter_err == ESP_OK)
        {
            DEBUG_SERIAL("appKey: %s", appKey);
        }
        else
        {
            DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
            snprintf(appKey, sizeof(appKey), "%s", APP_KEY_DEFAULT);
        }
    }

    outLen = 2;
    DEBUG_SERIAL("Reading loraClass from NVS ... ");
    inter_err = nvs_get_str(nvs_handler, "loraClass", loraClass, &outLen);
    if (inter_err == ESP_OK)
    {
        DEBUG_SERIAL("loraClass: %s", loraClass);
    }
    else
    {
        DEBUG_SERIAL("Error (%s) reading!", esp_err_to_name(inter_err));
        snprintf(loraClass, sizeof(loraClass), "%s", CLASS_DEFAULT);
    }

}

void Config::show_all_config()
{
    size_t outLen;

    if (nvs_get_u16(nvs_handler, "intervalSend", &intervalSend) == ESP_OK)
    {
        Serial.printf("INTERVAL: %u s\r\n", intervalSend);
    }
    else
    {
        Serial.println(F("INTERVAL: None"));
    }

    if (nvs_get_u8(nvs_handler, "band", &band) == ESP_OK)
    {
        Serial.printf("BAND: %u\r\n", band);
    }
    else
    {
        Serial.println(F("BAND: None"));
    }

    if (nvs_get_u8(nvs_handler, "dataRate", &dataRate) == ESP_OK)
    {
        Serial.printf("DR: %u\r\n", dataRate);
    }
    else
    {
        Serial.println(F("DR: None"));
    }

    if (nvs_get_u8(nvs_handler, "adaptiveRate", &adaptiveRate) == ESP_OK)
    {
        Serial.printf("ADR: %u\r\n", adaptiveRate);
    }
    else
    {
        Serial.println(F("ADR: None"));
    }

    outLen = 5;
    if (nvs_get_str(nvs_handler, "nwJoinMode", nwJoinMode, &outLen) == ESP_OK)
    {
        Serial.printf("NW JOIN MODE: %s\r\n", nwJoinMode);
    }
    else
    {
        Serial.println(F("NW JOIN MODE: None"));
    }

    outLen = 9;
    if (nvs_get_str(nvs_handler, "devAddr", devAddr, &outLen) == ESP_OK)
    {
        Serial.printf("DEV ADDR: %s\r\n", devAddr);
    }
    else
    {
        Serial.println(F("DEV ADDR: None"));
    }

    outLen = 33;
    if (nvs_get_str(nvs_handler, "appSKey", appSKey, &outLen) == ESP_OK)
    {
        Serial.printf("APP SKEY: %s\r\n", appSKey);
    }
    else
    {
        Serial.println(F("APP SKEY: None"));
    }

    if (nvs_get_str(nvs_handler, "nwkSKey", nwkSKey, &outLen) == ESP_OK)
    {
        Serial.printf("NWK SKEY: %s\r\n", nwkSKey);
    }
    else
    {
        Serial.println(F("NWK SKEY: None"));
    }

    if (nvs_get_str(nvs_handler, "appKey", appKey, &outLen) == ESP_OK)
    {
        Serial.printf("APP KEY: %s\r\n", appKey);
    }
    else
    {
        Serial.println(F("APP KEY: None"));
    }

    outLen = 17;
    if (nvs_get_str(nvs_handler, "devEui", devEui, &outLen) == ESP_OK)
    {
        Serial.printf("DEV EUI: %s\r\n", devEui);
    }
    else
    {
        Serial.println(F("DEV EUI: None"));
    }

    outLen = 2;
    if (nvs_get_str(nvs_handler, "loraClass", loraClass, &outLen) == ESP_OK)
    {
        Serial.printf("CLASS: %s\r\n", loraClass);
    }
    else
    {
        Serial.println(F("CLASS: None"));
    }
}

class Config SvConfig;
