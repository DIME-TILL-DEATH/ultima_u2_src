#pragma once
#include "abstractstage.h"
#include "firstorderfilters.h"

class PreampStage final : public AbstractStage
{
public:
	enum { Mode, Position, CleanVolume, DriveVolume, Clean, Crunch = Clean + 5, Lead = Crunch + 5, Count = Lead + 5 };
	static constexpr unsigned Model = 0, Gain = 1, Low = 2, Mid = 3, High = 4;

	void prepareParams(const TModuleDescriptor&, uint32_t) override;
	void applyParams(uint32_t) override;
	enum Modulation { CleanLevel, DriveLevel, InputGain };
	void modulate(Modulation target, float value);
	void applyModulation();
	void resetModulation();
	static float volume(int v) { return v * v * (1.f / (127.f * 127.f)); }
	uint8_t mode = 0, model = 0;
private:
	struct
	{
		FirstOrderFilter lp, hp;
		float coeff[30], gain, clean, drive;
		uint8_t mode, model;
	} pending{};
	uint32_t modulation[3]{};
};

class EqStage final : public AbstractStage
{
public:
	enum { On, Position, Gain, Frequency = Gain + 5, Q = Frequency + 5, Count = Q + 5 };
	static int hz(unsigned band, int offset);
	void prepareParams(const TModuleDescriptor&, uint32_t) override;
	void applyParams(uint32_t) override;
	bool enabled = false, post = false;
private:
	float coeff[25]{};
	bool nextEnabled = false, nextPost = false;
};

extern EqStage eqStage;
extern PreampStage preampStage;
