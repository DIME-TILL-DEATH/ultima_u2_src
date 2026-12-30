#include "volumestage.h"
#include "audio_process.h"

VolumeStage presetLevel, masterOutput;
static TModuleDescriptor masterDescriptor = makeMasterLevelModule();
TModuleRuntime masterRuntime{&masterDescriptor, &masterOutput};

void VolumeStage::prepareParams(const TModuleDescriptor &module, uint32_t)
{
	const float value = module.parameter[LEVEL].value;
	pending = scale(value);
}

void VolumeStage::applyParams(uint32_t)
{
	active = pending;
}
