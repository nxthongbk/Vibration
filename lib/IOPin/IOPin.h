#ifndef _IOPIN_H_
#define _IOPIN_H_
#include "board.h"

class InputPin
{
public:
    InputPin(int pinNum);
    ~InputPin();
    void enableWakeup(int wakeupState = LOW);
    bool get_state();

    // Only use for USER_BUTTON
    bool holdButton(int state);
    void update();

    int state;
    unsigned long _last_change;

private:
    int pin;
};

extern class InputPin SvButton;

class OutputPin
{
public:
    OutputPin(int pinNum, bool revert = false);
    ~OutputPin();
    void on();
    void off();
    void setValue(int value);
    void enablePWM(uint32_t freq = 1000, uint8_t resolution = 12);

private:
    int pin;
    int value;
    bool revertState;

};

extern class OutputPin SvNwLed;

#endif /* _IOPIN_H_ */
