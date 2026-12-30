#include "screens.h"
#include "panellistmenu.h"
#include "filt.h"
#include "format.h"

const uint8_t eq_list[][10] = { "Equalizer", "Position" };

namespace
{
void applyBand(uint8_t band)
{
	filt_ini(band, prog_data + fr1, prog_data + q1);
	set_filt(band, prog_data[eq1 + band]);
}

class EqBandMenu final : public PanelListMenu
{
public:
	explicit EqBandMenu(uint8_t band) : PanelListMenu(2, 0), band(band) {}

private:
	const uint8_t band;

	const char* label(uint8_t index) const override { return index ? "Bandwidth(Q)" : "Frequency"; }

	void drawValue(uint8_t index, uint8_t row) override
	{
		emb_string text;
		if(index)
		{
			display_task->line_5x7_clean(80, 1, "    ");
			emb_printf::sprintf(text, "%1.1", (int8_t(prog_data[q1 + band]) + 100.0f) * 0.1f + 0.11f);
			display_task->line_5x7(80, 1, text.c_str(), 0);
		}
		else
		{
			display_task->line_5x7_clean(74, 0, "     ");
			emb_printf::sprintf(text, "%1", (uint16_t)freq1[band]);
			display_task->line_5x7(74, 0, text.c_str(), 0);
			display_task->line_5x7(115, 0, "Hz", 0);
		}
	}

	void adjust(bool increase) override
	{
		auto& byte = prog_data[(selected() ? q1 : fr1) + band];
		int value = int8_t(byte);
		int limit = selected() ? 99 : 100;
		if(increase && value < limit) byte = enc_speed_inc(value, limit);
		if(!increase && value > -100) byte = enc_speed_dec(value, -100);
		applyBand(band);
		drawValue(selected(), selected());
	}
};

class EqualizerMenu final : public AbstractMenu
{
public:
	void show(TShowMode mode) override
	{
		display_task->EqInit();
		if(cursor >= 2) display_task->line_5x7(0, 3, "Press hold for edit", 2);
		restartBlinking(1);
		task();
	}

	void refresh() override
	{
		display_task->line_5x7(72, 0, prog_data[eq_on] ? "On " : "Off", 0);
		display_task->line_5x7(72, 1, prog_data[eq_po] ? "Post" : "Pre ", 0);
	}

	void task() override { draw(editing || blinkFlag); }
	void encoderClockwise() override { turn(1); }
	void encoderCounterClockwise() override { turn(-1); }
	void encoderPressed() override
	{
		if(cursor >= 2) return;
		auto& flag = prog_data[cursor ? eq_po : eq_on];
		flag = !flag;
		refresh();
	}

	void encoderDblPressed() override
	{
		if(cursor >= 2) editing = !editing;
		draw(editing);
	}

	void encoderLongPressed() override
	{
		if(cursor < 2) return;
		editing = false;
		showChild(new EqBandMenu(cursor - 2));
	}

private:
	uint8_t cursor = 0;
	bool editing = false;

	void draw(bool highlight)
	{
		if(cursor < 2) display_task->line_5x7(0, cursor, (const char*)eq_list[cursor], highlight ? 2 : 0);
		else display_task->EqInd(27 + (cursor - 2) * 14, 4, prog_data[eq1 + cursor - 2], highlight);
	}

	void turn(int delta)
	{
		if(editing)
		{
			auto& gain = prog_data[eq1 + cursor - 2];
			if(gain + delta < 0 || gain + delta > 30) return;
			gain += delta;
			applyBand(cursor - 2);
		}
		else
		{
			if(cursor + delta < 0 || cursor + delta > 6) return;
			draw(false);
			cursor += delta;
			if(cursor == 2 && delta > 0) display_task->line_5x7(0, 3, "Press hold for edit", 2);
			if(cursor == 1 && delta < 0) display_task->line_5x7_clean(0, 3, "                   ");
			restartBlinking(1);
		}
		draw(true);
	}
};
}

AbstractMenu* Screens::equalizer() { return new EqualizerMenu; }
