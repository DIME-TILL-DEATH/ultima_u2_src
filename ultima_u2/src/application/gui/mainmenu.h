#pragma once

#include "abstractmenu.h"

class PresetSelectionMenu : public AbstractMenu
{
public:
	void encoderClockwise() override;
	void encoderCounterClockwise() override;
	void task() override;

protected:
	void drawPreset(bool preview);
	virtual void drawFooter();
	uint8_t number = 1;
	bool previewActive = false;

private:
	void move(bool forward);
	bool missingImpulse = false;
};

class MainMenu final : public PresetSelectionMenu
{
public:
	void show(TShowMode mode = FirstShow) override;
	void refresh() override;
	void task() override;
	void encoderPressed() override;
	void encoderLongPressed() override;
	void keyEditEsc() override;
	void footswitchLongPressed() override;
	void tapChanged() override;
	void parametersApplied(uint32_t slots) override;

private:
	void drawFooter() override;
	uint16_t lastIcons = 0;
	bool showImpulse = false;
};
