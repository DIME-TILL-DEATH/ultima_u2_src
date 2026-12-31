#pragma once
#include "sdk.h"
namespace Board {
// STM32F7 EXTI_PR is write-one-to-clear. Never echo other pending lines.
template<unsigned line> inline void acknowledge()
{
    static_assert(line < 16);
    exti.pending.write(1u << line);
}
}
