#include "preset_io.h"
#include "modulemenu.h"

#include "listmenuparams/baseparam.h"


ModuleMenu::ModuleMenu(AbstractMenu* parent, gui_menu_type menuType, TModuleRuntime* module)
	: ParamListMenu(parent, menuType)
{
	m_module = module;
}

void ModuleMenu::setParams(BaseParam **rows, uint8_t count)
{
	const auto &module = *m_module->descriptor;
	for(unsigned row = 0; row < count; ++row)
		for(unsigned i = 0; i < module.parameterCount; ++i)
			if(rows[row]->descriptor() == &module.parameter[i])
			{
				rows[row]->bind(*m_module, i);
				break;
			}
	ParamListMenu::setParams(rows, count);
}
