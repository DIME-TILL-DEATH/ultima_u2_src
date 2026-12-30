#include "stringoutparam.h"

#include "gui/abstractmenu.h"
#include "gui/fonts/font.h"

#include "tasks/display_task.h"

StringOutParam::StringOutParam(const char* stringPtr)
	:BaseParam(BaseParam::GUI_PARAMETER_STRING_OUT, nullptr)
{
	m_stringPtr = stringPtr;
}

void StringOutParam::printParam(uint8_t row)
{
	if(m_stringPtr) display_task->line_5x7(m_xDisplayPosition, row, m_stringPtr, Font::fnsNormal);
}
