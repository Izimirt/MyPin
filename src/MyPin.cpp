#include "MyPin.h"

MyPin* MyPin::currentPtr = nullptr;

MyPin::MyPin(uint16_t pin, PinMode mode) : MyPin()
{
    SetPin(pin,mode);
}

MyPin::MyPin()
{
    ptrOnOther = currentPtr;
    currentPtr = this;
}

void MyPin::SetPin(uint16_t pin, PinMode mode)
{
    this-> pin = pin;
    this-> mode = mode;
    state = needState = false;

    if (mode == PinMode::OUT)
        Change(false);
    else if (mode == PinMode::IN)
        pinMode(pin,INPUT);
    else if (mode == PinMode::IN_PULLUP)
        pinMode(pin,INPUT_PULLUP);

    #ifdef ESP32

    else if (mode == PinMode::IN_PULLDOWN)
        pinMode(pin,INPUT_PULLDOWN);

    #endif
}

void MyPin::Change()
{
    Change(!needState,nullptr);
}

void MyPin::Change(bool isOn, Fader* set)
{
    if (mode == PinMode::OUT)
    {
        if ((isOn != needState) ||                       //  common turn
            ((isOn == state) && (state != needState)))   //  turn back when changing haven't done yet
        {
            needState = isOn;

            if (set != nullptr)
            {
                singlePtr = set;
                if (!firstFaderBrightSet)
                {
                    firstFaderBrightSet = true;
                    faderBright = (state ? set->onBright : set->offBright);
                } 
            }
            else if (modePtr != nullptr)
            {
                if (!firstFaderBrightSet)
                {
                    firstFaderBrightSet = true;
                    faderBright = (state ? modePtr->onBright : modePtr->offBright);
                }
            }
            else
            {
                AnalogWrite(isOn ? 255 : 0);     //  I've done it especially for correct work Fader functions
                state = isOn;
            }
        }
    }
}

void MyPin::AnalogWrite(uint8_t val)
{
    analogWrite(pin,val);
}

bool MyPin::Read()
{
    return digitalRead(pin);
}

int16_t MyPin::AnalogRead()
{
    return analogRead(pin);
}

uint8_t MyPin::AntiRattleButton(DigitAR& handler, uint32_t shortTime, uint32_t longTime) 
{
    bool reader = digitalRead(pin);
    if (!handler.signal)
        reader = !reader;

    if (reader)
    {
        if (handler.btn_ready)
            return 0;

        uint32_t ms = millis();
        if (!handler.prev_signal)
            handler.start_signal_ms = ms;
        
        if (ms - handler.start_signal_ms >= shortTime)
        {
            handler.btn_state = 1;

            if (longTime > shortTime)
            {
                if (ms - handler.start_signal_ms >= longTime)
                {
                    handler.btn_state = 2;
                    handler.btn_ready = true;
                }
            }
            else
                handler.btn_ready = true;
        }
    }
    else
        handler.btn_ready = false;

    handler.prev_signal = reader;

    if (handler.btn_ready || (!reader && handler.btn_state))
    {
        uint8_t s = handler.btn_state;
        handler.btn_state = 0;
        return s;
    }

    return 0;
}

uint8_t MyPin::AnalogAntiRattleButton(AnalogAR& handler, uint32_t shortTime, uint32_t longTime)
{
    bool goodLvl = false;
    uint16_t lvl = analogRead(pin);
    if ((lvl >= handler.min_lvl) && (lvl <= handler.max_lvl))
        goodLvl = true;

    if (goodLvl)
    {
        if (handler.btn_ready)
            return 0;

        uint32_t ms = millis();
        if (!handler.prev_signal)
            handler.start_signal_ms = ms;
        
        if (ms - handler.start_signal_ms >= shortTime)
        {
            handler.btn_state = 1;

            if (longTime > shortTime)
            {
                if (ms - handler.start_signal_ms >= longTime)
                {
                    handler.btn_state = 2;
                    handler.btn_ready = true;
                }
            }
            else
                handler.btn_ready = true;
        }
    }
    else
        handler.btn_ready = false;

    handler.prev_signal = goodLvl;

    if (handler.btn_ready || (!goodLvl && handler.btn_state))
    {
        uint8_t s = handler.btn_state;
        handler.btn_state = 0;
        return s;
    }

    return 0;
}

uint32_t MyPin::AntiRattleSensor(DigitAR& handler)
{
    bool reader = digitalRead(pin);
    if (!handler.signal)
        reader = !reader;

    uint32_t result = 0;
    if (reader)
    {
        uint32_t ms = millis();
        if (!handler.prev_signal)
            handler.start_signal_ms = ms;

        result = ms - handler.start_signal_ms;
    }
    handler.prev_signal = reader;
    return result;
}

uint32_t MyPin::AnalogAntiRattleSensor(AnalogAR& handler)
{
    bool goodLvl = false;
    uint16_t lvl = analogRead(pin);
    if ((lvl >= handler.min_lvl) && (lvl <= handler.max_lvl))
        goodLvl = true;

    uint32_t result = 0;
    if (goodLvl)
    {
        uint32_t ms = millis();
        if (!handler.prev_signal)
            handler.start_signal_ms = ms;

        result = ms - handler.start_signal_ms;
    }
    handler.prev_signal = goodLvl;
    return result;
}

uint8_t MyPin::GetPin()
{
    return pin;
}

bool MyPin::GetState()
{
    return state;
}