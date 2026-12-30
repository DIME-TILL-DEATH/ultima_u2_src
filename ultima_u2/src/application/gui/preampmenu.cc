#include "modulemenufactory.h"
#include "processing/tone_stages.h"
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
			case 5:
				if(auto *amp = presetRuntime(PA_MODULE)) number(row, amp->descriptor->parameter[PowerAmpStage::PRESENCE].value);
				break;
		}
	}

	void adjust(bool increase) override
	{
		if(selected() == 1) lpFilt.SetLPF(changeFrequency(prog_data[lop], false, increase));
		else if(selected() == 3) hpFilt.SetHPF(changeFrequency(prog_data[hip], true, increase));
		else
		{
			auto *amp = presetRuntime(PA_MODULE);
			if(!amp) return;
			const auto &level = amp->descriptor->parameter[PowerAmpStage::PRESENCE];
			if(increase ? level.value >= level.max : level.value <= level.min) return;
			int next = increase ? enc_speed_inc(level.value, level.max) : enc_speed_dec(level.value, level.min);
			setParameter(parameterAddress(*amp, PowerAmpStage::PRESENCE), next);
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

// Only the bindings depend on the selected analogue channel.
class PreampMenu final : public ModuleMenu
{
public:
	PreampMenu(AbstractMenu *parent, TModuleRuntime *module) : ModuleMenu(parent, MENU_ABSTRACT, module)
	{
		auto *p = module->descriptor->parameter;
		BaseParam *rows[7];
		rows[0] = new StringListParam(p, {"Off       ", "Clean     ", "Crunch    ", "Lead      "}, 10);
		rows[1] = new StringListParam(p + PreampStage::Clean, {"1", "2", "3"}, 1);
		rows[0]->setUpdatedByClick(true);
		rows[1]->setUpdatedByClick(true);
		for(unsigned i = 2; i < 7; ++i)
		{
			rows[i] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, nullptr);
			if(i >= 4) rows[i]->setScaling(1, 64);
		}
		setParams(rows, 7);
		rebind();
	}

private:
	int boundMode = -1;
	void rebind()
	{
		using P = PreampStage;
		int mode = m_module->descriptor->parameter[P::Mode].value;
		if(mode == boundMode) return;
		boundMode = mode;
		m_currentPageNumber = -1;
		const auto channel = preampChangeType(mode);
		unsigned base = channel.bank;
		unsigned fields[] = {base + P::Model, base + P::Gain, channel.volume,
			base + P::Low, base + P::Mid, base + P::High};
		for(unsigned i = 1; i < 7; ++i)
		{
			m_paramsList[i]->bind(*m_module, fields[i-1]);
			m_paramsList[i]->setDisabled(!mode);
		}
		if(!mode) m_encoderKnobSelected = false;
	}
	void printPage(bool force = false) override
	{
		rebind();
		ModuleMenu::printPage(force);
	}
};
}

AbstractMenu* ModuleMenuFactory::createPreampMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	return new PreampMenu(parent, module);
}

AbstractMenu* Screens::filters() { return new FilterMenu; }
