#pragma once
#include <M5Stack.h>
#include <Wire.h>

#define BUTTON_DOWN 0

// ----- SensorA (buttons) -----
class UnitButton
{
public:
    uint32_t last_value = 0;    // The button last value
    uint32_t current_value = 0; // The actual reading of the button
    int pin;                    // The pin number of the button

    UnitButton(int pin) : pin(pin) {}

    // Set up the pin as input
    void setup()
    {
        pinMode(pin, INPUT);
    }
    bool wasPressed()
    {
        current_value = digitalRead(pin);
        bool pressed = (current_value == BUTTON_DOWN && last_value != BUTTON_DOWN);
        last_value = current_value;
        return pressed;
    }
};

// ----- SensorB (keyboard) -----
class CardKB
{
public:
    CardKB(uint8_t addr) : i2cAddr(addr) {}
    void setup() { Wire.begin(); }

    // returns a character or 0, when nothing was received

    char readKey()
    {
        Wire.requestFrom((uint8_t)i2cAddr, (uint8_t)1); 
        while (Wire.available())
        {
            char c = Wire.read();
            if (c != 0)
                return c;
        }
        return 0;
    }

private:
    uint8_t i2cAddr;
};
