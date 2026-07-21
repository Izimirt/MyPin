#include "MyPin.h"

MyPin* MyPin::faderCurrentPtr = nullptr;

void MyPin::SetFader(fader_t* set, uint32_t fade_time_ms, uint8_t on_bright, uint8_t off_bright)
{
    if (set == nullptr)
        return;

    set->on_bright = on_bright;
    set->off_bright = off_bright;
    if (on_bright <= off_bright)
    {
        on_bright = off_bright;
        set->step_time_us = 0;
        set->bright_step = 0;
    }
    else
    {
        uint16_t delta_bright = on_bright - off_bright;
        set->bright_step = (_task_delay_ms * delta_bright + (fade_time_ms - 1)) / fade_time_ms; //  round up

        if (set->bright_step > delta_bright)
            set->bright_step = delta_bright;

        set->step_time_us = (fade_time_ms * set->bright_step * 1000UL) / delta_bright;
    }
}

void MyPin::StartFader(const fader_t& set)
{
    portENTER_CRITICAL(&_mux);
    _pending_fader = set;
    _has_new_fader = true;
    _fader_flag = true;
    portEXIT_CRITICAL(&_mux);
}

void MyPin::StartFaderAll(const fader_t& set)
{
    MyPin* ptr = faderCurrentPtr;
    while(ptr != nullptr) {
        ptr->StartFader(set);
        ptr = ptr->faderPtrOnOther;
    }
}

void MyPin::StopFader()
{
    portENTER_CRITICAL(&_mux);
    _fader_flag = false;
    portEXIT_CRITICAL(&_mux);
}

void MyPin::StopFaderAll()
{
    MyPin* ptr = faderCurrentPtr;
    while(ptr != nullptr) {
        ptr->StopFader();
        ptr = ptr->faderPtrOnOther;
    }
}

void MyPin::EnableFader()
{
    faderPtrOnOther = faderCurrentPtr;
    faderCurrentPtr = this;
}

void MyPin::EnableFaderAll()
{
    MyPin* ptr = currentPtr;
    while(ptr != nullptr) {
        ptr->EnableFader();
        ptr = ptr->ptrOnOther;
    }
}

void MyPin::_FaderHandler()
{
    int64_t us = esp_timer_get_time();
    
    MyPin* ptr = faderCurrentPtr;
    while(ptr != nullptr) {
        ptr->_FaderTick(us);
        ptr = ptr->faderPtrOnOther;
    }
}

void MyPin::_FaderTick(int64_t us)
{
    bool write = false;

    if (_has_new_fader)
    {
        portENTER_CRITICAL(&_mux);
        _current_fader = _pending_fader;
        _has_new_fader = false;
        portEXIT_CRITICAL(&_mux);

        if (_fader_bright == -1)
            _fader_bright = _fader_state ? _current_fader.on_bright : _current_fader.off_bright;
            else if (_fader_bright > _current_fader.on_bright)
            _fader_bright = _current_fader.on_bright;
        else if (_fader_bright < _current_fader.off_bright)
            _fader_bright = _current_fader.off_bright;

        write = true;
    }

    if (_fader_flag)
    {
        if (_fader_state != _fader_pending_state)
        {
            uint8_t target_bright = (_fader_pending_state ? _current_fader.on_bright : _current_fader.off_bright);
            if (_fader_bright != target_bright)
            {
                if (_current_fader.step_time_us == 0)
                {
                    _fader_bright = target_bright;
                    write = true;
                }
                else if (us - _fader_prev_us >= _current_fader.step_time_us)
                {
                    _fader_pending_state ? _fader_bright+=_current_fader.bright_step : _fader_bright-=_current_fader.bright_step;
                    if (_fader_bright < _current_fader.off_bright)
                        _fader_bright = _current_fader.off_bright;
                    else if (_fader_bright > _current_fader.on_bright)
                        _fader_bright = _current_fader.on_bright;
                    write = true;
                    _fader_prev_us = us;
                }
            }
            else
            {
                _fader_state.store(_fader_pending_state.load());
            }
        }

        if (write)
            WritePWM(_fader_bright);
    }
}