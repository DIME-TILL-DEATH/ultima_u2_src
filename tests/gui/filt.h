#pragma once
#include "init.h"
float freq1[5], coeff_preamp[32];
void pre_param(int, float *, int) {}
void filt_ini(int n, uint8_t *, uint8_t *) { assert(n < 5); }
void set_filt(int n, int) { assert(n < 5); }
