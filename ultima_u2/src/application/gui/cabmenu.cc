#include "screens.h"
#include "panellistmenu.h"
#include "irbrowsermenu.h"
#include "fs_browser.h"
#include "init.h"
#include "preset_io.h"

namespace
{
class PresetLevelMenu final : public AbstractMenu
{
public:
	bool usesMeters() const override { return true; }
	void show(TShowMode mode) override
	{
		display_task->clear();
		display_task->line_5x7(7, 3, "In ", 0);
		display_task->line_5x7(7, 4, "Out", 0);
		display_task->line_5x7(0, 1, "Preset Level", 0);
		refresh();
	}

	void refresh() override { display_task->par_indic(75, 1, prog_data[pres_lev]); }
	void encoderClockwise() override { adjust(true); }
	void encoderCounterClockwise() override { adjust(false); }

private:
	void adjust(bool increase)
	{
		auto& value = prog_data[pres_lev];
		if(increase && value < 127) value = enc_speed_inc(value, 127);
		if(!increase && value) value = enc_speed_dec(value, 0);
		p_vol = powf(value, 2.0f) * (1.0f / powf(127.0f, 2.0f));
		refresh();
	}
};

class CabMixMenu final : public PanelListMenu
{
public:
	CabMixMenu() : PanelListMenu(2) {}
	bool usesMeters() const override { return true; }

private:
	void drawHeader() override
	{
		display_task->line_5x7(7, 3, "In ", 0);
		display_task->line_5x7(7, 4, "Out", 0);
	}

	const char* label(uint8_t index) const override { return index ? "IR/Dry" : "IR volume"; }
	void drawLabel(uint8_t index, uint8_t row, bool highlight) override
	{
		display_task->line_5x7(0, index ? 6 : 1, label(index), highlight ? 2 : 0);
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		if(index) display_task->mix_indic(75, 6, prog_data[ir_mix], 1);
		else display_task->par_indic(75, 1, prog_data[cab_vol]);
	}

	void adjust(bool increase) override
	{
		auto& value = prog_data[selected() ? ir_mix : cab_vol];
		uint8_t limit = selected() ? 126 : 127;
		if(increase && value < limit) value = enc_speed_inc(value, limit);
		if(!increase && value) value = enc_speed_dec(value, 0);
		if(!selected()) cab_volume = powf(value, 2.0f) * (0.99f / powf(127.0f, 2.0f)) + 0.01f;
		drawValue(selected(), selected());
	}
};

class CabMenu final : public PanelListMenu
{
public:
	CabMenu() : PanelListMenu(3, 3) {}

	void encoderPressed() override
	{
		switch(selected())
		{
			case 0:
				prog_data[cab_on] = !prog_data[cab_on];
				drawValue(0, 0);
				break;
			case 1: showChild(new CabMixMenu); break;
			case 2: showChild(new IrBrowserMenu(this)); break;
		}
	}

private:
	const char* label(uint8_t index) const override
	{
		static const char* const names[] = { "IR", "Vol/Mix", "WAV Browser" };
		return names[index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		if(!index) display_task->line_5x7(75, 0, prog_data[cab_on] ? "On " : "Off", 0);
	}

	void drawHeader() override
	{
		if(PresetIO::hasPreview())
		{
			emb_string name;
			fs_browser_task->browser_name(name);
			display_task->line_5x7(1, 3, name.c_str(), 0);
		}
		else if(impulse_flag) display_task->line_5x7(1, 3, PresetIO::impulsePath() + 3, 0);
		else display_task->line_5x7(30, 3, "No impulse", 0);
	}
};
}

AbstractMenu* Screens::presetLevel() { return new PresetLevelMenu; }
AbstractMenu* Screens::cab() { return new CabMenu; }
