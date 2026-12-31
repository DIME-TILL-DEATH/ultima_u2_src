#pragma once
#include "abstractstage.h"
#include "firstorderfilters.h"

class FilterStage final : public AbstractStage
{
public:
	enum Parameters { LP_SLOPE, LP_FREQ, HP_SLOPE, HP_FREQ };
	static float frequency(bool highPass, int value);
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;
	void highPass(float *samples);
	void lowPass(float *samples);
private:
	struct
	{
		FirstOrderFilter lp, hp;
		uint8_t lowOrder, highOrder;
	} pending{};
	PassFilter lp, hp;
	uint8_t lowOrder = 0, highOrder = 0;
};

class CabStage final : public AbstractStage
{
public:
	enum Parameters { ENABLED, MIX, VOLUME };
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;
	void process(float *left, float *right) override;
private:
	struct Params { bool enabled; float dry, wet; };
	Params active{}, pending{};
};

extern FilterStage filters;
extern CabStage cabinet;
