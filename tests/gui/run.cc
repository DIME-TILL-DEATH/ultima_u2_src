#include "controls.cc"
#define FIRMWARE_VER "2.00.00"
#include "gui.cc"
#include "gui/startupmenu.cc"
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
		if (legacyAssignments[i].owner == key)
			return currentPreset.switches[i].owner;
		if (legacyAssignments[i].value == key)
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

CompressorStage compr;
#include "processing/volumestage.cc"
#include "tasks/dsp_service_task.cc"
#include "preset_v1.cc"
#include "preset_io.cc"

void serviceBlock()
{
	try { static_cast<task_t *>(dsp_service_task)->code(); }
	catch(const Idle &) {}
	dsp_service_task->applyReady();
}

unsigned scenarios = 0;
std::string script;
int counter = 0;
void step()
{
	serviceBlock();
	if (counter == script.size())
		throw 1;
	char c = script[counter++];
	switch (c)
	{
	case 's':
		usbMock.state = UsbMock::Idle;
		break;
	case 'u':
		usbMock.state = UsbMock::Choose;
		break;
	case 'D': Usb::cable = false; break;
	case 'X': fs.fault = true; break;
	case 'A': usbMock.state = UsbMock::Active; break;
	case 'C': usbMock.state = UsbMock::Closed; break;
	case 'T': ticks += 10000; break;
	case 'F': usbMock.state = UsbMock::Failed; break;
	case 'm':
		gui_task->requestPreset(22);
		break;
	case '+':

		controls.pending.direction = 2;
		break;
	case '-':

		controls.pending.direction = 1;
		break;
	case 'p':
		controls.pending.pressed = 1;
		break;
	case 'r':
		controls.pending.released = 1;
		break;
	case 'h':
		controls.pending.held = 1;
		break;
	case 'e':
		controls.pending.edit = 1;
		break;
	case 'f':
		controls.pending.foot = 1;
		controls.pending.selector = 5;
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
		controls.pending.pressed = controls.pending.edit = 1;
		break;
	case 'k':
		controls.pending.pressed = controls.pending.released = 1;
		break;
	case 'd':
		gui_task->ind_exp_on(0);
		break;
	case 'z': TestBoard::sample = 3500; break;
	case 'v':
		gui_task->ind_exp_on(1);
		break;
	case 'x':
		tim9.flag = false;
		controls.pending.pressed = 1;
		break;
	}
}
void run(std::string events)
{
	++scenarios;
	Usb::cable = true; fs.fault = false;
	systemState.leaveTuner();
	ind_clean1 = 1;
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
	static dsp_service_task_t service("DspServiceTask", 512, 1);
	dsp_service_task = &service;
	systemState.connect(gate_pres, gate_pres, masterOutput);
	fs.files["/system.ult"] = {1,0,0,0,0,0,1,4,0,0,1,0,0,0,0,10,0,0};
	TCabsimConfig initial{};
	TPreset seed{};
	importLegacy(seed,initial);
	seed.switches[36] = {5,{1,0}};
	uint8_t bytes[PresetV1::capacity];
	auto n = PresetV1::encode(bytes,seed,{},1);
	assert(n);
	for(auto path : {"/01/U2A.PST","/22/U2A.PST"})
		fs.files[path].assign(bytes, bytes+n);
	auto &wav = fs.files["/Impulses/test.wav"];
	wav.resize(48);
	memcpy(wav.data(), "RIFF",4);
	PresetV1::put32(wav.data()+4,40);
	memcpy(wav.data()+8,"WAVEfmt ",8);
	PresetV1::put32(wav.data()+16,16);
	PresetV1::put32(wav.data()+20,0x10001);
	PresetV1::put32(wav.data()+24,48000);
	PresetV1::put32(wav.data()+32,0x180003);
	memcpy(wav.data()+36,"data",4);
	PresetV1::put32(wav.data()+40,3);
	wav[46] = 0x40;
	auto &metro = *systemState.metronome().descriptor;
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
	assert(impulse_flag && currentPreset.irPath[0] && screen.labels[0] == "IR");
	run("se++++++p++p+pe");
	assert(!impulse_flag && !currentPreset.irPath[0] && screen.labels[0] == "IR");
	run("se++++++p++pf");
	assert(systemState.tunerActive() && screen.labels[0] == "Tuner");
	run("se++++++p++pff.");
	assert(!systemState.tunerActive() && gui.selectingPreset());
	run("se++++++p++pm");
	assert(systemState.preset() == 22 && gui.selectingPreset());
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
	assert(fs.files.count("/23/U2A.PST") && gui.selectingPreset());
	run("see+++p+p.");
	assert(fs.files.count("/22/U2B.PST") && !currentPreset.switches[36].owner && gui.selectingPreset());
	fs.files.erase("/22/U2B.PST");
	run("see++p");
	assert(screen.labels[0] == "[NG] Noise Gate");
	run("sh++ppp");
	assert(screen.labels[0] == "Calibration failed");
	run("sh++ppzp");
	assert(screen.labels[0] == "-------System--------");
	run("sh++++pp");
	assert(systemState.gate().descriptor->parameter[0].value == 1);
	run("sh++++++pp");
	assert(metro.parameter[0].value == 1);
	run("se+++++++++++++rhp");
	assert(valueOf(sel_ng) == 3);
	run("se++++++++++++++p+p+");
	assert(valueOf(ex_cln_lo) == 1);
	for(auto finish : {"e", "ppe"})
	{
		run(std::string("se++++++++++++++p+p+") + finish);
		const auto &pre = *presetRuntime(PR_MODULE);
		assert(pre.expressionMask == (1u << PreampStage::CleanVolume));
		assert(pre.modulation[PreampStage::CleanVolume] == 1);
		assert(pre.appliedRevision == pre.requestedRevision);
	}
	run("se++++++++++++++p+p+-e");
	assert(!presetRuntime(PR_MODULE)->expressionMask);
	run("se+++++++++++++++pp+pep");
	assert(currentPreset.name[0] == 'a');
	run("se+++++++++++u");
	assert(screen.labels[0] == "Serial port");
	run("se+++++++++++u+pAC");
	assert(gui.selectingPreset());
	run("suT"); assert(usbMock.state == UsbMock::Requested && usbMock.mode == Usb::Mode::Serial);
	run("su+T"); assert(usbMock.state == UsbMock::Choose);
	run("su+pA"); assert(screen.labels[0] == "USB drive" && !gui.selectingPreset());
	run("su++pA"); assert(gui.selectingPreset() && usbMock.mode == Usb::Mode::Audio);
	run("su+pF"); assert(gui.selectingPreset());
	run("suDC"); assert(gui.selectingPreset());
	run("su+Xp"); assert(!fs.host && usbMock.state == UsbMock::Choose);
	run("su+pAXC"); assert(!fs.host && !fs.mounted && screen.labels[0] == "Mount failed");
	run("su+pACu++pA"); assert(!fs.host && gui.selectingPreset() && usbMock.mode == Usb::Mode::Audio);
	run("sx+pu++pA"); assert(!systemState.tunerActive() && gui.selectingPreset());
	run("sx+p");
	assert(systemState.tunerActive());
	run("sfm");
	assert(!systemState.tunerActive() && gui.selectingPreset());
	for (int i = 0; i < 16; ++i)
	{
		auto path = "se" + std::string(i, '+') + (i == 13 ? "h" : "p");
		run(path + "be");
		run(path + "m");
		assert(gui.selectingPreset());
		run(path + "f");
		assert(systemState.tunerActive());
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
	assert(!systemState.tunerActive() && gui.selectingPreset());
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
	assert(systemState.master().descriptor->parameter[0].value == 126 && !valueOf(pres_lev));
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
	// Edit Preset Level, persist through the real menu and reload from the other copy.
	run("se++++++++++p+eepp.");
	assert(gui.selectingPreset() && valueOf(pres_lev)==1);
	assert(presetLevel.blockGain(false) == VolumeStage::scale(1));
	fs.interrupt = true;
	run("se++++++++++p+eepp");
	assert(screen.labels[7]=="Save failed" && valueOf(pres_lev)==2);
	run("see+++p+p");
	assert(screen.labels[7]=="Clear failed");
	fs.interrupt = false;
	run("s");
	assert(valueOf(pres_lev)==1 && presetLevel.blockGain(false)==VolumeStage::scale(1));
	run("sh++++ppee.");
	assert(fs.files.at("/system.ult")[12] == 1);
	run("s");
	assert(systemState.gate().descriptor->parameter[0].value == 1 && !valueOf(ga_on));
	fs.interrupt = true;
	run("shpe");
	assert(screen.labels[0]=="System save failed" && !gui.selectingPreset());
	std::cout << "navigation and storage OK, scenarios " << scenarios << "\n";
}
