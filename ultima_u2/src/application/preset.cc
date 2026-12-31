#include "preset.h"

// Keep the decoded preset out of the main stack region.
__attribute__((section(".itcm_data.preset"))) TPreset currentPreset;
