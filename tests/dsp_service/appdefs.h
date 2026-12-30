#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>
#include <cassert>

constexpr int eSetBits = 1, portMAX_DELAY = -1;
struct Idle {};
struct task_t
{
	uint32_t bits = 0;
	task_t(const char*, int, int, bool) {}
	virtual void code() = 0;
	task_t *get_handle() { return this; }
	void notify_wait(uint32_t, uint32_t clear, uint32_t *value, int)
	{
		if(!bits) throw Idle{};
		*value = bits;
		bits &= ~clear;
	}
};
inline void xTaskNotify(task_t *task, uint32_t bits, int action)
{
	assert(action == eSetBits);
	task->bits |= bits;
}

inline float fast_sinf(float x) { return sinf(x); }
inline void set_shelf(float, float*) {}
struct arm_biquad_casd_df1_inst_f32 {};
struct arm_fir_instance_f32 { float *coefficients; };
inline unsigned firResets = 0;
inline void arm_fir_init_f32(arm_fir_instance_f32 *fir, int, float *bank, float*, int)
{
	fir->coefficients = bank;
	++firResets;
}
inline void arm_biquad_cascade_df1_init_f32(arm_biquad_casd_df1_inst_f32*, int, float*, float*) {}
inline void arm_fir_f32(arm_fir_instance_f32*, float*, float*, int) {}
inline void arm_biquad_cascade_df1_f32(arm_biquad_casd_df1_inst_f32*, float*, float*, int) {}
inline void arm_copy_f32(float*, float*, int) {}
inline float fast_powf(float x, float y) { return powf(x,y); }
inline float sqrt_f32_main(float x) { return sqrtf(x); }
inline float fast_exp(float x) { return expf(x); }
inline float dB2rap(float x) { return powf(10, x / 20); }
inline float rap2dB(float x) { return 20 * log10f(x); }
inline float pow_temp = 1.f / (127 * 127);
inline float fast_cosf(float x) { return cosf(x); }
inline float sound_amp(float x, float y) { return powf(x,y); }
constexpr float FILT_PI = 3.141592653589793f;
inline float coeff_eq[25], coeff_preamp[30], pr_ga, pream_vol, od_volume;
struct FirstOrderFilter;
struct Distor { void applyFilters(const FirstOrderFilter&, const FirstOrderFilter&) {} };
inline Distor dist;
inline uint8_t prog_data[256];
#include "preset_bytes.h"
inline bool tap_ext_fl;
inline const float tap_tim_v[] = {1.f, 0.6666f, .5f, .3333f, .25f, 2.f};
inline arm_fir_instance_f32 cab_inst;
constexpr unsigned pre_size = 31488, rev_size = 65536;
inline float ear_mem[pre_size], memrev[rev_size], ear_vol, rev_fb_val, rev_nopr;
inline unsigned delayMs;
inline void del_param(unsigned value) { if((value & 255) == 1) delayMs = value >> 8; }
inline void rever_par(unsigned) {}
inline void rev_init(unsigned, unsigned) {}
inline void early_par(float) {}
inline struct { uint8_t gat_on, gat_thresh, gat_att, gat_dec; } system_file;
inline struct {
	bool clean = true, lead = false;
	void pin2_set() { clean = true; }
	void pin2_reset() { clean = false; }
	void pin3_set() { lead = true; }
	void pin3_reset() { lead = false; }
} gpioc;
inline struct {
	int state = 0;
	operator int() const { return state; }
	void operator=(int value) { state = value == 1 ? 2 : value; }
} m_vol_fl;
