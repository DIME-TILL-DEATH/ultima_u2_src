#pragma once
#include "ports/indicators.h"
#include "ports/analog_path.h"
#include "ports/panel.h"

namespace TestBoard {
inline bool connected = true;
inline bool lights[6]{};
inline unsigned preamp{};
}
inline bool Panel::pedalConnected() { return TestBoard::connected; }
inline void Indicators::set(Led led, bool on) { TestBoard::lights[unsigned(led)] = on; }
inline void AnalogPath::selectPreamp(unsigned mode) { TestBoard::preamp = mode; }

#include "ports/external_ports.h"
namespace TestBoard {
inline uint16_t sample = 50;
inline ExpressionPort::Mode expressionMode{};
inline SwitchPort::Mode switchMode{};
}
inline void SwitchPort::configure(Mode mode) { TestBoard::switchMode = mode; }
inline void ExpressionPort::configure(Mode mode) { TestBoard::expressionMode = mode; }
inline uint16_t ExpressionPort::position() { return 0; }
inline uint16_t ExpressionPort::calibrationSample() { return TestBoard::sample; }
