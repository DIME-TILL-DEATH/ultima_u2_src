#include "gui.cc"
#include "module.cc"
#include "configs/cabsim_config.cc"
#include "tasks/dsp_service_task.h"
#include "parameters.cc"
#include "gui/abstractmenu.cc"
#include "gui/listmenuparams/baseparam.cc"
#include "gui/listmenuparams/realparam.cc"
#include "gui/listmenuparams/customparam.cc"
#include "gui/listmenuparams/stringlistparam.cc"
#include "gui/listmenuparams/submenuparam.cc"
#include "gui/paramlistmenu.cc"
#include "gui/modulemenu.cc"
#include "gui/modulemenufactory.cc"
#include "gui/irbrowsermenu.cc"
#include "gui/presetnamemenu.cc"
#include "gui/assignmentmenu.cc"
#include "gui/cabmenu.cc"
#include "gui/effectsmenu.cc"
#include "gui/equalizermenu.cc"
#include "gui/preampmenu.cc"
#include "gui/preseteditmenu.cc"
#include "gui/mainmenu.cc"
#include "gui/systemmenu.cc"
#include "mock.h"
#include "footswitch.cc"
#include "u2_system.cc"
int valueOf(unsigned key)
{
	for (auto &slot : moduleRuntime)
	{
		auto *m = slot.descriptor;
		for (unsigned i = 0; i < m->parameterCount; ++i)
			if (presetOffset(m->type, i) == int(key))
			{
				int v = m->parameter[i].value;
				if (key == er_on)
					return EffectsStage::isEnabled(v) ? v : 0;
				if (key == d_tim_lo)
					return v & 255;
				return v;
			}
	}
	if (key == fx_type)
		return reverbSelected();
	if (key == od_on)
		return valueOf(preamp_on) >= 2;
	if (key == d_tim_hi)
		return presetRuntime(DL_MODULE)->descriptor->parameter[DelayStage::Time].value >> 8;
	for (unsigned i = 0; i < switchCount; ++i)
	{
		if (assignments[i].owner == key)
			return currentPreset.switches[i].owner;
		if (assignments[i].value == key)
			return currentPreset.switches[i].ends[0];
	}
	if (key == ex_cln_lo)
		return currentPreset.expression[1][0];
	assert(false);
}
PreampStage preampStage;
EqStage eqStage;
void PreampStage::prepareParams(const TModuleDescriptor &, uint32_t) {}
void PreampStage::applyParams(uint32_t) {}
void EqStage::prepareParams(const TModuleDescriptor &, uint32_t) {}
void EqStage::applyParams(uint32_t) {}
int EqStage::hz(unsigned, int) { return 123; }
PowerAmpStage amp_stage;
GateStage gate_pres;
PhaserStage phaser_stage;
FlangerStage flanger_stage;
void applyCalibration() {}
int saved = 0, erased = 0, restored = 0, loads = 0;
bool previewing = false;
namespace PresetIO
{
uint16_t activeIcons() { return 0; }
const char *loadWarning() { return nullptr; }
const Summary &previewInfo()
{
	static Summary summary{};
	return summary;
}
void load()
{
	++loads;
	tuner_use = 0;
	TCabsimConfig config{};
	importLegacy(currentPreset, config);
	attachPreset(currentPreset);
	setAssignment(36, 5, 1, 0);
	assert(currentPreset.moduleCount == 12);
	for (int i : {0, 1, 2, 3, 5})
		assert(moduleRuntime[i].descriptor == &currentPreset.module[i]);
	ind_clean1 = 1;
}
void select(uint8_t n)
{
	system_file.preset_num = n;
	load();
}
bool save(uint8_t n)
{
	saved = n;
	return true;
}
bool erase()
{
	++erased;
	return true;
}
bool preview(uint8_t n) { return true; }
bool previewImpulse(char *path) { return !strstr(path, "bad"); }
void restoreImpulse() { restored++; }
void selectPreview(bool v) { previewing = v; }
const char *impulsePath() { return "/01/123"; }
} // namespace PresetIO
std::string script;
int counter = 0;
void step()
{
	if (counter == script.size())
		throw 1;
	char c = script[counter++];
	switch (c)
	{
	case 's':
		gui_task->storageReady();
		break;
	case 'u':
		gui_task->usbConnected();
		break;
	case 'm':
		gui_task->requestPreset(22);
		break;
	case '+':
		encoder_fl1 = 1;
		encoder_fl = 2;
		break;
	case '-':
		encoder_fl1 = 1;
		encoder_fl = 1;
		break;
	case 'p':
		encoder_but = 1;
		break;
	case 'r':
		encoder_but_dub_short = 1;
		break;
	case 'h':
		encoder_but_dub_long = 1;
		break;
	case 'e':
		edit_but = 1;
		break;
	case 'f':
		foot_sw_dub_short = 1;
		f_sw_sel = 5;
		break;
	case 'b':
		irq_tim4();
		break;
	case '1':
	case '2':
	case '3':
	{
		int ticks = c == '1' ? 1 : c == '2' ? 65534 : 65536;
		tim4.counter += ticks;
		if (tim4.counter > 65535)
		{
			tim4.counter -= 65536;
			irq_tim4();
		}
		break;
	}
	case 't':
		gui_task->notifyTap(1500);
		break;
	case 'j':
		encoder_but = edit_but = 1;
		break;
	case 'k':
		encoder_but = encoder_but_dub_short = 1;
		break;
	case 'd':
		gui_task->ind_exp_on(0);
		break;
	case 'v':
		gui_task->ind_exp_on(1);
		break;
	case 'x':
		tim9.flag = false;
		encoder_but = 1;
		break;
	}
}
void run(std::string events)
{
	counter = 0;
	script = events;
	try
	{
		((task_t *)gui_task)->code();
	}
	catch (int)
	{
	}
}
int main()
{
	static gui_task_t gui("test", 100, 1, 16);
	gui_task = &gui;
	globalGate = makeNoiseGateModule(-1, 0);
	globalGateRuntime.descriptor = &globalGate;
	globalGateRuntime.stage = &gate_pres;
	metro = makeMetronomeModule(-2, 0);
	metronomeRuntime.descriptor = &metro;
	metronomeRuntime.stage = &gate_pres;
	system_file.preset_num = 1;
	system_file.f_sw_exp = 0;
	run("se+1");
	assert(screen.states[1] == 2 && screen.states[0] == 0);
	run("se+12");
	assert(screen.states[1] == 2);
	run("se+121");
	assert(screen.states[1] == 0);
	run("se+1213");
	assert(screen.states[1] == 2);
	run("se++b-1");
	assert(screen.states[1] == 2 && screen.states[2] == 0);
	run("se++++++++1");
	assert(screen.states[0] == 2);
	run("se++++++++-1");
	assert(screen.states[7] == 2);
	run("sep+1");
	assert(screen.states[0] == 0 && screen.states[1] == 2);
	run("sep+3");
	assert(screen.states[1] == 0);
	run("sep+p+3");
	assert(screen.states[1] == 2);
	run("sh+1");
	assert(screen.states[2] == 2);
	run("se++++++++++++p+1");
	assert(screen.states[1] == 2);
	run("se+++++++++++++++p+1");
	assert(screen.symbols[0][8] == 2);
	run("se+++++++++++++++pp+");
	assert(screen.symbols[2][6] == 1);
	run("sepp+e+p");
	assert(screen.labels[0] == "Compress.");
	run("sepp+e+p+pe");
	assert(screen.labels[0] == "[NG] Noise Gate");
	run("sepp");
	assert(valueOf(ga_on) == 1);
	run("se++++++p++pprp");
	assert(previewing && screen.labels[0] == "IR");
	run("se++++++p++p+pe");
	assert(!previewing && restored == 1 && screen.labels[0] == "IR");
	run("se++++++p++pf");
	assert(tuner_use && screen.labels[0] == "Tuner");
	run("se++++++p++pff.");
	assert(!tuner_use && gui.selectingPreset());
	run("se++++++p++pm");
	assert(system_file.preset_num == 22 && gui.selectingPreset());
	run("se++++++p+p");
	assert(gui.metersEnabled());
	run("se++++++++++p+");
	assert(gui.metersEnabled() && valueOf(pres_lev) == 1);
	run("se+++++++p++r+rhp+");
	assert(valueOf(eq1) == 1 && valueOf(fr1) == 1);
	run("se+++++++++pp+p+ppt+");
	assert(valueOf(er_on) == 1 && valueOf(d_tim_lo));
	run("se+++++++++ppp+p+p+p");
	assert(valueOf(r_typ) == 1);
	run("seep+p.");
	assert(saved == 23 && gui.selectingPreset());
	run("see+++p+p.");
	assert(erased == 1 && gui.selectingPreset());
	run("see++p");
	assert(screen.labels[0] == "[NG] Noise Gate");
	run("sh++ppp");
	assert(screen.labels[0] == "-------System--------");
	run("sh++++pp");
	assert(system_file.gat_on == 1);
	run("sh++++++pp");
	assert(metro.parameter[0].value == 1);
	run("se+++++++++++++rhp");
	assert(valueOf(sel_ng) == 3);
	run("se++++++++++++++p+p+");
	assert(valueOf(ex_cln_lo) == 1);
	run("se+++++++++++++++pp+pep");
	assert(currentPreset.name[0] == 'a');
	run("se+++++++++++u");
	assert(screen.labels[0] == "PC is connected");
	run("se+++++++++++us");
	assert(gui.selectingPreset());
	run("sx+p");
	assert(tuner_use);
	run("sfm");
	assert(!tuner_use && gui.selectingPreset());
	for (int i = 0; i < 16; ++i)
	{
		auto path = "se" + std::string(i, '+') + (i == 13 ? "h" : "p");
		run(path + "be");
		run(path + "m");
		assert(gui.selectingPreset());
		run(path + "f");
		assert(tuner_use);
	}
	for (int i = 0; i < 37; ++i)
		run("se++++++++++++p" + std::string(i, '+') + "p+p-pbe");
	for (int i = 0; i < 15; ++i)
		run("se+++++++++pp+p" + std::string(i, '+') + "p+-pbe");
	for (int i = 0; i < 13; ++i)
		run("se+++++++++ppp+p" + std::string(i, '+') + "p+-pbe");
	run("sej");
	assert(screen.labels[0] == "Gate");
	run("se+++++++p++k+");
	assert(valueOf(eq1) == 1);
	run("sh++pd");
	assert(screen.labels[3] == "Exp. OFF     ");
	run("se++++++p++pprj");
	assert(screen.labels[0] == "IR");
	run("se++++++p++pe");
	assert(screen.labels[0] == "IR");
	run("se++++++p++p+pfm");
	assert(!tuner_use && gui.selectingPreset());
	run("se+++++p++++p" + std::string(25, '+'));
	assert(valueOf(a_t) == 14);
	run("se+++++++p++h+p" + std::string(140, '-'));
	assert((int8_t)valueOf(q1) == -100);
	run("se+++++++++++++++p" + std::string(30, '+') + "p" + std::string(84, '-') + "ep");
	for (int i = 0; i < 5; ++i)
		run("se+++++++p++" + std::string(i, '+') + "hp+epbe");
	for (int i = 0; i < 7; ++i)
		run("se++++pp" + std::string(i, '+') + "p+-pe");
	for (int i = 0; i < 6; ++i)
		run("se++++++++p" + std::string(i, '+') + "p+-pe");
	for (int i = 0; i < 6; ++i)
		run("se++++++++++++++p" + std::string(i, '+') + "p+p+pe");
	metro.parameter[1].value = 120;
	run("sh++++++p+p" + std::string(135, '+'));
	assert(metro.parameter[1].value == 240);
	run("sh++++++p+p" + std::string(250, '-'));
	assert(metro.parameter[1].value == 20);
	run("se++++++++p+++++p+e---p++p");
	assert(valueOf(presen_vol) == 1 && currentPreset.module[5].parameter[2].value == 1);
	run("se++++pp++p+");
	assert(valueOf(prc_gain) > 0 && valueOf(preamp_on) == 1);
	run("se++++ppp++p+");
	assert(valueOf(prl_gain) > 0 && valueOf(preamp_on) == 2 && valueOf(od_on));
	run("se++++pppp++++p-");
	assert(int8_t(valueOf(ld_low)) == -1 && valueOf(preamp_on) == 3);
	run("se+++++++p++hp-");
	assert(int8_t(valueOf(fr1)) == -1);
	run("sxp-");
	assert(masterRuntime.descriptor->parameter[0].value == 126 && !valueOf(pres_lev));
	run("se++ppp");
	assert(valueOf(phaz_on) == 2);
	run("se+++ppp");
	assert(valueOf(flan_on) == 2);
	run("se++++++p+p+p+");
	assert(valueOf(ir_mix) == 1);
	run("se+++++++++pppp+p");
	assert(!valueOf(er_on) && valueOf(fx_type) && screen.labels[0] == "FX Type");
	std::string rv = "se+++++++++ppp+p";
	run(rv + "++++++++++p+");
	assert(!valueOf(rev_fed));
	run(rv + "+++++++++p" + std::string(21, '+') + "p+p+");
	assert(valueOf(r_pre) == 21 && valueOf(rev_fed) == 1);
	run(rv + "+p++++p++p+");
	assert(valueOf(r_typ) == 4 && !valueOf(r_size));
	run("se+++++++++pp+p+p+t");
	assert(valueOf(d_tim_hi) == 1 && valueOf(d_tim_lo) == 244);
	run("se++++++++++++p" + std::string(30, '+') + "p");
	assert(valueOf(Presenc) == 1 && !valueOf(FX));
	std::cout << "navigation OK, loads " << loads << "\n";
}
