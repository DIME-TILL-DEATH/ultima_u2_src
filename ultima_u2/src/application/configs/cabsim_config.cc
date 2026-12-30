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

static void setParameterValue(TModuleDescriptor& module, uint8_t index, int16_t value)
{
	if (index >= module.parameterCount)
	{
		return;
	}
	module.parameter[index].value = value;
}

static void applyCabValues(TModuleDescriptor& module, const TCabsimConfig& config)
{
	setParameterValue(module, 0, config.cab_on ? 1 : 0);
	setParameterValue(module, 1, config.ir_mix);
	setParameterValue(module, 2, config.cab_vol);
}

static void applyReverbValues(TModuleDescriptor& module, const TCabsimConfig& config)
{
	setParameterValue(module, 0, config.er_on && config.fx_type);
	setParameterValue(module, 1, config.r_vol);
	setParameterValue(module, 2, config.r_typ);
	setParameterValue(module, 3, config.r_time);
	setParameterValue(module, 4, config.r_size);
	setParameterValue(module, 5, config.r_dump);
	setParameterValue(module, 6, config.r_lp);
	setParameterValue(module, 7, config.r_hp);
	setParameterValue(module, 8, config.r_det);
	setParameterValue(module, 9, config.r_diff);
	setParameterValue(module, 10, config.r_pre);
	setParameterValue(module, 11, config.rev_tail);
	setParameterValue(module, 12, config.rev_fed);
	setParameterValue(module, 13, config.rev_nofed);
}

static void applyDelayValues(TModuleDescriptor& module, const TCabsimConfig& config)
{
	setParameterValue(module, 0, config.er_on && !config.fx_type);
	setParameterValue(module, 1, config.d_vol);
	setParameterValue(module, 2, config.d_fed);
	setParameterValue(module, 3, config.d_lp);
	setParameterValue(module, 4, config.d_hp);
	setParameterValue(module, 5, config.d_pan);
	setParameterValue(module, 6, config.dp_vol);
	setParameterValue(module, 7, config.dp_pan);
	setParameterValue(module, 8, config.dp_d);
	setParameterValue(module, 9, config.d_mod);
	setParameterValue(module, 10, config.d_ra);
	setParameterValue(module, 11, config.d_dir);
	setParameterValue(module, 12, config.d_tap_t);
	setParameterValue(module, 13, config.d_tail);
	const int ms = (config.d_tim_hi << 8) | config.d_tim_lo;
	const auto &time = module.parameter[14];
	setParameterValue(module, 14, ms < time.min ? time.min : ms > time.max ? time.max : ms);
}

static void addModule(TPreset& preset, const TModuleDescriptor& module)
{
	if (preset.moduleCount >= MAX_PRESET_MODULES)
	{
		return;
	}

	preset.module[preset.moduleCount++] = module;
}

extern PowerAmpStage amp_stage;

static void addCab(TPreset& preset, uint8_t moduleId, const TCabsimConfig& config)
{
	TModuleDescriptor cab = makeCabModule(moduleId, 0, MONO_CHANNEL);
	applyCabValues(cab, config);
	addModule(preset, cab);
}

extern GateStage gate_pres;
extern CompressorStage compr;
static void addReverb(TPreset& preset, uint8_t moduleId, const TCabsimConfig& config)
{
	TModuleDescriptor rev = makeReverbModule(moduleId, 0, MONO_CHANNEL);
	applyReverbValues(rev, config);
	addModule(preset, rev);
}

static void addDelay(TPreset& preset, uint8_t moduleId, const TCabsimConfig& config)
{
	TModuleDescriptor del = makeDelayModule(moduleId, 0, MONO_CHANNEL);
	applyDelayValues(del, config);
	addModule(preset, del);
}

extern PhaserStage phaser_stage;
extern FlangerStage flanger_stage;
// File offsets are shared by decoding and encoding. Signed fields use two's complement.
int presetOffset(TModuleType type, unsigned field)
{
	static_assert(sizeof(TCabsimConfig) <= 256);
#define FIELD(name) offsetof(TCabsimConfig, name)
	switch(type)
	{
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
				FIELD(amp_on), FIELD(a_vol), FIELD(presen_vol), FIELD(amp_slave), FIELD(a_t),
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
	const unsigned slot = preset.moduleCount;
	if(slot >= MAX_PRESET_MODULES) return;
	const auto *bytes = reinterpret_cast<const unsigned char*>(&config);
	for(unsigned i = 0; i < module.parameterCount; ++i)
	{
		auto &p = module.parameter[i];
		const int offset = presetOffset(module.type, i);
		if(offset < 0) continue;
		int value = p.min < 0 ? int(int8_t(bytes[offset])) : int(bytes[offset]);
		p.value = value < p.min ? p.min : value > p.max ? p.max : value;
	}
	addModule(preset, module);
	moduleRuntime[slot].descriptor = &preset.module[slot];
	moduleRuntime[slot].stage = &stage;
}
void loadCabsimConfig(TPreset& preset, const TCabsimConfig& config)
{

	memset(&preset, 0, sizeof(preset));

	strncpy(preset.name, "CabSim", sizeof(preset.name) - 1);
	strncpy(preset.author, "AMT", sizeof(preset.author) - 1);
	preset.moduleCount = 0;

	uint8_t moduleId = 0;

	for(uint8_t i=0; i<MAX_PRESET_MODULES; i++)
	{
		moduleRuntime[i].stage = nullptr;
		moduleRuntime[i].descriptor = nullptr;
	}

	bindModule(preset, makeNoiseGateModule(moduleId++, 0, MONO_CHANNEL), gate_pres, config);
	bindModule(preset, makeCompressorModule(moduleId++, 0, MONO_CHANNEL), compr, config);
	bindModule(preset, makePhaserModule(moduleId++, 0, MONO_CHANNEL), phaser_stage, config);
	bindModule(preset, makeFlangerModule(moduleId++, 0, MONO_CHANNEL), flanger_stage, config);
	bindModule(preset, makePreampModule(moduleId++, 0, MONO_CHANNEL), preampStage, config);
	bindModule(preset, makeAmpModule(moduleId++, 0, MONO_CHANNEL), amp_stage, config);
	addCab(preset, moduleId++, config);
	bindModule(preset, makeEqModule(moduleId++, 0, MONO_CHANNEL), eqStage, config);
	addReverb(preset, moduleId++, config);
	addDelay(preset, moduleId++, config);
}
