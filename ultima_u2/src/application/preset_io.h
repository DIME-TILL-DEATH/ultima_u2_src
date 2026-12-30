#pragma once

#include "appdefs.h"

struct TModuleRuntime;
extern TModuleRuntime globalGateRuntime;

#include "module.h"

enum class ParamSource : uint8_t { Menu, Footswitch, External };
enum class ParamStatus : uint8_t { Accepted, Unchanged, Invalid, Stale, OutOfRange };
struct ParamAddress
{
	TModuleRuntime *runtime;
	TModuleType type;
	uint32_t generation;
	unsigned field;
};
struct ParamResult
{
	ParamAddress address;
	ParamSource source;
	ParamStatus status;
	int value;
	uint32_t revision;
};

TModuleRuntime *presetRuntime(TModuleType type, uint8_t instance = 0);
ParamAddress parameterAddress(TModuleRuntime &runtime, unsigned field);
ParamResult setParameter(ParamAddress address, int value, ParamSource source = ParamSource::Menu);
bool parameterApplied(const ParamResult &result);
void syncGlobalGate();
void applyCalibration();

namespace PresetIO
{
void check();
void load();
void select(uint8_t number);
void save(uint8_t destination);
void erase();
bool preview(uint8_t number);
bool previewImpulse(char* path);
void restoreImpulse();
void selectPreview(bool selected);
bool hasPreview();
const char* impulsePath();
}
