#include "volumestage.h"

#include "processing/audio_process.h"

void VolumeStage::process(float* sampleL, float* sampleR)
{
	for(uint8_t i = 0; i < audioBlockSize; i++)
	{
		sampleL[i] *= m_volumeLevel;
		sampleR[i] *= m_volumeLevel;
	}
}

void VolumeStage::prepareParams(const TModuleDescriptor &module, uint32_t)
{
	pending.enabled = module.parameter[ENABLED].value;
	float normalized = module.parameter[LEVEL].value / 127.0f;
	pending.level = normalized * normalized;
}

void VolumeStage::applyParams(uint32_t)
{
	m_volumeLevel = pending.enabled ? pending.level : 1.0f;
}
