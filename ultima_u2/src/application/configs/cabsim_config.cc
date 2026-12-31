#include "preset_bytes.h"
#include "footswitch.h"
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

// The slot order is part of U2 V1. Decoding a candidate never changes live bindings.
static void layout(TPreset &preset, bool attach)
{
	uint8_t moduleId = 0;
	auto slot = [&](TModuleDescriptor module, AbstractStage &stage)
	{
		const auto index = unsigned(module.moduleId);
		auto &data = index == MAX_PRESET_MODULES ? preset.presetVolume : preset.module[index];
		if(attach)
		{
			auto &runtime = moduleRuntime[index];
			runtime.expressionMask = runtime.modulationMask = 0;
			runtime.descriptor = &data;
			runtime.stage = &stage;
		}
		else data = module;
	};
	slot(makeNoiseGateModule(moduleId++, 0, MONO_CHANNEL), gate_pres);
	slot(makeCompressorModule(moduleId++, 0, MONO_CHANNEL), compr);
	slot(makePhaserModule(moduleId++, 0, MONO_CHANNEL), phaser_stage);
	slot(makeFlangerModule(moduleId++, 0, MONO_CHANNEL), flanger_stage);
	slot(makePreampModule(moduleId++, 0, MONO_CHANNEL), preampStage);
	slot(makeAmpModule(moduleId++, 0, MONO_CHANNEL), amp_stage);
	slot(makeCabModule(moduleId++, 0, MONO_CHANNEL), cabinet);
	slot(makeEqModule(moduleId++, 0, MONO_CHANNEL), eqStage);
	slot(makeReverbModule(moduleId++, 0, MONO_CHANNEL), reverbStage);
	slot(makeDelayModule(moduleId++, 0, MONO_CHANNEL), delayStage);
	slot(makeFilterModule(moduleId++), filters);
	slot(makeEffectsModule(moduleId++), effectsStage);
	slot(makePresetLevelModule(MAX_PRESET_MODULES), presetLevel);
}

void initializePreset(TPreset &preset)
{
	preset = {};
	preset.moduleCount = MAX_PRESET_MODULES;
	layout(preset, false);
}

void attachPreset(TPreset &preset)
{
	layout(preset, true);
}

namespace
{
struct LegacyAssignment { uint8_t value, owner; };
constexpr LegacyAssignment legacyAssignments[] = {
	{Ng, sel_ng},
	{Ng_th, sel_ng_th},
	{Compres, sel_compr},
	{Phaz, sel_ph},
	{Flang, sel_fl},
	{Pr, sel_pr},
	{reamp_mod_, sel_preamp_mod_},
	{Preampgain, sel_cl_gain},
	{Cl_volum, sel_cl_vol},
	{Pr_low, sel_cl_low},
	{Pr_mid, sel_cl_mid},
	{Pr_hi, sel_cl_hi},
	{Cranch_gain, sel_cr_gain},
	{Od_vol, sel_dr_vol},
	{Od_low, sel_dr_low},
	{Od_mid, sel_dr_mid},
	{Od_hi, sel_dr_hi},
	{Lid_gain, sel_lid_gain},
	{Lid_vol, sel_lid_vol},
	{Lid_low, sel_lid_low},
	{Lid_mid, sel_lid_mid},
	{Lid_hig, sel_lid_hig},
	{Amp, sel_amp},
	{Amp_volum, sel_amp_vol},
	{Amp_slave, sel_amp_sl},
	{Amp_presence, sel_amp_pres},
	{Cab, sel_cabsim},
	{Equa, sel_eq},
	{LPF, sel_lopass},
	{HPF, sel_hipass},
	{Presenc, sel_pres},
	{FX, sel_eff},
	{FX_typ, sel_eff_t},
	{Del_volume, sel_del_v},
	{Ear_volume, set_ear_v},
	{Rev_volume, sel_rev_v},
	{Tu, sel_tu},
};
static_assert(sizeof(legacyAssignments)/sizeof(*legacyAssignments) == switchCount);

void importAssignments(TPreset &preset, const uint8_t *bytes)
{
	preset.internalSwitch = bytes[ifs_type] & 3;
	for(unsigned i = 0; i < switchCount; ++i)
	{
		const auto &item = assignments[i];
		const auto &offset = legacyAssignments[i];
		const auto owner = bytes[offset.owner];
		const auto first = bytes[offset.value];
		const uint8_t second = item.options ? 0 : bytes[offset.value+1];
		if(owner > 5 || first > 127 || second > 127 || (item.options && first >= item.count)) continue;
		preset.switches[i] = {owner, {first, second}};
	}
	for(unsigned i = 0; i < expressionCount; ++i)
		for(unsigned end = 0; end < 2; ++end)
		{
			auto value = bytes[ex_pr_lo + i*2 + end];
			preset.expression[i][end] = value > 127 ? 127 : value;
		}
}

}

void importLegacy(TPreset &preset, const TCabsimConfig &config)
{
	initializePreset(preset);
	const auto *bytes = reinterpret_cast<const unsigned char*>(&config);
	for(unsigned slot = 0; slot < PRESET_RUNTIME_COUNT; ++slot)
	{
		auto &module = slot == MAX_PRESET_MODULES ? preset.presetVolume : preset.module[slot];
		for(unsigned i = 0; i < module.parameterCount; ++i)
		{
			const auto &spec = module.spec(i);
			const int offset = presetOffset(module.type, i);
			if(offset < 0) continue;
			int value = spec.min < 0 ? int(int8_t(bytes[offset])) : int(bytes[offset]);
			if(module.type == DL_MODULE && i == DelayStage::Time) value |= config.d_tim_hi << 8;
			if(module.type == FX_MODULE)
				value = EffectsStage::mode(config.er_on || config.FX == 2 || config.FX_typ, config.fx_type);
			module.parameter[i].value = value < spec.min ? spec.min : value > spec.max ? spec.max : value;
		}
	}
	importAssignments(preset, bytes);
}
