#pragma once

#include "appdefs.h"

struct TModuleRuntime;

#include "module.h"

enum class ParamSource : uint8_t { Menu, Footswitch, Tap, External, SwitchModulation, Expression };
enum class ParamStatus : uint8_t { Accepted, Unchanged, Invalid, Stale, OutOfRange, Unavailable };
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
void setTapTicks(unsigned ticks);
bool modulateParameter(TModuleType type, unsigned field, int value, ParamSource source = ParamSource::SwitchModulation);
void releaseParameter(TModuleType type, unsigned field, ParamSource source = ParamSource::SwitchModulation);
bool parameterAvailable(const TModuleDescriptor &module, unsigned field);
ParamResult setParameter(ParamAddress address, int value, ParamSource source = ParamSource::Menu);
bool parameterApplied(const ParamResult &result);

namespace PresetIO
{
const char *loadWarning();
void load();
void select(uint8_t number);
bool save(uint8_t destination);
bool erase();
struct Summary { char name[16], author[16]; uint16_t icons; };
const Summary &previewInfo();
uint16_t activeIcons();
bool preview(uint8_t number);
bool previewImpulse(char* path);
void restoreImpulse();
void restoreProcessing();
void selectPreview(bool selected);
const char* impulsePath();
}
