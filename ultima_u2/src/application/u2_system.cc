#include <u2_system.h>

system_file_t system_file;

#include "init.h"
#include "gui.h"
#include "adc.h"
#include "fs_browser.h"
#include "preset_io.h"
#include "footswitch.h"
#include "tasks/dsp_service_task.h"

namespace System
{
bool save()
{
	return fs_browser_task->write("/system.ult", 0, sizeof(system_file), &system_file) == sizeof(system_file);
}

void initialize()
{
	const auto bytes = fs_browser_task->read("/system.ult", 0, sizeof(system_file), &system_file);
	system_file.exp_On_Off = gpioa.pin3();
	if(!bytes || !system_file.preset_num || system_file.preset_num > FS_PRESETS_COUNT)
	{
		system_file.preset_num = 1;
		save();
	}
	if(system_file.f_sw_exp) adc_contr_init();
	else adc_init();
	applyCalibration();
	syncGlobalGate();
	if(!system_file.preset_old || system_file.preset_old > FS_PRESETS_COUNT) system_file.preset_old = 1;
	init_ext_fs();
}

void enterTuner(bool fromSwitch)
{
	m_vol_fl = 1;
	while(m_vol_fl != 2);
	ind_clean = 1;
	while(!ind_clean1);
	proc_run = 0;
	display_task->TunInit();
	dsp_service_task->requestTunerCompressor(fromSwitch);
	tuner_use = 1;
	// SpectrumBuffsUpdate is inside the proc_run guard.
	proc_run = 1;
	m_vol_fl = 0;
}

void nextSwitchMode()
{
	system_file.fs_inver = (system_file.fs_inver + 1) % 5;
	init_ext_fs();
}

void toggleExpressionPort()
{
	system_file.f_sw_exp ^= 1;
	if(system_file.f_sw_exp)
	{
		adc_contr_init();
		gpioe.pin0_set();
		gpioe.pin1_set();
	}
	else adc_init();
	applyExpression(system_file.exp_On_Off && !system_file.f_sw_exp, adc_get_val());
}

void setCalibration(uint16_t low, uint16_t high)
{
	system_file.exp_calib_lo = low;
	system_file.exp_calib_hi = high;
	applyCalibration();
}

void toggleGlobalCab() { system_file.glob_cab ^= 1; }

void adjustMidiChannel(bool increase)
{
	if(increase && system_file.midi_ch < 15) ++system_file.midi_ch;
	if(!increase && system_file.midi_ch) --system_file.midi_ch;
}
}
