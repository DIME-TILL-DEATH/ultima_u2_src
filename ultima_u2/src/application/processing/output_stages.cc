#include "output_stages.h"
#include "arm_math.h"

extern arm_fir_instance_f32 cab_inst;
FilterStage filters __attribute__((section(".itcm_data.filters")));
CabStage cabinet __attribute__((section(".itcm_data.cab")));

float FilterStage::frequency(bool highPass, int value)
{
	if(highPass) return 20.f + value * (980.f / 255.f);
	const float offset = 195 - value;
	return 1000.f + offset * offset * (19000.f / (195.f * 195.f));
}

void FilterStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	pending.lowOrder = p[LP_SLOPE].value;
	pending.highOrder = p[HP_SLOPE].value;
	if(mask & (1u << LP_FREQ)) pending.lp.SetLPF(frequency(false, p[LP_FREQ].value));
	if(mask & (1u << HP_FREQ)) pending.hp.SetHPF(frequency(true, p[HP_FREQ].value));
}

void FilterStage::applyParams(uint32_t mask)
{
	lowOrder = pending.lowOrder;
	highOrder = pending.highOrder;
	if(mask & (1u << LP_FREQ)) lp.copyCoefficients(pending.lp);
	if(mask & (1u << HP_FREQ)) hp.copyCoefficients(pending.hp);
}

// The post EQ sits between HPF and LPF in the original audio path.
void FilterStage::highPass(float *samples)
{
	if(highOrder)
		for(unsigned i = 0; i < audioBlockSize; ++i) samples[i] = hp.filter(samples[i], highOrder);
}

void FilterStage::lowPass(float *samples)
{
	if(lowOrder)
		for(unsigned i = 0; i < audioBlockSize; ++i) samples[i] = lp.filter(samples[i], lowOrder);
}

void CabStage::prepareParams(const TModuleDescriptor &module, uint32_t)
{
	const auto *p = module.parameter;
	pending.enabled = p[ENABLED].value;
	pending.dry = p[MIX].value / 126.f;
	const float volume = p[VOLUME].value;
	pending.wet = 0.3f * (volume * volume / (127.f * 127.f)) * (1.f - pending.dry);
}

void CabStage::applyParams(uint32_t)
{
	active = pending;
}

void CabStage::process(float *left, float *)
{
	if(!active.enabled) return;
	arm_fir_f32(&cab_inst, left, dsp_scratch, audioBlockSize);
	for(unsigned i = 0; i < audioBlockSize; ++i)
		left[i] = left[i] * active.dry + dsp_scratch[i] * active.wet;
}
