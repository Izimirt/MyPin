#pragma once

#include <Arduino.h>
#include "AntiRattle.h"

class MyPin
{
    public:

        enum class PinMode : uint8_t
        {
            OUT,
            IN,
            IN_PULLUP,
            #ifdef ESP32
            IN_PULLDOWN
            #endif
        };

        struct Fader
        {
            uint16_t fadeTime_ms;
            uint16_t period_ms;
            uint8_t onBright;
            uint8_t offBright;
        };

        MyPin(uint16_t pin, PinMode mode);

        MyPin();

        void SetPin(uint16_t pin, PinMode mode);

        void Change();

        void Change(bool isOn, Fader* set = nullptr);

        void AnalogWrite(uint8_t val);
        
        bool Read();

        int16_t AnalogRead();

        uint8_t AntiRattleButton(DigitAR& handler, uint32_t shortTime = 50, uint32_t longTime = 0);

        uint8_t AnalogAntiRattleButton(AnalogAR& handler, uint32_t shortTime = 50, uint32_t longTime = 0);

        uint32_t AntiRattleSensor(DigitAR& handler);

        uint32_t AnalogAntiRattleSensor(AnalogAR& handler);

        uint8_t GetPin();

        bool GetState();


        static void BlinkHandler();

        void StartBlink(uint32_t changeTime_ms);

        void StopBlink(bool state);

        void EnableBlink();

        static void EnableBlinkAll();


        static void SetFader(Fader** ptrSet, uint16_t fadeTime_ms, uint8_t onBright = 255, uint8_t offBright = 0);

        static void FaderHandler();

        void StartFader(Fader* set);

        static void StartFaderAll(Fader* set);

        void StopFader();

        void EnableFader();

        static void EnableFaderAll();

    private:

        void InternalBlinkHandler(uint32_t currentMs);

        void InternalFaderHandler(uint32_t currentMs);

        uint16_t pin;               //  Common
        PinMode mode;
        bool state;
        bool needState;

        MyPin* ptrOnOther = nullptr;
        static MyPin* currentPtr;
        

        // bool btnPreviousReader;     //  AntiRattleButton
        // bool ready = false;
        // uint8_t btnState = 0;
        // uint32_t btnStartMs;

        // bool btnPreviousGoodLvl;     //  AnalogAntiRattleButton
        // bool analogReady = false;
        // uint8_t btnAnalogState = 0;
        // uint32_t btnAnalogStartMs;

        // bool snsPreviousReader;     //  AntiRattleSensor
        // uint32_t snsStartMs;

        // bool snsPreviousGoodLvl;  //  AnalogAntiRattleSensor
        // uint32_t snsAnalogStartMs;


        bool blinkFlag = false;     //  Blink
        uint32_t blinkStartMs;
        uint32_t changeTime_ms;

        MyPin* blinkPtrOnOther = nullptr;
        static MyPin* blinkCurrentPtr;


        uint32_t faderPreviousMs;   //  Fader
        uint8_t faderBright;
        bool firstFaderBrightSet = false;
        Fader* modePtr = nullptr;
        Fader* singlePtr = nullptr;
        Fader* prevPtr = nullptr;

        MyPin* faderPtrOnOther = nullptr;
        static MyPin* faderCurrentPtr;
};