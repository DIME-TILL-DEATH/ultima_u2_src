#include "powerampstage.h"

#include "amp_imp.h"
#include "filt.h"

PowerAmpStage::PowerAmpStage()
{
	m_master = 1.0f;
	m_level = 0.01f;
	m_type = 0;
	for(uint8_t i = 0; i < num_tab_amp + AbstractStage::audioBlockSize - 1; ++i)
		m_stateAmp[i] = 0.0f;
	arm_fir_init_f32(&m_ampInst, num_tab_amp, m_coefAmp[activeBank], m_stateAmp, AbstractStage::audioBlockSize);
	arm_biquad_cascade_df1_init_f32(&m_presenceInst, presence_stage, m_coeffPresen, m_stagePresen);

	m_coefAmp[activeBank][num_tab_amp - 1] = 1.0f;
}

void PowerAmpStage::process(float* sampleL, float* sampleR)
{
	if(!m_enabled) return;

	for(uint8_t i = 0; i < audioBlockSize; ++i)
		sampleL[i] = soft_clip_amp(sampleL[i] * m_master) * m_level;

	if(m_type > 0)
	{
		arm_fir_f32(&m_ampInst, sampleL, AbstractStage::dsp_scratch, AbstractStage::audioBlockSize);
		for(uint8_t i = 0; i < audioBlockSize; ++i)
			sampleL[i] = AbstractStage::dsp_scratch[i] * 0.6f;
	}

	if(m_presenceEnabled)
	{
		arm_biquad_cascade_df1_f32(&m_presenceInst, sampleL, dsp_scratch, audioBlockSize);
		arm_copy_f32(dsp_scratch, sampleL, audioBlockSize);
	}

	if(sampleR != nullptr)
	{
		for(uint8_t i = 0; i < audioBlockSize; ++i)
			sampleR[i] = sampleL[i];
	}
}

void PowerAmpStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	if(mask & (1u << PRESENCE_ENABLED)) pending.presence = p[PRESENCE_ENABLED].value;
	if(mask & (1u << ENABLED)) pending.enabled = p[ENABLED].value;
	if(mask & (1u << MASTER)) pending.master = powf(p[MASTER].value, 2.0f) * (20.0f / powf(127.0f, 2.0f)) + 1.0f;
	if(mask & (1u << LEVEL)) pending.level = powf(p[LEVEL].value, 4.0f) * (0.99f / powf(127.0f, 4.0f)) + 0.01f;
	if(mask & (1u << PRESENCE)) set_shelf(p[PRESENCE].value * (31.0f / 127.0f), pending.shelf);
	if(!(mask & (1u << TYPE))) return;

	static const float *const models[] = {
		nullptr, PP_6L6, PP_EL34, SE_6L6, SE_EL34, tc_1, fender, jcm800,
		lc50, mes_vint, mes_mod, Pr0_Re0_5150, Pr5_Re5_5150, Pr8_Re7_5150, Pr9_Re8_5150
	};
	unsigned type = p[TYPE].value;
	pending.type = type < sizeof(models) / sizeof(*models) ? type : 0;
	const float *source = models[pending.type];
	for(unsigned i = 0; i < num_tab_amp; ++i)
		m_coefAmp[activeBank ^ 1][num_tab_amp - 1 - i] = source ? source[i] : float(i == 0);
}

void PowerAmpStage::applyParams(uint32_t mask)
{
	m_enabled = pending.enabled;
	m_presenceEnabled = pending.presence;
	m_master = pending.master;
	m_level = pending.level;
	if(mask & (1u << PRESENCE)) memcpy(m_coeffPresen, pending.shelf, sizeof(m_coeffPresen));
	if(mask & (1u << TYPE))
	{
		m_type = pending.type;
		activeBank ^= 1;
		arm_fir_init_f32(&m_ampInst, num_tab_amp, m_coefAmp[activeBank], m_stateAmp, audioBlockSize);
	}
}

float PowerAmpStage::soft_clip_amp(float in)
{
	float aaa = fabsf(in);
	if(aaa < 0.1618f)
		aaa *= 4.294115f;
	else
		aaa = 0.81f * ((aaa - 0.11f) / (fabsf(aaa - 0.11f) + 0.033f)) + 0.2f;
	if(in < 0.0f)
		in = -aaa;
	else
		in = aaa;
	return in;
}
