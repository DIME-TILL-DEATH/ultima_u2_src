#include "preset_v1.h"
#include "configs/cabsim_config.h"
#include "footswitch.h"
#include <string.h>

namespace PresetV1
{
namespace
{
constexpr unsigned recordSize = 48;
constexpr unsigned moduleBytes = recordSize * MAX_PRESET_MODULES;
constexpr unsigned bitmap = (1u << MAX_PRESET_MODULES) - 1;
constexpr unsigned rows = switchCount + expressionCount;
static_assert(headerSize + moduleBytes + rows*8 + ((resourcePathLimit+5u)&~3u) + irCapacity <= capacity);
static_assert(MAX_PRESET_MODULES == 12 && MAX_MODULE_PARAMS == 23 && rows <= 64);
// IDs are local to the U2 V1 file, independent of the C++ enum values.
constexpr TModuleType types[] = {NG_MODULE, CM_MODULE, PH_MODULE, FL_MODULE, PR_MODULE, PA_MODULE,
	IR_MODULE, EQ_MODULE, RV_MODULE, DL_MODULE, FT_MODULE, FX_MODULE, PRESET_LEVEL_MODULE};

unsigned align4(unsigned n) { return (n + 3u) & ~3u; }
unsigned u16(const uint8_t *p) { return p[0] | unsigned(p[1]) << 8; }
uint32_t u32(const uint8_t *p) { return u16(p) | uint32_t(u16(p+2)) << 16; }
void put16(uint8_t *p, unsigned value) { p[0] = value; p[1] = value >> 8; }
void put32(uint8_t *p, uint32_t value) { put16(p, value); put16(p+2, value >> 16); }

uint32_t crc(const uint8_t *data, unsigned length)
{
	uint32_t value = UINT32_MAX;
	while(length--)
	{
		value ^= *data++;
		for(unsigned i = 0; i < 8; ++i)
			value = (value >> 1) ^ ((value & 1) ? 0xedb88320u : 0u);
	}
	return ~value;
}

unsigned slotOf(TModuleType type)
{
	for(unsigned i = 0; i < PRESET_RUNTIME_COUNT; ++i)
		if(types[i] == type) return i;
	return 255; // tuner action
}

Target target(unsigned row)
{
	if(row >= switchCount) return pedalTargets[row - switchCount];
	const auto &a = assignments[row];
	return {a.type, a.field};
}

bool validControl(unsigned row, unsigned owner, unsigned first, unsigned second)
{
	if(first > 127 || second > 127) return false;
	if(row >= switchCount) return owner == 6;
	const auto &a = assignments[row];
	return owner <= 5 && (!a.options || (first < a.count && !second));
}

bool validField(const TModuleDescriptor &module, unsigned field, int value)
{
	const auto &spec = module.spec(field);
	return value >= spec.min && value <= spec.max;
}
}

unsigned encode(uint8_t (&file)[capacity], const TPreset &preset, Resource ir, uint32_t generation)
{
	if(!generation || preset.moduleCount != MAX_PRESET_MODULES || preset.internalSwitch > 3 ||
		ir.size > irCapacity || ir.size % 3 || (ir.size && !ir.pcm)) return 0;
	memset(file, 0, capacity);
	memcpy(file, "U2PS", 4);
	put16(file+4, 1);
	put16(file+6, headerSize);
	memcpy(file+16, preset.name, 15);
	memcpy(file+32, preset.author, 15);
	put32(file+100, generation);
	put16(file+106, 1);
	put16(file+108, 1);
	file[110] = preset.internalSwitch;
	const int level = preset.presetVolume.parameter[0].value;
	if(level < 0 || level > 127) return 0;
	put16(file+114, level);
	put16(file+116, bitmap);

	auto *p = file + headerSize;
	for(unsigned slot = 0; slot < MAX_PRESET_MODULES; ++slot, p += recordSize)
	{
		const auto &module = preset.module[slot];
		if(module.type != types[slot] || !module.schema || module.parameterCount != module.schema->count) return 0;
		p[0] = slot + 1;
		for(unsigned i = 0; i < module.parameterCount; ++i)
		{
			const int value = module.parameter[i].value;
			if(!validField(module, i, value)) return 0;
			put16(p + 2 + i*2, uint16_t(value));
		}
	}
	auto *controllers = p;
	for(unsigned row = 0; row < rows; ++row)
	{
		const bool pedal = row >= switchCount;
		const auto *ends = pedal ? preset.expression[row-switchCount] : preset.switches[row].ends;
		const unsigned owner = pedal ? 6 : preset.switches[row].owner;
		if(!validControl(row, owner, ends[0], ends[1])) return 0;
		if(!ends[0] && !ends[1] && (pedal || !owner)) continue;
		auto t = target(row);
		p[0] = owner;
		p[1] = slotOf(t.type);
		p[2] = t.field;
		p[3] = row + 1;
		put16(p+4, ends[0]);
		put16(p+6, ends[1]);
		p += 8;
	}
	unsigned path = 0;
	while(path <= resourcePathLimit && preset.irPath[path]) ++path;
	if(path > resourcePathLimit || (path && !ir.size)) return 0;
	const unsigned infoSize = path ? path + 2 : 0;
	if(path)
	{
		put16(p, path);
		memcpy(p+2, preset.irPath, path);
	}
	const unsigned sizes[] = {moduleBytes, unsigned(p - controllers), infoSize, 0, ir.size, 0};
	if(ir.size) memcpy(p + align4(infoSize), ir.pcm, ir.size);
	unsigned offset = headerSize;
	for(unsigned i = 0; i < 6; ++i)
	{
		put32(file+48+i*4, sizes[i]);
		put32(file+72+i*4, crc(file+offset, sizes[i]));
		offset += align4(sizes[i]);
	}
	put32(file+8, offset);
	put32(file+96, crc(file, headerSize));
	return offset;
}

Status decode(const uint8_t *file, unsigned length, TPreset &preset, Resource &ir, uint32_t &generation)
{
	if(length < headerSize || length > capacity) return Status::Damaged;
	if(memcmp(file, "U2PS", 4)) return Status::Unsupported;
	if(u16(file+4) != 1 || u16(file+6) != headerSize) return Status::Unsupported;
	uint8_t header[headerSize];
	memcpy(header, file, headerSize);
	put32(header+96, 0);
	if(u32(file+96) != crc(header, headerSize) || u32(file+8) != length || !u32(file+100))
		return Status::Damaged;
	if(u32(file+12) || u16(file+104) || u16(file+106) != 1 || u16(file+108) != 1 ||
		u16(file+116) != bitmap || u32(file+60) || u32(file+68)) return Status::Unsupported;
	if(file[31] || file[47] || file[110] > 3 || u16(file+114) > 127) return Status::Damaged;
	if(file[111] || u16(file+112)) return Status::Unsupported;
	for(unsigned i = 118; i < headerSize; ++i) if(file[i]) return Status::Unsupported;
	unsigned offset = headerSize;
	const uint8_t *section[6];
	for(unsigned i = 0; i < 6; ++i)
	{
		const unsigned size = u32(file+48+i*4);
		if(size > length-offset || align4(size) > length-offset) return Status::Damaged;
		section[i] = file+offset;
		if(crc(section[i], size) != u32(file+72+i*4)) return Status::Damaged;
		for(unsigned j = size; j < align4(size); ++j) if(section[i][j]) return Status::Damaged;
		offset += align4(size);
	}
	const unsigned count = u32(file+52), info = u32(file+56), pcm = u32(file+64);
	if(offset != length || u32(file+48) != moduleBytes || count % 8 || count > rows*8 ||
		pcm > irCapacity || pcm % 3) return Status::Damaged;
	initializePreset(preset);
	memcpy(preset.name, file+16, 16);
	memcpy(preset.author, file+32, 16);
	preset.internalSwitch = file[110];
	preset.presetVolume.parameter[0].value = u16(file+114);
	for(unsigned slot = 0; slot < MAX_PRESET_MODULES; ++slot)
	{
		const auto *p = section[0]+recordSize*slot;
		auto &module = preset.module[slot];
		if(module.type != types[slot] || p[0] != slot+1 || p[1]) return Status::Unsupported;
		for(unsigned i = 0; i < MAX_MODULE_PARAMS; ++i)
		{
			int value = int16_t(u16(p+2+i*2));
			if(i >= module.parameterCount)
			{
				if(value) return Status::Unsupported;
				continue;
			}
			if(!validField(module, i, value)) return Status::Damaged;
			module.parameter[i].value = value;
		}
	}
	unsigned previous = 0;
	for(unsigned i = 0; i < count; i += 8)
	{
		const auto *p = section[1]+i;
		if(p[3] <= previous || p[3] > rows) return Status::Damaged;
		previous = p[3];
		const unsigned row = previous-1;
		auto t = target(row);
		if(p[1] != slotOf(t.type) || p[2] != t.field || !validControl(row, p[0], u16(p+4), u16(p+6)))
			return Status::Damaged;
		if(row < switchCount) preset.switches[row] = {p[0], {p[4], p[6]}};
		else
		{
			preset.expression[row-switchCount][0] = p[4];
			preset.expression[row-switchCount][1] = p[6];
		}
	}
	if(info)
	{
		if(!pcm || info < 3 || info > resourcePathLimit+2 || u16(section[2]) != info-2 ||
			memchr(section[2]+2, 0, info-2)) return Status::Damaged;
		memcpy(preset.irPath, section[2]+2, info-2);
	}
	ir = {section[4], pcm};
	generation = u32(file+100);
	return Status::Valid;
}
}
