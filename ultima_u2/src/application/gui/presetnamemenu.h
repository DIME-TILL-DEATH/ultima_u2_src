#ifndef PRESETNAMEMENU_H_
#define PRESETNAMEMENU_H_

#include "abstractmenu.h"
#include "gui/fonts/font.h"

class PresetNameMenu : public AbstractMenu
{
public:
	PresetNameMenu(AbstractMenu* parent, uint8_t* presetName, uint8_t* presetNameAlt);

	void show(TShowMode showMode = FirstShow) override;
	void task() override;

	void encoderPressed() override;
	void encoderClockwise() override;
	void encoderCounterClockwise() override;

	void keyEditEsc() override;



private:
    void move(int delta);
    uint8_t& letter(int i);
    char symbol() const;
    void drawName(int i, int style);
    void drawKey(int style);
    void drawKeyboard();

	// Persistent preset data used outside this menu.
	uint8_t* m_name{nullptr};
	uint8_t* m_altName{nullptr};

	// Local UI state only: selection/index counters, not project-wide parameter data.
	uint8_t m_cursor{0};
	uint8_t m_symbolIndex{0};
	bool m_editMode{false};
	bool m_shift{false};

};

#endif /* PRESETNAMEMENU_H_ */
