#include "submenuparam.h"

#include "tasks/display_task.h"

SubmenuParam::SubmenuParam(gui_param_type paramType, const char* name,
		AbstractMenu* (*submenuCreationFunction)(AbstractMenu* parent), AbstractMenu* parentMenu)
				: BaseParam(paramType, nullptr)
{
	m_menuName = name;
	m_submenuCreationFunction = submenuCreationFunction;
	m_parentMenu = parentMenu;
}

SubmenuParam::SubmenuParam(gui_param_type paramType, TParamDescriptor* paramDescriptor,
		AbstractMenu* (*submenuCreationFunction)(AbstractMenu* parent), AbstractMenu* parentMenu)
				: BaseParam(paramType, paramDescriptor)
{
	m_submenuCreationFunction = submenuCreationFunction;
	m_parentMenu = parentMenu;
}

void SubmenuParam::printParam(uint8_t yDisplayPosition)
{
	if(m_disabled) return;

}

const char* SubmenuParam::name()
{
	if(!m_descriptor) return m_menuName;

	if(m_disabled) return " -- ";
	else
	{
		if(!m_descriptor) return "";
		else return m_descriptor->name;
	}
}

void SubmenuParam::showSubmenu()
{
	showSubmenu(m_parentMenu);
}

void SubmenuParam::select(bool& encoderSelected)
{
	showSubmenu(m_parentMenu);
}

void SubmenuParam::showSubmenu(AbstractMenu* parent)
{
	if(m_submenuCreationFunction)
	{
		AbstractMenu* newSubMenu = m_submenuCreationFunction(parent);
		parent->showChild(newSubMenu);
	}
}
