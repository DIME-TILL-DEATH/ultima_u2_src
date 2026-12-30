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
		TYPE,
		PRESENCE_ENABLED
	};


	void process(float* sampleL, float* sampleR) override;
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;

private:
	static constexpr uint8_t num_tab_amp = 128;
	struct
	{
		bool enabled, presence;
		float master, level, shelf[5];
		uint8_t type;
	} pending{};

	static constexpr uint8_t presence_stage = 1;

	arm_fir_instance_f32 m_ampInst;
	arm_biquad_casd_df1_inst_f32 m_presenceInst;

	float m_coefAmp[2][num_tab_amp]{};
	uint8_t activeBank = 0;
	float m_stateAmp[num_tab_amp + AbstractStage::audioBlockSize - 1];
	float m_master{1.0f};
	float m_level{0.01f};

	float m_coeffPresen[presence_stage * 5];
	float m_stagePresen[presence_stage * 4];

	uint8_t m_type{0};
	bool m_presenceEnabled = false;

	static float soft_clip_amp(float in);
};

#endif /* _POWERAMPSTAGE_H_ */
