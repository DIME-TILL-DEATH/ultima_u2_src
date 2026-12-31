#ifndef _PROCESSING_PARAM_DESCRIPTOR_H_
#define _PROCESSING_PARAM_DESCRIPTOR_H_

#include "appdefs.h"

struct TParamSpec
{
	const char *name;
	int16_t min, max;
};

// One editable value. Names and bounds belong to the immutable schema.
struct TParamDescriptor { int16_t value; };

#endif /* _PROCESSING_PARAM_DSCRIPTOR_H_ */
