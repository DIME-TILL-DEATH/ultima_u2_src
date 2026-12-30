#pragma once

#include "paramlistmenu.h"

// Fixed panel layouts share the list cursor and paging, but render directly
// from preset bytes or system settings without allocating shadow descriptors.
class PanelListMenu : public ParamListMenu
{
public:
	void show(TShowMode mode = FirstShow) override;
	void task() override;
	void encoderPressed() override;

protected:
	explicit PanelListMenu(uint8_t rows, uint8_t x = 6, uint8_t y = 0);
	virtual const char* label(uint8_t index) const = 0;
	virtual void drawValue(uint8_t index, uint8_t row) {}
	virtual bool usePageIcon() const { return true; }
	virtual void drawHeader() {}
	virtual void drawLabel(uint8_t index, uint8_t row, bool highlight);
	virtual void adjust(bool increase) override {}
	void printPage(bool force = false) override;
	uint8_t selected() const { return m_currentParamNum; }
	bool editing() const { return m_encoderKnobSelected; }
	uint8_t rowOf(uint8_t index) const { return firstRow + index % paramsOnPage; }

private:
	uint8_t left;
	uint8_t firstRow;
};
