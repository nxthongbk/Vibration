#ifndef _RAK_H_
#define _RAK_H_

#if LORA_MODE == 1

#include <Arduino.h>
#include <HardwareSerial.h>
#include "sensor_comms.h"

class RAK
{
public:
    RAK();
    ~RAK();

    void begin();
    void end();
    void enable();
    void disable();
    void loop();
    void communication(const char* cmd);
    void config();
    void waitJoinNetwork(esp_sleep_wakeup_cause_t wakeup_reason = ESP_SLEEP_WAKEUP_UNDEFINED);
    void waitATOK(int timeout_ms = 10000);
    bool waitForReboot();
    void flushRX(uint32_t timeout);

    bool uplinkMessage(DataInfor data);

private:
#if ARDUINO_USB_CDC_ON_BOOT
    HardwareSerial &rakSerial = Serial0;
#else
    HardwareSerial &rakSerial = Serial1;
#endif
    uint8_t payload[64] = {0};
    uint8_t payloadLength;
    unsigned long uplinkTimeout = 3500;

    const char *createCmd(const char* _cmd, const char* format, ...);
    void send(uint8_t *data, uint8_t len, uint8_t port);
    std::string sendATCmd(const char *command);
};

extern class RAK SvRAK;

#endif // LORA_MODE

#endif /* _RAK_H_ */
