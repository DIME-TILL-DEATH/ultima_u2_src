#include "tone_stages.h"
#include "filt.h"
#include "distor.h"
#include <string.h>

extern Distor dist;
extern float od_volume;
EqStage eqStage __attribute__((section(".itcm_data.eq")));
PreampStage preampStage __attribute__((section(".itcm_data.preamp")));

int EqStage::hz(unsigned band, int offset)
{
	static constexpr int base[] = {120, 360, 800, 2000, 6000};
	static constexpr int step[] = {1, 1, 2, 10, 50};
	return base[band] + offset * step[band];
}

void EqStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	nextEnabled = p[On].value;
	nextPost = p[Position].value;
	for(unsigned i = 0; i < 5; ++i)
	{
		if(!(mask & ((1u << Gain | 1u << Frequency | 1u << Q) << i))) continue;
		float w = 2.0f * FILT_PI * hz(i, p[Frequency+i].value) / fs;
		float q = fast_powf(100 - p[Q+i].value, 3.0f) * (5.0f / fast_powf(200.0f, 3.0f)) + 0.225f;
		float alpha = fast_sinf(w) * 0.5f * q;
		float a = sound_amp(10.0f, (p[Gain+i].value - 15) / 40.0f);
		float a0 = 1.0f + alpha / a;
		auto *c = coeff + 5*i;
		c[0] = (1 + alpha * a) / a0;
		c[1] = -2.0f * fast_cosf(w) / a0;
		c[2] = (1 - alpha * a) / a0;
		c[3] = -c[1];
		c[4] = -(1 - alpha / a) / a0;
	}
}

void EqStage::applyParams(uint32_t mask)
{
	enabled = nextEnabled;
	post = nextPost;
	if(mask >> Gain) memcpy(coeff_eq, coeff, sizeof(coeff));
}

void PreampStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	pending.mode = p[Mode].value;
	const unsigned base = preampChangeType(pending.mode).bank;
	const auto *b = p + base;
	const bool switched = mask & (1u << Mode);
	if(switched || (mask & (1u << (base + Model))))
	{
		pending.model = b[Model].value;
		pending.lp.SetLPF(pending.model == 0 ? 8000.f : pending.model == 1 ? 4000.f : 3000.f);
		pending.hp.SetHPF(pending.model == 0 ? 120.f : 20.f);
	}
	for(unsigned i = 0; i < 3; ++i)
		if(switched || (mask & (1u << (base + Low + i))))
			pre_param(i, pending.coeff, b[Low+i].value);
	int gain = b[Gain].value;
	pending.gain = gain * gain * 0.001178002f + 1.f;
	pending.clean = volume(p[CleanVolume].value);
	pending.drive = volume(p[DriveVolume].value);
}

void PreampStage::applyParams(uint32_t mask)
{
	mode = pending.mode;
	const unsigned base = preampChangeType(mode).bank;
	const bool switched = mask & (1u << Mode);
	if(switched || (mask & (1u << (base + Model))))
	{
		model = pending.model;
		dist.applyFilters(pending.lp, pending.hp);
	}
	if(switched || (mask & (7u << (base + Low))))
		memcpy(coeff_preamp, pending.coeff, sizeof(pending.coeff));
	if(switched || (mask & (1u << (base + Gain)))) pr_ga = pending.gain;
	if(mask & (1u << CleanVolume)) pream_vol = pending.clean;
	if(mask & (1u << DriveVolume)) od_volume = pending.drive;
}

// Transient pedal/switch values do not edit the preset. The high bit marks
// a pending non-negative float, including zero. Consume once per audio block.
void PreampStage::modulate(Modulation target, float value)
{
	uint32_t bits;
	memcpy(&bits, &value, sizeof(bits));
	__atomic_store_n(&modulation[target], bits | 0x80000000u, __ATOMIC_RELEASE);
}

void PreampStage::resetModulation()
{
	for(auto &target : modulation) __atomic_store_n(&target, 0, __ATOMIC_RELEASE);
}

void PreampStage::applyModulation()
{
	float *targets[] = {&pream_vol, &od_volume, &pr_ga};
	for(unsigned i = 0; i < 3; ++i)
	{
		if(!__atomic_load_n(&modulation[i], __ATOMIC_RELAXED)) continue;
		uint32_t bits = __atomic_exchange_n(&modulation[i], 0, __ATOMIC_ACQUIRE) & 0x7fffffffu;
		memcpy(targets[i], &bits, sizeof(bits));
	}
}
