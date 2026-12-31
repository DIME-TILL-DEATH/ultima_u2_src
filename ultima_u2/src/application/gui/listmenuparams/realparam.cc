#include "realparam.h"
#include "format.h"
#include "tasks/display_task.h"
#include <math.h>
#include <string.h>

RealParam::RealParam(TParamDescriptor *p) : BaseParam(GUI_PARAMETER_REAL, p) {}

void RealParam::setDisplayPrecision(uint8_t digits)
{
	precision = digits > 3 ? 3 : digits;
}

void RealParam::setDisplayBounds(float low, float high)
{
	scale = m_maxValue == m_minValue ? 0.f : (high - low) / (m_maxValue - m_minValue);
	origin = low - m_minValue * scale;
}

void RealParam::setUnits(const char *text, uint8_t size)
{
	unsigned i = 0;
	while(text && i < size && i + 1 < sizeof(units) && text[i])
	{
		units[i] = text[i];
		++i;
	}
	units[i] = 0;
}

void RealParam::printParam(uint8_t row)
{
	if(!m_descriptor || disabled()) return BaseParam::printParam(row);
	const float number = origin + m_descriptor->value * scale;
	emb_string text;
	if(!precision) emb_printf::sprintf(text, "%1", int32_t(roundf(number)));
	else
	{
		const char *formats[] = {"", "%1.1", "%1.2", "%1.3"};
		emb_printf::sprintf(text, formats[precision], number);
	}
	display_task->line_5x7_clean(m_xDisplayPosition, row, "       ");
	display_task->line_5x7(m_xDisplayPosition, row, text.c_str(), 0);
	if(units[0]) display_task->line_5x7(127 - 6 * strlen(units), row, units, 0);
}
