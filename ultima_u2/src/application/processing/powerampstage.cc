#include "powerampstage.h"

#include "amp_imp.h"
#include "filt.h"

PowerAmpStage::PowerAmpStage()
{
	m_master = 1.0f;
	m_level = 0.01f;
	m_type = 0;
	for(uint8_t i = 0; i < num_tab_amp; ++i)
		m_coefAmp[i] = 0.0f;
	for(uint8_t i = 0; i < num_tab_amp + AbstractStage::audioBlockSize - 1; ++i)
		m_stateAmp[i] = 0.0f;
	arm_fir_init_f32(&m_ampInst, num_tab_amp, m_coefAmp, m_stateAmp, AbstractStage::audioBlockSize);
	arm_biquad_cascade_df1_init_f32(&m_presenceInst, presence_stage, m_coeffPresen, m_stagePresen);

	setType(m_type);
}

void PowerAmpStage::setType(uint8_t type)
{
	m_type = type;
	for(int i = 0; i < num_tab_amp; ++i)
		m_coefAmp[i] = 0.0f;

	switch(type)
	{
		case 0:
			m_coefAmp[num_tab_amp - 1] = 1.0f;
			for(int i = 0; i < num_tab_amp - 1; ++i)
				m_coefAmp[i] = 0.0f;
			break;
		case 1: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = PP_6L6[i]; break;
		case 2: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = PP_EL34[i]; break;
		case 3: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = SE_6L6[i]; break;
		case 4: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = SE_EL34[i]; break;
		case 5: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = tc_1[i]; break;
		case 6: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = fender[i]; break;
		case 7: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = jcm800[i]; break;
		case 8: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = lc50[i]; break;
		case 9: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = mes_vint[i]; break;
		case 10: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = mes_mod[i]; break;
		case 11: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = Pr0_Re0_5150[i]; break;
		case 12: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = Pr5_Re5_5150[i]; break;
		case 13: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = Pr8_Re7_5150[i]; break;
		case 14: for(int i = 0; i < num_tab_amp; ++i) m_coefAmp[num_tab_amp - 1 - i] = Pr9_Re8_5150[i]; break;
		default:
			m_coefAmp[num_tab_amp - 1] = 1.0f;
			break;
	}

	arm_fir_init_f32(&m_ampInst, num_tab_amp, m_coefAmp, m_stateAmp, AbstractStage::audioBlockSize);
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

	arm_biquad_cascade_df1_f32(&m_presenceInst, sampleL, AbstractStage::dsp_scratch, AbstractStage::audioBlockSize );
	arm_copy_f32(AbstractStage::dsp_scratch, sampleL, AbstractStage::audioBlockSize );

	if(sampleR != nullptr)
	{
		for(uint8_t i = 0; i < audioBlockSize; ++i)
			sampleR[i] = sampleL[i];
	}
}

void PowerAmpStage::updateParams(const TModuleDescriptor* module)
{
	if(module == nullptr) return;

	m_enabled = module->parameter[PowerAmpStage::ENABLED].value;
	m_master = powf(module->parameter[PowerAmpStage::MASTER].value, 2.0f) * (20.0f / powf(127.0f, 2.0f)) + 1.0f;
	m_level = powf(module->parameter[PowerAmpStage::LEVEL].value, 4.0f) * (0.99f / powf(127.0f, 4.0f)) + 0.01f;

	setType(module->parameter[PowerAmpStage::TYPE].value);
	set_shelf(module->parameter[PowerAmpStage::PRESENCE].value * (31.0f / 127.0f), m_coeffPresen);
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
