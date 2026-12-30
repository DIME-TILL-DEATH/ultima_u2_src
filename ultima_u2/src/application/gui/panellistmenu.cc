#include "panellistmenu.h"
#include "tasks/display_task.h"

PanelListMenu::PanelListMenu(uint8_t rows, uint8_t x, uint8_t y)
		: ParamListMenu(nullptr, MENU_ABSTRACT), left(x), firstRow(y)
{
	m_lastSelectableParam = rows - 1;
	m_pagesCount = (rows + paramsOnPage - 1) / paramsOnPage;
}

void PanelListMenu::show(TShowMode mode)
{
	restartBlinking(1);
	printPage(true);
}

void PanelListMenu::drawLabel(uint8_t index, uint8_t row, bool highlight)
{
	display_task->line_5x7(left, row, label(index), highlight ? 2 : 0);
}

void PanelListMenu::printPage(bool force)
{
	int page = selected() / paramsOnPage;
	if(force || page != m_currentPageNumber)
	{
		display_task->clear();
		m_currentPageNumber = page;
		if(m_pagesCount > 1 && usePageIcon()) display_task->ic_print(0, page ? 1 : 2);
		drawHeader();
	}

	uint8_t first = page * paramsOnPage;
	for(uint8_t i = first; i <= m_lastSelectableParam && i < first + paramsOnPage; ++i)
	{
		drawLabel(i, rowOf(i), i == selected() && (editing() || blinkFlag));
		drawValue(i, rowOf(i));
	}
}

void PanelListMenu::task()
{
	if(!editing()) drawLabel(selected(), rowOf(selected()), blinkFlag);
}

void PanelListMenu::encoderPressed()
{
	m_encoderKnobSelected = !editing();
	restartBlinking(1);
	drawLabel(selected(), rowOf(selected()), true);
}
