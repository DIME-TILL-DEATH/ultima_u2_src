#include "modulemenufactory.h"

#include "processing/powerampstage.h"
#include "processing/phaserstage.h"
#include "processing/flangerstage.h"

AbstractMenu* ModuleMenuFactory::createModuleMenu(AbstractMenu* parent, TModuleRuntime* module)
{
//	switch (module->descriptor->type)
	if(!module || !module->descriptor) return nullptr;
	switch (module->descriptor->type)
 	{
		case PR_MODULE: return createPreampMenu(parent, module);
		case EQ_MODULE: return createEqMenu(parent, module);
		case NG_MODULE:
			return createGateMenu(parent, module);
			break;
 		case CM_MODULE:
 			return createCompressorMenu(parent, module);
 			break;
 		case PA_MODULE:
 			return createAmpMenu(parent, module);
 			break;
 		case PH_MODULE:
 			return createPhaserMenu(parent, module);
 			break;
 		case FL_MODULE:
 			return createFlangerMenu(parent, module);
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

	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PowerAmpStage::MASTER]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PowerAmpStage::PRESENCE]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PowerAmpStage::LEVEL]);

	paramList[paramCount++] = new StringListParam(&module->descriptor->parameter[PowerAmpStage::TYPE],
			{"Default   ", "PP 6L6    ", "PP EL34   ", "SE 6L6    ", "SE EL34   ", "AMT TC-3  ",
			"California", "British M ", "British L ", "Calif Mod ", "Calif Vint",
			"PVH PR0RS0", "PVH PR5RS5", "PVH PR8RS7", "PVH PR9RS8"} , 10);
//	paramCount++;

	menu->setParams(paramList, paramCount);
	return menu;
}

AbstractMenu* ModuleMenuFactory::createPhaserMenu(AbstractMenu* parent, TModuleRuntime* module)
{
	ModuleMenu* menu = new ModuleMenu(parent, MENU_PHASER, module);

	BaseParam* paramList[ParamListMenu::maxParamCount];
	uint8_t paramCount = 0;

	paramList[paramCount] = new StringListParam(&module->descriptor->parameter[PhaserStage::ENABLED], {"Off", "On "}, 4);
	paramList[paramCount]->setUpdatedByClick(true);
	paramCount++;

	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PhaserStage::MIX]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PhaserStage::RATE]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PhaserStage::WIDTH]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PhaserStage::CENTER]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PhaserStage::FEEDBACK]);

	paramList[paramCount] = new StringListParam(&module->descriptor->parameter[PhaserStage::STAGES], {"4", "6", "8"}, 1);
	paramList[paramCount]->setUpdatedByClick(true);
	paramList[paramCount]->setDisplayPosition(74);
	paramCount++;

	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[PhaserStage::HPF]);
	menu->setParams(paramList, paramCount);
	return menu;
}

AbstractMenu* ModuleMenuFactory::createFlangerMenu(AbstractMenu* parent, TModuleRuntime* module)
{
	ModuleMenu* menu = new ModuleMenu(parent, MENU_FLANGER, module);

	BaseParam* paramList[ParamListMenu::maxParamCount];
	uint8_t paramCount = 0;

	paramList[paramCount] = new StringListParam(&module->descriptor->parameter[FlangerStage::ENABLED], {"Off", "On "}, 4);
	paramList[paramCount]->setUpdatedByClick(true);
	paramCount++;

	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_MIX, &module->descriptor->parameter[FlangerStage::MIX]);

	paramList[paramCount] = new StringListParam(&module->descriptor->parameter[FlangerStage::TYPE], { "Triangle", "Sinus   ", "Sinus X3" }, 9);
	paramList[paramCount]->setUpdatedByClick(true);
	paramCount++;

	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[FlangerStage::RATE]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[FlangerStage::WIDTH]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[FlangerStage::DELAY]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[FlangerStage::FEEDBACK]);
	paramList[paramCount++] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, &module->descriptor->parameter[FlangerStage::HPF]);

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
