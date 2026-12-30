#include <initializer_list>
#include "processing/audio_process.h"
#include "processing/output_stages.h"
#include "processing/powerampstage.h"
#include "preset_io.h"
#include "processing/tone_stages.h"
#include "footswitch.h"

#include "gui.h"
#include "init.h"

#include "processing/effects.h"
#include "processing/volumestage.h"

using P = PreampStage;
using PA = PowerAmpStage;

const char* const toggle[] = { "Off Off", "Off On ", "On  Off" };
const char* const position[] = { "Off Off", "Off Pre", "Pre Off", "Off Pst", "Pst Off" };
const char* const models[] = { "Off Off", " 1   2 ", " 1   3 ", " 2   1 ", " 3   1 ", " 2   3 ", " 3   2 " };
const char* const effects[] = { "Off Off", "DL  RV ", "RV  DL " };
const char* const preamps[] =
{
	"Off Off", "Off CL ", "CL  Off", "Off CR ", "CR  Off", "Off LD ", "LD  Off",
	"CL  CR ", "CR  CL ", "CL  LD ", "LD  CL ", "CR  LD ", "LD  CR"
};

const Assignment assignments[] =
{
	{ "NG", Ng, sel_ng, NG_MODULE, 0, toggle, 3 },
	{ "NG THR", Ng_th, sel_ng_th, NG_MODULE, 1 },
	{ "CM", Compres, sel_compr, CM_MODULE, 0, toggle, 3 },
	{ "PH", Phaz, sel_ph, PH_MODULE, 0, position, 5 },
	{ "FL", Flang, sel_fl, FL_MODULE, 0, position, 5 },
	{ "PR Type", Pr, sel_pr, PR_MODULE, P::Mode, preamps, 13 },
	{ "PR Model", reamp_mod_, sel_preamp_mod_, PR_MODULE, P::Model, models, 7 },
	{ "PR CL Gain", Preampgain, sel_cl_gain, PR_MODULE, P::Clean + P::Gain },
	{ "PR CL Volum", Cl_volum, sel_cl_vol, PR_MODULE, P::CleanVolume },
	{ "PR CL Low", Pr_low, sel_cl_low, PR_MODULE, P::Clean + P::Low },
	{ "PR CL Mid ", Pr_mid, sel_cl_mid, PR_MODULE, P::Clean + P::Mid },
	{ "PR CL High ", Pr_hi, sel_cl_hi, PR_MODULE, P::Clean + P::High },
	{ "PR CR Gain", Cranch_gain, sel_cr_gain, PR_MODULE, P::Crunch + P::Gain },
	{ "PR CR Volum", Od_vol, sel_dr_vol, PR_MODULE, P::DriveVolume },
	{ "PR CR Low", Od_low, sel_dr_low, PR_MODULE, P::Crunch + P::Low },
	{ "PR CR Mid ", Od_mid, sel_dr_mid, PR_MODULE, P::Crunch + P::Mid },
	{ "PR CR High ", Od_hi, sel_dr_hi, PR_MODULE, P::Crunch + P::High },
	{ "PR LD Gain", Lid_gain, sel_lid_gain, PR_MODULE, P::Lead + P::Gain },
	{ "PR LD Volum", Lid_vol, sel_lid_vol, PR_MODULE, P::DriveVolume },
	{ "PR LD Low", Lid_low, sel_lid_low, PR_MODULE, P::Lead + P::Low },
	{ "PR LD Mid ", Lid_mid, sel_lid_mid, PR_MODULE, P::Lead + P::Mid },
	{ "PR LD High ", Lid_hig, sel_lid_hig, PR_MODULE, P::Lead + P::High },
	{ "PA", Amp, sel_amp, PA_MODULE, 0, toggle, 3 },
	{ "PA Volume", Amp_volum, sel_amp_vol, PA_MODULE, PA::MASTER },
	{ "PA Slave", Amp_slave, sel_amp_sl, PA_MODULE, PA::LEVEL },
	{ "PA Presnc ", Amp_presence, sel_amp_pres, PA_MODULE, PA::PRESENCE },
	{ "IR CabSim", Cab, sel_cabsim, IR_MODULE, 0, toggle, 3 },
	{ "EQ", Equa, sel_eq, EQ_MODULE, 0, toggle, 3 },
	{ "LPF", LPF, sel_lopass, FT_MODULE, FilterStage::LP_SLOPE, toggle, 3 },
	{ "HPF", HPF, sel_hipass, FT_MODULE, FilterStage::HP_SLOPE, toggle, 3 },
	{ "Presence", Presenc, sel_pres, PA_MODULE, PA::PRESENCE_ENABLED, toggle, 3 },
	{ "DL/RV", FX, sel_eff, FX_MODULE, 0, toggle, 3 },
	{ "DL/RV Type", FX_typ, sel_eff_t, FX_MODULE, 0, effects, 3 },
	{ "DL Volume", Del_volume, sel_del_v, DL_MODULE, DelayStage::Volume },
	{ "ER Volume", Ear_volume, set_ear_v, DL_MODULE, DelayStage::EarlyVolume },
	{ "RV Volume", Rev_volume, sel_rev_v, RV_MODULE, ReverbStage::Volume },
	{ "Tuner", Tu, sel_tu, UNKNOWN_MODULE, 0, toggle, 2 }
};

namespace
{
struct Target { TModuleType type; unsigned field; };
constexpr Target pedalTargets[] = {
	{PRESET_LEVEL_MODULE, VolumeStage::LEVEL}, {PR_MODULE, P::CleanVolume}, {PR_MODULE, P::DriveVolume},
	{PA_MODULE, PA::MASTER}, {PA_MODULE, PA::LEVEL}, {PA_MODULE, PA::PRESENCE}
};

void selectValue(const Assignment &item, int value)
{
	if(auto *r = presetRuntime(item.type))
		setParameter(parameterAddress(*r, item.field), value, ParamSource::Footswitch);
}

void applySwitch(const Assignment &item, bool pressed)
{
	unsigned action = prog_data[item.value];
	if(!item.options)
	{
		auto *r = presetRuntime(item.type);
		if(!r || !(action || prog_data[item.value+1])) return;
		const auto &p = r->descriptor->parameter[item.field];
		modulateParameter(item.type, item.field, prog_data[item.value + pressed] + p.min);
		return;
	}
	if(!action || action >= item.count) return;
	const bool enabled = action & 1 ? pressed : !pressed;
	switch(item.value)
	{
		case Pr:
		{
			static constexpr uint8_t pairs[][2] = {
				{0,1}, {1,0}, {0,2}, {2,0}, {0,3}, {3,0},
				{1,2}, {2,1}, {1,3}, {3,1}, {2,3}, {3,2}
			};
			selectValue(item, pairs[action-1][pressed]);
			break;
		}
		case reamp_mod_:
		{
			static constexpr uint8_t models[][2] = {{0,1},{0,2},{1,0},{2,0},{1,2},{2,1}};
			auto *preamp = presetRuntime(PR_MODULE);
			if(!preamp) break;
			auto bank = preampChangeType(preamp->descriptor->parameter[P::Mode].value).bank;
			modulateParameter(PR_MODULE, bank + P::Model, models[action-1][pressed]);
			break;
		}
		case FX:
			selectValue(item, EffectsStage::mode(enabled, prog_data[fx_type]));
			break;
		case FX_typ:
			if(!prog_data[FX]) selectValue(item, EffectsStage::mode(true, enabled));
			break;
		case Phaz:
		case Flang:
			selectValue(item, enabled ? (action <= 2 ? 1 : 2) : 0);
			break;
		default:
			selectValue(item, enabled);
			break;
	}
}
}

void releaseAssignment(const Assignment &item)
{
	if(item.value == reamp_mod_)
	{
		for(unsigned bank : {P::Clean, P::Crunch, P::Lead}) releaseParameter(PR_MODULE, bank + P::Model);
	}
	else if(!item.options) releaseParameter(item.type, item.field);
}

bool controll_run(uint8_t selector, uint8_t pressed)
{
	if(!selector || selector > 5) return false;
	bool tuner = false;
	for(const auto &item : assignments)
	{
		if(prog_data[item.owner] != selector) continue;
		if(item.value == Tu) tuner = prog_data[Tu] != 0;
		else applySwitch(item, pressed);
	}
	return tuner;
}

void applyExpression(bool enabled, unsigned position)
{
	if(position > 127) position = 127;
	for(unsigned i = 0; i < sizeof(pedalTargets)/sizeof(*pedalTargets); ++i)
	{
		auto target = pedalTargets[i];
		const auto *pair = prog_data + ex_pr_lo + i * 2;
		if(enabled && (pair[0] || pair[1]))
		{
			const int value = (pair[0] * (127 - position) + pair[1] * position + 63) / 127;
			modulateParameter(target.type, target.field, value, ParamSource::Expression);
		}
		else releaseParameter(target.type, target.field, ParamSource::Expression);
	}
}
