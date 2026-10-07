#include "phaserstage.h"

#include "init.h"
#include "math.h"

float PhaserStage::s_buffer[14] __attribute__((section(".itcm_data")));

PhaserStage::PhaserStage()
{
	for(uint8_t i = 0; i < 14; ++i)
		s_buffer[i] = 0.0f;

	m_phase = 0.0f;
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
		float in_ph = sampleL[i];

		in_ph = ph_hpf.filt(in_ph);

		m_phase += m_rate;
		if(m_phase >= 1.0f)
			m_phase = 0.0f;

		float actual_phase;
		if(m_phase < 0.5f)
			actual_phase = 2.0f * m_phase * m_width;
		else
			actual_phase = 2.0f * (1.0f - m_phase) * m_width;

		float phaser_mod = actual_phase * (0.99f / 1.0f);
		phaser_mod = m_center - (phaser_mod * phaser_mod);
		if(phaser_mod > 0.99f)
			phaser_mod = 0.99f;
		if(phaser_mod < 0.0f)
			phaser_mod = 0.0f;

		s_buffer[13] = in_ph + m_accum * m_feedback;
		s_buffer[11] = s_buffer[13] * -phaser_mod + s_buffer[12];
		s_buffer[12] = s_buffer[11] * phaser_mod + s_buffer[13];

		for(int i = 0;i < m_stages;i++)
		{
			s_buffer[13] = s_buffer[11];
			m_accum = s_buffer[11] = s_buffer[13] * -phaser_mod + s_buffer[i];
			s_buffer[i] = s_buffer[11] * phaser_mod + s_buffer[13];
		}

		sampleL[i] += s_buffer[11] * m_mix;

		if(sampleR != nullptr) sampleR[i] += s_buffer[11] * m_mix;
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

	const uint8_t phas_stag_type[3] = { 3, 5, 7 };
	m_stages = phas_stag_type[module->parameter[STAGES].value];

	m_hpf = module->parameter[HPF].value * (980.0f / 127.0f) + 20.0f;
}
