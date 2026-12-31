#pragma once
#include <stdint.h>

namespace Medium {
constexpr unsigned sectorSize = 4096;
bool exportVolume();
void releaseVolume();
bool exported();
unsigned sectors();
bool readHost(uint32_t lba, uint8_t *data);
bool writeHost(uint32_t lba, const uint8_t *data);
}
