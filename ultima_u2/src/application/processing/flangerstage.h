#ifndef _FLANGERSTAGE_H_
#define _FLANGERSTAGE_H_

#include "abstractstage.h"

class FlangerStage : public AbstractStage
{
public:
	uint8_t position = 0;
	FlangerStage();
	~FlangerStage() {};

	enum Parameters
	{
		ENABLED = 0,
		MIX,
		TYPE,
		RATE,
		WIDTH,
		DELAY,
		FEEDBACK,
		HPF
	};

	void process(float* sampleL, float* sampleR) override;
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;

private:
	struct
	{
		uint8_t position;
		float mix, rate, width, delay, feedback, hpf;
		uint8_t type;
	} pending{};

	static float s_buffer[2048];

	float m_mix{0.5f};
	float m_rate{0.0001f};
	float m_width{512.0f};
	float m_delay{256.0f};
	float m_feedback{0.0f};
	float m_hpf{20.0f};
	uint8_t m_type{0};
	float m_phase{0.0f};
	float m_accum{0.0f};
	uint16_t m_pos{0};
	float m_dry{1.0f};
};

#endif /* _FLANGERSTAGE_H_ */
