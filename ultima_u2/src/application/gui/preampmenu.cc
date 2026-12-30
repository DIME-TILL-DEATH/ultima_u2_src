#include "processing/audio_process.h"
#include "screens.h"
#include "preset_io.h"
#include "processing/powerampstage.h"
#include "panellistmenu.h"
#include "filt.h"
#include "format.h"
#include "distor.h"
#include "processing/firstorderfilters.h"

extern Distor dist;
extern PassFilter hpFilt;
extern PassFilter lpFilt;

namespace
{
const char* const slopes[] = { "Off  ", "-6dB", "-12dB", "-18dB" };

float frequency(bool highPass, uint8_t value)
{
	if(highPass) return value * (980.0f / 255.0f) + 20.0f;
	return powf(195 - value, 2.0) * (19000.0 / powf(195.0, 2.0)) + 1000.0;
}

void number(uint8_t row, uint16_t value)
{
	emb_string text;
	emb_printf::sprintf(text, "%1", value);
	display_task->line_5x7_clean(80, row, "     ");
	display_task->line_5x7(80, row, text.c_str(), 0);
}

float changeFrequency(uint8_t& value, bool highPass, bool increase)
{
	int limit = highPass ? 255 : 195;
	if(increase == highPass)
	{
		if(value < limit) value = enc_speed_inc(value, limit);
	}
	else if(value) value = enc_speed_dec(value, 0);
	return frequency(highPass, value);
}

class FilterMenu final : public PanelListMenu
{
public:
	FilterMenu() : PanelListMenu(6) {}

	void encoderPressed() override
	{
		switch(selected())
		{
			case 0: prog_data[lop_on] = (prog_data[lop_on] + 1) & 3; break;
			case 2: prog_data[hip_on] = (prog_data[hip_on] + 1) & 3; break;
			case 4: prog_data[pr_on] = !prog_data[pr_on]; break;
			default: PanelListMenu::encoderPressed(); return;
		}
		drawValue(selected(), selected());
	}

private:
	const char* label(uint8_t index) const override
	{
		static const char* const names[] = { "LPF", "Frequency", "HPF", "Frequency", "Presence", "Level" };
		return names[index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		switch(index)
		{
			case 0:
			case 2:
				display_task->line_5x7(80, row, slopes[prog_data[index ? hip_on : lop_on] & 3], 0);
				break;
			case 1:
			case 3:
				number(row, frequency(index == 3, prog_data[index == 3 ? hip : lop]));
				display_task->line_5x7(115, row, "Hz", 0);
				break;
			case 4: display_task->line_5x7(80, row, prog_data[pr_on] ? "On " : "Off", 0); break;
			case 5: number(row, prog_data[presen_vol]); break;
		}
	}

	void adjust(bool increase) override
	{
		if(selected() == 1) lpFilt.SetLPF(changeFrequency(prog_data[lop], false, increase));
		else if(selected() == 3) hpFilt.SetHPF(changeFrequency(prog_data[hip], true, increase));
		else
		{
			for(auto &amp : moduleRuntime)
			{
				if(!amp.descriptor || amp.descriptor->type != PA_MODULE) continue;
				auto &level = amp.descriptor->parameter[PowerAmpStage::PRESENCE];
				if(increase && level.value < level.max) level.value = enc_speed_inc(level.value, level.max);
				else if(!increase && level.value > level.min) level.value = enc_speed_dec(level.value, level.min);
				else return;
				publishModule(amp, PowerAmpStage::PRESENCE);
				break;
			}
		}
		drawValue(selected(), selected());
	}
};

// The original drive_init entry was disabled. Keep its eight-row editor
// available without adding a new item to the seven-row preamp screen.
class DriveFilterMenu final : public PanelListMenu
{
public:
	DriveFilterMenu() : PanelListMenu(8, 0) {}

	void encoderPressed() override
	{
		if(!(selected() & 1)) return PanelListMenu::encoderPressed();
		auto& value = prog_data[prf_LP1 + selected()];
		value = (value + 1) & 3;
		drawValue(selected(), selected());
	}

private:
	const char* label(uint8_t index) const override
	{
		static const char* const names[] =
		{
			"LPF1_frec", "LPF1_fac ", "HPF1_frec", "HPF1_fac ",
			"LPF2_frec", "LPF2_fac ", "HPF2_frec", "HPF2_fac "
		};
		return names[index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		auto value = prog_data[prf_LP1 + index];
		if(index & 1) display_task->line_5x7(80, row, slopes[value & 3], 0);
		else number(row, frequency(index & 2, value));
	}

	void adjust(bool increase) override
	{
		float hz = changeFrequency(prog_data[prf_LP1 + selected()], selected() & 2, increase);
		if(selected() & 2) dist.clip_HPF(hz, selected() / 4);
		else dist.clip_LPF(hz, selected() / 4);
		number(selected(), hz);
	}
};

class PreampMenu final : public PanelListMenu
{
public:
	PreampMenu() : PanelListMenu(7) {}

	void encoderPressed() override
	{
		if(!selected()) changeType();
		else if(!type()) return;
		else if(selected() == 1)
		{
			auto& model = prog_data[pr_over_cl + type() - 1];
			model = (model + 1) % 3;
			applyModel();
		}
		else return PanelListMenu::encoderPressed();
		refresh();
	}

private:
	static uint8_t type() { return prog_data[preamp_on] & 3; }
	static uint8_t toneBase() { return type() == 3 ? ld_low : type() == 2 ? od_low : preamp_lo; }

	const char* label(uint8_t index) const override
	{
		static const char* const names[] = { "Preamp", "Model", "Gain", "Volume", "Low", "Mid", "High" };
		return names[index];
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		static const char* const types[] = { "Off       ", "Clean     ", "Crunch    ", "Lead      " };
		if(!index) display_task->line_5x7(60, row, types[type()], 0);
		else if(index == 1)
		{
			display_task->num_5x7(48, row, type() ? prog_data[pr_over_cl + type() - 1] + 1 : 1, 0);
			display_task->line_5x7(48, row, "  ", 0);
		}
		else if(index == 2) display_task->par_indic(60, row, prog_data[type() ? prc_gain + type() - 1 : prc_gain]);
		else if(index == 3) display_task->par_indic(60, row, prog_data[type() < 2 ? preamp_vol : od_vol]);
		else if(type()) display_task->par_indic(60, row, int8_t(prog_data[toneBase() + index - 4]) + 64);
	}

	void adjust(bool increase) override
	{
		if(!type()) return;
		if(selected() >= 4)
		{
			uint8_t band = selected() - 4;
			auto& value = prog_data[toneBase() + band];
			int tone = int8_t(value);
			if(increase && tone < 63) value = enc_speed_inc(tone, 63);
			if(!increase && tone > -64) value = enc_speed_dec(tone, -64);
			pre_param(band, coeff_preamp, int8_t(value));
		}
		else
		{
			auto& value = prog_data[selected() == 2 ? prc_gain + type() - 1 : (type() < 2 ? preamp_vol : od_vol)];
			if(increase && value < 127) value = enc_speed_inc(value, 127);
			if(!increase && value) value = enc_speed_dec(value, 0);
			if(selected() == 2) pr_ga = value * value * 0.001178002f + 1.0f;
			else (type() < 2 ? pream_vol : od_volume) = powf(value, 2.0f) * (1.0f / powf(127.0f, 2.0f));
		}
		drawValue(selected(), selected());
	}

	void applyModel()
	{
		auto model = prog_data[pr_over_cl + type() - 1];
		if(model > 2) return;
		float lp = model == 0 ? 8000.0f : model == 1 ? 4000.0f : 3000.0f;
		float hp = model == 0 ? 120.0f : 20.0f;
		dist.clip_LPF(lp, 0);
		dist.clip_LPF(lp, 1);
		dist.clip_HPF(hp, 0);
		dist.clip_HPF(hp, 1);
	}

	void changeType()
	{
		prog_data[preamp_on] = (type() + 1) % 4;
		if(type())
		{
			m_vol_fl = 1;
			while(m_vol_fl != 2);
		}
		prog_data[od_on] = type() >= 2;
		if(type() < 2) gpioc.pin2_set();
		else
		{
			gpioc.pin2_reset();
			if(type() == 2) gpioc.pin3_reset();
			else gpioc.pin3_set();
		}
		if(!type()) return;
		m_vol_fl = 0;
		auto gain = prog_data[prc_gain + type() - 1];
		pr_ga = gain * gain * 0.000868002f + 1.0f;
		applyModel();
	}
};
}

AbstractMenu* Screens::preamp() { return new PreampMenu; }
AbstractMenu* Screens::filters() { return new FilterMenu; }
