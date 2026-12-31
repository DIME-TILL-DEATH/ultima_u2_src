#ifndef _MODULE_H_
#define _MODULE_H_

#include "processing/param_descriptor.h"
//#include "processing/abstractstage.h"

enum TModuleType
{
	UNKNOWN_MODULE = 0,
	NG_MODULE,
	CM_MODULE,
	PH_MODULE,
	FL_MODULE,
	PR_MODULE,
	PA_MODULE,
	IR_MODULE,
	EQ_MODULE,
	FT_MODULE,
	RV_MODULE,
	DL_MODULE,
	FX_MODULE,
	WH_MODULE,
	TR_MODULE,
	CH_MODULE,

	PRESET_LEVEL_MODULE,

	// GLOBAL
	METRONOME_MODULE,
	MASTER_LEVEL_MODULE
};

enum TModuleChannel
{
	UNKNOWN_CHANNEL = 0, MONO_CHANNEL, STEREO_CHANNEL
};

typedef void (*updateModuleParametersHandler)(void);

constexpr unsigned MAX_MODULE_PARAMS = 23;
struct TModuleSchema
{
	TParamSpec fields[MAX_MODULE_PARAMS];
	uint8_t count;
};
typedef struct
{
	TModuleType type;
	TModuleChannel channel;
	const TModuleSchema *schema;
	const TParamSpec &spec(unsigned index) const { return schema->fields[index]; }
	TParamDescriptor parameter[MAX_MODULE_PARAMS];
	uint8_t parameterCount;
	int8_t moduleId;	// negative values for global modules
	uint8_t instaceId;	// number of module type instance in the preset
} TModuleDescriptor;

TModuleDescriptor makeEmptyModule(TModuleType type, TModuleChannel channel, uint8_t moduleId, uint8_t instanceId);

TModuleDescriptor makeNoiseGateModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
//TModuleDescriptor makeGlobalNoiseGateModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeCompressorModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makePreampModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeAmpModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeFilterModule(uint8_t moduleId);
TModuleDescriptor makeMasterLevelModule();
TModuleDescriptor makePresetLevelModule(uint8_t moduleId);
TModuleDescriptor makeCabModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeEqModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makePhaserModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeFlangerModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeReverbModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeEffectsModule(uint8_t moduleId);
TModuleDescriptor makeDelayModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);
TModuleDescriptor makeMetronomeModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel = MONO_CHANNEL);

// Descriptor indices only. The three banks live in the preset.
struct TPreampModule
{
	unsigned bank;
	unsigned volume;
};

TPreampModule preampChangeType(unsigned mode);

#endif /* _MODULE_H_ */
