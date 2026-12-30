#pragma once
#include "abstractstage.h"

// Delay and Reverb share a single history buffer. Only one can run at a time.
class EffectsStage final : public AbstractStage
{
public:
	enum Mode { OffDelay, Delay, Reverb, OffReverb };
	static Mode mode(bool enabled, bool reverb)
	{
		return reverb ? (enabled ? Reverb : OffReverb) : (enabled ? Delay : OffDelay);
	}
	static bool isReverb(int value) { return value >= Reverb; }
	static bool isEnabled(int value) { return value == Delay || value == Reverb; }
	bool enabled() const { return isEnabled(active); }
	bool reverb() const { return isReverb(active); }
	static bool ready();
	void prepareParams(const TModuleDescriptor&, uint32_t) override;
	void applyParams(uint32_t) override;
private:
	int active = OffDelay, pending = OffDelay;
};

class DelayStage final : public AbstractStage
{
public:
	enum Field { Volume, Time, Feedback, LPF, HPF, Pan, Volume2, Pan2, Offset, Modulation,
		Rate, Direction, Division, Tail, Source, EarlyVolume, EarlySize };
	bool tail = false;
	void prepareParams(const TModuleDescriptor&, uint32_t) override;
	void applyParams(uint32_t) override;
private:
	bool pendingTail = false;
};

class ReverbStage final : public AbstractStage
{
public:
	enum Field { Volume, Type, Time, Size, Damp, LPF, HPF, Detune, Diffusion, PreDelay, PreFeedback, NoPreDelay, Tail };
	bool tail = false;
	void prepareParams(const TModuleDescriptor&, uint32_t) override;
	void applyParams(uint32_t) override;
private:
	bool pendingTail = false;
};

extern DelayStage delayStage;
extern ReverbStage reverbStage;
extern EffectsStage effectsStage;
