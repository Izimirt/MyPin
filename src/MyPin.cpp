#include "MyPin.h"

MyPin*   MyPin::currentPtr =            nullptr;
uint32_t MyPin::_pwm_channel_mask =     0UL;
bool     MyPin::_ledc_ls_timer_init =   false;
bool     MyPin::_ledc_hs_timer_init =   false;
std::atomic<uint16_t> MyPin::_task_delay_ms { 5 };

MyPin::MyPin(uint16_t pin, pin_mode_t mode) : MyPin()
{
    SetPin(pin,mode);
}

MyPin::MyPin()
{
    ptrOnOther = currentPtr;
    currentPtr = this;
}

void MyPin::_PinTask()
{
    while (true)
    {
        _BlinkHandler();
        _FaderHandler();
        vTaskDelay(pdMS_TO_TICKS((uint16_t)_task_delay_ms));
    }
}

void MyPin::_TaskWrapper(void* arg)
{
    MyPin* unit = (MyPin*)arg;
    unit->_PinTask();
}

void MyPin::SetPin(uint8_t pin, pin_mode_t mode)
{
    if (mode == pin_mode_t::NO)
    {
        _pin = pin;
        _mode = mode;

        switch (mode)
        {
            case pin_mode_t::IN:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_FLOATING); 
                break;

            case pin_mode_t::IN_PULLUP:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLUP_ONLY);
                break;

            case pin_mode_t::IN_PULLDOWN:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLDOWN_ONLY);
                break;

            case pin_mode_t::IN_PULLUP_PULLDOWN:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLUP_PULLDOWN);
                break;

            case pin_mode_t::IN_OUT_OD:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT_OUTPUT_OD);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_FLOATING);
                _WriteHigh();                                           // high Z
                break;

            case pin_mode_t::IN_OUT_OD_PULLUP:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT_OUTPUT_OD);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLUP_ONLY);
                _WriteHigh();                                           // high Z
                break;

            case pin_mode_t::IN_OUT_OD_PULLDOWN:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT_OUTPUT_OD);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLDOWN_ONLY);
                _WriteHigh();                                           // high Z
                break;

            case pin_mode_t::IN_OUT_OD_PULLUP_PULLDOWN:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT_OUTPUT_OD);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLUP_PULLDOWN);
                _WriteHigh();                                           // high Z
                break;

            case pin_mode_t::IN_OUT_PP:
                gpio_set_direction((gpio_num_t)_pin, GPIO_MODE_INPUT_OUTPUT);
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_FLOATING); 
                _WriteLow();
                break;

            case pin_mode_t::IN_ANALOG:
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_FLOATING);
                _InitADC();
                break;

            case pin_mode_t::OUT_PWM:
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_FLOATING); 
                _InitPWM();
                break;

            case pin_mode_t::OUT_PWM_PULLUP:
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLUP_ONLY);
                _InitPWM();
                break;

            case pin_mode_t::OUT_PWM_PULLDOWN:
                gpio_set_pull_mode((gpio_num_t)_pin, GPIO_PULLDOWN_ONLY);
                _InitPWM();
                break;
            
            default:
                break;
        }
    }
}

void MyPin::Change()
{
    switch (_mode)
    {
        case pin_mode_t::OUT_PWM:
            bool write = false;
            bool state = false;

            portENTER_CRITICAL(&_mux);
            if (_fader_flag) {
                _fader_pending_state = (bool)!_fader_pending_state;
            } else {
                state = _fader_state = _fader_pending_state = (bool)!_fader_pending_state;
                write = true;
            }
            portEXIT_CRITICAL(&_mux);

            if (write)
                state ? WritePWM(255) : WritePWM(0);

            break;

        case pin_mode_t::IN_OUT_OD:
        case pin_mode_t::IN_OUT_OD_PULLUP:
        case pin_mode_t::IN_OUT_OD_PULLDOWN:
        case pin_mode_t::IN_OUT_OD_PULLUP_PULLDOWN:
        case pin_mode_t::IN_OUT_PP:
            FastWrite(!GetState());
            break;
        
        default:
            break;
    }
}

void MyPin::Write(bool state)
{
    switch (_mode)
    {
        case pin_mode_t::OUT_PWM:
            if (_fader_flag) {
                _fader_pending_state = state;
            } else {
                _fader_state = _fader_pending_state = state;
                state ? WritePWM(255) : WritePWM(0);
            }
            break;

        case pin_mode_t::IN_OUT_OD:
        case pin_mode_t::IN_OUT_OD_PULLUP:
        case pin_mode_t::IN_OUT_OD_PULLDOWN:
        case pin_mode_t::IN_OUT_OD_PULLUP_PULLDOWN:
        case pin_mode_t::IN_OUT_PP:
            FastWrite(state);
            break;
        
        default:
            break;
    }
}

void MyPin::WritePWM(uint8_t val)
{
    if ((_mode != pin_mode_t::OUT_PWM))
        return;

    if (_pwm_channel < 16)
    {
        ledc_set_duty(_pwm_settings.ledc.mode, _pwm_settings.ledc.ch, val);
        ledc_update_duty(_pwm_settings.ledc.mode, _pwm_settings.ledc.ch);
    }
    else
    {
        mcpwm_set_duty(
            _pwm_settings.mcpwm.unit,
            _pwm_settings.mcpwm.timer,
            _pwm_settings.mcpwm.gen,
            val * _pwm_settings.mcpwm._pwm_multiplier
        );
    }
}

bool MyPin::Read()
{
    return digitalRead(pin);
}

int16_t MyPin::AnalogRead()
{
    return analogRead(pin);
}

uint8_t MyPin::AntiRattleButton(bool signal, uint32_t shortTime, uint32_t longTime) 
{
    bool reader = digitalRead(pin);
    if (!signal)
        reader = !reader;

    if (reader)
    {
        if (ready)
            return 0;

        uint32_t ms = millis();
        if (!btnPreviousReader)
            btnStartMs = ms;
        
        if (ms - btnStartMs >= shortTime)
        {
            btnState = 1;

            if (longTime > shortTime)
            {
                if (ms - btnStartMs >= longTime)
                {
                    btnState = 2;
                    ready = true;
                }
            }
            else
                ready = true;
        }
    }
    else
        ready = false;

    btnPreviousReader = reader;

    if (ready || (!reader && btnState))
    {
        uint8_t bS = btnState;
        btnState = 0;
        return bS;
    }

    return 0;
}

uint8_t MyPin::AnalogAntiRattleButton(uint16_t minLvl, uint16_t maxLvl, uint32_t shortTime, uint32_t longTime)
{
    bool goodLvl = false;
    uint16_t lvl = analogRead(pin);
    if ((lvl >= minLvl) && (lvl <= maxLvl))
        goodLvl = true;

    if (goodLvl)
    {
        if (analogReady)
            return 0;

        uint32_t ms = millis();
        if (!btnPreviousGoodLvl)
            btnAnalogStartMs = ms;
        
        if (ms - btnAnalogStartMs >= shortTime)
        {
            btnAnalogState = 1;

            if (longTime > shortTime)
            {
                if (ms - btnAnalogStartMs >= longTime)
                {
                    btnAnalogState = 2;
                    analogReady = true;
                }
            }
            else
                analogReady = true;
        }
    }
    else
        analogReady = false;

    btnPreviousGoodLvl = goodLvl;

    if (analogReady || (!goodLvl && btnAnalogState))
    {
        uint8_t bS = btnAnalogState;
        btnAnalogState = 0;
        return bS;
    }

    return 0;
}

uint32_t MyPin::AntiRattleSensor(bool signal)
{
    bool reader = digitalRead(pin);
    if (!signal)
        reader = !reader;

    uint32_t result = 0;
    if (reader)
    {
        uint32_t ms = millis();
        if (!snsPreviousReader)
            snsStartMs = ms;

        result = ms - snsStartMs;
    }
    snsPreviousReader = reader;
    return result;
}

uint32_t MyPin::AnalogAntiRattleSensor(uint16_t minLvl, uint16_t maxLvl)
{
    bool goodLvl = false;
    uint16_t lvl = analogRead(pin);
    if ((lvl >= minLvl) && (lvl <= maxLvl))
        goodLvl = true;

    uint32_t result = 0;
    if (goodLvl)
    {
        uint32_t ms = millis();
        if (!snsPreviousGoodLvl)
            snsAnalogStartMs = ms;

        result = ms - snsStartMs;
    }
    snsPreviousGoodLvl = goodLvl;
    return result;
}

bool MyPin::_InitPWM()
{
    int16_t free_ch = -1;
    for (int i = 0; i < 28; i++)
    {
        if (!(_pwm_channel_mask & (1 << i)))
        {
            free_ch = i;
            _pwm_channel_mask |= (1 << i);
            break;
        }
    }
    if (free_ch < 0)
        return false; // no free channels
    _pwm_channel = free_ch;

    if (free_ch < 16)   // LEDC init (channel 0..15)
    {
        if (!_ledc_ls_timer_init)
        {
            ledc_timer_config_t t_cfg = { LEDC_LOW_SPEED_MODE, _pwm_resolution, LEDC_TIMER_0, _pwm_freq, LEDC_AUTO_CLK };
            ledc_timer_config(&t_cfg);
            _ledc_ls_timer_init = true;
        }
        else if (!_ledc_hs_timer_init && free_ch >= 8)
        {
            ledc_timer_config_t t_cfg = { LEDC_HIGH_SPEED_MODE, _pwm_resolution, LEDC_TIMER_1, _pwm_freq, LEDC_AUTO_CLK };
            ledc_timer_config(&t_cfg);
            _ledc_hs_timer_init = true;
        }

        ledc_timer_t timer_sel;
        if (free_ch < 8)
        {
            _pwm_settings.ledc.mode = LEDC_LOW_SPEED_MODE;
            _pwm_settings.ledc.ch = (ledc_channel_t)free_ch;
            timer_sel = LEDC_TIMER_0;
        }
        else
        {
            _pwm_settings.ledc.mode = LEDC_HIGH_SPEED_MODE;
            _pwm_settings.ledc.ch = (ledc_channel_t)(free_ch - 8);
            timer_sel = LEDC_TIMER_1;
        }

        ledc_channel_config_t ch_cfg {};
        ch_cfg.gpio_num =   (gpio_num_t)_pin;
        ch_cfg.speed_mode = _pwm_settings.ledc.mode;
        ch_cfg.channel =    _pwm_settings.ledc.ch;
        ch_cfg.timer_sel =  timer_sel;
        ch_cfg.duty =       0;
        ledc_channel_config(&ch_cfg);
    }
    else    //  MCPWM init (channel 16..27)
    {
        uint16_t mcpwm_idx = free_ch - 16;

        _pwm_settings.mcpwm.unit = (mcpwm_unit_t)(mcpwm_idx / 6);           //  (0..1)
        _pwm_settings.mcpwm.timer = (mcpwm_timer_t)((mcpwm_idx % 6) / 2);   //  (0..2)
        _pwm_settings.mcpwm.gen = (mcpwm_generator_t)(mcpwm_idx % 2);       //  (A..B)
        bool is_gen_A = (_pwm_settings.mcpwm.gen == MCPWM_GEN_A);

        mcpwm_io_signals_t io_sig = (mcpwm_io_signals_t)((int)MCPWM0A + ((int)_pwm_settings.mcpwm.timer * 2) + (int)_pwm_settings.mcpwm.gen);
        mcpwm_gpio_init(_pwm_settings.mcpwm.unit, io_sig, _pin);

        if (is_gen_A)   //  MCPWM timer init
        {
            mcpwm_config_t pwm_config;
            pwm_config.frequency = _pwm_freq;
            pwm_config.cmpr_a = 0;  //  pwm duty = 0
            pwm_config.cmpr_b = 0;  //  pwm duty = 0
            pwm_config.counter_mode = MCPWM_UP_COUNTER;
            pwm_config.duty_mode = MCPWM_DUTY_MODE_0;
            mcpwm_init(_pwm_settings.mcpwm.unit, _pwm_settings.mcpwm.timer, &pwm_config);
        }
        else            //  this MCPW timer is already init 
        {
            mcpwm_set_duty(_pwm_settings.mcpwm.unit, _pwm_settings.mcpwm.timer, MCPWM_GEN_B, 0);
            mcpwm_set_duty_type(_pwm_settings.mcpwm.unit, _pwm_settings.mcpwm.timer, MCPWM_GEN_B, MCPWM_DUTY_MODE_0);
        }
        _pwm_settings.mcpwm._pwm_multiplier = 100.0f / (float)((1 << _pwm_resolution) - 1);
    }
    return true;
}

bool MyPin::_InitADC()
{
    adc1_config_width(ADC_WIDTH_BIT_12);

    adc1_channel_t channel = _GetAdc1Channel(_pin);
    if (channel != ADC1_CHANNEL_MAX)
    {
        adc1_config_channel_atten(channel, ADC_ATTEN_DB_11); // (0 - 3.3) v
        return true;
    }
    else
    {
        adc2_channel_t ch2 = _GetAdc2Channel(_pin);
        if (ch2 != ADC2_CHANNEL_MAX)
        {
            adc2_config_channel_atten(ch2, ADC_ATTEN_DB_11);    // (0 - 3.3) v
            return true;
        }
        else
        {
            return false;
        }
    }
}

void MyPin::_SetMask()
{
    if (_pin < 32)
    {
        _mask = (1UL << _pin);
        _set_reg = 


        _set_reg =      (volatile uint32_t*)GPIO_OUT_W1TS_REG;
        _clear_reg =    (volatile uint32_t*)GPIO_OUT_W1TC_REG;
        _out_reg =      (volatile uint32_t*)GPIO_OUT_REG;
    }
    else
    {
        _mask = (1UL << (_pin - 32));
        _set_reg =      (volatile uint32_t*)GPIO_OUT1_W1TS_REG;
        _clear_reg =    (volatile uint32_t*)GPIO_OUT1_W1TC_REG;
        _out_reg =      (volatile uint32_t*)GPIO_OUT1_REG;
    }
}

adc1_channel_t MyPin::_GetAdc1Channel(uint8_t gpio_num)
{
    switch (gpio_num)
    {
        case 36: return ADC1_CHANNEL_0;
        // case 37: return ADC1_CHANNEL_1;  // have no pin
        // case 38: return ADC1_CHANNEL_2;  // have no pin
        case 39: return ADC1_CHANNEL_3;
        case 32: return ADC1_CHANNEL_4;
        case 33: return ADC1_CHANNEL_5;
        case 34: return ADC1_CHANNEL_6;
        case 35: return ADC1_CHANNEL_7;
        default: return ADC1_CHANNEL_MAX;
    }
}

adc2_channel_t MyPin::_GetAdc2Channel(uint8_t gpio_num)
{
    switch (gpio_num)
    {
        case 4:  return ADC2_CHANNEL_0;
        case 0:  return ADC2_CHANNEL_1;
        case 2:  return ADC2_CHANNEL_2;
        case 15: return ADC2_CHANNEL_3;
        case 13: return ADC2_CHANNEL_4;
        case 12: return ADC2_CHANNEL_5;
        case 14: return ADC2_CHANNEL_6;
        case 27: return ADC2_CHANNEL_7;
        case 25: return ADC2_CHANNEL_8;
        case 26: return ADC2_CHANNEL_9;
        default: return ADC2_CHANNEL_MAX;
    }
}