#include "u2_system.h"
#include "processing/tone_stages.h"
#include "dsp_service_task.h"
#include "preset_io.h"
#include "processing/compressorstage.h"

dsp_service_task_t *dsp_service_task;

namespace
{
constexpr unsigned gateSlot = PRESET_RUNTIME_COUNT;
constexpr unsigned metroSlot = gateSlot + 1;
constexpr unsigned masterSlot = metroSlot + 1;
static_assert(masterSlot < 32 && MAX_MODULE_PARAMS <= 32);
static_assert(__atomic_always_lock_free(sizeof(uint32_t), nullptr));

TModuleRuntime &instance(unsigned slot)
{
	if(slot == gateSlot) return systemState.gate();
	if(slot == metroSlot) return systemState.metronome();
	if(slot == masterSlot) return systemState.master();
	return moduleRuntime[slot];
}
}

void dsp_service_task_t::request(TModuleRuntime &runtime, uint32_t mask)
{
	if(!mask || !runtime.stage || !runtime.descriptor) return;
	for(unsigned slot = 0; slot <= masterSlot; ++slot)
	{
		if(&instance(slot) != &runtime) continue;
		runtime.changedParams |= mask;
		++runtime.requestedRevision;
		if(runtime.descriptor->type == PR_MODULE && (mask & (1u << PreampStage::Mode)))
			__atomic_store_n(&routeHeld, 1, __ATOMIC_RELEASE);
		xTaskNotify(get_handle(), 1u << slot, eSetBits);
		return;
	}
}

void dsp_service_task_t::invalidatePreset()
{
	tunerMode = TunerMode::Off;
	// Called muted, before rebinding any descriptor. Global slots survive.
	__atomic_fetch_and(&ready, ~((1u << gateSlot) - 1), __ATOMIC_ACQ_REL);
	for(auto &runtime : moduleRuntime)
		runtime.changedParams = 0;
}

void dsp_service_task_t::preparePreset()
{
	uint32_t slots = 0;
	for(unsigned i = 0; i < gateSlot; ++i)
	{
		auto &runtime = instance(i);
		if(!runtime.stage || !runtime.descriptor) continue;
		runtime.changedParams = AbstractStage::fullRefresh;
		++runtime.requestedRevision;
		if(runtime.descriptor->type == PR_MODULE)
			__atomic_store_n(&routeHeld, 1, __ATOMIC_RELEASE);
		slots |= 1u << i;
	}
	if(slots) xTaskNotify(get_handle(), slots, eSetBits);
}

void dsp_service_task_t::requestTunerCompressor(bool fromSwitch)
{
	for(auto &runtime : moduleRuntime)
	{
		if(runtime.descriptor && runtime.descriptor->type == CM_MODULE)
		{
			tunerMode = fromSwitch ? TunerMode::Enable : TunerMode::Fixed;
			request(runtime, AbstractStage::fullRefresh);
			return;
		}
	}
}

void dsp_service_task_t::code()
{
	// Single core, strict priorities Audio > Service > GUI. This loop never
	// blocks during preparation. GUI cannot mutate descriptors until we wait.
	for(;;)
	{
		uint32_t slots = 0;
		notify_wait(0, UINT32_MAX, &slots, portMAX_DELAY);
		// Withdraw unpublished banks before writing. Audio can preempt this
		// task, but cannot be preempted by it while consuming a bank.
		uint32_t previous = __atomic_fetch_and(&ready, ~slots, __ATOMIC_ACQ_REL);
		uint32_t completed = 0;
		while(slots)
		{
			unsigned index = __builtin_ctz(slots);
			uint32_t bit = 1u << index;
			slots &= ~bit;
			auto &runtime = instance(index);
			uint32_t changes = runtime.changedParams;
			runtime.changedParams = 0;
			if(!changes) continue;
			const bool tuner = tunerMode != TunerMode::Off && runtime.descriptor->type == CM_MODULE;
			if(tuner || runtime.modulationMask)
			{
				auto temporary = *runtime.descriptor;
				for(auto bits = runtime.modulationMask; bits; bits &= bits - 1)
				{
					const unsigned field = __builtin_ctz(bits);
					temporary.parameter[field].value = runtime.modulation[field];
				}
				if(tuner) temporary.parameter[CompressorStage::ENABLED].value = 1;
				if(tuner && tunerMode == TunerMode::Fixed)
				{
					temporary.parameter[CompressorStage::THRESHOLD].value = 50;
					temporary.parameter[CompressorStage::RATIO].value = 30;
				}
				runtime.stage->prepareParams(temporary, changes);
			}
			else runtime.stage->prepareParams(*runtime.descriptor, changes);
			runtime.preparedParams = changes | ((previous & bit) ? runtime.preparedParams : 0);
			runtime.preparedRevision = runtime.requestedRevision;
			completed |= bit;
		}
		__atomic_fetch_or(&ready, completed, __ATOMIC_RELEASE);
	}
}

void dsp_service_task_t::applyReady()
{
	uint32_t slots = __atomic_exchange_n(&ready, 0, __ATOMIC_ACQUIRE);
	while(slots)
	{
		unsigned index = __builtin_ctz(slots);
		slots &= slots - 1;
		auto &runtime = instance(index);
		runtime.stage->applyParams(runtime.preparedParams);
		__atomic_store_n(&runtime.appliedRevision, runtime.preparedRevision, __ATOMIC_RELEASE);
		// A superseded bank must never release the analogue transition.
		if(runtime.descriptor->type == PR_MODULE && runtime.preparedRevision == runtime.requestedRevision)
			__atomic_store_n(&routeHeld, 0, __ATOMIC_RELEASE);
	}
}
