#ifndef _PRESET_H_
#define _PRESET_H_

#include "processing/param_descriptor.h"
#include "processing/audio_process.h"
#include "module.h"

struct ControllerSetting
{
	uint8_t owner;
	uint8_t ends[2];
};

constexpr unsigned switchCount = 37, expressionCount = 6;
constexpr unsigned resourcePathLimit = 255;

typedef struct
{
	char name[16];
	char author[16];
	uint8_t moduleCount;
	TModuleDescriptor module[MAX_PRESET_MODULES];
	TModuleDescriptor presetVolume;
	ControllerSetting switches[switchCount];
	uint8_t expression[expressionCount][2];
	uint8_t internalSwitch;
	char irPath[resourcePathLimit + 1];
} TPreset;

extern TPreset currentPreset;

#endif /* _PRESET_H_ */
