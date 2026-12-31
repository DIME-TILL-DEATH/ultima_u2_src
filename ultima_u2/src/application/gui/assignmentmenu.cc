#include "u2_system.h"
#include "footswitch.h"
#include "adc.h"
#include "processing/effects.h"
#include "processing/audio_process.h"
#include "preset_io.h"
#include "screens.h"
#include "abstractmenu.h"
#include "init.h"

namespace
{
// Both grids have a scrolling label and two independently editable endpoints.
class AssignmentMenu : public AbstractMenu
{
public:
	void show(TShowMode mode) override
	{
		display_task->clear();
		restartBlinking(1);
		refresh();
	}

	void refresh() override
	{
		drawHeader();
		for(uint8_t i = 0; i < visible; ++i) drawRow(first() + i);
	}

	void task() override
	{
		if(column)
			display_task->num_5x7(column == 1 ? left : 108, row(cursor), values(cursor)[column - 1], blinkFlag ? 2 : 0);
		else display_task->line_5x7(6, row(cursor), label(cursor), blinkFlag ? 2 : 0);
	}

	void encoderPressed() override
	{
		column = (column + 1) % 3;
		if(!column) finished();
		drawRow(cursor);
		restartBlinking(1);
		task();
	}

	void encoderClockwise() override { turn(1); }
	void encoderCounterClockwise() override { turn(-1); }

protected:
	AssignmentMenu(uint8_t count, uint8_t visible, uint8_t left) : count(count), visible(visible), left(left) {}

	virtual const char* label(uint8_t index) const = 0;
	virtual const uint8_t* values(uint8_t index) const = 0;
	virtual void drawHeader() = 0;
	virtual void changed(unsigned first, unsigned second) = 0;
	virtual void finished() {}
	virtual const char* choice(uint8_t index) const { return nullptr; }
	uint8_t cursor = 0;

private:
	const uint8_t count, visible, left;
	uint8_t column = 0;

	uint8_t first() const { return cursor > count - visible ? count - visible : cursor; }
	uint8_t row(uint8_t index) const { return index - first() + 1; }

	void drawRow(uint8_t index)
	{
		uint8_t y = row(index);
		display_task->line_5x7(6, y, "           ", 0);
		display_task->line_5x7(6, y, label(index), index == cursor && (column || blinkFlag) ? 2 : 0);
		auto text = choice(index);
		if(text) display_task->line_5x7(left, y, text, 0);
		else
		{
			auto pair = values(index);
			if(!pair[0] && !pair[1] && !(index == cursor && column))
				display_task->line_5x7(left, y, left == 78 ? "Off  Off" : "Off Off", 0);
			else
			{
				display_task->num_5x7(left, y, pair[0], 0);
				display_task->num_5x7(108, y, pair[1], 0);
			}
		}
	}

	void turn(int delta)
	{
		if(column)
		{
			auto *pair = values(cursor);
			auto value = pair[column - 1];
			if(delta > 0 && value < 127) value = enc_speed_inc(value, 127);
			if(delta < 0 && value) value = enc_speed_dec(value, 0);
			changed(column == 1 ? value : pair[0], column == 2 ? value : pair[1]);
			task();
			return;
		}
		if(cursor + delta < 0 || cursor + delta >= count) return;
		cursor += delta;
		restartBlinking(1);
		refresh();
	}
};

class ExpressionMenu final : public AssignmentMenu
{
public:
	ExpressionMenu() : AssignmentMenu(6, 6, 78) {}

private:
	void drawHeader() override { display_task->line_5x7(0, 0, " Expression  Min  Max", 1); }

	const char* label(uint8_t index) const override
	{
		static const char* const names[] = { "Preset Vol", "PR CL Vol", "PR DR Vol", "PA Volume", "PA Slave", "PA Presnc" };
		return names[index];
	}

	const uint8_t* values(uint8_t index) const override { return currentPreset.expression[index]; }
	void changed(unsigned a, unsigned b) override { setExpression(cursor, a, b); }

	void finished() override
	{
		applyExpression(systemState.pedalAvailable(), adc_get_val());
	}
};

class FootswitchMenu final : public AssignmentMenu
{
public:
	explicit FootswitchMenu(uint8_t selector)
			: AssignmentMenu(sizeof(assignments) / sizeof(*assignments), 7, 84), selector(selector) {}

	void encoderPressed() override
	{
		const auto& item = assignments[cursor];
		if(!item.options) return AssignmentMenu::encoderPressed();
		if(item.action == SwitchAction::EffectType && effectSwitchAssigned()) return;
		auto value = (values(cursor)[0] + 1) % item.count;
		setAssignment(cursor, selector, value, 0);
		refresh();
	}

private:
	const uint8_t selector;

	void drawHeader() override
	{
		static const char* const headers[] =
		{
			" Int F.Switch Off On", " Ext F.SW A1  Off On", " Ext F.SW A2  Off On",
			" Ext F.SW B1  Off On", " Ext F.SW B2  Off On"
		};
		auto owner = currentPreset.switches[cursor].owner;
		display_task->line_5x7(0, 0, headers[(owner && owner <= 5 ? owner : selector) - 1], 1);
	}

	const char* label(uint8_t index) const override { return assignments[index].name; }
	const uint8_t* values(uint8_t index) const override { return currentPreset.switches[index].ends; }

	const char* choice(uint8_t index) const override
	{
		const auto& item = assignments[index];
		if(item.action == SwitchAction::EffectType && effectSwitchAssigned()) return "--- ---";
		return item.options ? item.options[values(index)[0] % item.count] : nullptr;
	}

	void changed(unsigned first, unsigned second) override
	{
		setAssignment(cursor, selector, first, second);
		drawHeader();
	}
};
}

AbstractMenu* Screens::expression() { return new ExpressionMenu; }
AbstractMenu* Screens::footswitch(unsigned selector) { return new FootswitchMenu(selector); }
