#pragma once
#include "baseparam.h"

// Linear display scale. The descriptor keeps its signed integer value.
class RealParam final : public BaseParam
{
public:
	explicit RealParam(TParamDescriptor *descriptor);
	void printParam(uint8_t row) override;
	void setUnits(const char *units, uint8_t size);
	void setDisplayBounds(float low, float high);
	void setDisplayPrecision(uint8_t precision);
private:
	float origin = 0, scale = 1;
	uint8_t precision = 1;
	char units[4]{};
};
