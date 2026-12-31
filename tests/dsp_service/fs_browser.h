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

struct fs_browser_task_t
{
	enum { Absent = -1, Failed = -2, TooLarge = -3 };
	std::map<std::string,std::vector<uint8_t>> files;
	bool interrupt = false;
	bool unreadable = false;
	int readImage(const char *path, uint8_t *out, unsigned capacity)
	{
		if(unreadable) return Failed;
		if(!files.count(path)) return Absent;
		auto &data = files[path];
		if(data.size() > capacity) return TooLarge;
		if(!data.empty()) memcpy(out, data.data(), data.size());
		return data.size();
	}
	bool replaceImage(const char *path, const uint8_t *data, unsigned length)
	{
		files[path].assign(data, data + (interrupt ? length/2 : length));
		return !interrupt;
	}
	size_t read(const char *path, unsigned offset, unsigned n, void *out)
	{
		if(!files.count(path) || offset+n > files[path].size()) return 0;
		memcpy(out, files[path].data()+offset, n);
		return n;
	}
	int check_wave(char *path, size_t)
	{
		if(!files.count(std::string(path)+"/test.wav")) return false;
		strcat(path,"/test.wav");
		return true;
	}
	void write(const char*, int, unsigned, void*) {}
};
inline fs_browser_task_t disk, *fs_browser_task = &disk;
constexpr unsigned FS_PRESETS_COUNT = 49;
inline uint8_t prog_init[256], fs_but, ext_fsw_a1, ext_fsw_a2, ext_fsw_b1, ext_fsw_b2, int_fsw_a1;
inline int proc_run, ind_clean;
inline float coef_cab[1024], adc_delta;
inline int adc_get_val() { return 0; }
inline struct { int left, right; } adc_data[32], dac_data[32];
inline struct { void pin0_set(){} void pin1_set(){} void pin13_set(){} } gpioa, gpioe, gpiod;
using system_file_t = decltype(system_file);

namespace System { inline bool save(){return true;} }
