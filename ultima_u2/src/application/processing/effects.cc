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

	pending = module.parameter[0].value;
	const bool tail = reverb() ? reverbStage.tail : delayStage.tail;
	if(mask == fullRefresh || isReverb(pending) != reverb() || (!enabled() && isEnabled(pending) && !tail))
	{
		beginEdit(Route);
		revmem_clean();
	}
}

void EffectsStage::applyParams(uint32_t)
{
	active = pending;
	endEdit(Route);
}

// Only history changes need exclusion. Coefficients remain private to
// Service until DspTask consumes the prepared bank at a block boundary.
extern float dl_wet, del_fe, del_vo1, panL1, panR1, panL2, panR2, del_wh, del_ra;
extern uint8_t hpf_fl, lpf_fl;
extern uint32_t direc;
extern int32_t del_p, del_p_rev, del_p1, del_p2;
extern FirstOrderFilter del_lp1, del_lp2, del_lp3, del_hp1, del_hp2, del_hp3;

namespace
{
struct Filters
{
	FirstOrderFilter low, high;
	void prepare(float lp, float hp)
	{
		low.SetLPF((127.f-lp)*(127.f-lp)*(19000.f/(127.f*127.f))+1000.f);
		high.SetHPF(hp*hp*(980.f/(127.f*127.f))+20.f);
	}
};
struct Pan
{
	float left, right;
	void prepare(int value)
	{
		left = value <= 63 ? 1.f : (126-value)/63.f;
		right = value >= 63 ? 1.f : value/63.f;
	}
};
struct DelayBank
{
	Filters filter;
	Pan one, two;
	float wet, feedback, volume2, width, rate, earlyVolume;
	int32_t samples, offset;
	bool low, high, reverse;
	uint32_t early[30];
} delayBank;
struct ReverbBank
{
	Filters filter;
	float wet, time, damping, detune, diffusion, feedback, noPre, spring[7];
	uint16_t pre;
} reverbBank;
float volume(int v) { return v*v*(1.f/(127.f*127.f)); }
}

void DelayStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	pendingTail = p[Tail].value;
	delayBank.wet = volume(p[Volume].value);
	delayBank.feedback = p[Feedback].value / 127.f;
	delayBank.low = p[LPF].value;
	delayBank.high = p[HPF].value;
	delayBank.filter.prepare(p[LPF].value, p[HPF].value + 0.001f);
	delayBank.one.prepare(p[Pan].value);
	delayBank.two.prepare(p[Pan2].value);
	delayBank.volume2 = volume(p[Volume2].value);
	delayBank.samples = p[Time].value * 48;
	delayBank.offset = p[Offset].value * (delayBank.samples / 127.f);
	delayBank.width = volume(p[Modulation].value) * 510.f;
	delayBank.rate = volume(p[Rate].value) * 0.0002f + 0.00001f;
	delayBank.reverse = p[Direction].value;
	delayBank.earlyVolume = volume(p[EarlyVolume].value);
	if(mask & (1u << EarlySize)) prepareEarly(p[EarlySize].value * (8.3553f/127.f) + 0.3f, delayBank.early);
	if((mask & (1u << Time)) && delayBank.reverse && !effectsStage.reverb())
	{
		beginEdit(Echo);
		memset(memrev, 0, rev_size * sizeof(float));
	}
}

void DelayStage::applyParams(uint32_t mask)
{
	tail = pendingTail;
	dl_wet = delayBank.wet;
	del_fe = delayBank.feedback;
	lpf_fl = delayBank.low;
	hpf_fl = delayBank.high;
	del_lp1.copyCoefficients(delayBank.filter.low);
	del_lp2.copyCoefficients(delayBank.filter.low);
	del_lp3.copyCoefficients(delayBank.filter.low);
	del_hp1.copyCoefficients(delayBank.filter.high);
	del_hp2.copyCoefficients(delayBank.filter.high);
	del_hp3.copyCoefficients(delayBank.filter.high);
	panL1 = delayBank.one.left;
	panR1 = delayBank.one.right;
	panL2 = delayBank.two.left;
	panR2 = delayBank.two.right;
	del_vo1 = delayBank.volume2;
	del_wh = delayBank.width;
	del_ra = delayBank.rate;
	direc = delayBank.reverse;
	del_p1 = delayBank.samples;
	del_p2 = delayBank.offset;
	if(mask & (1u << Time))
	{
		if(del_p >= del_p1) del_p = 0;
		del_p_rev = 0;
	}
	ear_vol = delayBank.earlyVolume;
	if(mask & (1u << EarlySize)) applyEarly(delayBank.early);
	endEdit(Echo);
}

void ReverbStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	pendingTail = p[Tail].value;
	if(mask & ((1u << Type) | (1u << Size)))
	{
		beginEdit(Room);
		if(mask != fullRefresh && effectsStage.reverb()) revmem_clean();
		rev_init(p[Type].value, p[Size].value);
	}
	reverbBank.wet = volume(p[Volume].value);
	if(mask & (1u << Time))
	{
		reverbBank.time = sound_amp(p[Time].value+1, 0.4f) / sound_amp(128.f, 0.4f);
		prepareSpring(p[Time].value, reverbBank.spring);
	}
	reverbBank.damping = p[Damp].value / 127.f;
	reverbBank.filter.prepare(p[LPF].value, p[HPF].value);
	reverbBank.detune = p[Detune].value * (0.000025f/127.f) + 0.0000001f;
	reverbBank.diffusion = (127-p[Diffusion].value) * (0.7f/127.f);
	reverbBank.pre = p[PreDelay].value * (27391.f/127.f);
	reverbBank.feedback = p[PreFeedback].value * (0.9f/127.f);
	reverbBank.noPre = p[NoPreDelay].value / 127.f;
}

void ReverbStage::applyParams(uint32_t mask)
{
	tail = pendingTail;
	rv_wet = reverbBank.wet;
	if(mask & (1u << Time))
	{
		rev_time = reverbBank.time;
		applySpring(reverbBank.spring);
	}
	filt_fed1 = 1.f - reverbBank.damping;
	filt_fed2 = reverbBank.damping;
	rev_lp.copyCoefficients(reverbBank.filter.low);
	rev_hp.copyCoefficients(reverbBank.filter.high);
	ph_rev_in = reverbBank.detune;
	rev_diff = reverbBank.diffusion;
	rev_pre = reverbBank.pre;
	rev_fb_val = reverbBank.feedback;
	rev_nopr = reverbBank.noPre;
	endEdit(Room);
}
