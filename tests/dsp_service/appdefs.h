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
