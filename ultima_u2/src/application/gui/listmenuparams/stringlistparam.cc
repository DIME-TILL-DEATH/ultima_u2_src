#include "stringlistparam.h"

#include "gui/fonts/font.h"

#include "tasks/display_task.h"


StringListParam::StringListParam(TParamDescriptor* paramDesc,
		std::initializer_list<const char*> stringList, uint8_t maxStringLength)
			: BaseParam(BaseParam::GUI_PARAMETER_LIST, paramDesc)
{
	m_stringCount = stringList.size();
	m_maxStringLength = maxStringLength;

//	m_strings = new char*[m_stringCount];
//	for(int i = 0; i<m_stringCount; i++)
//		m_strings[i] = new char[m_maxStringLength];

//	uint8_t strCounter = 0;
//	for(auto strIter = stringList.begin(); strIter != stringList.end(); ++strIter)
//	{
//		strcpy(m_strings[strCounter], *strIter);
//		strCounter++;
//	}


	// Factory labels are string literals. Only the pointer array is owned.
	m_strings = new const char*[m_stringCount];
	uint8_t index = 0;
	for(const char* label : stringList) m_strings[index++] = label;
	m_maxValue = m_stringCount - 1;
}

StringListParam::~StringListParam()
{
//	if(m_strings)
//	{
//		for(int i = 0; i<m_stringCount; i++)
//				delete[] m_strings[i];
//	}


	delete[] m_strings;
	if(m_disableMask)
	{
		for(int i = 0; i<m_stringCount; i++)
//				delete[] m_disableMask[i];
			delete[] m_disableMask[i];
		delete[] m_disableMask;
	}
}

const char* StringListParam::getString(uint8_t stringNum)
{
	return m_strings[stringNum];
}

void StringListParam::setAffectedParamsList(BaseParam** affectedParamList, uint8_t affectedParamCount)
{
	if(affectedParamCount > maxAffectedParamsCount) return;
	for(int i=0; i<affectedParamCount; i++)
	{
		m_affectedParamsList[i] = affectedParamList[i];
	}

	m_affectedParamsCount = affectedParamCount;
}

void StringListParam::setDisableMask(uint8_t stringNum, std::initializer_list<uint8_t> disableMask)
{
	if(stringNum >= m_stringCount) return;
	if(!m_disableMask)
	{
		m_disableMask = new uint8_t*[m_stringCount];

		for(int i = 0; i<m_stringCount; i++)
		{
			m_disableMask[i] = new uint8_t[maxAffectedParamsCount]; // max affected params count
			memset(m_disableMask[i], 0, maxAffectedParamsCount);
		}
	}

	uint8_t i = 0;
	for (auto val = disableMask.begin(); val != disableMask.end() && i < maxAffectedParamsCount; ++val)
	{
		m_disableMask[stringNum][i] = *val;
		i++;
	}
}

uint8_t* StringListParam::getDisableMask()
{
	if(!m_disableMask) return nullptr;

//	return m_disableMask[value()];
	return value() < m_stringCount ? m_disableMask[value()] : nullptr;
}

void StringListParam::increaseParam()
{
	if(!m_descriptor) return;

	if(m_descriptor->value < m_maxValue)
	{
		writeValue(m_descriptor->value + 1);

		for(int i=0; i<m_affectedParamsCount; i++)
		{
			m_affectedParamsList[i]->setDisabled(m_disableMask[m_descriptor->value ][i]);
		}
	}
}

void StringListParam::decreaseParam()
{
	if(!m_descriptor) return;

	if(m_descriptor->value  > m_minValue)
	{
		writeValue(m_descriptor->value - 1);

		for(int i=0; i<m_affectedParamsCount; i++)
		{
			m_affectedParamsList[i]->setDisabled(m_disableMask[m_descriptor->value][i]);
		}
	}
}

void StringListParam::printParam(uint8_t yDisplayPosition)
{
	if(m_disabled) return;

//	if(m_descriptor->value < m_stringCount)
	if(value() < m_stringCount)
		display_task->line_5x7(m_xDisplayPosition, yDisplayPosition, getString(m_descriptor->value), Font::fnsNormal);
}
