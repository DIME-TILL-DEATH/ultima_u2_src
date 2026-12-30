#pragma once

#include "appdefs.h"

struct TModuleRuntime;
extern TModuleRuntime globalGateRuntime;

void publishModule(TModuleRuntime& module, uint8_t parameter);
void syncSwitches();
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
