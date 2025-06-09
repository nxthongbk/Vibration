#if LORA_MODE == 1

#include "rak.h"
#include "board.h"
#include "config.h"
#include <string>
#include <regex>

RAK::RAK()
{
    pinMode(RAK_EN_PIN, OUTPUT);
    enable();
}

RAK::~RAK()
{
    disable();
}

void RAK::enable()
{
    digitalWrite(RAK_EN_PIN, HIGH);
}

void RAK::disable()
{
    digitalWrite(RAK_EN_PIN, LOW);
}

void RAK::begin()
{
    pinMode(RAK_TX_PIN, OUTPUT);
    pinMode(RAK_RX_PIN, INPUT);
    rakSerial.begin(115200, SERIAL_8N1, RAK_RX_PIN, RAK_TX_PIN);
    rakSerial.setTimeout(1000);
}

void RAK::end()
{
    rakSerial.end();
}

void RAK::loop()
{
    while (rakSerial.available())
    {
        Serial.write(rakSerial.read());
    }
}

void RAK::communication(const char* cmd)
{
    rakSerial.print(cmd);
    rakSerial.print("\r\n");
    rakSerial.flush();

    my_delay_ms(10);

    while (rakSerial.available())
    {
        Serial.write(rakSerial.read());
    }
}

void RAK::send(uint8_t *data, uint8_t len, uint8_t port)
{
    rakSerial.printf("AT+SEND=%u:", port);
    for (int i = 0; i < len; i++)
    {
        rakSerial.printf("%02X", data[i]);
    }
    rakSerial.print("\r\n");
}

bool RAK::uplinkMessage(DataInfor data)
{
    std::string resp = "";
    payloadLength = 0;
    payload[payloadLength++] = (uint8_t)(data.temp * 100);
    payload[payloadLength++] = (uint8_t)(data.temp * 100) >> 8;
    payload[payloadLength++] = (uint8_t)(data.hum * 100);
    payload[payloadLength++] = (uint8_t)(data.hum * 100) >> 8;

    for (int i = 0; i < 2; i++)
    {
        Serial.print(F("Uplink message: "));
        for (int i = 0; i < payloadLength; i++)
        {
            Serial.printf("%02X", payload[i]);
        }
        Serial.println();

        send(payload, payloadLength, 2);
        unsigned long checkTime = millis();
        while (millis() - checkTime < uplinkTimeout)
        {
            while (rakSerial.available())
            {
                char a = rakSerial.read();
                resp.push_back(a);
                if ((resp.find("OK") != std::string::npos) && (resp.find("+EVT:TX_DONE") != std::string::npos))
                {
                    DEBUG_SERIAL("%s", resp.c_str());
                    Serial.println(F("========== TX_DONE =========="));
                    return true;
                }
            }
            my_delay_ms(10);
        }
        DEBUG_SERIAL("%s", resp.c_str());
        DEBUG_SERIAL("Uplink failed, retry uplink message...");
        resp.clear();
    }
    DEBUG_SERIAL("Can not uplink message after 2 attempts!!!");
    return false;
}

void RAK::waitATOK(int timeout_ms)
{
    unsigned long start = millis();
    while (millis() - start < timeout_ms)
    {
        std::string rsp = sendATCmd("AT");
        if (rsp.find("OK") != std::string::npos)
        {
            Serial.println("AT commands is OK");
            break;
        }
    }
}

std::string RAK::sendATCmd(const char *command)
{
    std::string response = "";
    for (int j = 0; j < 2; j++)
    {
        DEBUG_SERIAL("AT Command: %s", command);
        rakSerial.print("\r\n");
        rakSerial.flush();
        my_delay_ms(50);

        rakSerial.print(command);
        rakSerial.print("\r\n");
        rakSerial.flush();
        my_delay_ms(50);
        unsigned long startTime = millis();
        while (millis() - startTime < 1000)
        {
            while (rakSerial.available())
            {
                char c = rakSerial.read();
                response.push_back(c);
                if (response.find("OK") != std::string::npos)
                {
                    DEBUG_SERIAL("%s", response.c_str());
                    return response;
                }
            }
            my_delay_ms(10);
        }
        DEBUG_SERIAL("%s", response.c_str());
        response.clear();
    }
    DEBUG_SERIAL("Did not receive OK after sending AT command on RAK");
    return response;
}

bool RAK::waitForReboot()
{
    std::string rsp = "";
    unsigned long startReboot = millis();
    while (millis() - startReboot < 1000)
    {
        while (rakSerial.available())
        {
            char a = rakSerial.read();
            rsp.push_back(a);
            if (rsp.find("Current Work Mode: LoRaWAN.") != std::string::npos)
            {
                DEBUG_SERIAL("%s", rsp.c_str());
                return true;
            }
        }
        my_delay_ms(10);
    }
    DEBUG_SERIAL("%s", rsp.c_str());
    return false;
}

void RAK::config()
{
    DEBUG_SERIAL("ESP32 AT Commands for RAK3172 SiP.");
    sendATCmd("AT+JOIN=0:0:10:10");
    sendATCmd("AT+NWM=1");
    // Wait for the device to restart automatically to switch to network work mode
    waitForReboot();

    if (SvConfig.adaptiveRate == 1)
    {
        sendATCmd("AT+ADR=1");
    }
    else
    {
        sendATCmd("AT+ADR=0");
    }

    const char *bandCmd = createCmd("AT+BAND=", "%u", SvConfig.band);
    sendATCmd(bandCmd);
    const char *classCmd = createCmd("AT+CLASS=", "%s", SvConfig.loraClass);
    sendATCmd(classCmd);
    const char *dataRateCmd = createCmd("AT+DR=", "%u", SvConfig.dataRate);
    sendATCmd(dataRateCmd);

    if (SvConfig.abpMode && *SvConfig.devAddr != '\0' && *SvConfig.appSKey != '\0' && *SvConfig.nwkSKey != '\0')
    {
        sendATCmd("AT+NJM=0");

        const char *devaddrCmd = createCmd("AT+DEVADDR=", "%s", SvConfig.devAddr);
        sendATCmd(devaddrCmd);

        const char *appskeyCmd = createCmd("AT+APPSKEY=", "%s", SvConfig.appSKey);
        sendATCmd(appskeyCmd);

        const char *nwkskeyCmd = createCmd("AT+NWKSKEY=", "%s", SvConfig.nwkSKey);
        sendATCmd(nwkskeyCmd);
    }
    else
    {
        sendATCmd("AT+NJM=1");

        const char *deveuiCmd = createCmd("AT+DEVEUI=", "%s", SvConfig.devEui);
        sendATCmd(deveuiCmd);

        const char *appkeyCmd = createCmd("AT+APPKEY=", "%s", SvConfig.appKey);
        sendATCmd(appkeyCmd);

        sendATCmd("AT+APPEUI=0000000000000000");
    }
}

const char* RAK::createCmd(const char* _cmd, const char* format, ...)
{
    static char buffer[64];
    memset(buffer, 0, sizeof(buffer));

    va_list args;
    va_start(args, format);

    size_t cmdLen = strlen(_cmd);
    strncpy(buffer, _cmd, sizeof(buffer) - 1);

    vsnprintf(buffer + cmdLen, sizeof(buffer) - cmdLen, format, args);

    va_end(args);

    return buffer;
}

void RAK::waitJoinNetwork(esp_sleep_wakeup_cause_t wakeup_reason)
{
    if (wakeup_reason == ESP_SLEEP_WAKEUP_UNDEFINED)
    {
        sendATCmd("AT+JOIN=1:1:10:10");
    }
    unsigned long currentTime = millis();
    while (millis() - currentTime < 10 * 10 * 1000)
    {
        if (rakSerial.available() > 0)
        {
            loop();
        }

        std::string rsp = sendATCmd("AT+NJS=?");
        if (rsp.find("AT+NJS=1") != std::string::npos)
        {
            Serial.println("===== Joined to server =====");
            break;
        }
        sleep(5);
    }
}

void RAK::flushRX(uint32_t timeout)
{
    std::string rsp = "";
	time_t start_listen = millis();
	while ((millis() - start_listen) < timeout)
	{
		if (rakSerial.available())
		{
			char c = rakSerial.read();
			if ((c != '\r') || (c != '\n'))
			{
				rsp.push_back(c);
			}
		}

		if (rsp.find("Current Work Mode: LoRaWAN.") != std::string::npos)
		{
			return;
		}
		my_delay_ms(5);
	}
	return;
}


class RAK SvRAK;

#endif // LORA_MODE
