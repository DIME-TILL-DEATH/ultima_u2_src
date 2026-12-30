#pragma once
#include "abstractstage.h"

class VolumeStage final : public AbstractStage
{
public:
	enum Parameters { LEVEL };
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;
	static float scale(float value) { return value * value / (127.f * 127.f); }
	float blockGain(bool muted)
	{
		return muted ? 0.f : active;
	}
private:
	float pending = 0.f, active = 0.f;
};

extern VolumeStage presetLevel, masterOutput;
