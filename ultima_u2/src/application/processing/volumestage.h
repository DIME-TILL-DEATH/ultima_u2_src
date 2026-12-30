#ifndef VOLUMESTAGE_H_
#define VOLUMESTAGE_H_

#include "abstractstage.h"

class VolumeStage : public AbstractStage
{
public:
	VolumeStage();
	~VolumeStage() {};

	enum Parameters{
		ENABLED = 0,
		LEVEL
	};

	void process(float* sampleL, float* sampleR) override;
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;

private:
	struct
	{
		bool enabled;
		float level;
	} pending{};


	float m_volumeLevel{1.0f};
};

#endif /* VOLUMESTAGE_H_ */
