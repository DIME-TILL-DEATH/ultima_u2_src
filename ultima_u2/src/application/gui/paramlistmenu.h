#ifndef _PARAMLISTMENU_H_
#define _PARAMLISTMENU_H_

#include "abstractmenu.h"

#include "listmenuparams/baseparam.h"
#include "listmenuparams/stringlistparam.h"
#include "listmenuparams/submenuparam.h"

class ParamListMenu : public AbstractMenu
{
public:
	ParamListMenu(AbstractMenu* parent, gui_menu_type menuType);
	~ParamListMenu() override;

	void setParams(BaseParam** settlingParamList, uint8_t setlingParamCount);

	virtual void show(TShowMode showMode = FirstShow) override;
	virtual void task() override;
	virtual void refresh() override;

	virtual void encoderPressed() override;
	virtual void encoderClockwise() override;
	virtual void encoderCounterClockwise() override;

	static constexpr uint8_t maxParamCount = MAX_MODULE_PARAMS;

	static constexpr uint8_t paramsOnPage = 8;

protected:
	// System settings and navigation rows read their labels/values directly.
	explicit ParamListMenu(uint8_t rows, uint8_t left = 6, uint8_t firstRow = 0);
	virtual const char* label(uint8_t index) const { return m_paramsList[index]->name(); }
	virtual void drawValue(uint8_t index, uint8_t row) { if(m_paramsCount) m_paramsList[index]->printParam(row); }
	virtual void drawLabel(uint8_t index, uint8_t row, bool highlight);
	virtual void drawHeader() {}
	virtual bool usePageIcon() const { return true; }
	uint8_t selected() const { return m_currentParamNum; }
	bool editing() const { return m_encoderKnobSelected; }
	uint8_t leftPad = 0, firstRow = 0;
	uint8_t m_currentParamNum{0};

	BaseParam* m_paramsList[maxParamCount]{};
	uint8_t m_paramsCount{0};

	uint8_t m_firstSelectableParam{0};
	int m_lastSelectableParam{-1};

	int8_t m_currentPageNumber{-1};

	uint8_t m_pagesCount{1};

	bool m_encoderKnobSelected{false};

	virtual void printPage(bool forceDrawIcon = false);
	virtual uint8_t displayRow(uint8_t index) const { return firstRow + index % paramsOnPage; }
	virtual void adjust(bool increase);
	void turn(bool clockwise);
};

#endif
