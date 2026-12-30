#include "modulemenufactory.h"
#include "listmenuparams/customparam.h"
#include "init.h"
#include "preset_io.h"
#include "irbrowsermenu.h"
#include "fs_browser.h"
#include "processing/output_stages.h"

namespace
{
class MeterMenu final : public ModuleMenu
{
public:
	using ModuleMenu::ModuleMenu;
	bool usesMeters() const override { return true; }
	uint8_t displayRow(uint8_t index) const override { return index ? 6 : 1; }
	void printPage(bool force) override
	{
		ModuleMenu::printPage(force);
		if(!force) return;
		display_task->line_5x7(7, 3, "In ", 0);
		display_task->line_5x7(7, 4, "Out", 0);
	}
};

class CabMenu final : public ModuleMenu
{
public:
	using ModuleMenu::ModuleMenu;
	void printPage(bool force) override
	{
		ModuleMenu::printPage(force);
		if(!force) return;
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

AbstractMenu* ModuleMenuFactory::createLevelMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	auto *menu = new MeterMenu(parent, MENU_ABSTRACT, module);
	BaseParam *row = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, module->descriptor->parameter);
	row->setDisplayPosition(75);
	menu->setParams(&row, 1);
	return menu;
}

AbstractMenu* ModuleMenuFactory::createCabMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	auto *menu = new CabMenu(parent, MENU_ABSTRACT, module);
	BaseParam *rows[] = {
		new StringListParam(module->descriptor->parameter, {"Off", "On "}, 3),
		new SubmenuParam(BaseParam::GUI_PARAMETER_SUBMENU, "Vol/Mix", [](AbstractMenu *parent) -> AbstractMenu*
		{
			auto *cab = presetRuntime(IR_MODULE);
			auto *mix = new MeterMenu(parent, MENU_ABSTRACT, cab);
			auto *p = cab->descriptor->parameter;
			BaseParam *fields[] = {
				new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, p + CabStage::VOLUME),
				new CustomParam(CustomParam::Mix, p + CabStage::MIX)
			};
			for(auto *row : fields) row->setDisplayPosition(75);
			mix->setParams(fields, 2);
			return mix;
		}, menu),
		new SubmenuParam(BaseParam::GUI_PARAMETER_SUBMENU, "WAV Browser",
			[](AbstractMenu *parent) -> AbstractMenu* { return new IrBrowserMenu(parent); }, menu)
	};
	rows[0]->setUpdatedByClick(true);
	rows[0]->setDisplayPosition(75);
	menu->setParams(rows, 3);
	return menu;
}
