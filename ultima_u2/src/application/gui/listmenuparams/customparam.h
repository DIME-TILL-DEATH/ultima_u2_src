#pragma once
#include "baseparam.h"

class CustomParam final : public BaseParam
{
public:
	enum TDisplayType { Frequency, Number, Mix, DelayTime };
	CustomParam(TDisplayType type, TParamDescriptor *p) : BaseParam(GUI_PARAMETER_CUSTOM, p), display(type) {}
	void increaseParam() override;
	void decreaseParam() override;
	void printParam(uint8_t row) override;
private:
	TDisplayType display;
	void adjustTime(bool increase);
};
