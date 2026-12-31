#include "screens.h"
#include "footswitch.h"
#include "ports/external_ports.h"
#include "paramlistmenu.h"
#include "modulemenufactory.h"
#include "preset_io.h"
#include "init.h"
#include "u2_system.h"
#include "fs_browser.h"

namespace
{
class CalibrationMenu final : public AbstractMenu
{
public:
	// Normal entry is the inline System prompt. The former standalone
	// calibration state has no panel shortcut in this firmware.
	explicit CalibrationMenu(bool standalone = false) : standalone(standalone) {}

	void show(TShowMode mode) override
	{
		if(standalone) display_task->clear();
		refresh();
	}

	void task() override
	{
		if(standalone)
			display_task->line_12x13(27, 4, maximum ? "Set to max" : "Set to min", blinkFlag ? 2 : 0);
	}

	void refresh() override
	{
		if(standalone) return task();
		display_task->line_5x7(84, 3, maximum ? "Set Max" : "Set Min", 0);
	}

	void encoderPressed() override
	{
		if(!standalone && !systemState.pedalAvailable()) return;
		uint16_t sample = ExpressionPort::calibrationSample();
		if(standalone)
		{
			display_task->line_12x13_clean(27, 4, 100);
			display_task->line_12x13(27, 4, "    Ok!", 0);
			gui_task->gu_del(1000);
		}
		if(!maximum)
		{
			minimum = sample;
			maximum = true;
			refresh();
			return;
		}
		if(!systemState.setCalibration(minimum, sample) || (standalone && !systemState.save()))
		{
			display_task->line_5x7(0, 0, "Calibration failed", 0);
			maximum = false;
			return;
		}
		returnToParent();
	}

	void keyEditEsc() override {}
	void expressionChanged() override
	{
		if(!systemState.pedalAvailable()) returnToParent();
	}

private:
	const bool standalone;
	uint16_t minimum = 0;
	bool maximum = false;
};

class SystemMenu final : public ParamListMenu
{
public:
	SystemMenu() : ParamListMenu(7, 0, 1) {}

	void encoderPressed() override
	{
		switch(selected())
		{
			case 0:
				systemState.nextSwitchMode();
				break;
			case 1:
				systemState.toggleExpressionPort();
				expressionChanged();
				break;
			case 2:
				if(systemState.pedalAvailable()) showChild(new CalibrationMenu);
				return;
			case 3: return ParamListMenu::encoderPressed();
			case 4: return showChild(ModuleMenuFactory::createModuleMenu(this, &systemState.gate()));
			case 5: systemState.toggleGlobalCab(); break;
			case 6: return showChild(ModuleMenuFactory::createModuleMenu(this, &systemState.metronome()));
		}
		drawValue(selected(), displayRow(selected()));
	}

	void keyEditEsc() override
	{
		if(!systemState.save())
		{
			display_task->line_5x7(0, 0, "System save failed", 0);
			return;
		}
		gui_task->reloadPreset();
	}

	void expressionChanged() override { drawLabel(2, 3, selected() == 2 && blinkFlag); }

private:
	void drawHeader() override { display_task->line_5x7(0, 0, "-------System--------", 0); }

	const char* label(uint8_t index) const override
	{
		static const char* const names[] =
		{
			"Ext F.SW A", "Ext F.SW B/Exp", "", "MIDI Channel", "Global N.Gate", "Global IR", "Metronome"
		};
		if(index == 2) return systemState.pedalAvailable() ? "Exp.Calibrate" : "Exp. OFF     ";
		return names[index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		static const char* const modes[] = { "Direct   ", "Inverse  ", "MIDI     ", "2-Preamps", "CTR. A   " };
		switch(index)
		{
			case 0: display_task->line_5x7(68, row, modes[systemState.switchMode() % 5], 0); break;
			case 1: display_task->line_5x7(90, row, systemState.controllerPort() ? "CTR.B" : "EXP. ", 0); break;
			case 3:
				display_task->num_5x7(72, row, systemState.midiChannel() + 1, 0);
				display_task->line_5x7(72, row, " ", 0);
				break;
			case 5: display_task->line_5x7(68, row, systemState.cabBypassed() ? "Off" : "On ", 0); break;
		}
	}

	void adjust(bool increase) override
	{
		systemState.adjustMidiChannel(increase);
		drawValue(3, 4);
	}
};
}

AbstractMenu* Screens::system() { return new SystemMenu; }
