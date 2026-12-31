#include "processing/effects.h"
#include "appdefs.h"
#include "init.h"
#include "math.h"
#include "fx_sin.h"
#include "vdt/vdt.h"
#include "gui.h"
#include "processing/firstorderfilters.h"

extern float del_in_contr;
int16_t *del_buf = (int16_t*) memrev;
float del_accL;
float del_accR;
float del_acc1;
float del_acc2;
float del_acc_fed;
float del_rev_acc1;
float del_fe = 0.5f;
float del_vo = 0.5f;
float tail_vol = 1.0f;
float del_vo1 = 0.5f;
int32_t del_p;
int32_t del_p_rev;
int32_t del_p1 = 40000;
int32_t del_p2 = 20000;
float del_ph;
float del_wh = 0.0f;
float del_ra = 0.00001f;
float delay_outl;
float delay_outr;
uint8_t d_on_off = 0;

FirstOrderFilter del_lp1;
FirstOrderFilter del_lp2;
FirstOrderFilter del_lp3;
FirstOrderFilter del_hp1;
FirstOrderFilter del_hp2;
FirstOrderFilter del_hp3;

float panL1 = 1.0f;
float panL2 = 1.0f;
float panR1 = 1.0f;
float panR2 = 1.0f;
float dl_dry;
float dl_wet;

uint32_t direc;
uint8_t hpf_fl = 0;
uint8_t lpf_fl = 0;

float del_in_contr1;
float wh;
uint32_t d_p;
float fr;
void del_proc(float *ls, float *rs)
{
	float in = *ls;
	del_ph += del_ra;
	if(del_ph > 1.0f)
		del_ph = 0.0f;
	wh = vector_sin[(uint32_t) (del_ph * 16384.0f)] * 0.00006103515625f;
	wh *= del_wh;
	fr = del_p;
	wh = wh + fr;
	d_p = wh;
	fr = wh - d_p;

	if(!ind_clean)
	{

		float swell = (del_p - del_p_rev) & 0x7fffffff;
//--------------------------------------------------------------------------------------------
		if(swell <= 128.0f)
			del_rev_acc1 = del_buf[del_p_rev] * swell * 0.0078125f;
		else
			del_rev_acc1 = del_buf[del_p_rev];
//-----------------------------------------------------------------------------------------------
		del_acc_fed = del_acc1 = del_buf[d_p % del_p1] * (1.0f - fr) + del_buf[(d_p + 1) % del_p1] * fr;
//----------------------------------------------------------------------------------------------------
		if(direc)
			del_acc1 = del_rev_acc1;
		if(hpf_fl)
		{
			del_acc_fed = del_hp3.filter(del_acc_fed);
			del_acc1 = del_hp1.filter(del_acc1);
		}
		if(lpf_fl)
		{
			del_acc_fed = del_lp3.filter(del_acc_fed);
			del_acc1 = del_lp1.filter(del_acc1);
		}
//---------------------------------------------------------------------------------------------------------
		del_accL = del_acc1 * panL1;
		del_accR = del_acc1 * panR1;

		d_p = del_p2 + d_p;
//----------------------------------------------------------------------------------------------------------
		del_acc2 = del_buf[d_p % del_p1] * (1.0f - fr) + del_buf[(d_p + 1) % del_p1] * fr;
//------------------------------------------------------------------------------------------------------------
		if(hpf_fl)
			del_acc2 = del_hp2.filter(del_acc2);
		if(lpf_fl)
			del_acc2 = del_lp2.filter(del_acc2);
		if((!del_p2) || (del_p2 == del_p1))
			del_acc2 = 0.0f;
//------------------------------------------------------------------------------------------------------------
		del_accL += del_acc2 * panL2 * del_vo1;
		del_accR += del_acc2 * panR2 * del_vo1;

		del_acc_fed = (del_acc_fed * del_fe) * 3.051850947599719e-5;

		del_acc_fed = soft_clip_v2(del_acc_fed);
		del_acc_fed *= 32767.0f;

		del_buf[del_p] = in * del_vo * del_in_contr1 + del_acc_fed;

		if(++del_p >= del_p1)
			del_p = 0;
		if(!del_p_rev)
			del_p_rev = del_p1;
		del_p_rev--;

	}

	*ls = del_accL * dl_wet * tail_vol;
	*rs = del_accR * dl_wet * tail_vol;

	if(del_in_contr1 < del_in_contr)
		del_in_contr1 += 0.001f;
	else
	{
		if(del_in_contr1 > del_in_contr)
			del_in_contr1 -= 0.001f;
	}

	if(effectsStage.enabled())
	{
		if(del_vo < 1.0f)
			del_vo += 0.001f;
		tail_vol = 1.0f;
	}
	else
	{
		if(del_vo > 0.0f)
			del_vo -= 0.001f;
		if(del_vo < 0.0f)
		{
			del_vo = 0.0f;
		}
		if(!delayStage.tail)
		{
			if(tail_vol > 0.0f)
				tail_vol -= 0.01f;
			if(tail_vol < 0.0f)
				tail_vol = 0.0f;
		}
	}
}
