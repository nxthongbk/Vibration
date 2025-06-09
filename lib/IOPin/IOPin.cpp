#include "IOPin.h"
#include <Arduino.h>
#include "board.h"

static void pinChangeInterrupt(void *params)
{
    class InputPin *io = (class InputPin *)params;
    io->update();
}

InputPin::InputPin(int pin_num)
{
    pin = pin_num;

    pinMode(pin, INPUT);
    update();
    attachInterruptArg(digitalPinToInterrupt(pin), pinChangeInterrupt, this, CHANGE);
}

InputPin::~InputPin()
{
}

void InputPin::enableWakeup(int wakeupState)
{
    // Configure ESP32 deep sleep wakeup using GPIO
    esp_deep_sleep_enable_gpio_wakeup(BIT(pin),
                                      wakeupState == LOW ? ESP_GPIO_WAKEUP_GPIO_LOW : ESP_GPIO_WAKEUP_GPIO_HIGH);
}

bool InputPin::get_state()
{
    return state == HIGH;
}

void InputPin::update()
{
    state = digitalRead(pin);
    _last_change = millis();
}

bool InputPin::holdButton(int _state)
{
    // Only use for USER_BUTTON - GPIO2
    return (_state == state && millis() - _last_change > 150);
}

OutputPin::OutputPin(int pinNum, bool revert)
{
    pin = pinNum;
    revertState = revert;
    pinMode(pin, OUTPUT);
    gpio_deep_sleep_hold_dis();
    gpio_hold_dis(gpio_num_t(NETWORK_LED_PIN));
    off();
}

OutputPin::~OutputPin()
{
}

void OutputPin::on()
{
    if (revertState)
    {
        setValue(LOW);
    }
    else
    {
        setValue(HIGH);
    }
}

void OutputPin::off()
{
    if (revertState)
    {
        setValue(HIGH);
    }
    else
    {
        setValue(LOW);
    }
}

void OutputPin::setValue(int value)
{
    digitalWrite(pin, value);
}

void OutputPin::enablePWM(uint32_t freq, uint8_t resolution)
{
    analogWriteFrequency(freq);
    analogWriteResolution(resolution);
}

class OutputPin SvNwLed(NETWORK_LED_PIN, true);
class InputPin SvButton(BUTTON_ALERT_PIN);
