#include "flangerstage.h"

#include "init.h"
#include "math.h"

float FlangerStage::s_buffer[2048] __attribute__((section(".itcm_data")));

FlangerStage::FlangerStage()
{
	for(uint16_t i = 0; i < 2048; ++i)
		s_buffer[i] = 0.0f;
	m_mix = 0.5f;
	m_rate = 0.0001f;
	m_width = 512.0f;
	m_delay = 256.0f;
	m_feedback = 0.0f;
	m_hpf = 20.0f;
	m_type = 0;
	m_phase = 0.0f;
	m_accum = 0.0f;
	m_pos = 0;
	m_dry = 1.0f;
}

void FlangerStage::process(float* sampleL, float* sampleR)
{
	if(!m_enabled) return;

	for(uint8_t i = 0; i < audioBlockSize; ++i)
	{
		float in = sampleL[i];
		float filtered = in;

//		if(m_hpf > 0.0f)
//		{
//			float omega = 2.0f * kPi * m_hpf / AbstractStage::fs;
//			float alpha = fast_sinf(omega) / (2.0f * 0.7071f);
//			float b0 =  (1.0f + fast_cosf(omega)) * 0.5f;
//			float b1 = -(1.0f + fast_cosf(omega));
//			float b2 =  (1.0f + fast_cosf(omega)) * 0.5f;
//			float a1 = -2.0f * fast_cosf(omega);
//			float a2 = 1.0f - 2.0f * alpha;
//			float out = b0 * filtered + b1 * s_buffer[0] + b2 * s_buffer[1] - a1 * s_buffer[2] - a2 * s_buffer[3];
//			s_buffer[1] = s_buffer[0];
//			s_buffer[0] = filtered;
//			s_buffer[3] = s_buffer[2];
//			s_buffer[2] = out;
//			filtered = out;
//		}

		if(m_type == 2)
			m_phase += m_rate * 0.3f;
		else
			m_phase += m_rate;
		if(m_phase > 1.0f)
			m_phase = 0.0f;

		s_buffer[2047 - m_pos] = filtered + m_accum * m_feedback;
		float s0 = 0.0f;
		if(m_type)
		{
			s0 = fast_sinf(m_phase * 2.0f * kPi) * 0.5f + 0.5f;
		}
		else
		{
			s0 = m_phase * 2.0f;
			if(s0 > 1.0f)
				s0 = 2.0f - s0;
		}

		float pos = s0 * m_width;
		float frac = pos - floorf(pos);
		uint16_t idx = (uint16_t)pos + (uint16_t)m_delay;
		float delayed = s_buffer[(m_pos + idx) & 0x7ff] * (1.0f - frac) + s_buffer[(m_pos + idx + 1) & 0x7ff] * frac;
		m_accum = delayed;
		--m_pos &= 0x7ff;

		sampleL[i] = in * m_dry + delayed * m_mix;
		if(sampleR != nullptr)
			sampleR[i] = sampleR[i] * m_dry + delayed * m_mix;
	}
}

void FlangerStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	if(mask & (1u << ENABLED)) pending.position = module.parameter[ENABLED].value;
	if(mask & (1u << MIX)) pending.mix = module.parameter[MIX].value * (1.0f / 127.0f);
	if(mask & (1u << TYPE)) pending.type = module.parameter[TYPE].value;
	if(mask & (1u << RATE)) pending.rate = powf(module.parameter[RATE].value, 2.0f) * (0.0001f / powf(127.0f, 2.0f));
	if(mask & (1u << WIDTH)) pending.width = powf(module.parameter[WIDTH].value, 2.0f) * (1023.0f / powf(127.0f, 2.0f));
	if(mask & (1u << DELAY)) pending.delay = module.parameter[DELAY].value * (1024.0f / 127.0f);
	if(mask & (1u << FEEDBACK)) pending.feedback = module.parameter[FEEDBACK].value * (0.9f / 127.0f);
	if(mask & (1u << HPF)) pending.hpf = module.parameter[HPF].value * (980.0f / 127.0f) + 20.0f;
}

void FlangerStage::applyParams(uint32_t mask)
{
	position = pending.position;
	m_enabled = position != 0;
	m_mix = pending.mix;
	m_type = pending.type;
	m_rate = pending.rate;
	m_width = pending.width;
	m_delay = pending.delay;
	m_feedback = pending.feedback;
	m_hpf = pending.hpf;
	// A knob edit must not erase the delay line or restart the LFO.
	if(mask == fullRefresh)
	{
		m_phase = m_accum = 0.0f;
		m_pos = 0;
		m_dry = 1.0f;
		memset(s_buffer, 0, sizeof(s_buffer));
	}
}
