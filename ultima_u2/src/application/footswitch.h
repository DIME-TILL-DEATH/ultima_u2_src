#ifndef FOOTSWITCH_H_
#define FOOTSWITCH_H_

#include "appdefs.h"

#include "preset.h"
struct Target { TModuleType type; unsigned field; };
extern const Target pedalTargets[expressionCount];
bool setAssignment(unsigned row, unsigned owner, unsigned first, unsigned second);
bool setExpression(unsigned row, unsigned first, unsigned second);
bool effectsTapIndicator();
bool effectSwitchAssigned();
bool reverbSelected();
void setInternalSwitch(uint8_t mode);

enum class SwitchAction : uint8_t { Parameter, Channel, Model, Position, Effect, EffectType, Tuner };

struct Assignment
{
	const char* name;
	SwitchAction action;
	TModuleType type;
	unsigned field;
	const char* const* options = nullptr;
	uint8_t count = 0;
};

extern const Assignment assignments[switchCount];
void applyExpression(bool enabled, unsigned position);
void releaseAssignment(const Assignment &item);
bool controll_run(uint8_t selector, uint8_t pressed);


#endif /* FOOTSWITCH_H_ */
