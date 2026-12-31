#include "init.h"
#include "tasks/display_task.h"
#include "modulemenufactory.h"
#include "processing/tone_stages.h"
#include "preset_io.h"
#include "screens.h"
#include "paramlistmenu.h"
#include "listmenuparams/realparam.h"

const uint8_t eq_list[][10] = { "Equalizer", "Position" };

namespace
{
AbstractMenu *bandMenu(AbstractMenu *parent, TModuleRuntime &runtime, unsigned band)
{
	auto *menu = new ModuleMenu(parent, MENU_ABSTRACT, &runtime);
	auto *p = runtime.descriptor->parameter;
	auto *frequency = new RealParam(p + EqStage::Frequency + band);
	frequency->bind(runtime, EqStage::Frequency + band);
	frequency->setDisplayPosition(74);
	frequency->setDisplayBounds(EqStage::hz(band, frequency->minValue()), EqStage::hz(band, frequency->maxValue()));
	frequency->setDisplayPrecision(0);
	frequency->setUnits("Hz", 2);
	auto *q = new RealParam(p + EqStage::Q + band);
	q->bind(runtime, EqStage::Q + band);
	q->setDisplayPosition(80);
	q->setDisplayBounds(0.11f, 20.01f);
	BaseParam *rows[] = {frequency, q};
	menu->setParams(rows, 2);
	return menu;
}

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
		showChild(bandMenu(this, runtime, cursor - 2));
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
