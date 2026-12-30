#include "preset.h"

//---------------
#include "configs/cabsim_config.h"
//----------------
#include "format.h"

#include "init.h"
#include "string.h"
#include "gui.h"
#include "math.h"

#include "processing/audio_process.h"
#include "processing/firstorderfilters.h"

#include "u2_system.h"
#include "footswitch.h"

#include "fs_browser.h"
#include "preset_io.h"

extern PassFilter hpFilt;
extern PassFilter lpFilt;

__attribute__((section(".dtcm_data"))) static uint8_t impulse_buf[4096];
__attribute__((section(".itcm_data"))) uint8_t prog_data[256];
__attribute__((section(".itcm_data"))) uint8_t prog_data_t[256];
uint8_t prog;
uint8_t prog_old = 1;
float ear_vol = 1.0f;
volatile uint8_t impulse_flag = 0;
uint8_t adcinv_fl = 0;
uint16_t delay_time;
float del_in_contr = 1.0f;

void applyCalibration()
{
	adcinv_fl = 0;
	if(system_file.exp_calib_hi < system_file.exp_calib_lo)
	{
		uint16_t a = system_file.exp_calib_lo;
		system_file.exp_calib_lo = system_file.exp_calib_hi;
		system_file.exp_calib_hi = a;
		adcinv_fl = 1;
	}
	uint16_t range = system_file.exp_calib_hi - system_file.exp_calib_lo;
	adc_delta = range ? 127.0f / range : 0.0f;
}

namespace
{
const uint8_t imya_init[16]
{ "Preset        " };
const uint8_t imya_init1[16]
{ "Name          " };
const uint8_t fl_in[4] =
{ 63, 0, 31, 50 };
const uint8_t ph_in[4] =
{ 127, 49, 0, 55 };
// check_wave appends '/' and up to 127 bytes to the preset folder.
constexpr size_t impulsePathSize = 3 + 1 + 127 + 1;
char wave0[impulsePathSize];
bool previewSelected = false;

void param_set(void)
{
	p_vol = powf(prog_data[pres_lev], 2.0f) * (1.0f / powf(127.0f, 2.0f));
	float lopas = powf(195 - prog_data[lop], 2.0f) * (19000.0f / powf(195.0f, 2.0f)) + 1000.0f;
	lpFilt.SetLPF(lopas);
	float hipas = prog_data[hip] * (980.0f / 255.0f) + 20.0f;
	hpFilt.SetHPF(hipas);

	cab_volume = powf(prog_data[cab_vol], 2.0f) * (1.0f / powf(127.0f, 2.0f));
	for(uint8_t i = 0;i < 10;i++)
		rever_par(i | (prog_data[i + r_vol] << 8));
	rev_fb_val = prog_data[rev_fed] * (0.9f / 127.0f);
	rev_nopr = prog_data[rev_nofed] * (1.0f / 127.0f);
	revmem_clean();
	ear_vol = (prog_data[ear_del_vol] * prog_data[ear_del_vol]) * 6.2000124000248e-5;
	rev_n = prog_data[ear_del_size] * (8.3553f / 127.0f) + 0.3f;
	early_par(rev_n);
	for(uint8_t i = 0;i < 14;i++)
		del_param(i | (prog_data[i + d_vol] << 8));
	delay_time = (del_p1 / 48000.0f) * 1000.0f;
	del_in_contr = 1.0f;
	if(prog_data[FX] == 2 || prog_data[FX_typ])
		prog_data[er_on] = 1;
	if(prog_data[del_ex_tap])
		tap_ext_fl = 1;
}

bool is_valid_wave(char *path)
{
	uint8_t wav_hider[4];
	if(fs_browser_task->read(path, 0, 4, (char*) wav_hider) != 4) return false;
	// RIFF
	if(!(wav_hider[0] == 'R' && wav_hider[1] == 'I' && wav_hider[2] == 'F' && wav_hider[3] == 'F'))
	{
		return false;
	}
	if(fs_browser_task->read(path, 8, 4, (char*) wav_hider) != 4) return false;
	// WAVE
	if(!(wav_hider[0] == 'W' && wav_hider[1] == 'A' && wav_hider[2] == 'V' && wav_hider[3] == 'E'))
	{
		return false;
	}

	uint32_t find_data = 12;
	while(1)
	{
		if(fs_browser_task->read(path, find_data++, 4, (char*) wav_hider) != 4) return false;
		if((wav_hider[0] == 'f' && wav_hider[1] == 'm' && wav_hider[2] == 't' && wav_hider[3] == ' '))
			break;
	}
	find_data += 3;
	if(fs_browser_task->read(path, find_data, 4, (char*) wav_hider) != 4) return false; //16 PCM
	if(wav_hider[0] != 16 && wav_hider[0] != 18)
		return false;
	find_data += 4;
	if(fs_browser_task->read(path, find_data, 2, (char*) wav_hider) != 2) return false; //1 PCM
	if(wav_hider[0] != 1)
		return false;
	find_data += 2;
	if(fs_browser_task->read(path, find_data, 2, (char*) wav_hider) != 2) return false; //1 mono
	if(wav_hider[0] != 1)
		return false;
	find_data += 2;
	uint32_t samp_rat;
	if(fs_browser_task->read(path, find_data, 4, (char*) &samp_rat) != 4) return false; // 48000
	if(samp_rat != 48000)
		return false;
	find_data += 10;
	if(fs_browser_task->read(path, find_data, 2, (char*) wav_hider) != 2) return false; //24 bit
	if(wav_hider[0] != 24)
		return false;
	find_data += 2;
	while(1)
	{
		if(fs_browser_task->read(path, find_data++, 4, (char*) wav_hider) != 4) return false;
		if((wav_hider[0] == 'd' && wav_hider[1] == 'a' && wav_hider[2] == 't' && wav_hider[3] == 'a'))
			break;
	}
	find_data += 7;
	fs_browser_task->truncate_wave(path, find_data, 3072, (char*) impulse_buf);
	impulse_flag = 1;
	return true;
}
}

namespace PresetIO
{
bool hasPreview() { return previewSelected; }
void selectPreview(bool selected) { previewSelected = selected; }
const char* impulsePath() { return wave0; }

bool previewImpulse(char *path)
{
	imp_data_t impulse_data;
	if(is_valid_wave(path) == true)
	{
		uint16_t temp = 1023;
		for(uint16_t i = 0;i < 1024;i++)
		{
			impulse_data.im_1 = impulse_buf[i * 3];
			impulse_data.im_2 = impulse_buf[i * 3 + 1];
			impulse_data.im_3 = impulse_buf[i * 3 + 2];
			impulse_data.im_0 = 0;
			coef_cab[temp--] = (float) (impulse_data.val >> 8) * 0.000000119f;
		}
		return true;
	}
	else
		return false;
}

void restoreImpulse()
{
	emb_string preset_str;
	emb_printf::sprintf(preset_str, "/%2", prog);
	strncpy(wave0, preset_str.c_str(), 127);
	if(fs_browser_task->check_wave(wave0) && previewImpulse(wave0)) return;

	impulse_flag = 0;
	for(uint16_t i = 0; i < 1024; i++) coef_cab[i] = 0.0f;
	coef_cab[1023] = 1.0f;
}

void load()
{
	emb_string preset_str;
	m_vol_fl = 1;
	while(m_vol_fl != 2);

	proc_run = 0;
	ind_clean = 1;
	gpiod.pin13_set();
	emb_printf::sprintf(preset_str, "/%2/preset_cab.ult", prog);
	fs_browser_task->read(preset_str.c_str(), 0, 256, (char*) prog_data);
	// Only 226 bytes of the in-memory parameter layout are present on disk.
	constexpr size_t headerSize = 30;
	constexpr size_t payloadSize = sizeof(prog_data) - headerSize;
	static_assert(sizeof(TCabsimConfig) == pdCount && pdCount <= sizeof(prog_data));
	uint8_t header[headerSize];
	memcpy(header, prog_data, headerSize);
	memmove(prog_data, prog_data + headerSize, payloadSize);
	memset(prog_data + payloadSize, 0, sizeof(prog_data) - payloadSize);
	restoreImpulse();
	tap_fs_fl = 0;
	uint8_t sum = 0;
	for(uint8_t i = 0;i < 4;i++)
		sum += prog_data[fl_mix + i];
	if(!sum)
		for(uint8_t i = 0;i < 4;i++)
			prog_data[fl_mix + i] = fl_in[i];
	sum = 0;
	for(uint8_t i = 0;i < 4;i++)
		sum += prog_data[ph_mix + i];
	if(!sum)
		for(uint8_t i = 0;i < 4;i++)
			prog_data[ph_mix + i] = ph_in[i];
	// Bind descriptors after applying defaults, keeping runtime pointers stable.
	TCabsimConfig config;
	memcpy(&config, prog_data, sizeof(config));
	bindPreset(config);
	memcpy(currentPreset.name, header, 15);
	memcpy(currentPreset.author, header + 15, 15);
	param_set();
	for(uint8_t i = 0;i < (AbstractStage::audioBlockSize * 2);i++)
		adc_data[i].left = adc_data[i].right = dac_data[i].left = dac_data[i].right = 0;
	gpioc.pin13_set();
	gpioa.pin0_set();
	gpioa.pin1_set();
	gpioe.pin0_set();
	gpioe.pin1_set();
	fs_but = ext_fsw_a1 = ext_fsw_a2 = ext_fsw_b1 = ext_fsw_b2 = int_fsw_a1 = 0;
	m_vol_fl = 0;
	proc_run = 1;
	ind_clean = 0;
	previewSelected = false;
	fs_but = 0;
	// Apply the five initial switch positions without triggering a tuner event.
	for(uint8_t i = 1; i < 6; ++i) controll_run(i, 0);
}

void save(uint8_t destination)
{
	emb_string str_temp, preset_str;
	emb_printf::sprintf(str_temp, "/%2", destination);
	emb_printf::sprintf(preset_str, "/%2/preset_cab.ult", destination);
	fs_browser_task->write(preset_str.c_str(), 0, 15, (char*) currentPreset.name);
	fs_browser_task->write(preset_str.c_str(), 15, 15, (char*) currentPreset.author);
	fs_browser_task->write(preset_str.c_str(), 30, 256 - 30, (char*) prog_data);
	emb_printf::sprintf(preset_str, "/%2", prog);
	fs_browser_task->write_impulse((char*) preset_str.c_str(), (char*) str_temp.c_str(), impulse_buf, previewSelected);
}

bool preview(uint8_t number)
{
	emb_string preset_str;
	char path[impulsePathSize];
	emb_printf::sprintf(preset_str, "/%2/preset_cab.ult", number);
	fs_browser_task->read(preset_str.c_str(), 0, 256, (char*) prog_data_t);
	emb_printf::sprintf(preset_str, "/%2", number);
	strncpy(path, preset_str.c_str(), 127);
	return fs_browser_task->check_wave(path) != 0;
}

void select(uint8_t number)
{
	gpioc.pin13_set();
	fs_but = 0;
	prog_old = prog;
	prog = number;
	system_file.preset_num = prog;
	system_file.preset_old = prog_old;
	fs_browser_task->write("/system.ult", 0, sizeof(system_file_t), &system_file);
	load();
}

void erase()
{
	emb_string preset_str;
	m_vol_fl = 1;
	while(m_vol_fl != 2)
		;
	proc_run = 0;
	ind_clean = 1;
	emb_printf::sprintf(preset_str, "/%2", prog);
	fs_browser_task->priority(1);
	fs_browser_task->erase_cur_preset((char*) preset_str.c_str(), (char*) prog_data, (char*) prog_init, (char*) imya_init, (char*) imya_init1);
	fs_browser_task->priority(0UL);
}

void check()
{
	fs_browser_task->check_preset( FS_PRESETS_COUNT, (char*) prog_data, (char*) prog_init, (char*) imya_init, (char*) imya_init1);
}
}
