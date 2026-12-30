#include "paramlistmenu.h"
#include "gui/fonts/font.h"
#include "tasks/display_task.h"

ParamListMenu::ParamListMenu(AbstractMenu* parent, gui_menu_type menuType)
{
	topLevelMenu = parent;
	m_menuType = menuType;
}

ParamListMenu::ParamListMenu(uint8_t rows, uint8_t left, uint8_t first)
	: ParamListMenu(nullptr, MENU_ABSTRACT)
{
	leftPad = left;
	firstRow = first;
	m_lastSelectableParam = int(rows) - 1;
	m_pagesCount = (rows + paramsOnPage - 1) / paramsOnPage;
}

ParamListMenu::~ParamListMenu()
{
	for(unsigned i = 0; i < m_paramsCount; ++i) delete m_paramsList[i];
}

void ParamListMenu::setParams(BaseParam** rows, uint8_t count)
{
	m_paramsCount = count;
	for(unsigned i = 0; i < count; ++i) m_paramsList[i] = rows[i];
	m_lastSelectableParam = int(count) - 1;
	m_pagesCount = (count + paramsOnPage - 1) / paramsOnPage;
}

void ParamListMenu::show(TShowMode mode)
{
	restartBlinking(1);
	if(mode == FirstShow)
	{
		m_encoderKnobSelected = m_paramsCount == 1;
		while(m_firstSelectableParam < m_lastSelectableParam && m_paramsCount &&
			(m_paramsList[m_firstSelectableParam]->type() == BaseParam::GUI_PARAMETER_DUMMY ||
			 m_paramsList[m_firstSelectableParam]->type() == BaseParam::GUI_PARAMETER_STRING_OUT))
			++m_firstSelectableParam;
		m_currentParamNum = m_firstSelectableParam;
	}
	printPage(true);
}

void ParamListMenu::refresh()
{
	printPage();
}

void ParamListMenu::drawLabel(uint8_t index, uint8_t row, bool highlight)
{
	display_task->line_5x7(leftPad, row, label(index), highlight ? Font::fnsHighlight : Font::fnsNormal);
}

void ParamListMenu::task()
{
	if(m_lastSelectableParam >= 0 && !editing()) drawLabel(selected(), displayRow(selected()), blinkFlag);
}

void ParamListMenu::encoderPressed()
{
	if(m_lastSelectableParam < 0) return;
	if(m_paramsCount)
	{
		auto *row = m_paramsList[selected()];
		if(m_paramsCount == 1 || row->disabled()) return;
		if(row->updatedByClick()) return printPage();
		row->select(m_encoderKnobSelected);
		if(transitionPending()) return;
	}
	else m_encoderKnobSelected = !editing();
	restartBlinking(1);
	drawLabel(selected(), displayRow(selected()), true);
}

void ParamListMenu::encoderClockwise()
{
	turn(true);
}

void ParamListMenu::encoderCounterClockwise()
{
	turn(false);
}

void ParamListMenu::turn(bool clockwise)
{
	if(m_encoderKnobSelected)
	{
		adjust(clockwise);
		return;
	}

	int next = m_currentParamNum;
	for(;;)
	{
		next += clockwise ? 1 : -1;
		if(next < m_firstSelectableParam || next > m_lastSelectableParam) return;
		if(!m_paramsCount) break; // Custom rows, no descriptor array
		auto type = m_paramsList[next]->type();
		if(type != BaseParam::GUI_PARAMETER_DUMMY && type != BaseParam::GUI_PARAMETER_STRING_OUT) break;
	}
	m_currentParamNum = next;
	restartBlinking(1);
	printPage();
}

void ParamListMenu::adjust(bool increase)
{
	if(!m_paramsCount) return;
	BaseParam* param = m_paramsList[m_currentParamNum];
	if(increase != param->inverse()) param->increaseParam();
	else param->decreaseParam();
	if(param->type() == BaseParam::GUI_PARAMETER_LIST) printPage();
	else param->printParam(displayRow(m_currentParamNum));
}

void ParamListMenu::printPage(bool force)
{
	const int page = selected() / paramsOnPage;
	if(force || page != m_currentPageNumber)
	{
		display_task->clear();
		m_currentPageNumber = page;
		if(m_pagesCount > 1 && usePageIcon()) display_task->ic_print(0, page ? 1 : 2);
		drawHeader();
	}
	const int first = page * paramsOnPage;
	for(int i = first; i <= m_lastSelectableParam && i < first + paramsOnPage; ++i)
	{
		if(m_paramsCount && m_paramsList[i]->type() == BaseParam::GUI_PARAMETER_DUMMY) continue;
		auto row = displayRow(i);
		drawLabel(i, row, i == selected() && m_paramsCount != 1 && (editing() || blinkFlag));
		drawValue(i, row);
	}
}
