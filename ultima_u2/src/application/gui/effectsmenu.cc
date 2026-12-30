#include "modulemenufactory.h"
#include "listmenuparams/customparam.h"
#include "init.h"
#include "preset_io.h"
#include "processing/effects.h"

namespace
{
using D = DelayStage;
using R = ReverbStage;

class ModeParam final : public StringListParam
{
public:
	using StringListParam::StringListParam;
	bool updatedByClick() override
	{
		writeValue(EffectsStage::isEnabled(value()) ? value() + 1 : unsigned(EffectsStage::Delay));
		return true;
	}
};

class DelayMenu final : public ModuleMenu
{
public:
	using ModuleMenu::ModuleMenu;
	void tapChanged() override
	{
		const unsigned row = m_paramsCount == 3 ? 0u : unsigned(D::Time);
		if(!m_currentPageNumber) m_paramsList[row]->printParam(row);
	}
};

class TimeLink final : public SubmenuParam
{
public:
	using SubmenuParam::SubmenuParam;
	void printParam(uint8_t row) override { display_task->del_time_ind(60, row, m_descriptor->value, 1); }
};

class ReverbMenu final : public ModuleMenu
{
public:
	using ModuleMenu::ModuleMenu;
	void printPage(bool force) override
	{
		auto *type = static_cast<StringListParam*>(m_paramsList[R::Type]);
		auto *mask = type->getDisableMask();
		for(unsigned i = 0; i < m_paramsCount; ++i)
			m_paramsList[i]->setDisabled(mask && mask[i]);
		bool disabled = m_paramsList[R::PreDelay]->value() <= 20;
		m_paramsList[R::PreFeedback]->setDisabled(disabled);
		m_paramsList[R::NoPreDelay]->setDisabled(disabled);
		ModuleMenu::printPage(force);
	}
	void adjust(bool increase) override
	{
		ModuleMenu::adjust(increase);
		if(m_currentParamNum == R::PreDelay) printPage(false);
	}
};

StringListParam *tailToggle(TParamDescriptor *p)
{
	auto *row = new StringListParam(p, {"Off", "On "}, 3);
	row->setUpdatedByClick(true);
	return row;
}
}

AbstractMenu *ModuleMenuFactory::createEffectsMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	auto *menu = new ModuleMenu(parent, MENU_ABSTRACT, module);
	BaseParam *rows[] = {
		new ModeParam(module->descriptor->parameter, {"Off   ", "Delay ", "Reverb", "Off   "}, 6),
		new SubmenuParam(BaseParam::GUI_PARAMETER_SUBMENU, "Edit", [](AbstractMenu *parent) -> AbstractMenu*
		{
			int mode = presetRuntime(FX_MODULE)->descriptor->parameter[0].value;
			if(!EffectsStage::isEnabled(mode)) return nullptr;
			return createModuleMenu(parent, presetRuntime(EffectsStage::isReverb(mode) ? RV_MODULE : DL_MODULE));
		}, menu)
	};
	menu->setParams(rows, 2);
	return menu;
}

AbstractMenu *ModuleMenuFactory::createDelayMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	auto *menu = new DelayMenu(parent, MENU_ABSTRACT, module);
	auto *p = module->descriptor->parameter;
	BaseParam *rows[15];
	for(unsigned i = 0; i <= D::Rate; ++i)
	{
		if(i == D::Time) continue;
		bool pan = i == D::Pan || i == D::Pan2;
		rows[i] = new BaseParam(pan ? BaseParam::GUI_PARAMETER_PAN : BaseParam::GUI_PARAMETER_LEVEL, p+i);
	}
	rows[D::Time] = new TimeLink(BaseParam::GUI_PARAMETER_SUBMENU, p+D::Time, [](AbstractMenu *parent) -> AbstractMenu*
	{
		auto *delay = presetRuntime(DL_MODULE);
		auto *tap = new DelayMenu(parent, MENU_ABSTRACT, delay);
		auto *p = delay->descriptor->parameter;
		BaseParam *fields[] = {
			new CustomParam(CustomParam::DelayTime, p+D::Time),
			new StringListParam(p+D::Division, {"1/1  ", "1/1.5", "1/2  ", "1/3  ", "1/4  ", "2/1  "}, 5),
			new StringListParam(p+D::Source, {"Off", "A1 ", "A2 ", "B1 ", "B2 "}, 3)
		};
		fields[2]->setUpdatedByClick(true);
		fields[2]->setDisplayPosition(90);
		tap->setParams(fields, 3);
		return tap;
	}, menu);
	rows[11] = new StringListParam(p+D::Direction, {"Forward", "Reverse"}, 7);
	rows[11]->setUpdatedByClick(true);
	rows[12] = tailToggle(p+D::Tail);
	rows[13] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, p+D::EarlyVolume);
	rows[14] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, p+D::EarlySize);
	for(auto *row : rows) row->setDisplayPosition(60);
	menu->setParams(rows, 15);
	return menu;
}

AbstractMenu *ModuleMenuFactory::createReverbMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	auto *menu = new ReverbMenu(parent, MENU_ABSTRACT, module);
	auto *p = module->descriptor->parameter;
	BaseParam *rows[R::Tail+1];
	auto *type = new StringListParam(p+R::Type, {"Early ref", "Hall     ", "Room     ", "Plate    ",
		"Spring   ", "Gate     ", "Reverse  "}, 9);
	type->setDisableMask(0, {0,0,1,0,1,0,0,1,1});
	type->setDisableMask(4, {0,0,0,1,1,0,0,1,1});
	for(unsigned i : {5,6}) type->setDisableMask(i, {0,0,1,0,0,0,0,1});
	rows[R::Type] = type;
	for(unsigned i = 0; i < R::Tail; ++i)
		if(i != R::Type) rows[i] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, p+i);
	rows[R::Tail] = tailToggle(p+R::Tail);
	for(auto *row : rows) row->setDisplayPosition(60);
	menu->setParams(rows, R::Tail+1);
	return menu;
}
