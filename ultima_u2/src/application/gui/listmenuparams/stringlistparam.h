#ifndef STRINGPARAM_H_
#define STRINGPARAM_H_

#include "baseparam.h"

#include "processing/param_descriptor.h"

class StringListParam : public BaseParam
{
public:
	StringListParam(TParamDescriptor* paramDesc,
			std::initializer_list<const char*> stringList, uint8_t maxStringLength);
	~StringListParam();

	const char* getString(uint8_t stringNum);

	void setDisableMask(uint8_t stringNum, std::initializer_list<uint8_t> disableMask);
	uint8_t* getDisableMask();

	void increaseParam() override;
	void decreaseParam() override;

	void printParam(uint8_t yPos) override;

private:
	const char** m_strings{nullptr};
	uint8_t m_stringCount;
	uint8_t m_maxStringLength;

	static constexpr uint8_t maxAffectedParamsCount = MAX_MODULE_PARAMS;
	uint8_t** m_disableMask{nullptr};
};

#endif /* STRINGPARAM_H_ */
