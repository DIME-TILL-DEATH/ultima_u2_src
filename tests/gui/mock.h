#define STUBSTAGE(T, n)                                                                                      \
	T n;                                                                                                     \
	void T::prepareParams(const TModuleDescriptor &, uint32_t) {}                                            \
	void T::applyParams(uint32_t) {}
STUBSTAGE(FilterStage, filters)
STUBSTAGE(CabStage, cabinet)
STUBSTAGE(VolumeStage, presetLevel)
STUBSTAGE(DelayStage, delayStage)
STUBSTAGE(ReverbStage, reverbStage)
STUBSTAGE(EffectsStage, effectsStage)
float FilterStage::frequency(bool, int v) { return v; }
void CabStage::process(float *, float *) {}
static TModuleDescriptor masterDescriptor = makeMasterLevelModule();
TModuleRuntime masterRuntime{&masterDescriptor, &presetLevel};
