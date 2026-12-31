#pragma once
#include "module.h"
struct AbstractStage
{
	virtual void process(float *, float *) {}
	virtual void prepareParams(const TModuleDescriptor &, unsigned) {}
	virtual void applyParams(unsigned) {}
	static constexpr unsigned fullRefresh = ~0u;
	static constexpr int audioBlockSize = 16;
};
