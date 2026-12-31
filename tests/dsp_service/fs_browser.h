#pragma once
#include <map>
#include <string>
#include <vector>
#include <cstdio>

using emb_string = std::string;
namespace emb_printf
{
inline void sprintf(std::string &out, const char *pattern, unsigned value)
{
	char digits[8];
	std::snprintf(digits, sizeof digits, "%02u", value);
	out = pattern;
	out.replace(out.find("%2"), 2, digits);
}
}

#include "../memory_disk.h"
using fs_browser_task_t = MemoryDisk;
inline fs_browser_task_t disk, *fs_browser_task = &disk;
constexpr unsigned FS_PRESETS_COUNT = 49;
inline uint8_t prog_init[256], fs_but, ext_fsw_a1, ext_fsw_a2, ext_fsw_b1, ext_fsw_b2, int_fsw_a1;
inline int ind_clean;
inline float coef_cab[1024];
inline int adc_get_val() { return 0; }
inline struct { int left, right; } adc_data[32], dac_data[32];
inline struct { bool pin3(){return true;} void pin0_set(){} void pin1_set(){} void pin13_set(){} } gpioa, gpioe, gpiod;
inline void adc_init() {}
inline void adc_contr_init() {}
inline void init_ext_fs() {}
inline uint8_t ind_clean1 = 1;
inline struct { void TunInit() {} } display, *display_task = &display;
