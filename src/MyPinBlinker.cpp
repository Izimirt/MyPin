#include "MyPin.h"

MyPin* MyPin::blinkCurrentPtr = nullptr;

void MyPin::StartBlink(uint32_t half_period_ms)
{
    _blink_half_period_us = half_period_ms * 1000UL;
    _blink_flag = true;
}

void MyPin::StartBlinkAll(uint32_t half_period_ms)
{
}

void MyPin::StopBlink(bool state)
{
    _blink_flag = false;
    Write(state);
}

void MyPin::EnableBlink()
{
    blinkPtrOnOther = blinkCurrentPtr;
    blinkCurrentPtr = this;
}

void MyPin::EnableBlinkAll()
{
    MyPin* ptr = currentPtr;

    while (ptr != nullptr)
    {
        ptr->EnableBlink();
        ptr = ptr->ptrOnOther;
    }
}

void MyPin::_BlinkHandler()
{
    uint64_t us = esp_timer_get_time();
    MyPin* ptr = blinkCurrentPtr;

    while (ptr != nullptr)
    {
        ptr->_BlinkTick(us);
        ptr = ptr->blinkPtrOnOther;
    }   
}

void MyPin::_BlinkTick(int64_t us)
{
    if (_blink_flag)
    {
        if (us - _blink_start_us >= _blink_half_period_us)
        {
            Change();
            _blink_start_us = us;
        } 
    }
}