#pragma once
#include <stdint.h>

// IRQ producers latch input. GuiTask takes one snapshot under its critical section.
struct PanelInput
{
    uint8_t direction{};
    bool pressed{}, released{}, held{}, edit{}, foot{}, footHeld{};
    uint8_t selector{}, position{};
};
