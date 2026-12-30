#include "screens.h"
#include "panellistmenu.h"
#include "init.h"

namespace
{
class TapDelayMenu final : public PanelListMenu
{
public:
	TapDelayMenu() : PanelListMenu(3) { delay_time = del_p1 / 48; }

	void tapChanged() override { drawValue(0, 0); }

	void encoderPressed() override
	{
		if(selected() != 2) return PanelListMenu::encoderPressed();
		auto& source = prog_data[del_ex_tap];
		source = (source + 1) % 5;
		tap_ext_fl = source != 0;
		drawValue(2, 2);
	}

private:
	const char* label(uint8_t index) const override
	{
		static const char* const names[] = { "Time", "TAP", "Ext.F.SW TAP" };
		return names[index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		static const char* const divisions[] = { "1/1  ", "1/1.5", "1/2  ", "1/3  ", "1/4  ", "2/1  " };
		static const char* const sources[] = { "Off", "A1 ", "A2 ", "B1 ", "B2 " };
		if(index == 0) display_task->del_time_ind(60, row, delay_time, 1);
		if(index == 1) display_task->line_5x7(60, row, divisions[prog_data[d_tap_t] % 6], 0);
		if(index == 2) display_task->line_5x7(90, row, sources[prog_data[del_ex_tap] % 5], 0);
	}

	void adjust(bool increase) override
	{
		if(selected())
		{
			auto& division = prog_data[d_tap_t];
			if(increase && division < 5) ++division;
			if(!increase && division) --division;
			drawValue(1, 1);
			return;
		}

		if(increase ? delay_time >= 2730 : delay_time <= 10) return;
		int step = 1;
		if(!tim6.update_interrupt_flag())
		{
			// Preserve the effective asymmetric acceleration of the panel.
			if(tim6.counter > 0x1fff) step = (increase ? delay_time < 2720 : delay_time > 20) ? 10 : 1;
			else if(!increase) step = delay_time > 110 ? 100 : 1;
			else if(tim6.counter > 0xfff) step = delay_time < 2690 ? 30 : 1;
			else if(tim6.counter > 0x7ff) step = delay_time < 2630 ? 60 : 1;
			else step = delay_time < 2530 ? 100 : 1;
		}
		delay_time += increase ? step : -step;
		drawValue(0, 0);
		tim6.counter = 0;
		tim6.update_interrupt_flag_clear();
		tim6.enable();
		prog_data[d_tim_lo] = delay_time & 0xff;
		prog_data[d_tim_hi] = delay_time >> 8;
		del_param(12 | prog_data[d_tim_hi] << 8);
		del_param(13 | prog_data[d_tim_lo] << 8);
	}
};

class DelayMenu final : public PanelListMenu
{
public:
	DelayMenu() : PanelListMenu(15) {}

	void tapChanged() override
	{
		if(selected() < 8) display_task->del_time_ind(60, 1, delay_time, 1);
	}

	void encoderPressed() override
	{
		if(selected() == 1) return showChild(new TapDelayMenu);
		if(selected() != 11 && selected() != 12) return PanelListMenu::encoderPressed();
		auto& value = prog_data[selected() == 11 ? d_dir : d_tail];
		value = !value;
		if(selected() == 11) del_param(11 | value << 8);
		drawValue(selected(), rowOf(selected()));
	}

private:
	const char* label(uint8_t index) const override
	{
		static const char* const names[] =
		{
			"Volume", "Time", "FDBK", "LPF", "HPF", "DL Pan", "DL2 Vol", "DL2 Pan",
			"DL>>DL2", "DL Mdl", "M Rate", "Direct", "Tail", "ER Vol.", "ER Size"
		};
		return names[index];
	}

	static uint8_t& level(uint8_t index)
	{
		return prog_data[index == 13 ? ear_del_vol : index == 14 ? ear_del_size : d_vol + index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		switch(index)
		{
			case 1: display_task->del_time_ind(60, row, del_p1 / 48, 1); break;
			case 5:
			case 7: display_task->pan_indic(60, row, level(index)); break;
			case 11: display_task->line_5x7(60, row, prog_data[d_dir] ? "Reverse" : "Forward", 0); break;
			case 12: display_task->line_5x7(60, row, prog_data[d_tail] ? "On " : "Off", 0); break;
			default: display_task->par_indic(60, row, level(index)); break;
		}
	}

	void adjust(bool increase) override
	{
		uint8_t index = selected();
		auto& value = level(index);
		uint8_t limit = index == 5 || index == 7 ? 126 : 127;
		if(increase && value < limit) value = enc_speed_inc(value, limit);
		if(!increase && value) value = enc_speed_dec(value, 0);
		drawValue(index, rowOf(index));
		if(index < 11) del_param(index | value << 8);
		if(index == 13) ear_vol = value * value * 6.2000124000248e-5;
		if(index == 14)
		{
			rev_n = value * (8.3553f / 127.0f) + 0.3f;
			early_par(rev_n);
		}
	}
};

class ReverbMenu final : public PanelListMenu
{
public:
	ReverbMenu() : PanelListMenu(13) {}

	void encoderPressed() override
	{
		if(selected() == 12)
		{
			prog_data[rev_tail] = !prog_data[rev_tail];
			drawValue(12, 4);
		}
		else if(available(selected()) || selected() == 10 || selected() == 11)
			PanelListMenu::encoderPressed();
	}

private:
	const char* label(uint8_t index) const override
	{
		static const char* const names[] =
		{
			"Volume", "Type", "Time", "Size", "Damp", "LPF", "HPF", "Detune",
			"Diffus", "PreDL", "PreFDB", "NoPrDL", "Tail"
		};
		return names[index];
	}

	static bool available(uint8_t index)
	{
		auto type = prog_data[r_typ];
		if(index == 10 || index == 11) return prog_data[r_pre] > 20;
		if(type > 4) return index != 2 && index != 7;
		if(type == 4) return index != 3 && index != 4 && index != 7 && index != 8;
		if(!type) return index != 2 && index != 4 && index != 7 && index != 8;
		return true;
	}

	static uint8_t& level(uint8_t index)
	{
		return prog_data[index == 10 ? rev_fed : index == 11 ? rev_nofed : r_vol + index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		static const char* const types[] =
		{
			"Early ref", "Hall     ", "Room     ", "Plate    ", "Spring   ", "Gate     ", "Reverse  "
		};
		if(!available(index)) display_task->line_5x7(60, row, " ---     ", 0);
		else if(index == 1) display_task->line_5x7(60, row, types[prog_data[r_typ] % 7], 0);
		else if(index == 12) display_task->line_5x7(60, row, prog_data[rev_tail] ? "Off" : "On ", 0);
		else display_task->par_indic(60, row, level(index));
	}

	void adjust(bool increase) override
	{
		uint8_t index = selected();
		if(!available(index)) return;
		auto& value = level(index);
		if(increase ? value >= (index == 1 ? 6 : 127) : !value) return;
		if(index == 1) value += increase ? 1 : -1;
		else value = increase ? enc_speed_inc(value, 127) : enc_speed_dec(value, 0);

		if(index == 10) rev_fb_val = value * (0.9f / 127.0f);
		else if(index == 11) rev_nopr = value * (0.9f / 127.0f);
		else rever_par(index | value << 8);

		if(index == 1 || index == 9) refresh();
		else drawValue(index, rowOf(index));
	}
};

class EffectsMenu final : public PanelListMenu
{
public:
	EffectsMenu() : PanelListMenu(2) {}

	void encoderPressed() override
	{
		auto& enabled = prog_data[er_on];
		if(selected())
		{
			if(!enabled) return;
			if(prog_data[fx_type]) showChild(new ReverbMenu);
			else showChild(new DelayMenu);
			return;
		}

		enabled = (enabled + 1) % 3;
		ind_clean = 1;
		if(enabled) prog_data[fx_type] = enabled - 1;
		drawValue(0, 0);
		revmem_clean();
		ind_clean = 0;
	}

private:
	const char* label(uint8_t index) const override { return index ? "Edit" : "FX Type"; }

	void drawValue(uint8_t index, uint8_t row) override
	{
		if(!index)
			display_task->line_5x7(60, row, !prog_data[er_on] ? "Off   " : prog_data[fx_type] ? "Reverb" : "Delay ", 0);
	}
};
}

AbstractMenu* Screens::effects() { return new EffectsMenu; }
