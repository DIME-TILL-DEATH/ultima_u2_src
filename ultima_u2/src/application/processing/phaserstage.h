#ifndef _PHASERSTAGE_H_
#define _PHASERSTAGE_H_

#include "abstractstage.h"
#include "firstorderfilters.h"

class PhaserStage : public AbstractStage
{
public:
	uint8_t position = 0;
	PhaserStage();
	~PhaserStage() {};

	enum Parameters
	{
		ENABLED = 0,
		MIX,
		RATE,
		WIDTH,
		CENTER,
		FEEDBACK,
		STAGES,
		HPF
	};

	void process(float* sampleL, float* sampleR) override;
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;

private:
	struct
	{
		uint8_t position;
		float mix, rate, center, width, feedback, hpf;
		uint8_t stages;
	} pending{};

	FirstOrderFilter hpf;

	static float s_buffer[14];

	float m_mix{0.25f};
	float m_rate{0.0001f};
	float m_width{0.7f};
	float m_center{0.98f};
	float m_feedback{0.0f};
	float m_hpf{20.0f};
	uint8_t m_stages{3};

	float m_phase{0.0f};
	float m_accum{0.0f};
};

#endif /* _PHASERSTAGE_H_ */
