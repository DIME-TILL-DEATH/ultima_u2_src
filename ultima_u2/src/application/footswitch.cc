#include <initializer_list>
#include "processing/audio_process.h"
#include "processing/output_stages.h"
#include "processing/powerampstage.h"
#include "preset_io.h"
#include "processing/tone_stages.h"
#include "footswitch.h"

#include "ports/external_ports.h"
#include "u2_system.h"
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

constexpr Assignment assignments[] =
{
	{ "NG", SwitchAction::Parameter, NG_MODULE, 0, toggle, 3 },
	{ "NG THR", SwitchAction::Parameter, NG_MODULE, 1 },
	{ "CM", SwitchAction::Parameter, CM_MODULE, 0, toggle, 3 },
	{ "PH", SwitchAction::Position, PH_MODULE, 0, position, 5 },
	{ "FL", SwitchAction::Position, FL_MODULE, 0, position, 5 },
	{ "PR Type", SwitchAction::Channel, PR_MODULE, P::Mode, preamps, 13 },
	{ "PR Model", SwitchAction::Model, PR_MODULE, P::Model, models, 7 },
	{ "PR CL Gain", SwitchAction::Parameter, PR_MODULE, P::Clean + P::Gain },
	{ "PR CL Volum", SwitchAction::Parameter, PR_MODULE, P::CleanVolume },
	{ "PR CL Low", SwitchAction::Parameter, PR_MODULE, P::Clean + P::Low },
	{ "PR CL Mid ", SwitchAction::Parameter, PR_MODULE, P::Clean + P::Mid },
	{ "PR CL High ", SwitchAction::Parameter, PR_MODULE, P::Clean + P::High },
	{ "PR CR Gain", SwitchAction::Parameter, PR_MODULE, P::Crunch + P::Gain },
	{ "PR CR Volum", SwitchAction::Parameter, PR_MODULE, P::DriveVolume },
	{ "PR CR Low", SwitchAction::Parameter, PR_MODULE, P::Crunch + P::Low },
	{ "PR CR Mid ", SwitchAction::Parameter, PR_MODULE, P::Crunch + P::Mid },
	{ "PR CR High ", SwitchAction::Parameter, PR_MODULE, P::Crunch + P::High },
	{ "PR LD Gain", SwitchAction::Parameter, PR_MODULE, P::Lead + P::Gain },
	{ "PR LD Volum", SwitchAction::Parameter, PR_MODULE, P::DriveVolume },
	{ "PR LD Low", SwitchAction::Parameter, PR_MODULE, P::Lead + P::Low },
	{ "PR LD Mid ", SwitchAction::Parameter, PR_MODULE, P::Lead + P::Mid },
	{ "PR LD High ", SwitchAction::Parameter, PR_MODULE, P::Lead + P::High },
	{ "PA", SwitchAction::Parameter, PA_MODULE, 0, toggle, 3 },
	{ "PA Volume", SwitchAction::Parameter, PA_MODULE, PA::MASTER },
	{ "PA Slave", SwitchAction::Parameter, PA_MODULE, PA::LEVEL },
	{ "PA Presnc ", SwitchAction::Parameter, PA_MODULE, PA::PRESENCE },
	{ "IR CabSim", SwitchAction::Parameter, IR_MODULE, 0, toggle, 3 },
	{ "EQ", SwitchAction::Parameter, EQ_MODULE, 0, toggle, 3 },
	{ "LPF", SwitchAction::Parameter, FT_MODULE, FilterStage::LP_SLOPE, toggle, 3 },
	{ "HPF", SwitchAction::Parameter, FT_MODULE, FilterStage::HP_SLOPE, toggle, 3 },
	{ "Presence", SwitchAction::Parameter, PA_MODULE, PA::PRESENCE_ENABLED, toggle, 3 },
	{ "DL/RV", SwitchAction::Effect, FX_MODULE, 0, toggle, 3 },
	{ "DL/RV Type", SwitchAction::EffectType, FX_MODULE, 0, effects, 3 },
	{ "DL Volume", SwitchAction::Parameter, DL_MODULE, DelayStage::Volume },
	{ "ER Volume", SwitchAction::Parameter, DL_MODULE, DelayStage::EarlyVolume },
	{ "RV Volume", SwitchAction::Parameter, RV_MODULE, ReverbStage::Volume },
	{ "Tuner", SwitchAction::Tuner, UNKNOWN_MODULE, 0, toggle, 2 }
};

const Target pedalTargets[] = {
	{PRESET_LEVEL_MODULE, VolumeStage::LEVEL}, {PR_MODULE, P::CleanVolume}, {PR_MODULE, P::DriveVolume},
	{PA_MODULE, PA::MASTER}, {PA_MODULE, PA::LEVEL}, {PA_MODULE, PA::PRESENCE}
};

namespace
{
constexpr unsigned actionIndex(SwitchAction key)
{
	for(unsigned i = 0; i < switchCount; ++i)
		if(assignments[i].action == key) return i;
	return switchCount;
}
}

bool effectsTapIndicator()
{
	constexpr auto enable = actionIndex(SwitchAction::Effect), type = actionIndex(SwitchAction::EffectType);
	static_assert(enable < switchCount && type < switchCount);
	return currentPreset.switches[enable].ends[0] && currentPreset.switches[type].ends[0];
}

bool effectSwitchAssigned()
{
	return currentPreset.switches[actionIndex(SwitchAction::Effect)].ends[0] != 0;
}

bool reverbSelected()
{
	return EffectsStage::isReverb(presetRuntime(FX_MODULE)->descriptor->parameter[0].value);
}

void setInternalSwitch(uint8_t mode)
{
	if(mode > 1) return;
	currentPreset.internalSwitch = mode;
	tap_fs_fl = mode;
}

bool setAssignment(unsigned row, unsigned owner, unsigned first, unsigned second)
{
	if(row >= switchCount || owner > 5 || first > 127 || second > 127) return false;
	const auto &item = assignments[row];
	if(item.options && (first >= item.count || second)) return false;
	const bool active = first || second;
	if(active && !owner) return false;
	currentPreset.switches[row] = {uint8_t(active ? owner : 0), {uint8_t(first), uint8_t(second)}};
	if(!active) releaseAssignment(item);
	if(item.action == SwitchAction::EffectType && !effectSwitchAssigned())
		if(auto *fx = presetRuntime(FX_MODULE))
			setParameter(parameterAddress(*fx, 0), EffectsStage::mode(active, reverbSelected()));
	return true;
}

namespace
{
void selectValue(const Assignment &item, int value)
{
	if(auto *r = presetRuntime(item.type))
		setParameter(parameterAddress(*r, item.field), value, ParamSource::Footswitch);
}

void applySwitch(const Assignment &item, const ControllerSetting &setting, bool pressed)
{
	unsigned action = setting.ends[0];
	if(!item.options)
	{
		auto *r = presetRuntime(item.type);
		if(!r || !(action || setting.ends[1])) return;
		const auto &p = r->descriptor->spec(item.field);
		modulateParameter(item.type, item.field, setting.ends[pressed] + p.min);
		return;
	}
	if(!action || action >= item.count) return;
	const bool enabled = action & 1 ? pressed : !pressed;
	switch(item.action)
	{
		case SwitchAction::Channel:
		{
			static constexpr uint8_t pairs[][2] = {
				{0,1}, {1,0}, {0,2}, {2,0}, {0,3}, {3,0},
				{1,2}, {2,1}, {1,3}, {3,1}, {2,3}, {3,2}
			};
			selectValue(item, pairs[action-1][pressed]);
			break;
		}
		case SwitchAction::Model:
		{
			static constexpr uint8_t models[][2] = {{0,1},{0,2},{1,0},{2,0},{1,2},{2,1}};
			auto *preamp = presetRuntime(PR_MODULE);
			if(!preamp) break;
			auto bank = preampChangeType(preamp->descriptor->parameter[P::Mode].value).bank;
			modulateParameter(PR_MODULE, bank + P::Model, models[action-1][pressed]);
			break;
		}
		case SwitchAction::Effect:
			selectValue(item, EffectsStage::mode(enabled, reverbSelected()));
			break;
		case SwitchAction::EffectType:
			if(!effectSwitchAssigned()) selectValue(item, EffectsStage::mode(true, enabled));
			break;
		case SwitchAction::Position:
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
	if(item.action == SwitchAction::Model)
	{
		for(unsigned bank : {P::Clean, P::Crunch, P::Lead}) releaseParameter(PR_MODULE, bank + P::Model);
	}
	else if(!item.options) releaseParameter(item.type, item.field);
}

bool controll_run(uint8_t selector, uint8_t pressed)
{
	if(!selector || selector > 5) return false;
	bool tuner = false;
	for(unsigned i = 0; i < switchCount; ++i)
	{
		const auto &setting = currentPreset.switches[i];
		if(setting.owner != selector) continue;
		if(assignments[i].action == SwitchAction::Tuner) tuner = setting.ends[0] != 0;
		else applySwitch(assignments[i], setting, pressed);
	}
	return tuner;
}

namespace
{
void applyPedalTarget(unsigned row, bool enabled, unsigned position)
{
	const auto target = pedalTargets[row];
	const auto *pair = currentPreset.expression[row];
	if(enabled && (pair[0] || pair[1]))
	{
		if(position > 127) position = 127;
		const int value = (pair[0] * (127 - position) + pair[1] * position + 63) / 127;
		modulateParameter(target.type, target.field, value, ParamSource::Expression);
	}
	else releaseParameter(target.type, target.field, ParamSource::Expression);
}
}

bool setExpression(unsigned row, unsigned first, unsigned second)
{
	if(row >= expressionCount || first > 127 || second > 127) return false;
	if(currentPreset.expression[row][0] == first && currentPreset.expression[row][1] == second) return true;
	currentPreset.expression[row][0] = first;
	currentPreset.expression[row][1] = second;
	// Re-evaluate only this binding. Other rows may be owned by a footswitch.
	applyPedalTarget(row, systemState.pedalAvailable(), ExpressionPort::position());
	return true;
}

void applyExpression(bool enabled, unsigned position)
{
	for(unsigned row = 0; row < expressionCount; ++row)
		applyPedalTarget(row, enabled, position);
}
