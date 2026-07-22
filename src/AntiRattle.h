#pragma once

#include <stdint.h>

class MyPin;

class _AR
{
    protected:
        _AR() = default;

        bool prev_signal = false;
        uint32_t start_signal_ms = 0;
        uint8_t btn_state = false;
        bool btn_ready = false;
};

class DigitAR : _AR
{
    friend class MyPin;

    public:
        inline void SetSignal(bool signal) { this->signal = signal; }

    private:
        bool signal = false;
};

class AnalogAR : _AR
{
    friend class MyPin;

    public:
        inline void SetSignal(uint16_t min_lvl, uint16_t max_lvl) { this->min_lvl = min_lvl; this->max_lvl = max_lvl; }

    private:
        uint16_t min_lvl = 0;
        uint16_t max_lvl = 0;
};