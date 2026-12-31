#include "init.h"
#include "baseparam.h"
#include "processing/audio_process.h"

#include "gui/paramlistmenu.h"

#include "tasks/display_task.h"


BaseParam::BaseParam(gui_param_type paramType, TParamDescriptor* paramDescriptor)
{
	m_type = paramType;
	m_descriptor = paramDescriptor;
}

void BaseParam::bind(TModuleRuntime &runtime, unsigned field)
{
	m_address = parameterAddress(runtime, field);
	m_descriptor = &runtime.descriptor->parameter[field];
	const auto &spec = runtime.descriptor->spec(field);
	setBounds(spec.min, spec.max);
}

void BaseParam::writeValue(int value)
{
	setParameter(m_address, value);
}

void BaseParam::setDisplayPosition(uint8_t xCoord)
{
	m_xDisplayPosition = xCoord;
}

void BaseParam::setScaling(uint8_t stepSize, int32_t offset)
{
	m_stepSize = stepSize;
	m_offset = offset;
}

void BaseParam::setBounds(int32_t minBound, int32_t maxBound)
{
	m_minValue = minBound;
	m_maxValue = maxBound;
}

void BaseParam::select(bool& selected)
{
	selected = !selected;
}

const char* BaseParam::name()
{
	return m_address.runtime ? m_address.runtime->descriptor->spec(m_address.field).name : "";
}

void BaseParam::setByteSize(uint8_t size)
{
	m_byteSize = size;
}

void BaseParam::setIndicatorType(TIndicatorType indicatorType)
{
	m_indicatorType = indicatorType;
}

uint32_t BaseParam::value() const
{
	if(!m_descriptor) return 0;
	else
	{
		return m_descriptor->value + m_offset;
	}
}

void BaseParam::setInverse(bool isInverse)
{
	m_inverse = isInverse;
}


bool BaseParam::updatedByClick()
{
	if(m_isUpdatingByClick)
	{
		int next = m_descriptor->value + m_stepSize;
		writeValue(next > m_maxValue ? m_minValue : next);

		return true;
	}
	else
	{
		return false;
	}
}

void BaseParam::increaseParam()
{
	if(!m_descriptor) return;

	if(m_descriptor->value < m_maxValue)
	{
		if(m_type != GUI_PARAMETER_NUM)
			writeValue(encoderStep(m_descriptor->value, m_maxValue, 1, 16, m_stepSize));
		else
			writeValue(m_descriptor->value + m_stepSize);
	}
}

void BaseParam::decreaseParam()
{
	if(!m_descriptor) return;

	if(m_descriptor->value > m_minValue)
	{
		if(m_type != GUI_PARAMETER_NUM)
			writeValue(encoderStep(m_descriptor->value, m_minValue, -1, 16, m_stepSize));
		else
			writeValue(m_descriptor->value - m_stepSize);
	}
}

void BaseParam::printParam(uint8_t yDisplayPosition)
{
	if(m_disabled)
	{
		display_task->line_5x7(m_xDisplayPosition, yDisplayPosition, " ---     ", 0);
		return;
	}

	switch(m_type)
	{
		case BaseParam::GUI_PARAMETER_VOLUME:
		case BaseParam::GUI_PARAMETER_LEVEL:
			display_task->par_indic(m_xDisplayPosition, yDisplayPosition, m_descriptor->value + m_offset);
			break;
		case BaseParam::GUI_PARAMETER_MIX:
			display_task->mix_indic(m_xDisplayPosition, yDisplayPosition, m_descriptor->value + m_offset, 0);
			break;
		case BaseParam::GUI_PARAMETER_PAN:
			display_task->pan_indic(m_xDisplayPosition, yDisplayPosition, m_descriptor->value);
			break;
		case BaseParam::GUI_PARAMETER_NUM:
			display_task->num_5x7(m_xDisplayPosition, yDisplayPosition, m_descriptor->value + m_offset, 0);
			break;
		default: break;
	}
}
