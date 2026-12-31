#pragma once
#include "gui.h"
#include "u2_system.h"
#include "preset.h"
#include "preset_io.h"
struct Mute
{
	int flag = 0;
	void operator=(int i) { flag = i == 1 ? 2 : i; }
	operator int() const { return flag; }
} m_vol_fl;
uint8_t proc_run = 1, tap_fs_fl, tap_ext_fl;
float p_vol, mas_v, cab_volume, pr_ga, pream_vol, od_volume, rev_fb_val, rev_n, rev_nopr;
uint16_t delay_time;
int32_t del_p1 = 48000;
extern float ear_vol;
uint8_t prog_init[256], ext_fsw_a1, ext_fsw_a2, ext_fsw_b1, ext_fsw_b2, int_fsw_a1;
float coef_cab[1024];
struct { int left, right; } adc_data[32], dac_data[32];
int enc_speed_dec(int n, int l)
{
	assert(n > l);
	return n - 1;
}
int enc_speed_inc(int n, int l)
{
	assert(n < l);
	return n + 1;
}
void adc_init() {}
void adc_contr_init() {}
void init_ext_fs() {}
void start_irq() {}
void del_param(int) {}
void rever_par(int) {}
void revmem_clean() {}
void early_par(float) {}
struct
{
	struct
	{
		int regular_data = 50;
	} converter_1;
} adc;
void path_fold(emb_string &);
TPreset currentPreset;
TModuleRuntime moduleRuntime[PRESET_RUNTIME_COUNT];

inline int16_t encoderStep(int16_t v, int16_t bound, int dir, int, int step) { return v + dir * step; }
