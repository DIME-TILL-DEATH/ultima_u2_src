#include "appdefs.h"
#include "filt.h"

float eq_coef[5][5];

float eq_1_buf[5];
float eq_1_coef[5];
float eq_2_buf[5];
float eq_2_coef[5];
float eq_3_buf[5];
float eq_3_coef[5];
float eq_4_buf[5];
float eq_4_coef[5];
float eq_5_buf[5];
float eq_5_coef[5];
float pres_buf[5];

float filt_cos[5];
float filt_sin[5];
float filt_alpha[5];

const float freq[5] =
{ 120.0f, 360.0f, 800.0f, 2000.0f, 6000.0f };
float freq1[5];
volatile float filt_q;
float w0 = 2.0f * FILT_PI / 48000.0f;


void set_shelf(float gain, float* coeffs)
{
	float A = sound_amp(10.0f, gain / 40.0f);
	float w0 = 2.0f * FILT_PI * 5000.0f / 48000.0f;
	float cos_ = fast_cosf(w0);
	float sin_ = fast_sinf(w0);
	float alfa = sin_ / 2.0f * sqrt_f32_main((A + 1.0f / A) * (1.0f / 0.3f/*slop*/- 1.0f) + 2.0f);
	float a0 = (A + 1.0f) - (A - 1.0f) * cos_ + 2.0f * sqrt_f32_main(A) * alfa;
	coeffs[0] = (A * ((A + 1.0f) + (A - 1.0f) * cos_ + 2.0f * sqrt_f32_main(A) * alfa)) / a0;
	coeffs[1] = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cos_)) / a0;
	coeffs[2] = (A * ((A + 1.0f) + (A - 1.0f) * cos_ - 2.0f * sqrt_f32_main(A) * alfa)) / a0;
	coeffs[3] = -(2.0f * ((A - 1.0f) - (A + 1.0f) * cos_)) / a0;
	coeffs[4] = -((A + 1.0f) - (A - 1.0f) * cos_ - 2.0f * sqrt_f32_main(A) * alfa) / a0;
}
