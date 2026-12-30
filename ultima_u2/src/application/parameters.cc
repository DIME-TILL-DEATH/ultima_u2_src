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
	preampStage.resetModulation();
	if(!++presetGeneration) ++presetGeneration; // Zero denotes system scope.
	loadCabsimConfig(currentPreset, config);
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
	const bool global = &runtime == &globalGateRuntime || &runtime == &metronomeRuntime;
	return {&runtime, runtime.descriptor ? runtime.descriptor->type : UNKNOWN_MODULE,
		global ? 0u : presetGeneration, field};
}

namespace
{
ParamStatus validate(ParamAddress a)
{
	auto *r = a.runtime;
	bool known = r == &globalGateRuntime || r == &metronomeRuntime;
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
	// Legacy switch actions 3/4 encode the enabled position as 2.
	// Keep that file byte while exposing the boolean field to the editor.
	const int encoded = value;
	const bool position = source == ParamSource::Footswitch && a.field == 0
		&& (a.type == PH_MODULE || a.type == FL_MODULE);
	if(position && value == 2) value = 1;
	if(value < p.min || value > p.max)
	{
		reply.status = ParamStatus::OutOfRange;
		return reply;
	}
	if(value == p.value)
	{
		if(position && prog_data[offset] != encoded) prog_data[offset] = uint8_t(encoded);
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
	p.value = value;
	if(&r == &globalGateRuntime) *globalGateBytes[a.field] = value;
	else if(a.generation) prog_data[offset] = uint8_t(encoded);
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
	return applied == r.requestedRevision && int32_t(applied - result.revision) >= 0
		&& r.descriptor->parameter[result.address.field].value == result.value;
}
