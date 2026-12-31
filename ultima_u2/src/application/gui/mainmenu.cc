#include "u2_system.h"
#include "processing/effects.h"
#include "mainmenu.h"
#include "modulemenufactory.h"
#include "screens.h"
#include "init.h"
#include "preset.h"
#include "preset_io.h"
#include "tasks/dsp_service_task.h"

namespace
{
class TunerMenu final : public AbstractMenu
{
public:
	explicit TunerMenu(bool fromSwitch) : fromSwitch(fromSwitch) {}

	void show(TShowMode mode) override
	{
		System::enterTuner(fromSwitch);
	}

	void keyEditEsc() override { gui_task->reloadPreset(); }
	void encoderPressed() override { keyEditEsc(); }
	void footswitchPressed() override { keyEditEsc(); }
	void footswitchLongPressed() override { keyEditEsc(); }

private:
	bool fromSwitch;
};

class UsbMenu final : public AbstractMenu
{
public:
	void show(TShowMode mode) override
	{
		display_task->clear();
		display_task->line_12x13(5, 0, "PC is connected", 0);
	}
};

class SaveDestinationMenu final : public PresetSelectionMenu
{
public:
	void show(TShowMode mode) override
	{
		number = system_file.preset_num;
		drawPreset(true);
	}

	void encoderPressed() override
	{
		if(!PresetIO::save(number)) return display_task->line_5x7(0, 7, "Save failed", 0);
		gui_task->reloadPreset();
	}

	void keyEditEsc() override { gui_task->reloadPreset(); }

private:
	void drawFooter() override { display_task->line_12x13(46, 6, "Save?", 0); }
};

class SaveMenu final : public AbstractMenu
{
public:
	void show(TShowMode mode) override
	{
		display_task->clear();
		display_task->line_12x13(46, 0, "Save?", 0);
		for(uint8_t i = 0; i < 4; ++i) draw(i, false);
		restartBlinking(1);
		task();
	}

	void task() override { draw(choice, blinkFlag); }
	void encoderClockwise() override { if(choice < 3) move(choice + 1); }
	void encoderCounterClockwise() override { if(choice) move(choice - 1); }
	void encoderPressed() override;
	void keyEditEsc() override { gui_task->reloadPreset(); }

private:
	void draw(uint8_t index, bool highlight)
	{
		static const char* const actions[] = { "YES", " NO", "RTN", "CL" };
		display_task->line_12x13(index * 35 + 2, 4, actions[index], highlight ? 2 : 0);
	}

	void move(uint8_t next)
	{
		draw(choice, false);
		choice = next;
		restartBlinking(1);
		task();
	}

	uint8_t choice = 0;
};

class ClearPresetMenu final : public AbstractMenu
{
public:
	void show(TShowMode mode) override
	{
		display_task->clear();
		display_task->line_12x13(12, 1, "Sure you want", 0);
		display_task->line_12x13(34, 3, "to clear?", 0);
		select(false);
	}

	void task() override
	{
		display_task->line_12x13(confirm ? 72 : 37, 5, confirm ? "YES" : "NO", blinkFlag ? 2 : 0);
	}

	void encoderClockwise() override { select(true); }
	void encoderCounterClockwise() override { select(false); }
	void encoderPressed() override
	{
		if(confirm && !PresetIO::erase()) return display_task->line_5x7(0, 7, "Clear failed", 0);
		gui_task->reloadPreset();
	}
	void keyEditEsc() override { gui_task->reloadPreset(); }

private:
	void select(bool yes)
	{
		confirm = yes;
		display_task->line_12x13(yes ? 37 : 72, 5, yes ? "NO" : "YES", 0);
		restartBlinking(1);
		task();
	}
	bool confirm = false;
};

void SaveMenu::encoderPressed()
{
	switch(choice)
	{
		case 0: showChild(new SaveDestinationMenu); break;
		case 1: keyEditEsc(); break;
		case 2: returnToParent(); break;
		case 3: showChild(new ClearPresetMenu); break;
	}
}
}

AbstractMenu* Screens::tuner(bool fromSwitch) { return new TunerMenu(fromSwitch); }
AbstractMenu* Screens::usb() { return new UsbMenu; }
AbstractMenu* Screens::savePreset() { return new SaveMenu; }

void PresetSelectionMenu::move(bool forward)
{
	if(forward) number = number == FS_PRESETS_COUNT ? 1 : number + 1;
	else number = number == 1 ? FS_PRESETS_COUNT : number - 1;
	restartBlinking(1);
	drawPreset(true);
}

void PresetSelectionMenu::encoderClockwise() { move(true); }
void PresetSelectionMenu::encoderCounterClockwise() { move(false); }

void PresetSelectionMenu::drawPreset(bool preview)
{
	previewActive = preview;
	missingImpulse = preview ? !PresetIO::preview(number) : !impulse_flag;
	display_task->clear();
	char name[16] = {}, author[16] = {};
	memcpy(name, preview ? PresetIO::previewInfo().name : currentPreset.name, 15);
	memcpy(author, preview ? PresetIO::previewInfo().author : currentPreset.author, 15);
	display_task->line_5x7(2, 0, name, 0);
	display_task->line_5x7(2, 1, author, 0);
	display_task->prog_indic(number, 1, missingImpulse);
	// The display request carries IR availability along with the preview mode.
	display_task->icon_eff(preview ? (missingImpulse ? 1 : 2) : 0);
	drawFooter();
}

void PresetSelectionMenu::drawFooter()
{
	display_task->line_12x13(16, 6, "IR CabSim/FX", 0);
}

void PresetSelectionMenu::task()
{
	display_task->prog_indic(number, blinkFlag, missingImpulse);
}

void MainMenu::show(TShowMode mode)
{
	number = system_file.preset_num;
	showImpulse = false;
	lastIcons = PresetIO::activeIcons();
	drawPreset(false);
	if(auto *message = PresetIO::loadWarning()) display_task->line_5x7(0, 7, message, 0);
}

void MainMenu::drawFooter()
{
	showImpulse = false;
	if(number == system_file.preset_num && previewActive) tap_fs_fl = 0;
	PresetSelectionMenu::drawFooter();
}

void MainMenu::refresh()
{
	if(number == system_file.preset_num && !showImpulse && !tap_fs_fl)
	{
		lastIcons = PresetIO::activeIcons();
		display_task->icon_eff(0);
	}
}

void MainMenu::parametersApplied(uint32_t slots)
{
	if(previewActive || showImpulse || tap_fs_fl || !(slots & ((1u << MAX_PRESET_MODULES)-1))) return;
	const auto icons = PresetIO::activeIcons();
	if(icons != lastIcons) refresh();
}

void MainMenu::task()
{
	if(number == system_file.preset_num) return;
	PresetSelectionMenu::task();
	gui_task->blinkIndicators(blinkFlag);
}

void MainMenu::tapChanged()
{
	if(!tap_fs_fl || showImpulse) return;
	display_task->line_12x13_clean(35, 4, 54);
	display_task->del_time_ind(35, 4, presetRuntime(DL_MODULE)->descriptor->parameter[DelayStage::Time].value, 0);
}

void MainMenu::encoderPressed()
{
	if(number != system_file.preset_num)
	{
		gui_task->requestPreset(number);
		return;
	}
	tim9.disable();
	bool quick = !tim9.update_interrupt_flag();
	tim9.counter = 0;
	tim9.update_interrupt_flag_clear();
	tim9.enable();
	if(quick)
	{
		showChild(ModuleMenuFactory::createModuleMenu(this, &masterRuntime));
		return;
	}

	showImpulse = !showImpulse;
	display_task->line_12x13_clean(0, 2, 127);
	display_task->line_12x13_clean(0, 4, 127);
	display_task->line_12x13_clean(0, 6, 127);
	if(showImpulse)
	{
		if(impulse_flag) display_task->line_5x7(1, 4, PresetIO::impulsePath(), 0);
		else display_task->line_5x7(0, 4, "No impulse", 0);
		return;
	}
	if(tap_fs_fl)
	{
		display_task->line_12x13(45, 2, "TAP", 0);
		tapChanged();
	}
	else refresh();
	PresetSelectionMenu::drawFooter();
}

void MainMenu::encoderLongPressed()
{
	if(number == system_file.preset_num) showChild(Screens::system());
}

void MainMenu::keyEditEsc()
{
	if(number == system_file.preset_num) showChild(Screens::editPreset());
	else
	{
		number = system_file.preset_num;
		drawPreset(true);
	}
}

void MainMenu::footswitchLongPressed()
{
	switch(currentPreset.internalSwitch)
	{
		case 0:
			gui_task->requestPreset(system_file.preset_old);
			break;
		case 1:
			showImpulse = false;
			PresetSelectionMenu::drawFooter();
			display_task->line_12x13_clean(0, 2, 54);
			display_task->line_12x13_clean(0, 4, 127);
			if(tap_fs_fl)
			{
				tap_fs_fl = 0;
				refresh();
			}
			else if(presetRuntime(FX_MODULE)->descriptor->parameter[0].value == EffectsStage::Delay)
			{
				tap_fs_fl = 1;
				display_task->line_12x13(45, 2, "TAP", 0);
				tapChanged();
			}
			else
			{
				display_task->line_12x13(11, 4, "Nothing to Tap", 0);
				gui_task->gu_del(1500);
				display_task->line_12x13_clean(11, 4, 116);
				refresh();
			}
			break;
		case 2:
		case 3:
			showChild(Screens::tuner(false));
			break;
	}
}
