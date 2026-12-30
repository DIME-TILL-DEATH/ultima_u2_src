#include "processing/audio_process.h"
#include "preset_io.h"
#include "processing/tone_stages.h"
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
	virtual uint8_t* values(uint8_t index) const = 0;
	virtual void drawHeader() = 0;
	virtual void changed() {}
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
			auto& value = values(cursor)[column - 1];
			if(delta > 0 && value < 127) value = enc_speed_inc(value, 127);
			if(delta < 0 && value) value = enc_speed_dec(value, 0);
			changed();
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

	uint8_t* values(uint8_t index) const override { return &prog_data[ex_pr_lo + index * 2]; }

	void finished() override
	{
		if(values(cursor)[0] || values(cursor)[1]) return;
		switch(cursor)
		{
			case 0: p_vol = powf(prog_data[pres_lev], 2.0f) * (1.0f / powf(127.0f, 2.0f)); break;
			case 1:
			case 2:
				if(auto *preamp = presetRuntime(PR_MODULE))
				{
					using P = PreampStage;
					auto field = cursor == 1 ? P::CleanVolume : P::DriveVolume;
					auto target = cursor == 1 ? P::CleanLevel : P::DriveLevel;
					preampStage.modulate(target, P::volume(preamp->descriptor->parameter[field].value));
				}
				break;
		}
	}
};

struct Assignment
{
	const char* name;
	uint8_t value, owner;
	const char* const* options = nullptr;
	uint8_t count = 0;
};

const char* const toggle[] = { "Off Off", "Off On ", "On  Off" };
const char* const position[] = { "Off Off", "Off Pre", "Pre Off", "Off Pst", "Pst Off" };
const char* const models[] = { "Off Off", " 1   2 ", " 1   3 ", " 2   1 ", " 3   1 ", " 2   3 ", " 3   2 " };
const char* const effects[] = { "Off Off", "DL  RV ", "RV  DL " };
const char* const preamps[] =
{
	"Off Off", "Off CL ", "CL  Off", "Off CR ", "CR  Off", "Off LD ", "LD  Off",
	"CL  CR ", "CR  CL ", "CL  LD ", "LD  CL ", "CR  LD ", "LD  CR"
};

const Assignment assignments[] =
{
	{ "NG", Ng, sel_ng, toggle, 3 },
	{ "NG THR", Ng_th, sel_ng_th },
	{ "CM", Compres, sel_compr, toggle, 3 },
	{ "PH", Phaz, sel_ph, position, 5 },
	{ "FL", Flang, sel_fl, position, 5 },
	{ "PR Type", Pr, sel_pr, preamps, 13 },
	{ "PR Model", reamp_mod_, sel_preamp_mod_, models, 7 },
	{ "PR CL Gain", Preampgain, sel_cl_gain },
	{ "PR CL Volum", Cl_volum, sel_cl_vol },
	{ "PR CL Low", Pr_low, sel_cl_low },
	{ "PR CL Mid ", Pr_mid, sel_cl_mid },
	{ "PR CL High ", Pr_hi, sel_cl_hi },
	{ "PR CR Gain", Cranch_gain, sel_cr_gain },
	{ "PR CR Volum", Od_vol, sel_dr_vol },
	{ "PR CR Low", Od_low, sel_dr_low },
	{ "PR CR Mid ", Od_mid, sel_dr_mid },
	{ "PR CR High ", Od_hi, sel_dr_hi },
	{ "PR LD Gain", Lid_gain, sel_lid_gain },
	{ "PR LD Volum", Lid_vol, sel_lid_vol },
	{ "PR LD Low", Lid_low, sel_lid_low },
	{ "PR LD Mid ", Lid_mid, sel_lid_mid },
	{ "PR LD High ", Lid_hig, sel_lid_hig },
	{ "PA", Amp, sel_amp, toggle, 3 },
	{ "PA Volume", Amp_volum, sel_amp_vol },
	{ "PA Slave", Amp_slave, sel_amp_sl },
	{ "PA Presnc ", Amp_presence, sel_amp_pres },
	{ "IR CabSim", Cab, sel_cabsim, toggle, 3 },
	{ "EQ", Equa, sel_eq, toggle, 3 },
	{ "LPF", LPF, sel_lopass, toggle, 3 },
	{ "HPF", HPF, sel_hipass, toggle, 3 },
	{ "Presence", Presenc, sel_pres },
	{ "DL/RV", FX, sel_eff, toggle, 3 },
	{ "DL/RV Type", FX_typ, sel_eff_t, effects, 3 },
	{ "DL Volume", Del_volume, sel_del_v },
	{ "ER Volume", Ear_volume, set_ear_v },
	{ "RV Volume", Rev_volume, sel_rev_v },
	{ "Tuner", Tu, sel_tu, toggle, 2 }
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
		if(item.value == FX_typ && prog_data[FX]) return;
		auto& value = prog_data[item.value];
		value = (value + 1) % item.count;
		prog_data[item.owner] = value ? selector : 0;
		if(item.value == FX_typ) prog_data[er_on] = value != 0;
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
		auto owner = prog_data[assignments[cursor].owner];
		display_task->line_5x7(0, 0, headers[(owner && owner <= 5 ? owner : selector) - 1], 1);
	}

	const char* label(uint8_t index) const override { return assignments[index].name; }
	uint8_t* values(uint8_t index) const override { return &prog_data[assignments[index].value]; }

	const char* choice(uint8_t index) const override
	{
		const auto& item = assignments[index];
		if(item.value == FX_typ && prog_data[FX]) return "--- ---";
		return item.options ? item.options[prog_data[item.value] % item.count] : nullptr;
	}

	void changed() override
	{
		auto pair = values(cursor);
		prog_data[assignments[cursor].owner] = pair[0] || pair[1] ? selector : 0;
		drawHeader();
	}
};
}

AbstractMenu* Screens::expression() { return new ExpressionMenu; }
AbstractMenu* Screens::footswitch(unsigned selector) { return new FootswitchMenu(selector); }
