#ifndef _POWERAMPSTAGE_H_
#define _POWERAMPSTAGE_H_

#include "abstractstage.h"

#include "init.h"
#include "arm_math.h"

class PowerAmpStage : public AbstractStage
{
public:
	PowerAmpStage();
	~PowerAmpStage() {};

	enum Parameters
	{
		ENABLED = 0,
		MASTER,
		PRESENCE,
		LEVEL,
		TYPE
	};

	void setType(uint8_t type);
	void process(float* sampleL, float* sampleR) override;
	void updateParams(const TModuleDescriptor* module) override;

private:
	static constexpr uint8_t num_tab_amp = 128;
	static constexpr uint8_t presence_stage = 1;

	arm_fir_instance_f32 m_ampInst;
	arm_biquad_casd_df1_inst_f32 m_presenceInst;

	float m_coefAmp[num_tab_amp];
	float m_stateAmp[num_tab_amp + AbstractStage::audioBlockSize - 1];
	float m_master{1.0f};
	float m_level{0.01f};

	float m_coeffPresen[presence_stage * 5];
	float m_stagePresen[presence_stage * 4];

	uint8_t m_type{0};

	static float soft_clip_amp(float in);
};

#endif /* _POWERAMPSTAGE_H_ */
