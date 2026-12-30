#ifndef AUDIO_PROCESS_H_
#define AUDIO_PROCESS_H_

#include "appdefs.h"

#include "module.h"
#include "abstractstage.h"

constexpr unsigned MAX_PRESET_MODULES = 12;
// TPreset::presetVolume has its own slot after the effect chain.
constexpr unsigned PRESET_RUNTIME_COUNT = MAX_PRESET_MODULES + 1;

struct TModuleRuntime
{
    TModuleDescriptor* descriptor;
    AbstractStage* stage;
    int16_t modulation[MAX_MODULE_PARAMS]{};
    uint32_t modulationMask = 0;
    uint32_t expressionMask = 0;
    uint32_t changedParams = 0;
    uint32_t preparedParams = 0;
    uint32_t requestedRevision = 0;
    uint32_t preparedRevision = 0;
    uint32_t appliedRevision = 0;
};

void audioProcessInit();
void audioCaptureBlock();
void audioProcessBlock();

extern TModuleRuntime moduleRuntime[PRESET_RUNTIME_COUNT];
extern TModuleRuntime metronomeRuntime, masterRuntime;

#endif /* AUDIO_PROCESS_H_ */
