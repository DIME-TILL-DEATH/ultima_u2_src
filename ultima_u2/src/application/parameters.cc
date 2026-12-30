#include "processing/effects.h"
#include "processing/volumestage.h"
#include "preset_io.h"
#include "configs/cabsim_config.h"
#include "gui.h"
#include "init.h"
#include "u2_system.h"
#include "processing/tone_stages.h"
#include "tasks/dsp_service_task.h"

namespace
{
uint32_t presetGeneration = 1;

void syncEffects()
{
	const int mode = presetRuntime(FX_MODULE)->descriptor->parameter[0].value;
	prog_data[er_on] = EffectsStage::isEnabled(mode) ? mode : 0;
	prog_data[fx_type] = EffectsStage::isReverb(mode);
	tap_ext_fl = presetRuntime(DL_MODULE)->descriptor->parameter[DelayStage::Source].value != 0;
}

void selectPreamp(unsigned mode)
{
	prog_data[od_on] = mode >= 2;
	if(mode < 2) gpioc.pin2_set();
	else
	{
		gpioc.pin2_reset();
		if(mode == 2) gpioc.pin3_reset();
		else gpioc.pin3_set();
	}
}

}

void bindPreset(const TCabsimConfig &config)
{
	dsp_service_task->invalidatePreset();
	if(!++presetGeneration) ++presetGeneration; // Zero denotes system scope.
	loadCabsimConfig(currentPreset, config);
	syncEffects();
	selectPreamp(presetRuntime(PR_MODULE)->descriptor->parameter[PreampStage::Mode].value);
	dsp_service_task->preparePreset();
}

// Runtime parameter order and file offsets are defined by presetOffset().
namespace
{
uint8_t* const globalGateBytes[] =
{
	&system_file.gat_on, &system_file.gat_thresh, &system_file.gat_att, &system_file.gat_dec
};
}

void syncGlobalGate()
{
	if(!globalGateRuntime.descriptor) return;
	for(unsigned i = 0; i < sizeof(globalGateBytes) / sizeof(*globalGateBytes); ++i)
	{
		auto &p = globalGateRuntime.descriptor->parameter[i];
		const int value = *globalGateBytes[i];
		p.value = value > p.max ? p.max : value;
	}
	dsp_service_task->request(globalGateRuntime, AbstractStage::fullRefresh);
}

TModuleRuntime *presetRuntime(TModuleType type, uint8_t instance)
{
	for(auto &r : moduleRuntime)
		if(r.descriptor && r.descriptor->type == type && r.descriptor->instaceId == instance) return &r;
	return nullptr;
}

ParamAddress parameterAddress(TModuleRuntime &runtime, unsigned field)
{
	const bool global = &runtime == &globalGateRuntime || &runtime == &metronomeRuntime || &runtime == &masterRuntime;
	return {&runtime, runtime.descriptor ? runtime.descriptor->type : UNKNOWN_MODULE,
		global ? 0u : presetGeneration, field};
}

namespace
{
ParamStatus validate(ParamAddress a)
{
	auto *r = a.runtime;
	bool known = r == &globalGateRuntime || r == &metronomeRuntime || r == &masterRuntime;
	for(auto &slot : moduleRuntime) known |= r == &slot;
	if(!known || !r->descriptor || !r->stage) return ParamStatus::Invalid;
	if(a.generation != parameterAddress(*r, a.field).generation) return ParamStatus::Stale;
	if(a.type != r->descriptor->type || a.field >= r->descriptor->parameterCount)
		return ParamStatus::Invalid;
	return ParamStatus::Accepted;
}
}

ParamResult setParameter(ParamAddress a, int value, ParamSource source)
{
	ParamResult reply{a, source, validate(a), 0, 0};
	if(reply.status != ParamStatus::Accepted) return reply;
	auto &r = *a.runtime;
	auto &p = r.descriptor->parameter[a.field];
	reply.value = p.value;
	reply.revision = r.requestedRevision;
	const int offset = presetOffset(a.type, a.field);
	if((a.generation && offset < 0) || (&r == &globalGateRuntime && a.field >= sizeof(globalGateBytes)/sizeof(*globalGateBytes)))
	{
		reply.status = ParamStatus::Invalid;
		return reply;
	}
	if(value < p.min || value > p.max)
	{
		reply.status = ParamStatus::OutOfRange;
		return reply;
	}
	const auto bit = 1u << a.field;
	const bool expression = source == ParamSource::Expression;
	if(expression || source == ParamSource::SwitchModulation)
	{
		// Routing and system settings cannot be temporary numeric controls.
		if(!a.generation || a.type == FX_MODULE || (a.type == PR_MODULE && a.field == PreampStage::Mode))
		{
			reply.status = ParamStatus::Invalid;
			return reply;
		}
		const bool unchanged = (r.modulationMask & bit) && r.modulation[a.field] == value;
		r.modulation[a.field] = value;
		r.modulationMask |= bit;
		r.expressionMask = (r.expressionMask & ~bit) | (expression ? bit : 0u);
		if(unchanged) reply.status = ParamStatus::Unchanged;
		else dsp_service_task->request(r, bit);
		reply.value = value;
		reply.revision = r.requestedRevision;
		return reply;
	}
	if(value == p.value && !(r.modulationMask & bit))
	{
		reply.status = ParamStatus::Unchanged;
		return reply;
	}

	const bool route = a.type == PR_MODULE && a.field == PreampStage::Mode;
	const bool mute = route && !m_vol_fl;
	if(mute)
	{
		m_vol_fl = 1;
		while(m_vol_fl != 2);
	}
	r.modulationMask &= ~bit;
	r.expressionMask &= ~bit;
	p.value = value;
	if(&r == &globalGateRuntime) *globalGateBytes[a.field] = value;
	else if(a.generation)
	{
		prog_data[offset] = uint8_t(value);
		if(a.type == DL_MODULE && a.field == DelayStage::Time) prog_data[d_tim_hi] = value >> 8;
		if(a.type == FX_MODULE || (a.type == DL_MODULE && a.field == DelayStage::Source)) syncEffects();
	}
	if(route) selectPreamp(value);
	dsp_service_task->request(r, 1u << a.field);
	if(mute) m_vol_fl = 0;
	reply.revision = r.requestedRevision;
	reply.value = p.value;
	return reply;
}

bool parameterApplied(const ParamResult &result)
{
	if(result.status != ParamStatus::Accepted && result.status != ParamStatus::Unchanged) return false;
	if(validate(result.address) != ParamStatus::Accepted) return false;
	const auto &r = *result.address.runtime;
	const auto applied = __atomic_load_n(&r.appliedRevision, __ATOMIC_ACQUIRE);
	if(applied != r.requestedRevision || int32_t(applied - result.revision) < 0) return false;
	const unsigned field = result.address.field;
	const auto bit = 1u << field;
	if(r.modulationMask & bit)
	{
		const auto owner = r.expressionMask & bit ? ParamSource::Expression : ParamSource::SwitchModulation;
		return result.source == owner && r.modulation[field] == result.value;
	}
	return result.source != ParamSource::Expression && result.source != ParamSource::SwitchModulation
		&& r.descriptor->parameter[field].value == result.value;
}

void setTapTicks(unsigned ticks)
{
	auto *delay = presetRuntime(DL_MODULE);
	if(!delay || !ticks || ticks >= 8191) return;
	const auto division = delay->descriptor->parameter[DelayStage::Division].value;
	const int ms = int(ticks * tap_tim_v[division] / 3.f);
	setParameter(parameterAddress(*delay, DelayStage::Time), ms < 10 ? 10 : ms > 2730 ? 2730 : ms, ParamSource::Tap);
}

bool modulateParameter(TModuleType type, unsigned field, int value, ParamSource source)
{
	auto *r = presetRuntime(type);
	if(!r || (source != ParamSource::Expression && source != ParamSource::SwitchModulation)) return false;
	auto result = setParameter(parameterAddress(*r, field), value, source);
	return result.status == ParamStatus::Accepted || result.status == ParamStatus::Unchanged;
}

void releaseParameter(TModuleType type, unsigned field, ParamSource source)
{
	auto *r = presetRuntime(type);
	if(!r || field >= r->descriptor->parameterCount || !(r->modulationMask & (1u << field))) return;
	if(bool(r->expressionMask & (1u << field)) != (source == ParamSource::Expression)) return;
	r->modulationMask &= ~(1u << field);
	r->expressionMask &= ~(1u << field);
	dsp_service_task->request(*r, 1u << field);
}
