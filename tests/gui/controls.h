#pragma once
#include "panel_input.h"
struct MockControls {
    PanelInput pending;
    PanelInput takeInput() { auto result = pending; pending = {}; return result; }
} controls;
