#include "processing/effects.h"
#include "processing/output_stages.h"
#include "processing/volumestage.h"
#include <stddef.h>
#include "processing/tone_stages.h"
#include "cabsim_config.h"

#include <string.h>

#include "processing/audio_process.h"
#include "processing/gatestage.h"
#include "processing/compressorstage.h"
#include "processing/powerampstage.h"
#include "processing/phaserstage.h"
#include "processing/flangerstage.h"

#include "module.h"

extern PowerAmpStage amp_stage;

extern GateStage gate_pres;
extern CompressorStage compr;
extern PhaserStage phaser_stage;
extern FlangerStage flanger_stage;
// File offsets are shared by decoding and encoding. Signed fields use two's complement.
int presetOffset(TModuleType type, unsigned field)
{
	static_assert(sizeof(TCabsimConfig) <= 256);
#define FIELD(name) offsetof(TCabsimConfig, name)
	switch(type)
	{
		case RV_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(r_vol), FIELD(r_typ), FIELD(r_time), FIELD(r_size), FIELD(r_dump),
				FIELD(r_lp), FIELD(r_hp), FIELD(r_det), FIELD(r_diff), FIELD(r_pre),
				FIELD(rev_fed), FIELD(rev_nofed), FIELD(rev_tail),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case DL_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(d_vol), FIELD(d_tim_lo), FIELD(d_fed), FIELD(d_lp), FIELD(d_hp),
				FIELD(d_pan), FIELD(dp_vol), FIELD(dp_pan), FIELD(dp_d), FIELD(d_mod),
				FIELD(d_ra), FIELD(d_dir), FIELD(d_tap_t), FIELD(d_tail), FIELD(del_ex_tap),
				FIELD(ear_del_vol), FIELD(ear_del_size),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case FX_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(er_on),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case IR_MODULE:
		{
			static constexpr uint8_t bytes[] = {FIELD(cab_on), FIELD(ir_mix), FIELD(cab_vol)};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case FT_MODULE:
		{
			static constexpr uint8_t bytes[] = {FIELD(lop_on), FIELD(lop), FIELD(hip_on), FIELD(hip)};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case PRESET_LEVEL_MODULE:
			return field == VolumeStage::LEVEL ? FIELD(pres_lev) : -1;
		case PR_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(preamp_on), FIELD(preamp_pos), FIELD(preamp_vol), FIELD(od_vol), FIELD(pr_over_cl),
				FIELD(prc_gain), FIELD(preamp_lo), FIELD(preamp_mi), FIELD(preamp_hi), FIELD(pr_over_cr),
				FIELD(prl_gain), FIELD(od_low), FIELD(od_mid), FIELD(od_high), FIELD(pr_over_ld),
				FIELD(prh_gain), FIELD(ld_low), FIELD(ld_mid), FIELD(ld_high),
			};
			static_assert(sizeof(bytes) == PreampStage::Count);
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case EQ_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(eq_on), FIELD(eq_position), FIELD(eq1), FIELD(eq2), FIELD(eq3),
				FIELD(eq4), FIELD(eq5), FIELD(fr1), FIELD(fr2), FIELD(fr3),
				FIELD(fr4), FIELD(fr5), FIELD(q1), FIELD(q2), FIELD(q3),
				FIELD(q4), FIELD(q5),
			};
			static_assert(sizeof(bytes) == EqStage::Count);
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case PA_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(amp_on), FIELD(a_vol), FIELD(presen_vol), FIELD(amp_slave), FIELD(a_t), FIELD(pr_on),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case NG_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(ga_on), FIELD(ga_th), FIELD(ga_at), FIELD(ga_de),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case CM_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(compr_on), FIELD(c_thr), FIELD(c_rat), FIELD(c_vol), FIELD(c_at),
				FIELD(c_rel),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case FL_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(flan_on), FIELD(fl_mix), FIELD(fl_lfo), FIELD(fl_rat), FIELD(fl_widt),
				FIELD(fl_del), FIELD(fl_fb), FIELD(fl_hpf),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		case PH_MODULE:
		{
			static constexpr uint8_t bytes[] = {
				FIELD(phaz_on), FIELD(ph_mix), FIELD(ph_rate), FIELD(ph_width), FIELD(ph_cent),
				FIELD(ph_fb), FIELD(ph_stag), FIELD(ph_hpf),
			};
			return field < sizeof(bytes) ? bytes[field] : -1;
		}
		default: return -1;
	}
#undef FIELD
}

static void bindModule(TPreset &preset, TModuleDescriptor module, AbstractStage &stage, const TCabsimConfig &config)
{
	const bool volume = module.type == PRESET_LEVEL_MODULE;
	const unsigned slot = volume ? MAX_PRESET_MODULES : preset.moduleCount;
	if(!volume && slot >= MAX_PRESET_MODULES) return;
	const auto *bytes = reinterpret_cast<const unsigned char*>(&config);
	for(unsigned i = 0; i < module.parameterCount; ++i)
	{
		auto &p = module.parameter[i];
		const int offset = presetOffset(module.type, i);
		if(offset < 0) continue;
		int value = p.min < 0 ? int(int8_t(bytes[offset])) : int(bytes[offset]);
		if(module.type == DL_MODULE && i == DelayStage::Time) value |= config.d_tim_hi << 8;
		if(module.type == FX_MODULE)
			value = EffectsStage::mode(config.er_on || config.FX == 2 || config.FX_typ, config.fx_type);
		p.value = value < p.min ? p.min : value > p.max ? p.max : value;
	}
	auto &destination = volume ? preset.presetVolume : preset.module[preset.moduleCount++];
	destination = module;
	moduleRuntime[slot].descriptor = &destination;
	moduleRuntime[slot].stage = &stage;
}
void loadCabsimConfig(TPreset& preset, const TCabsimConfig& config)
{

	memset(&preset, 0, sizeof(preset));

	strncpy(preset.name, "CabSim", sizeof(preset.name) - 1);
	strncpy(preset.author, "AMT", sizeof(preset.author) - 1);
	preset.moduleCount = 0;

	uint8_t moduleId = 0;

	for(uint8_t i=0; i<PRESET_RUNTIME_COUNT; i++)
	{
		moduleRuntime[i].expressionMask = moduleRuntime[i].modulationMask = 0;
		moduleRuntime[i].stage = nullptr;
		moduleRuntime[i].descriptor = nullptr;
	}

	bindModule(preset, makeNoiseGateModule(moduleId++, 0, MONO_CHANNEL), gate_pres, config);
	bindModule(preset, makeCompressorModule(moduleId++, 0, MONO_CHANNEL), compr, config);
	bindModule(preset, makePhaserModule(moduleId++, 0, MONO_CHANNEL), phaser_stage, config);
	bindModule(preset, makeFlangerModule(moduleId++, 0, MONO_CHANNEL), flanger_stage, config);
	bindModule(preset, makePreampModule(moduleId++, 0, MONO_CHANNEL), preampStage, config);
	bindModule(preset, makeAmpModule(moduleId++, 0, MONO_CHANNEL), amp_stage, config);
	bindModule(preset, makeCabModule(moduleId++, 0, MONO_CHANNEL), cabinet, config);
	bindModule(preset, makeEqModule(moduleId++, 0, MONO_CHANNEL), eqStage, config);
	bindModule(preset, makeReverbModule(moduleId++, 0, MONO_CHANNEL), reverbStage, config);
	bindModule(preset, makeDelayModule(moduleId++, 0, MONO_CHANNEL), delayStage, config);
	bindModule(preset, makeFilterModule(moduleId++), filters, config);
	bindModule(preset, makeEffectsModule(moduleId++), effectsStage, config);
	bindModule(preset, makePresetLevelModule(MAX_PRESET_MODULES), presetLevel, config);
}
