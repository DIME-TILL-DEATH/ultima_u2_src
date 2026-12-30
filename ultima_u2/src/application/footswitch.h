#ifndef FOOTSWITCH_H_
#define FOOTSWITCH_H_

#include "appdefs.h"

#include "module.h"

struct Assignment
{
	const char* name;
	uint8_t value, owner;
	TModuleType type;
	unsigned field;
	const char* const* options = nullptr;
	uint8_t count = 0;
};

extern const Assignment assignments[37];
void applyExpression(bool enabled, unsigned position);
void releaseAssignment(const Assignment &item);
bool controll_run(uint8_t selector, uint8_t pressed);


#endif /* FOOTSWITCH_H_ */
