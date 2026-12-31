#ifndef __CONTROLS_H__
#define __CONTROLS_H__

#include "panel_input.h"

class controls_t
{
public:
    PanelInput pending{};
    PanelInput takeInput()
    {
        const PanelInput snapshot = pending;
        pending = {};
        return snapshot;
    }
};

extern controls_t controls;
#endif
