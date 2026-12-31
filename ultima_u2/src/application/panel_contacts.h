#pragma once
#include "ports/panel.h"

class PanelContacts
{
    struct Key
    {
        uint32_t changed{};
        bool known{}, down{};
        bool press(bool level, uint32_t now)
        {
            if(!known) {
                known = true;
                down = level; // A held contact on connection is not a new press.
                changed = now - 70u;
                return false;
            }
            // Original TIM14 guard at 120 MHz, PSC 127 and ARR 65535.
            if(level == down || uint32_t(now - changed) < 70u) return false;
            changed = now;
            down = level;
            return level;
        }
    };
    Key edit, b1, b2;
    uint8_t waiting{};
public:
    void disconnectB()
    {
        b1 = b2 = {};
        waiting &= Panel::Edit;
    }
    void sample(Panel::Sample frame, uint32_t nowMs)
    {
        auto check = [&](Key &key, Panel::Contact id) {
            if((frame.fresh & id) && key.press(frame.pressed & id, nowMs))
                waiting |= id;
        };
        check(edit, Panel::Edit);
        check(b1, Panel::B1);
        check(b2, Panel::B2);
    }
    bool take(Panel::Contact id)
    {
        if(!(waiting & id)) return false;
        waiting &= ~id;
        return true;
    }
};
