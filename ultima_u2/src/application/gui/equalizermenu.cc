#include "init.h"
#include "tasks/display_task.h"
#include "modulemenufactory.h"
#include "processing/tone_stages.h"
#include "preset_io.h"
#include "screens.h"
#include "panellistmenu.h"
#include "format.h"

const uint8_t eq_list[][10] = { "Equalizer", "Position" };

namespace
{
class EqBandMenu final : public PanelListMenu
{
public:
	EqBandMenu(TModuleRuntime &runtime, uint8_t band) : PanelListMenu(2, 0), runtime(runtime), band(band) {}

private:
	TModuleRuntime &runtime;
	const uint8_t band;

	const char* label(uint8_t index) const override { return index ? "Bandwidth(Q)" : "Frequency"; }

	void drawValue(uint8_t index, uint8_t row) override
	{
		emb_string text;
		if(index)
		{
			display_task->line_5x7_clean(80, 1, "    ");
			emb_printf::sprintf(text, "%1.1", (runtime.descriptor->parameter[EqStage::Q + band].value + 100.0f) * 0.1f + 0.11f);
			display_task->line_5x7(80, 1, text.c_str(), 0);
		}
		else
		{
			display_task->line_5x7_clean(74, 0, "     ");
			emb_printf::sprintf(text, "%1", (uint16_t)EqStage::hz(band, runtime.descriptor->parameter[EqStage::Frequency + band].value));
			display_task->line_5x7(74, 0, text.c_str(), 0);
			display_task->line_5x7(115, 0, "Hz", 0);
		}
	}

	void adjust(bool increase) override
	{
		const unsigned field = (selected() ? EqStage::Q : EqStage::Frequency) + band;
		const auto &p = runtime.descriptor->parameter[field];
		if(increase ? p.value >= p.max : p.value <= p.min) return;
		int next = increase ? enc_speed_inc(p.value, p.max) : enc_speed_dec(p.value, p.min);
		setParameter(parameterAddress(runtime, field), next);
		drawValue(selected(), selected());
	}
};

class EqualizerMenu final : public AbstractMenu
{
public:
	explicit EqualizerMenu(TModuleRuntime &runtime) : runtime(runtime) {}
	void show(TShowMode mode) override
	{
		display_task->EqInit();
		refresh();
		for(unsigned band = 0; band < 5; ++band)
			display_task->EqInd(27 + band * 14, 4, value(EqStage::Gain + band), false);
		if(cursor >= 2) display_task->line_5x7(0, 3, "Press hold for edit", 2);
		restartBlinking(1);
		task();
	}

	void refresh() override
	{
		display_task->line_5x7(72, 0, value(EqStage::On) ? "On " : "Off", 0);
		display_task->line_5x7(72, 1, value(EqStage::Position) ? "Post" : "Pre ", 0);
	}

	void task() override { draw(editing || blinkFlag); }
	void encoderClockwise() override { turn(1); }
	void encoderCounterClockwise() override { turn(-1); }
	void encoderPressed() override
	{
		if(cursor >= 2) return;
		setParameter(parameterAddress(runtime, cursor), !value(cursor));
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
		showChild(new EqBandMenu(runtime, cursor - 2));
	}

private:
	TModuleRuntime &runtime;
	int value(unsigned field) const { return runtime.descriptor->parameter[field].value; }
	uint8_t cursor = 0;
	bool editing = false;

	void draw(bool highlight)
	{
		if(cursor < 2) display_task->line_5x7(0, cursor, (const char*)eq_list[cursor], highlight ? 2 : 0);
		else display_task->EqInd(27 + (cursor - 2) * 14, 4, value(EqStage::Gain + cursor - 2), highlight);
	}

	void turn(int delta)
	{
		if(editing)
		{
			unsigned field = EqStage::Gain + cursor - 2;
			setParameter(parameterAddress(runtime, field), value(field) + delta);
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

AbstractMenu* ModuleMenuFactory::createEqMenu(AbstractMenu*, TModuleRuntime *module)
{
	return new EqualizerMenu(*module);
}
