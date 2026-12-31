#pragma once
#include "preset.h"

namespace PresetV1
{
constexpr unsigned headerSize = 128, irCapacity = 1024 * 3;
constexpr unsigned capacity = headerSize + 16 * 48 + 64 * 8 + 260 + irCapacity;
struct Resource { const uint8_t *pcm; unsigned size; };
enum class Status { Valid, Damaged, Unsupported };

// The decoded resource borrows the input bytes until the next file read.
// Always decode into an inactive preset; never bind a partially decoded file.
unsigned encode(uint8_t (&file)[capacity], const TPreset &preset, Resource ir, uint32_t generation);
Status decode(const uint8_t *file, unsigned length, TPreset &preset, Resource &ir, uint32_t &generation);
}
