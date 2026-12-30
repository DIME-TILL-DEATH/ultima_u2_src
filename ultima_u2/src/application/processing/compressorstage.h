#ifndef _COMPRESSOR_H_
#define _COMPRESSOR_H_

#include "abstractstage.h"

#include "processing/envelope.h"

class CompressorStage: public AbstractStage
{
public:
	~CompressorStage() {};

	enum Parameters
	{
		ENABLED = 0,
		THRESHOLD,
		RATIO,
		VOLUME,
		ATTACK,
		DECAY
	};

	void process(float* sampleL, float* sampleR) override;
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;

private:
	struct
	{
		bool enabled;
		float threshold, ratio, output, attack, release;
	} pending{};

	Envelope m_envelope;
	float m_thres_db, m_outlevel, m_keydB, m_coef_at, m_coef_rel;
	float m_ratio = 1.0f;

};

#endif /* _COMPRESSOR_H_ */
