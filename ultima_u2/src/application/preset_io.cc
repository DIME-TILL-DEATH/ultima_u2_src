#include "preset_v1.h"
#include "tasks/dsp_service_task.h"
#include "processing/effects.h"
#include "processing/powerampstage.h"
#include "adc.h"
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

#include "u2_system.h"
#include "footswitch.h"

#include "fs_browser.h"
#include "preset_io.h"


float ear_vol = 1.0f;
volatile uint8_t impulse_flag = 0;
uint8_t adcinv_fl = 0;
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
class AudioUpdate
{
public:
	AudioUpdate() : m_previousRun(proc_run)
	{
		m_vol_fl = 1;
		while(m_vol_fl != 2);
		proc_run = 0;
	}

	~AudioUpdate()
	{
		proc_run = m_previousRun;
		m_vol_fl = 0;
	}

private:
	uint8_t m_previousRun;
};

const uint8_t imya_init[16]
{ "Preset        " };
const uint8_t imya_init1[16]
{ "Name          " };
const uint8_t fl_in[4] =
{ 63, 0, 31, 50 };
const uint8_t ph_in[4] =
{ 127, 49, 0, 55 };
using namespace PresetV1;
struct Workspace
{
	uint8_t file[capacity];
	TPreset candidate;
	Resource ir;
	char auditionPath[resourcePathLimit+1];
	uint8_t selected[irCapacity];
	unsigned selectedSize;
};

// One GUI-owned workspace, never on a task stack or used by the audio ISR.
Workspace &workspace()
{
	static Workspace *const buffer = new Workspace{};
	return *buffer;
}

PresetIO::Summary catalog{};
const char *warning = nullptr;
bool audition = false;
static_assert(sizeof(TCabsimConfig) == pdCount && pdCount <= 256);

void prepareIR(Resource ir)
{
	impulse_flag = ir.size != 0;
	memset(coef_cab, 0, 1024 * sizeof(float));
	if(!ir.size) coef_cab[1023] = 1.f;
	for(unsigned i = 0; i < ir.size / 3; ++i)
	{
		auto *p = ir.pcm + i*3;
		int sample = int(p[0]) | int(p[1]) << 8 | int(p[2]) << 16;
		if(sample >= 0x800000) sample -= 0x1000000;
		coef_cab[1023-i] = float(sample) * 0.000000119f;
	}
}

uint32_t word(const uint8_t *p)
{
	return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

// Read only. The old truncate_wave modified the source during audition.
bool readWave(const char *path, Workspace &w)
{
	uint8_t data[16];
	auto read = [&](unsigned offset, unsigned n) {
		return fs_browser_task->read(path, offset, n, data) == n;
	};
	if(!read(0, 12) || memcmp(data,"RIFF",4) || memcmp(data+8,"WAVE",4)) return false;
	const uint32_t length = word(data+4);
	if(length < 36 || length > UINT32_MAX-8) return false;
	bool format = false;
	for(unsigned pos = 12; pos <= length && pos < 65536; )
	{
		if(!read(pos, 8)) return false;
		const unsigned size = word(data+4);
		if(size > length-pos) return false;
		if(!memcmp(data,"fmt ",4))
		{
			if(size < 16 || !read(pos+8, 16) || word(data) != 0x00010001 ||
				word(data+4) != 48000 || word(data+12) != 0x00180003) return false;
			format = true;
		}
		else if(!memcmp(data,"data",4))
		{
			if(!format || !size || size%3) return false;
			unsigned n = size > irCapacity ? irCapacity : size;
			if(fs_browser_task->read(path, pos+8, n, w.file) != n) return false;
			w.ir = {w.file, n};
			return true;
		}
		if(size >= 65536) return false;
		pos += 8 + size + (size & 1);
	}
	return false;
}

void legacy(Workspace &w, const uint8_t *payload, const uint8_t *header)
{
	TCabsimConfig config{};
	memcpy(&config, payload, 226);
	auto *bytes = reinterpret_cast<uint8_t*>(&config);
	const uint8_t zero[4]{};
	if(!memcmp(bytes+fl_mix, zero, 4)) memcpy(bytes+fl_mix, fl_in, 4);
	if(!memcmp(bytes+ph_mix, zero, 4)) memcpy(bytes+ph_mix, ph_in, 4);
	importLegacy(w.candidate, config);
	memcpy(w.candidate.name, header ? header : imya_init, 15);
	memcpy(w.candidate.author, header ? header+15 : imya_init1, 15);
	w.ir = {};
}

struct Copies
{
	int newest = -1;
	uint32_t generation = 0;
	bool buffered = false;
	bool damaged = false;
	bool blocked = false;
};

void imagePath(emb_string &path, uint8_t number, int copy)
{
	emb_printf::sprintf(path, copy ? "/%2/U2B.PST" : "/%2/U2A.PST", number);
}

Copies scan(Workspace &w, uint8_t number)
{
	Copies copies;
	emb_string path;
	for(int i = 0; i < 2; ++i)
	{
		imagePath(path, number, i);
		int n = fs_browser_task->readImage(path.c_str(), w.file, capacity);
		if(n == fs_browser_task_t::Absent) continue;
		copies.buffered = false;
		if(n < 0) { copies.blocked = true; continue; }
		uint32_t generation = 0;
		auto status = decode(w.file, n, w.candidate, w.ir, generation);
		if(status == Status::Unsupported) copies.blocked = true;
		else if(status == Status::Damaged) copies.damaged = true;
		else if(generation > copies.generation)
		{
			copies.buffered = true;
			copies.newest = i;
			copies.generation = generation;
		}
	}
	return copies;
}

bool readSlot(Workspace &w, uint8_t number, bool preview)
{
	const auto copies = scan(w, number);
	if(!preview)
		warning = copies.blocked ? "Preset read error" : copies.damaged ? "Preset recovered" : nullptr;
	emb_string path;
	if(copies.newest >= 0)
	{
		if(copies.buffered) return true;
		imagePath(path, number, copies.newest);
		int n = fs_browser_task->readImage(path.c_str(), w.file, capacity);
		uint32_t generation = 0;
		return n > 0 && decode(w.file, n, w.candidate, w.ir, generation) == Status::Valid
			&& generation == copies.generation;
	}
	if(copies.blocked) return false;
	emb_printf::sprintf(path, "/%2/preset_cab.ult", number);
	int n = fs_browser_task->readImage(path.c_str(), w.file, 256);
	if(n == 256) legacy(w, w.file+30, w.file);
	else if(n == fs_browser_task_t::Absent || n == 0) legacy(w, prog_init, nullptr);
	else return false;
	emb_printf::sprintf(path, "/%2", number);
	strcpy(w.candidate.irPath, path.c_str());
	const int found = fs_browser_task->check_wave(w.candidate.irPath, sizeof(w.candidate.irPath));
	if(found < 0) return false;
	if(!found) w.candidate.irPath[0] = 0;
	else if(!preview && !readWave(w.candidate.irPath, w))
	{
		w.candidate.irPath[0] = 0;
		warning = "Invalid legacy WAV";
	}
	return true;
}

bool store(uint8_t number, bool clear)
{
	if(!number || number > FS_PRESETS_COUNT) return false;
	auto &w = workspace();
	const auto copies = scan(w, number);
	if(copies.blocked || copies.generation == UINT32_MAX) return false;
	const uint32_t generation = copies.generation + 1;
	if(clear) legacy(w, prog_init, nullptr);
	const auto size = encode(w.file, clear ? w.candidate : currentPreset,
		clear ? Resource{} : Resource{w.selected, w.selectedSize}, generation);
	if(!size) return false;

	emb_string path;
	imagePath(path, number, copies.newest == 0 ? 1 : 0);
	if(!fs_browser_task->replaceImage(path.c_str(), w.file, size)) return false;
	int n = fs_browser_task->readImage(path.c_str(), w.file, capacity);
	uint32_t saved = 0;
	return n == int(size) && decode(w.file, size, w.candidate, w.ir, saved) == Status::Valid && saved == generation;
}

uint16_t icons(const TPreset &preset, bool hasIR)
{
	uint16_t bits = 0;
	for(unsigned i = 0; i < preset.moduleCount; ++i)
	{
		const auto &m = preset.module[i];
		const auto *p = m.parameter;
		if(i < 8 && p[0].value && (m.type != IR_MODULE || hasIR)) bits |= 1u << i;
		if((m.type == FT_MODULE && (p[0].value || p[2].value)) ||
			(m.type == PA_MODULE && p[PowerAmpStage::PRESENCE_ENABLED].value)) bits |= 1u << 8;
		if(m.type == FX_MODULE)
		{
			if(EffectsStage::isEnabled(p[0].value)) bits |= 1u << 9;
			if(EffectsStage::isReverb(p[0].value)) bits |= 1u << 10;
		}
	}
	return bits;
}
}

namespace PresetIO
{
const Summary &previewInfo() { return catalog; }
uint16_t activeIcons() { return icons(currentPreset, impulse_flag); }
const char *loadWarning() { return warning; }
const char *impulsePath()
{
	const char *path = currentPreset.irPath;
	const char *slash = strrchr(path, '/');
	return slash ? slash+1 : *path ? path : "Embedded IR";
}

bool previewImpulse(char *path)
{
	auto &w = workspace();
	audition = false;
	if(strlen(path) > resourcePathLimit || !readWave(path, w)) return false;
	strcpy(w.auditionPath, path);
	AudioUpdate update;
	prepareIR(w.ir);
	audition = true;
	return true;
}

void selectPreview(bool selected)
{
	auto &w = workspace();
	if(selected && audition)
	{
		memcpy(w.selected, w.ir.pcm, w.ir.size);
		w.selectedSize = w.ir.size;
		strcpy(currentPreset.irPath, w.auditionPath);
	}
	audition = false;
}

void restoreImpulse()
{
	auto &w = workspace();
	AudioUpdate update;
	prepareIR({w.selected, w.selectedSize});
	audition = false;
}

static void keepActive()
{
	// A forced transition may interrupt audition or leave a tuner override.
	restoreImpulse();
	dsp_service_task->invalidatePreset();
	dsp_service_task->preparePreset();
	warning = "Preset unavailable";
}

static void activate(Workspace &w)
{
	m_vol_fl = 1;
	while(m_vol_fl != 2);
	proc_run = 0;
	ind_clean = 1;
	gpiod.pin13_set();
	w.selectedSize = w.ir.size;
	if(w.ir.size) memcpy(w.selected, w.ir.pcm, w.ir.size);
	prepareIR({w.selected, w.selectedSize});
	audition = false;
	tap_fs_fl = 0;
	activatePreset(w.candidate);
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
	fs_but = 0;
	// Apply the five initial switch positions without triggering a tuner event.
	for(uint8_t i = 1; i < 6; ++i) controll_run(i, 0);
	applyExpression(system_file.exp_On_Off && !system_file.f_sw_exp, adc_get_val());
}

void load()
{
	auto &w = workspace();
	if(!readSlot(w, system_file.preset_num, false))
	{
		if(currentPreset.moduleCount) return keepActive();
		warning = "Preset unavailable";
		legacy(w, prog_init, nullptr);
	}
	activate(w);
}

bool save(uint8_t destination) { return store(destination, false); }

bool preview(uint8_t number)
{
	auto &w = workspace();
	catalog = {};
	if(!readSlot(w, number, true))
	{
		strcpy(catalog.name, "Read error");
		return false;
	}
	memcpy(catalog.name, w.candidate.name, 16);
	memcpy(catalog.author, w.candidate.author, 16);
	bool ir = w.ir.size || w.candidate.irPath[0];
	catalog.icons = icons(w.candidate, ir);
	return ir;
}

void select(uint8_t number)
{
	auto &w = workspace();
	if(!number || number > FS_PRESETS_COUNT || !readSlot(w, number, false))
	{
		return keepActive();
	}
	system_file.preset_old = system_file.preset_num;
	system_file.preset_num = number;
	if(!System::save()) warning = "System save failed";
	activate(w);
}

bool erase() { return store(system_file.preset_num, true); }
}
