#pragma once
namespace Indicators {
enum class Led : unsigned char { A1, A2, B1, B2, Effect, Tap };
void set(Led led, bool on);
}
