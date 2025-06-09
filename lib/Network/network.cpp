#if WIFI_MODE == 1

#include "network.h"
#include "IOPin.h"
#include "config.h"
#include <WiFi.h>

const String ap_ssid = String(AP_NAME) + "-" + String(WIFI_getChipId(), HEX);

Network::Network() {};
Network::~Network() {
    delete custom_device_id;
    delete custom_broker;
    delete custom_user;
    delete custom_pw;
    delete custom_interval;
    delete custom_authen;
};

void Network::checkWifiConnection()
{
    bool connected = false;

    DEBUG_SERIAL("Saved WiFi found, attempting to connect %s", SvConfig.ssid.c_str());
    WiFi.mode(WIFI_STA);
    my_delay_ms(100);
    WiFi.begin(SvConfig.ssid.c_str(), SvConfig.password.c_str());

    for (uint8_t i = 0; i < 2; i++)
    {
        if (i == 1)
        {
            WiFi.disconnect();
            my_delay_ms(1000);
            WiFi.begin(SvConfig.ssid.c_str(), SvConfig.password.c_str());
        }

        unsigned long startTime = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - startTime < WIFI_CONNECT_TIMEOUT)
        {
            flecker();
            Serial.print(".");
        }
        DEBUG_SERIAL();

        if (WiFi.status() == WL_CONNECTED)
        {
            connected = true;
            break;
        }
    }

    if (!connected)
    {
        DEBUG_SERIAL("Unable to connect %s", SvConfig.ssid.c_str());
        // Notifies user of WiFi connection failure and then enters deep sleep mode.
        led_indicator(false);
        enter_deep_sleep(SvConfig.intervalSend);
    }
    else
    {
        DEBUG_SERIAL("Connected to WiFi: %s", SvConfig.ssid.c_str());
        return;
    }
}

void Network::configuration()
{
    snprintf(buffer, sizeof(buffer), "%u", SvConfig.intervalSend);

    if (custom_device_id == nullptr) custom_device_id = new WiFiManagerParameter("deviceID", "DEVICE ID", SvConfig.deviceID, 20);
    if (custom_broker == nullptr) custom_broker = new WiFiManagerParameter("broker", "BROKER", SvConfig.broker, 64);
    if (custom_user == nullptr) custom_user = new WiFiManagerParameter("user", "USER", SvConfig.user, 20);
    if (custom_pw == nullptr) custom_pw = new WiFiManagerParameter("passw", "PASSWORD", SvConfig.passw, 20);
    if (custom_interval == nullptr) custom_interval = new WiFiManagerParameter("interval", "INTERVAL(s)", buffer, 6);
    if (custom_authen == nullptr) custom_authen = new WiFiManagerParameter("authen", "AUTHEN(yes/no)", SvConfig.authen ? "yes" : "no", 3);

    //     const char *authSelect = "<label for='authen'>AUTHENTICATION</label>\
    //     <select id='authen' name='authen'>\
    //     <option value='yes'>yes</option>\
    //     <option value='no' selected>no</option>\
    //     </select><br/>"
    //     "<input type='hidden' name='authen' id='authen' value='%s'>";

    wm.addParameter(custom_device_id);
    wm.addParameter(custom_broker);
    wm.addParameter(custom_interval);
    wm.addParameter(custom_authen);
    wm.addParameter(custom_user);
    wm.addParameter(custom_pw);

    WiFi.mode(WIFI_AP_STA);

    DEBUG_SERIAL("Connect Wifi to accesspoint: %s and connect to IP: 192.168.4.1", ap_ssid.c_str());
    wm.setTitle(String("SMART-VIBRATION"));
    wm.setAPCallback(startAPCallback);
    wm.setSaveParamsCallback(saveParamCallback);
    wm.setParamsPage(true);
    wm.setDebugOutput(false);
    wm.setConfigPortalTimeout(CONFIG_PORTAL_TIMEOUT);
    wm.startConfigPortal(ap_ssid.c_str(), AP_PW);

    if (WiFi.status() == WL_CONNECTED)
    {
        DEBUG_SERIAL("Connected to WiFi: %s", WiFi.SSID().c_str());
        SvConfig.putWiFiCredentials();
        if (!SvConfig.getParameters())
        {
            // Notify the user of a missing configuration information error 
            // and then go into deep sleep mode.
            led_indicator(false);
            enter_deep_sleep();
        }
        // Notifies user of successful WiFi configuration
        led_indicator(true);
        return;
    }

    // Notifies user of WiFi connection failure or failed to put WiFi credentials
    led_indicator(false);
    enter_deep_sleep(SvConfig.intervalSend);
}

//callback notification to us when entering AP mode
void Network::startAPCallback(WiFiManager *wm)
{
    led_indicator(true);
}

class Network SvNetwork;

void saveParamCallback()
{
    DEBUG_SERIAL("Save param callback");
    snprintf(SvConfig.deviceID, sizeof(SvConfig.deviceID), "%s", SvNetwork.custom_device_id->getValue());
    snprintf(SvConfig.broker, sizeof(SvConfig.broker), "%s", SvNetwork.custom_broker->getValue());
    snprintf(SvConfig.user, sizeof(SvConfig.user), "%s", SvNetwork.custom_user->getValue());
    snprintf(SvConfig.passw, sizeof(SvConfig.passw), "%s", SvNetwork.custom_pw->getValue());
    char_to_u16(SvNetwork.custom_interval->getValue(), &SvConfig.intervalSend);
    SvConfig.authen = (strncmp(SvNetwork.custom_authen->getValue(), "yes", 3) == 0);

    SvConfig.putParamaters();
}

void char_to_u16(const char* str, uint16_t* result, uint16_t default_value)
{
    // Check if *str is empty
    if (str == nullptr || str[0] == '\0')
    {
        *result = (uint16_t)default_value;
        return;
    }

    char* endPtr;
    unsigned long val = strtoul(str, &endPtr, 10);

    if (*endPtr != '\0' || val > 65535)
    {
        *result = (uint16_t)default_value;
        return;
    }

    *result = (uint16_t)val;
}

#endif