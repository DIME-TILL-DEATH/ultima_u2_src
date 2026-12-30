#ifndef AUDIO_PROCESS_H_
#define AUDIO_PROCESS_H_

#include "appdefs.h"

#include "module.h"
#include "abstractstage.h"

#define MAX_PRESET_MODULES 10

struct TModuleRuntime
{
    TModuleDescriptor* descriptor;
    AbstractStage* stage;
    uint32_t changedParams = 0;
    uint32_t preparedParams = 0;
    uint32_t requestedRevision = 0;
    uint32_t preparedRevision = 0;
    uint32_t appliedRevision = 0;
};

void audioProcessInit();
void audioCaptureBlock();
void audioProcessBlock();

extern TModuleRuntime moduleRuntime[MAX_PRESET_MODULES];
extern TModuleRuntime metronomeRuntime;

#endif /* AUDIO_PROCESS_H_ */
