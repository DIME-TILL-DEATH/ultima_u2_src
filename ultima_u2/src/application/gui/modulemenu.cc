#include "preset_io.h"
#include "modulemenu.h"

#include "listmenuparams/baseparam.h"
#include "listmenuparams/stringlistparam.h"

ModuleMenu::ModuleMenu(AbstractMenu* parent, gui_menu_type menuType, TModuleRuntime* module)
	: ParamListMenu(parent, menuType){
	m_module = module;}

void ModuleMenu::encoderPressed()
{
	ParamListMenu::encoderPressed();
//	m_module->dirty = true;
	publishModule(*m_module, m_currentParamNum);

	// TODO consoleEvent for expression, fsw and gui: console_task_>write("event fxset m%d p%d v%d", m_module->moduleId,
	//m_currentParamNum, m_module->parameter[m_currentParamNum].value);
	//console_task->paramChanged(moduleId, paramId);
}

void ModuleMenu::encoderClockwise()
{
	ParamListMenu::encoderClockwise();
//	m_module->dirty = true;
	if(m_encoderKnobSelected) publishModule(*m_module, m_currentParamNum);
}

void ModuleMenu::encoderCounterClockwise()
{
	ParamListMenu::encoderCounterClockwise();
//	m_module->dirty = true;
	if(m_encoderKnobSelected) publishModule(*m_module, m_currentParamNum);
}
