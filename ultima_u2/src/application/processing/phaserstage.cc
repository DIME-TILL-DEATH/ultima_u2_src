#include "phaserstage.h"

#include "init.h"
#include "math.h"

PhaserStage::PhaserStage()
{
	for(uint8_t i = 0; i < 14; ++i)
		m_buffer[i] = 0.0f;
	m_phase = 0.0f;
	m_prev = 0.0f;
	m_mix = 0.25f;
	m_rate = 0.0001f;
	m_width = 0.7f;
	m_center = 0.98f;
	m_feedback = 0.0f;
	m_hpf = 20.0f;
	m_stages = 3;
}

void PhaserStage::process(float* sampleL, float* sampleR)
{
	if(!m_enabled) return;

	for(uint8_t i = 0; i < audioBlockSize; ++i)
	{
		float in = sampleL[i];
		float hp = in;

		// Filter object
//		if(m_hpf > 0.0f)
//		{
//			float omega = 2.0f * kPi * m_hpf / AbstractStage::fs;
//			float alpha = fast_sinf(omega) / (2.0f * 0.7071f);
//			float b0 =  (1.0f + fast_cosf(omega)) * 0.5f;
//			float b1 = -(1.0f + fast_cosf(omega));
//			float b2 =  (1.0f + fast_cosf(omega)) * 0.5f;
//			float a1 = -2.0f * fast_cosf(omega);
//			float a2 = 1.0f - 2.0f * alpha;
//			float out = b0 * hp + b1 * m_buffer[0] + b2 * m_buffer[1] - a1 * m_buffer[2] - a2 * m_buffer[3];
//			m_buffer[1] = m_buffer[0];
//			m_buffer[0] = hp;
//			m_buffer[3] = m_buffer[2];
//			m_buffer[2] = out;
//			hp = out;
//		}

		m_phase += m_rate;
		if(m_phase >= 1.0f)
			m_phase = 0.0f;

		float phase = (m_phase < 0.5f) ? 2.0f * m_phase * m_width : 2.0f * (1.0f - m_phase) * m_width;

		float mod = m_center - (phase * phase * 0.99f);
		if(mod > 0.99f) mod = 0.99f;
		if(mod < 0.0f) mod = 0.0f;

		// A serial phaser with 7 all-pass stages is only stable while each
		// stage coefficient stays safely below 1.0. With wide modulation and a
		// high center value, k approaches 1 and the cascade becomes self-oscillating.
		// Keep the effect audible without allowing the state feedback to explode.
		const float maxAllpassCoeff = 0.75f;
		if(mod > maxAllpassCoeff)
			mod = maxAllpassCoeff;

		const float maxFeedback = 0.75f;
		float feedback = m_feedback;
		if(feedback > maxFeedback)
			feedback = maxFeedback;
		if(feedback < -maxFeedback)
			feedback = -maxFeedback;

		m_buffer[13] = hp + m_prev * feedback;
		m_buffer[11] = m_buffer[13] * -mod + m_buffer[12];
		m_buffer[12] = m_buffer[11] * mod + m_buffer[13];

		for(int stage = 0; stage < m_stages; ++stage)
		{
			m_buffer[13] = m_buffer[11];
			float stageIn = m_buffer[stage];
			float stageOut = m_buffer[13] * -mod + stageIn;
			m_prev = m_buffer[11] = stageOut;
			m_buffer[stage] = stageOut * mod + m_buffer[13];
		}

		sampleL[i] = in + m_buffer[11] * m_mix;

		if(sampleR != nullptr)
			sampleR[i] = sampleL[i] + m_buffer[11] * m_mix;
	}
}

void PhaserStage::updateParams(const TModuleDescriptor* module)
{
	if(module == nullptr) return;

	m_enabled = module->parameter[ENABLED].value != 0;
	m_mix = module->parameter[MIX].value * (1.0f / 127.0f);
	m_rate = powf(module->parameter[RATE].value, 2.0f) * (0.0001f / powf(127.0f, 2.0f));
	m_center = fast_powf((127.0f - module->parameter[CENTER].value), 0.1f) * (0.99f / fast_powf(127.0f, 0.1f));
	m_width = module->parameter[WIDTH].value * (1.0f / 127.0f);
	m_feedback = sqrt_f32_main(module->parameter[FEEDBACK].value) * (0.9f / sqrt_f32_main(127.0f));

	const uint8_t phas_stag_type[4] = { 3, 5, 7 };
	m_stages = phas_stag_type[module->parameter[STAGES].value];

	m_hpf = module->parameter[HPF].value * (980.0f / 127.0f) + 20.0f;

	for(uint8_t i = 0; i < 14; ++i)
		m_buffer[i] = 0.0f;
	m_prev = 0.0f;
	m_phase = 0.0f;
}
