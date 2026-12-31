#pragma once
#include <stdint.h>

namespace SwitchPort {
enum class Mode { Switches, Midi };
void configure(Mode mode);
}

namespace ExpressionPort {
enum class Mode { Pedal, Switches };
void configure(Mode mode);
uint16_t position();
uint16_t calibrationSample();
}
