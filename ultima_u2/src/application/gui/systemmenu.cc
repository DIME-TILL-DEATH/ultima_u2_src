#include "screens.h"
#include "footswitch.h"
#include "adc.h"
#include "paramlistmenu.h"
#include "modulemenufactory.h"
#include "preset_io.h"
#include "init.h"
#include "u2_system.h"
#include "fs_browser.h"

namespace
{
bool pedalAvailable()
{
	return system_file.exp_On_Off && !system_file.f_sw_exp;
}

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
		if(!standalone && !pedalAvailable()) return;
		uint16_t sample = adc.converter_1.regular_data;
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
		system_file.exp_calib_lo = minimum;
		system_file.exp_calib_hi = sample;
		if(standalone) fs_browser_task->write("/system.ult", 0, sizeof(system_file_t), &system_file);
		applyCalibration();
		returnToParent();
	}

	void keyEditEsc() override {}
	void expressionChanged() override
	{
		if(!pedalAvailable()) returnToParent();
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
				system_file.fs_inver = (system_file.fs_inver + 1) % 5;
				init_ext_fs();
				break;
			case 1:
				system_file.f_sw_exp ^= 1;
				if(system_file.f_sw_exp)
				{
					adc_contr_init();
					gpioe.pin0_set();
					gpioe.pin1_set();
				}
				else adc_init();
				applyExpression(pedalAvailable(), adc_get_val());
				expressionChanged();
				break;
			case 2:
				if(pedalAvailable()) showChild(new CalibrationMenu);
				return;
			case 3: return ParamListMenu::encoderPressed();
			case 4: return showChild(ModuleMenuFactory::createModuleMenu(this, &globalGateRuntime));
			case 5: system_file.glob_cab ^= 1; break;
			case 6: return showChild(ModuleMenuFactory::createModuleMenu(this, &metronomeRuntime));
		}
		drawValue(selected(), displayRow(selected()));
	}

	void keyEditEsc() override
	{
		fs_browser_task->priority(1);
		fs_browser_task->write("/system.ult", 0, sizeof(system_file_t), &system_file);
		fs_browser_task->priority(1);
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
		if(index == 2) return pedalAvailable() ? "Exp.Calibrate" : "Exp. OFF     ";
		return names[index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		static const char* const modes[] = { "Direct   ", "Inverse  ", "MIDI     ", "2-Preamps", "CTR. A   " };
		switch(index)
		{
			case 0: display_task->line_5x7(68, row, modes[system_file.fs_inver % 5], 0); break;
			case 1: display_task->line_5x7(90, row, system_file.f_sw_exp ? "CTR.B" : "EXP. ", 0); break;
			case 3:
				display_task->num_5x7(72, row, system_file.midi_ch + 1, 0);
				display_task->line_5x7(72, row, " ", 0);
				break;
			case 5: display_task->line_5x7(68, row, system_file.glob_cab ? "Off" : "On ", 0); break;
		}
	}

	void adjust(bool increase) override
	{
		if(increase && system_file.midi_ch < 15) ++system_file.midi_ch;
		if(!increase && system_file.midi_ch) --system_file.midi_ch;
		drawValue(3, 4);
	}
};
}

AbstractMenu* Screens::system() { return new SystemMenu; }
