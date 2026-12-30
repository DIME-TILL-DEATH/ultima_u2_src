#include "preset_io.h"
#include "modulemenu.h"

#include "listmenuparams/baseparam.h"


ModuleMenu::ModuleMenu(AbstractMenu* parent, gui_menu_type menuType, TModuleRuntime* module)
	: ParamListMenu(parent, menuType)
{
	m_module = module;
}

namespace
{
template<class Edit>
void editParameter(TModuleRuntime &runtime, const BaseParam &row, Edit edit)
{
	const auto *param = row.descriptor();
	const auto before = param ? param->value : 0;
	edit();
	if(!param || param->value == before) return;

	// Submenus and reordered rows need not match descriptor indices.
	const auto &module = *runtime.descriptor;
	for(uint8_t i = 0; i < module.parameterCount; ++i)
	{
		if(&module.parameter[i] != param) continue;
		publishModule(runtime, i);
		return;
	}
}
}

void ModuleMenu::encoderPressed()
{
	editParameter(*m_module, *m_paramsList[m_currentParamNum],
		[this] { ParamListMenu::encoderPressed(); });
}

void ModuleMenu::adjust(bool increase)
{
	editParameter(*m_module, *m_paramsList[m_currentParamNum],
		[this, increase] { ParamListMenu::adjust(increase); });
}
