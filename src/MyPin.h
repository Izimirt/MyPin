#pragma once

// #include <Arduino.h>
#include <stdint.h>
#include <atomic>
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <driver/mcpwm.h>
#include <driver/adc.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

class MyPin
{
    public:

        typedef struct
        {
            uint32_t step_time_us;
            uint8_t bright_step;
            uint8_t on_bright;
            uint8_t off_bright;
        } fader_t;

        typedef enum class PinMode : uint8_t
        {
            NO,
            IN,
            IN_PULLUP,
            IN_PULLDOWN,
            IN_PULLUP_PULLDOWN,
            IN_OUT_OD,
            IN_OUT_OD_PULLUP,
            IN_OUT_OD_PULLDOWN,
            IN_OUT_OD_PULLUP_PULLDOWN,
            IN_OUT_PP,
            IN_ANALOG,
            OUT_PWM,
            OUT_PWM_PULLUP,
            OUT_PWM_PULLDOWN
        } pin_mode_t;

        MyPin(uint16_t pin, pin_mode_t mode);

        MyPin();

        void SetPin(uint8_t pin, pin_mode_t mode);

        static inline void SetTaskDelay(uint16_t task_delay_ms) { _task_delay_ms = task_delay_ms; }



        inline void FastChange() __attribute__((always_inline)) { GetState() ? _WriteLow() : _WriteHigh(); }

        inline void FastWrite(bool state) __attribute__((always_inline)) { state ? _WriteHigh() : _WriteLow(); }

        inline bool FastRead() __attribute__((always_inline)) { return (*_in_reg & _mask); }

        bool Read();

        void Change();

        void Write(bool state);

        void WritePWM(uint8_t val);

        int16_t AnalogRead();



        uint8_t AntiRattleButton(bool signal, uint32_t shortTime = 50, uint32_t longTime = 0);

        uint8_t AnalogAntiRattleButton(uint16_t minLvl, uint16_t maxLvl, uint32_t shortTime = 50, uint32_t longTime = 0);

        uint32_t AntiRattleSensor(bool signal);

        uint32_t AnalogAntiRattleSensor(uint16_t minLvl, uint16_t maxLvl);

        inline uint8_t GetPin() { return _pin; };

        inline bool GetState() __attribute__((always_inline)) { return (*_out_reg & _mask); };



        void StartBlink(uint32_t half_period_ms);

        static void StartBlinkAll(uint32_t half_period_ms);

        void StopBlink(bool state);

        static void StopBlinkAll(bool state);

        void EnableBlink();

        static void EnableBlinkAll();



        static void SetFader(fader_t* set, uint32_t fade_time_ms, uint8_t on_bright, uint8_t off_bright);

        void StartFader(const fader_t& set);

        static void StartFaderAll(const fader_t& set);

        void StopFader();

        static void StopFaderAll();

        void EnableFader();

        static void EnableFaderAll();

    private:

        uint8_t  _pin = 0;
        pin_mode_t _mode = pin_mode_t::NO;

        uint32_t _mask = 0;
        volatile uint32_t* _set_reg = nullptr;
        volatile uint32_t* _clear_reg = nullptr;
        volatile uint32_t* _out_reg = nullptr;
        volatile uint32_t* _in_reg = nullptr;

        uint16_t _pwm_freq = 50000;
        ledc_timer_bit_t _pwm_resolution = LEDC_TIMER_8_BIT;

        uint8_t  _pwm_channel; // 0-15: LEDC, 16-27: MCPWM
        union {
            struct {
                ledc_mode_t mode;
                ledc_channel_t ch;
            } ledc;
            struct {
                mcpwm_unit_t unit;
                mcpwm_timer_t timer;
                mcpwm_generator_t gen;
                float _pwm_multiplier;
            } mcpwm;
        } _pwm_settings {};
        
        static uint32_t _pwm_channel_mask;  // 16 LEDC + 12 MCPWM

        static bool _ledc_ls_timer_init;
        static bool _ledc_hs_timer_init;

        bool _needState;

        MyPin* ptrOnOther = nullptr;
        static MyPin* currentPtr;
        



        bool btnPreviousReader;     //  AntiRattleButton
        bool ready = false;
        uint8_t btnState = 0;
        int64_t btnStartMs;

        bool btnPreviousGoodLvl;     //  AnalogAntiRattleButton
        bool analogReady = false;
        uint8_t btnAnalogState = 0;
        uint32_t btnAnalogStartMs;

        bool snsPreviousReader;     //  AntiRattleSensor
        int64_t snsStartMs;

        bool snsPreviousGoodLvl;  //  AnalogAntiRattleSensor
        uint32_t snsAnalogStartMs;

        portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;
        static std::atomic<uint16_t> _task_delay_ms;

        std::atomic<bool> _blink_flag { false };     //  Blink
        std::atomic<int32_t> _blink_half_period_us { 0 };
        int64_t _blink_start_us = 0;

        MyPin* blinkPtrOnOther = nullptr;
        static MyPin* blinkCurrentPtr;


        fader_t _current_fader;     //  Fader
        fader_t _pending_fader;
        std::atomic<bool> _fader_flag { false };
        std::atomic<bool> _has_new_fader { false };
        uint64_t _fader_prev_us = 0;
        int16_t _fader_bright = -1;
        std::atomic<bool> _fader_state { false };
        std::atomic<bool> _fader_pending_state { false };


        MyPin* faderPtrOnOther = nullptr;
        static MyPin* faderCurrentPtr;






        bool _InitPWM();

        bool _InitADC();

        void _SetMask();

        adc1_channel_t _GetAdc1Channel(uint8_t gpio_num);
        adc2_channel_t _GetAdc2Channel(uint8_t gpio_num);

        inline void _WriteHigh() __attribute__((always_inline)) { *_set_reg = _mask; }
        inline void _WriteLow()  __attribute__((always_inline)) { *_clear_reg = _mask; }



        static void _TaskWrapper(void* arg);

        void _PinTask();

        static void _BlinkHandler();

        void _BlinkTick(int64_t us);

        static void _FaderHandler();

        void _FaderTick(int64_t us);
};