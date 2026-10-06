#include "modulemenufactory.h"

#include "processing/powerampstage.h"

AbstractMenu* ModuleMenuFactory::createModuleMenu(AbstractMenu* parent, TModuleRuntime* module)
{
	switch (module->descriptor->type)
 	{
		case NG_MODULE:
			return createGateMenu(parent, module);
			break;
 		case CM_MODULE:
 			return createCompressorMenu(parent, module);
 			break;
 		case PA_MODULE:
 			return createAmpMenu(parent, module);
 			break;

 		case METRONOME_MODULE:
 			return createMetronomeMenu(parent, module);
 			break;
 		default:
 			return nullptr;
 	}
}

AbstractMenu* ModuleMenuFactory::createGateMenu(AbstractMenu* parent, TModuleRuntime* module)
{
 	ModuleMenu* menu = new ModuleMenu(parent, MENU_GATE, module);

 	BaseParam* paramList[ParamListMenu::maxParamCount];
 	uint8_t paramCount = 0;

 	paramList[0] = new StringListParam(&module->descriptor->parameter[0], {"Off", "On "}, 4);
 	paramList[0]->setUpdatedByClick(true);
 	paramCount++;

 	for (uint8_t i = 1; i < module->descriptor->parameterCount; ++i)
 	{
 		paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[i]);
 	}

 	menu->setParams(paramList, paramCount);

 	return menu;
}

AbstractMenu* ModuleMenuFactory::createCompressorMenu(AbstractMenu* parent, TModuleRuntime* module)
{
 	ModuleMenu* menu = new ModuleMenu(parent, MENU_COMPRESSOR, module);

 	BaseParam* paramList[ParamListMenu::maxParamCount];
 	uint8_t paramCount = 0;

 	paramList[0] = new StringListParam(&module->descriptor->parameter[0], {"Off", "On "}, 4);
 	paramList[0]->setUpdatedByClick(true);
 	paramCount++;

 	for (uint8_t i = 1; i < module->descriptor->parameterCount; ++i)
 	{
 		paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[i]);
 	}

 	menu->setParams(paramList, paramCount);

 	return menu;
}

AbstractMenu* ModuleMenuFactory::createAmpMenu(AbstractMenu* parent, TModuleRuntime* module)
{
	ModuleMenu* menu = new ModuleMenu(parent, MENU_AMP, module);

	BaseParam* paramList[ParamListMenu::maxParamCount];
	uint8_t paramCount = 0;

	paramList[paramCount] = new StringListParam(&module->descriptor->parameter[PowerAmpStage::ENABLED], {"Off", "On "}, 4);
	paramList[paramCount]->setUpdatedByClick(true);
	paramCount++;

	paramList[paramCount] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PowerAmpStage::MASTER]);
	paramCount++;

	paramList[paramCount] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PowerAmpStage::PRESENCE]);
	paramCount++;

	paramList[paramCount] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PowerAmpStage::LEVEL]);
	paramCount++;

	paramList[paramCount] = new StringListParam(&module->descriptor->parameter[PowerAmpStage::TYPE],
			{"Default   ", "PP 6L6    ", "PP EL34   ", "SE 6L6    ", "SE EL34   ", "AMT TC-3  ",
			"California", "British M ", "British L ", "Calif Mod ", "Calif Vint",
			"PVH PR0RS0", "PVH PR5RS5", "PVH PR8RS7", "PVH PR9RS8"} , 10);
	paramCount++;

	menu->setParams(paramList, paramCount);
	return menu;
}

AbstractMenu* ModuleMenuFactory::createMetronomeMenu(AbstractMenu* parent, TModuleRuntime* module)
{
	ModuleMenu* menu = new ModuleMenu(parent, MENU_METRONOME, module);

	BaseParam* paramList[ParamListMenu::maxParamCount];
	uint8_t paramCount = 0;

	paramList[paramCount] = new StringListParam(&module->descriptor->parameter[0], {"Off", "On "}, 4);
	paramList[paramCount]->setUpdatedByClick(true);
	paramCount++;

	paramList[paramCount] = new BaseParam(BaseParam::GUI_PARAMETER_NUM, &module->descriptor->parameter[1]);
	paramCount++;

	paramList[paramCount] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[2]);
	paramCount++;

	menu->setParams(paramList, paramCount);

	return menu;
}
