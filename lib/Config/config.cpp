#include "config.h"
#include "board.h"
#if LORA_MODE == 1
  #include "rak.h"
#endif
#include <WiFi.h>
#include <Preferences.h>

Preferences preferences;

Config::Config() {} // Not use for now
Config::~Config() {}

#if LORA_MODE == 1
    void Config::configuration()
    {
        led_indicator(true);
        preferences.begin("storage", false);
        write_lora_config();
        preferences.end();
        led_indicator(true);

        // End of Serial port connection session
        my_delay_ms(1000);
        Serial.println(F("DONE"));
    }

    void Config::getLoraConfiguration()
    {
        preferences.begin("storage", false);
        read_lora_config();
        preferences.end();
    }
#endif

void Config::storeAcceleration()
{
    preferences.begin("storage", false);
    write_accel();
    preferences.end();
}

void Config::getAcceleration()
{
    preferences.begin("storage", false);
    read_accel();
    preferences.end();
}

#if WIFI_MODE == 1
    bool Config::getParameters()
    {
        preferences.begin("storage", false);

        ssid                    = preferences.getString("ssid");
        password                = preferences.getString("password");
        String _device_id       = preferences.getString("device_id");
        String _client_id       = preferences.getString("client_id");
        String _broker          = preferences.getString("broker_ip");
        String _user            = preferences.getString("user");
        String _passw           = preferences.getString("passw");
        String _authen          = preferences.getString("authencation");
        intervalSend            = preferences.getUShort("intervalSend", INTERVAL_DEFAULT);

        preferences.end();

        if (ssid.isEmpty() || password.isEmpty())
        {
            DEBUG_SERIAL("Missing saved WiFi credentials!");
            return false;
        }

        if (_device_id.isEmpty() || _broker.isEmpty() || _client_id.isEmpty())
        {
            DEBUG_SERIAL("Missing Device ID or Client ID or Broker IP!");
            return false;
        }

        if (_authen == "yes" && (_user.isEmpty() || _passw.isEmpty()))
        {
            DEBUG_SERIAL("Missing client credentials!");
            return false;
        }

        snprintf(deviceID, sizeof(deviceID), "%s", _device_id.c_str());
        snprintf(clientID, sizeof(clientID), "%s", _client_id.c_str());
        snprintf(broker, sizeof(broker), "%s", _broker.c_str());
        snprintf(user, sizeof(user), "%s", _user.c_str());
        snprintf(passw, sizeof(passw), "%s", _passw.c_str());

        DEBUG_SERIAL("Device ID: %s", deviceID);
        DEBUG_SERIAL("Client ID: %s", clientID);
        DEBUG_SERIAL("Server: %s - Port: %d", broker, MQTT_PORT);
        DEBUG_SERIAL("Authen: %s", _authen.c_str());
        DEBUG_SERIAL("User: %s", user);
        DEBUG_SERIAL("Passw: %s", passw);
        DEBUG_SERIAL("Interval: %u", intervalSend);

        authen = (_authen == "yes");

        return true;
    }

    void Config::putParamaters()
    {
        DEBUG_SERIAL("Put parameters to NVS");
        preferences.begin("storage", false);

        preferences.putString("device_id", deviceID);
        preferences.putString("client_id", clientID);
        preferences.putString("broker_ip", broker);
        preferences.putString("user", user);
        preferences.putString("passw", passw);
        preferences.putString("authencation", authen ? "yes" : "no");
        preferences.putUShort("intervalSend", intervalSend);

        preferences.end();
    }

    void Config::putWiFiCredentials()
    {
        DEBUG_SERIAL("Put WiFi Credentials to NVS");
        preferences.begin("storage", false);

        preferences.putString("ssid", WiFi.SSID().c_str());
        preferences.putString("password", WiFi.psk().c_str());

        preferences.end();
    }
#endif

void Config::write_accel()
{
    DEBUG_SERIAL("Writing acceleration data...");

    preferences.putShort("accelX", accelX);
    preferences.putShort("accelY", accelY);
    preferences.putShort("accelZ", accelZ);

    DEBUG_SERIAL("Done writing accelerometer data.");
}

void Config::read_accel()
{
    accelX = preferences.getShort("accelX", 0); // Default to 0 if not found
    accelY = preferences.getShort("accelY", 0);
    accelZ = preferences.getShort("accelZ", 0);

    DEBUG_SERIAL("Accel X: %d mg", accelX);
    DEBUG_SERIAL("Accel Y: %d mg", accelY);
    DEBUG_SERIAL("Accel Z: %d mg", accelZ);
}

#if LORA_MODE == 1
    void Config::write_lora_config()
    {
        std::string cmd;
        std::string rcvStr;
        char received;
        nwJoinModeFlag = false;
        size_t len;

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
                        len = preferences.putString("nwJoinMode", nwJoinMode);
                    }
                    else if (key == "CLASS")
                    {
                        std::copy(rcvStr.begin(), rcvStr.end(), loraClass);
                        len = preferences.putString("loraClass", loraClass);
                    }
                    else if (key == "BAND")
                    {
                        band = std::stoi(rcvStr);
                        len = preferences.putUChar("band", band);
                    }
                    else if (key == "DR")
                    {
                        dataRate = std::stoi(rcvStr);
                        len = preferences.putUChar("dataRate", dataRate);
                    }
                    else if (key == "ADR")
                    {
                        adaptiveRate = std::stoi(rcvStr);
                        len = preferences.putUChar("adaptiveRate", adaptiveRate);
                    }
                    else if (key == "DEVADDR")
                    {
                        std::copy(rcvStr.begin(), rcvStr.end(), devAddr);
                        len = preferences.putString("devAddr", devAddr);
                    }
                    else if (key == "APPSKEY")
                    {
                        std::copy(rcvStr.begin(), rcvStr.end(), appSKey);
                        len = preferences.putString("appSKey", appSKey);
                    }
                    else if (key == "NWKSKEY")
                    {
                        std::copy(rcvStr.begin(), rcvStr.end(), nwkSKey);
                        len = preferences.putString("nwkSKey", nwkSKey);
                    }
                    else if (key == "APPKEY")
                    {
                        std::copy(rcvStr.begin(), rcvStr.end(), appKey);
                        len = preferences.putString("appKey", appKey);
                    }
                    else if (key == "DEVEUI")
                    {
                        std::copy(rcvStr.begin(), rcvStr.end(), devEui);
                        len = preferences.putString("devEui", devEui);
                    }
                    else if (key == "INTERVAL")
                    {
                        intervalSend = std::stoi(rcvStr);
                        len = preferences.putUShort("intervalSend", intervalSend);
                    }
                    else
                    {
                        Serial.println(F("INVALID CONFIG"));
                    }

                    if (len > 0)
                    {
                        Serial.println(F("---EOF---"));
                    }
                    else if (len == 0)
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
    }

    void Config::read_lora_config()
    {
        intervalSend = preferences.getUShort("intervalSend", INTERVAL_DEFAULT);
        band = preferences.getUChar("band", BAND_DEFAULT);
        dataRate = preferences.getUChar("dataRate", DATARATE_DEFAULT);
        adaptiveRate = preferences.getUChar("adaptiveRate", ADR_DEFAULT);
        if (preferences.getString("nwJoinMode", nwJoinMode, sizeof(nwJoinMode)) == 0)
        {
            snprintf(nwJoinMode, sizeof(nwJoinMode), "%s", NW_JOIN_MODE_DEFAULT);
        }

        DEBUG_SERIAL("intervalSend: %u", intervalSend);
        DEBUG_SERIAL("band: %u", band);
        DEBUG_SERIAL("dataRate: %u", dataRate);
        DEBUG_SERIAL("adaptiveRate: %u", adaptiveRate);
        DEBUG_SERIAL("nwJoinMode: %s", nwJoinMode);

        if (strncmp(nwJoinMode, "ABP", 3) == 0)
        {
            abpMode = true;

            if (preferences.getString("devAddr", devAddr, sizeof(devAddr)) > 0) {
                DEBUG_SERIAL("devAddr: %s", devAddr);
            } else {
                DEBUG_SERIAL("devAddr not found");
                memset(devAddr, 0, sizeof(devAddr));
            }

            if (preferences.getString("appSKey", appSKey, sizeof(appSKey)) > 0) {
                DEBUG_SERIAL("appSKey: %s", appSKey);
            } else {
                DEBUG_SERIAL("appSKey not found");
                memset(appSKey, 0, sizeof(appSKey));
            }

            if (preferences.getString("nwkSKey", nwkSKey, sizeof(nwkSKey)) > 0) {
                DEBUG_SERIAL("nwkSKey: %s", nwkSKey);
            } else {
                DEBUG_SERIAL("nwkSKey not found");
                memset(nwkSKey, 0, sizeof(nwkSKey));
            }
        }
        else
        {
            abpMode = false;

            if (preferences.getString("devEui", devEui, sizeof(devEui)) > 0) {
                DEBUG_SERIAL("devEui: %s", devEui);
            } else {
                DEBUG_SERIAL("devEui not found");
                snprintf(devEui, sizeof(devEui), "%s", DEV_EUI_DEFAULT);
            }

            if (preferences.getString("appKey", appKey, sizeof(appKey)) > 0) {
                DEBUG_SERIAL("appKey: %s", appKey);
            } else {
                DEBUG_SERIAL("appKey not found");
                snprintf(appKey, sizeof(appKey), "%s", APP_KEY_DEFAULT);
            }
        }

        if (preferences.getString("loraClass", loraClass, sizeof(loraClass)) > 0) {
            DEBUG_SERIAL("loraClass: %s", loraClass);
        } else {
            DEBUG_SERIAL("loraClass not found");
            snprintf(loraClass, sizeof(loraClass), "%s", CLASS_DEFAULT);
        }
    }

    void Config::show_all_config()
    {
        intervalSend = preferences.getUShort("intervalSend", INTERVAL_DEFAULT);
        Serial.printf("INTERVAL: %u s\r\n", intervalSend);

        band = preferences.getUChar("band", BAND_DEFAULT);
        Serial.printf("BAND: %s\r\n", band);

        dataRate = preferences.getUChar("dataRate", DATARATE_DEFAULT);
        Serial.printf("DR: %s\r\n", dataRate);

        adaptiveRate = preferences.getUChar("adaptiveRate", ADR_DEFAULT);
        Serial.printf("ADR: %s\r\n", adaptiveRate);

        String str;

        str = preferences.getString("nwJoinMode", NW_JOIN_MODE_DEFAULT);
        Serial.printf("NW JOIN MODE: %s\r\n", str.c_str());

        str = preferences.getString("devAddr", "");
        Serial.printf("DEV ADDR: %s\r\n", str.length() > 0 ? str.c_str() : "None");

        str = preferences.getString("appSKey", "");
        Serial.printf("APP SKEY: %s\r\n", str.length() > 0 ? str.c_str() : "None");

        str = preferences.getString("nwkSKey", "");
        Serial.printf("NWK SKEY: %s\r\n", str.length() > 0 ? str.c_str() : "None");

        str = preferences.getString("appKey", APP_KEY_DEFAULT);
        Serial.printf("APP KEY: %s\r\n", str.c_str());

        str = preferences.getString("devEui", DEV_EUI_DEFAULT);
        Serial.printf("DEV EUI: %s\r\n", str.c_str());

        str = preferences.getString("loraClass", CLASS_DEFAULT);
        Serial.printf("CLASS: %s\r\n", str.c_str());
    }
#endif

class Config SvConfig;
