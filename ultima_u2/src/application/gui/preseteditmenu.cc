#include "footswitch.h"
#include "processing/output_stages.h"
#include "processing/powerampstage.h"
#include "processing/effects.h"
#include "preset_io.h"
#include "screens.h"
#include "paramlistmenu.h"
#include "modulemenufactory.h"
#include "presetnamemenu.h"
#include "init.h"
#include "preset.h"

namespace
{
class PresetEditMenu final : public ParamListMenu
{
public:
	static constexpr TModuleType types[] = {NG_MODULE, CM_MODULE, PH_MODULE, FL_MODULE, PR_MODULE, PA_MODULE, IR_MODULE, EQ_MODULE, FT_MODULE, FX_MODULE, PRESET_LEVEL_MODULE};
	PresetEditMenu() : ParamListMenu(16) {}

	void encoderPressed() override
	{
		switch(selected())
		{
			case 0: case 1: case 2: case 3: case 4: case 5:
			case 6: case 7: case 8: case 9: case 10:
				showChild(ModuleMenuFactory::createModuleMenu(this, presetRuntime(types[selected()])));
				break;
			case 11:
				setInternalSwitch((currentPreset.internalSwitch + 1) & 1);
				drawValue(11, 3);
				break;
			case 12: showChild(Screens::footswitch(1)); break;
			case 13: break; // Selection and entry use release and hold.
			case 14: showChild(Screens::expression()); break;
			case 15:
				showChild(new PresetNameMenu(this, (uint8_t*)currentPreset.name, (uint8_t*)currentPreset.author));
				break;
		}
	}

	void encoderDblPressed() override
	{
		if(selected() != 13) return;
		external = (external + 1) % 4;
		drawValue(13, 5);
	}

	void encoderLongPressed() override
	{
		if(selected() == 13) showChild(Screens::footswitch(external + 2));
	}

	void keyEditEsc() override { showChild(Screens::savePreset()); }

private:
	uint8_t external = 0;

	const char* label(uint8_t index) const override
	{
		static const char* const names[] =
		{
			"[NG] Noise Gate", "[CM] Compressor", "[PH] Phaser", "[FL] Flanger",
			"[PR] Preamp", "[PA] PowerAmp", "[IR] CabSim", "[EQ] Equalizer",
			"[FT] Filters", "[FX] DL/RV", "Preset Level", "Int F.SW",
			"Int F.SW list", "Ext F.SW list", "EXP. list", "Rename"
		};
		return names[index];
	}

	void drawLabel(uint8_t index, uint8_t row, bool highlight) override
	{
		display_task->line_5x7(index < 10 ? 17 : 6, row, label(index), highlight ? 2 : 0);
	}

	void drawValue(uint8_t index, uint8_t row) override
	{
		static const char* const switches[] = { "A1", "A2", "B1", "B2" };
		if(index < 10)
		{
			auto *runtime = presetRuntime(types[index]);
			if(!runtime) return;
			const auto *p = runtime->descriptor->parameter;
			bool on = p[0].value != 0;
			if(types[index] == IR_MODULE) on &= impulse_flag != 0;
			if(types[index] == FX_MODULE) on = EffectsStage::isEnabled(p[0].value);
			if(types[index] == FT_MODULE)
			{
				auto *amp = presetRuntime(PA_MODULE);
				on = p[FilterStage::LP_SLOPE].value || p[FilterStage::HP_SLOPE].value ||
					(amp && amp->descriptor->parameter[PowerAmpStage::PRESENCE_ENABLED].value);
			}
			display_task->QuadPrint(6, row, on);
		}
		else if(index == 11) display_task->line_5x7(59, row, currentPreset.internalSwitch == 1 ? "CTRL/TAP " : "CTRL/PRST", 0);
		else if(index == 13) display_task->line_5x7(91, row, switches[external], 0);
	}

	bool usePageIcon() const override { return false; }

	void drawHeader() override
	{
		bool second = selected() >= 8;
		display_task->Strel_print(117, second ? 0 : 7, second);
	}
};
}

AbstractMenu* Screens::editPreset() { return new PresetEditMenu; }
