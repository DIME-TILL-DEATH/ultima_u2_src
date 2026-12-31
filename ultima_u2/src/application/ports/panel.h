#pragma once
#include <stdint.h>

namespace Panel {
enum Contact : uint8_t { Edit = 1, B1 = 2, B2 = 4 };
struct Sample {
    uint8_t pressed;
    uint8_t fresh;
};
Sample read();
bool pedalConnected();
}
