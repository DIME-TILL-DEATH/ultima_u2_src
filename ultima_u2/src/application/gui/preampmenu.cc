#include "processing/output_stages.h"
#include "listmenuparams/customparam.h"
#include "modulemenufactory.h"
#include "processing/tone_stages.h"
#include "processing/audio_process.h"
#include "preset_io.h"
#include "processing/powerampstage.h"

namespace
{
const char* const slopes[] = { "Off  ", "-6dB", "-12dB", "-18dB" };

// Only the bindings depend on the selected analogue channel.
class PreampMenu final : public ModuleMenu
{
public:
	PreampMenu(AbstractMenu *parent, TModuleRuntime *module) : ModuleMenu(parent, MENU_ABSTRACT, module)
	{
		auto *p = module->descriptor->parameter;
		BaseParam *rows[7];
		rows[0] = new StringListParam(p, {"Off       ", "Clean     ", "Crunch    ", "Lead      "}, 10);
		rows[1] = new StringListParam(p + PreampStage::Clean, {"1", "2", "3"}, 1);
		rows[0]->setUpdatedByClick(true);
		rows[1]->setUpdatedByClick(true);
		for(unsigned i = 2; i < 7; ++i)
		{
			rows[i] = new BaseParam(BaseParam::GUI_PARAMETER_LEVEL, nullptr);
			if(i >= 4) rows[i]->setScaling(1, 64);
		}
		setParams(rows, 7);
		rebind();
	}

private:
	int boundMode = -1;
	void rebind()
	{
		using P = PreampStage;
		int mode = m_module->descriptor->parameter[P::Mode].value;
		if(mode == boundMode) return;
		boundMode = mode;
		m_currentPageNumber = -1;
		const auto channel = preampChangeType(mode);
		unsigned base = channel.bank;
		unsigned fields[] = {base + P::Model, base + P::Gain, channel.volume,
			base + P::Low, base + P::Mid, base + P::High};
		for(unsigned i = 1; i < 7; ++i)
		{
			m_paramsList[i]->bind(*m_module, fields[i-1]);
			m_paramsList[i]->setDisabled(!mode);
		}
		if(!mode) m_encoderKnobSelected = false;
	}
	void printPage(bool force = false) override
	{
		rebind();
		ModuleMenu::printPage(force);
	}
};
}

AbstractMenu* ModuleMenuFactory::createPreampMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	return new PreampMenu(parent, module);
}

AbstractMenu* ModuleMenuFactory::createFilterMenu(AbstractMenu *parent, TModuleRuntime *module)
{
	auto *amp = presetRuntime(PA_MODULE);
	if(!amp) return nullptr;
	auto *menu = new ModuleMenu(parent, MENU_ABSTRACT, module);
	auto *p = module->descriptor->parameter;
	BaseParam *rows[6];
	for(unsigned i = 0; i < 4; i += 2)
	{
		rows[i] = new StringListParam(p+i, {slopes[0], slopes[1], slopes[2], slopes[3]}, 5);
		rows[i]->setUpdatedByClick(true);
		auto *hz = new CustomParam(CustomParam::Frequency, p+i+1);
		hz->setInverse(i == 0);
		rows[i+1] = hz;
	}
	using PA = PowerAmpStage;
	auto *a = amp->descriptor->parameter;
	rows[4] = new StringListParam(a + PA::PRESENCE_ENABLED, {"Off", "On "}, 3);
	rows[4]->bind(*amp, PA::PRESENCE_ENABLED);
	rows[4]->setUpdatedByClick(true);
	rows[5] = new CustomParam(CustomParam::Number, a + PA::PRESENCE);
	rows[5]->bind(*amp, PA::PRESENCE);
	for(auto *row : rows) row->setDisplayPosition(80);
	menu->setParams(rows, 6);
	return menu;
}
