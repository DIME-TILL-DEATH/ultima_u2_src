#include "effects.h"
#include "init.h"
#include <string.h>

DelayStage delayStage;
ReverbStage reverbStage;
EffectsStage effectsStage;

namespace
{
// Audio preempts Service, never the reverse. Bypass the wet path while
// Service updates the legacy in-place DSP or clears their shared history.
enum Bank : uint32_t { Route = 1, Echo = 2, Room = 4 };
uint32_t editing;
void beginEdit(Bank bank) { __atomic_fetch_or(&editing, bank, __ATOMIC_ACQ_REL); }
void endEdit(Bank bank) { __atomic_fetch_and(&editing, ~uint32_t(bank), __ATOMIC_RELEASE); }
}

bool EffectsStage::ready()
{
	return !__atomic_load_n(&editing, __ATOMIC_ACQUIRE);
}

void revmem_clean()
{
	memset(ear_mem, 0, pre_size * sizeof(float));
	memset(memrev, 0, rev_size * sizeof(float));
}

void EffectsStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	beginEdit(Route);
	pending = module.parameter[0].value;
	const bool tail = reverb() ? reverbStage.tail : delayStage.tail;
	if(mask == fullRefresh || isReverb(pending) != reverb() || (!enabled() && isEnabled(pending) && !tail))
		revmem_clean();
}

void EffectsStage::applyParams(uint32_t)
{
	active = pending;
	endEdit(Route);
}

void DelayStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	beginEdit(Echo);
	const auto *p = module.parameter;
	pendingTail = p[Tail].value;
	for(unsigned i = 0; i <= Direction; ++i)
		if(i != Time && (mask & (1u << i))) del_param(i | (unsigned(p[i].value) << 8));
	if(mask & (1u << Time)) del_param(Time | (unsigned(p[Time].value) << 8));
	if(mask & (1u << EarlyVolume))
		ear_vol = p[EarlyVolume].value * p[EarlyVolume].value / (127.f * 127.f);
	if(mask & (1u << EarlySize)) early_par(p[EarlySize].value * (8.3553f / 127.f) + 0.3f);
}

void DelayStage::applyParams(uint32_t)
{
	tail = pendingTail;
	endEdit(Echo);
}

void ReverbStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	beginEdit(Room);
	const auto *p = module.parameter;
	pendingTail = p[Tail].value;
	if(mask & ((1u << Type) | (1u << Size)))
	{
		if(mask != fullRefresh && effectsStage.reverb()) revmem_clean();
		rev_init(p[Type].value, p[Size].value);
	}
	for(unsigned i = 0; i <= PreDelay; ++i)
		if(i != Type && i != Size && (mask & (1u << i))) rever_par(i | (unsigned(p[i].value) << 8));
	rev_fb_val = p[PreFeedback].value * (0.9f / 127.f);
	rev_nopr = p[NoPreDelay].value / 127.f;
}

void ReverbStage::applyParams(uint32_t)
{
	tail = pendingTail;
	endEdit(Room);
}
