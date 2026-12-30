#include "processing/tone_stages.h"
#include "module.h"

static void setParam(TModuleDescriptor &module, uint8_t index, const char *name, int16_t min, int16_t max)
{
	module.parameter[index].value = 0;
	module.parameter[index].min = min;
	module.parameter[index].max = max;
	module.parameter[index].name = name;
}

static void addParam(TModuleDescriptor &module, const char *name, int16_t min = 0, int16_t max = 127)
{
	if(module.parameterCount >= MAX_MODULE_PARAMS)
	{
		return;
	}
	setParam(module, module.parameterCount++, name, min, max);
}

static void initModuleParameters(TModuleDescriptor &module)
{
	module.parameterCount = 0;
	for(uint8_t i = 0;i < MAX_MODULE_PARAMS; ++i)
	{
		module.parameter[i].value = 0;
		module.parameter[i].min = 0;
		module.parameter[i].max = 127;
		module.parameter[i].name = 0;
	}
}

TModuleDescriptor makeEmptyModule(TModuleType type, TModuleChannel channel, uint8_t moduleId, uint8_t instanceId)
{
	TModuleDescriptor module;
	memset(&module, 0, sizeof(module));
	module.type = type;
	module.channel = channel;
	module.moduleId = moduleId;
	module.instaceId = instanceId;
	module.parameterCount = 0;
	return module;
}

TModuleDescriptor makeNoiseGateModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(NG_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "Gate", 0, 1);
	addParam(module, "Threshold", 0, 127);
	addParam(module, "Attack", 0, 127);
	addParam(module, "Decay", 0, 127);
	return module;
}

TModuleDescriptor makeCompressorModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(CM_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "Compress.", 0, 1);
	addParam(module, "Threshold", 0, 127);
	addParam(module, "Ratio", 0, 127);
	addParam(module, "Volume", 0, 127);
	addParam(module, "Attack", 0, 127);
	addParam(module, "Decay", 0, 127);
	return module;
}

TModuleDescriptor makePreampModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(PR_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	static_assert(PreampStage::Count <= MAX_MODULE_PARAMS);
	addParam(module, "Preamp", 0, 3);
	addParam(module, "Position", 0, 1);
	addParam(module, "Volume");
	addParam(module, "Volume");
	for(unsigned bank = 0; bank < 3; ++bank)
	{
		addParam(module, "Model", 0, 2);
		addParam(module, "Gain");
		addParam(module, "Low", -64, 63);
		addParam(module, "Mid", -64, 63);
		addParam(module, "High", -64, 63);
	}
	return module;
}

TModuleDescriptor makeAmpModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(PA_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "PwAmp", 0, 1);
	addParam(module, "Master", 0, 127);
	addParam(module, "Presenc", 0, 127);
	addParam(module, "Level", 0, 127);
	addParam(module, "Type", 0, 14);
	addParam(module, "Presence", 0, 1);
	return module;
}

TModuleDescriptor makeFilterModule(uint8_t moduleId)
{
	auto module = makeEmptyModule(FT_MODULE, MONO_CHANNEL, moduleId, 0);
	initModuleParameters(module);
	addParam(module, "LPF", 0, 3);
	addParam(module, "Frequency", 0, 195);
	addParam(module, "HPF", 0, 3);
	addParam(module, "Frequency", 0, 255);
	return module;
}

TModuleDescriptor makeMasterLevelModule()
{
	auto module = makeEmptyModule(MASTER_LEVEL_MODULE, STEREO_CHANNEL, -4, 0);
	initModuleParameters(module);
	addParam(module, "Master vol", 0, 127);
	module.parameter[0].value = 127;
	return module;
}

TModuleDescriptor makePresetLevelModule(uint8_t moduleId)
{
	auto module = makeEmptyModule(PRESET_LEVEL_MODULE, STEREO_CHANNEL, moduleId, 0);
	initModuleParameters(module);
	addParam(module, "Preset Level", 0, 127);
	return module;
}

TModuleDescriptor makeCabModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(IR_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "IR", 0, 1);
	addParam(module, "IR/Dry", 0, 126);
	addParam(module, "IR volume", 0, 127);
	return module;
}

TModuleDescriptor makeEqModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(EQ_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	static_assert(EqStage::Count <= MAX_MODULE_PARAMS);
	addParam(module, "Equalizer", 0, 1);
	addParam(module, "Position", 0, 1);
	for(unsigned i = 0; i < 5; ++i) addParam(module, "Gain", 0, 30);
	for(unsigned i = 0; i < 5; ++i) addParam(module, "Frequency", -100, 100);
	for(unsigned i = 0; i < 5; ++i) addParam(module, "Bandwidth(Q)", -100, 99);
	return module;
}

TModuleDescriptor makePhaserModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(PH_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "Phaser", 0, 2);
	addParam(module, "Mix", 0, 127);
	addParam(module, "Rate", 0, 127);
	addParam(module, "Width", 0, 127);
	addParam(module, "Center", 0, 127);
	addParam(module, "FDBK", 0, 127);
	addParam(module, "Stage", 0, 2);
	addParam(module, "HPF", 0, 127);
	return module;
}

TModuleDescriptor makeFlangerModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(FL_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "Flanger", 0, 2);
	addParam(module, "Mix", 0, 127);
	addParam(module, "LFO", 0, 2);
	addParam(module, "Rate", 0, 127);
	addParam(module, "Width", 0, 127);
	addParam(module, "Delay", 0, 127);
	addParam(module, "FDBK", 0, 127);
	addParam(module, "HPF", 0, 127);
	return module;
}

TModuleDescriptor makeReverbModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(RV_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "Volume", 0, 127);
	addParam(module, "Type", 0, 6);
	addParam(module, "Time", 0, 127);
	addParam(module, "Size", 0, 127);
	addParam(module, "Damp", 0, 127);
	addParam(module, "LPF", 0, 127);
	addParam(module, "HPF", 0, 127);
	addParam(module, "Detune", 0, 127);
	addParam(module, "Diffus", 0, 127);
	addParam(module, "PreDL", 0, 127);
	addParam(module, "PreFDB", 0, 127);
	addParam(module, "NoPrDL", 0, 127);
	addParam(module, "Tail", 0, 1);
	return module;
}

TModuleDescriptor makeDelayModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(DL_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "Volume", 0, 127);
	addParam(module, "Time", 10, 2730);
	addParam(module, "FDBK", 0, 127);
	addParam(module, "LPF", 0, 127);
	addParam(module, "HPF", 0, 127);
	addParam(module, "DL Pan", 0, 126);
	addParam(module, "DL2 Vol", 0, 127);
	addParam(module, "DL2 Pan", 0, 126);
	addParam(module, "DL>>DL2", 0, 127);
	addParam(module, "DL Mdl", 0, 127);
	addParam(module, "M Rate", 0, 127);
	addParam(module, "Direct", 0, 1);
	addParam(module, "TAP", 0, 5);
	addParam(module, "Tail", 0, 1);
	addParam(module, "Ext.F.SW TAP", 0, 4);
	addParam(module, "ER Vol.", 0, 127);
	addParam(module, "ER Size", 0, 127);
	return module;
}

TModuleDescriptor makeEffectsModule(uint8_t moduleId)
{
	TModuleDescriptor module = makeEmptyModule(FX_MODULE, MONO_CHANNEL, moduleId, 0);
	initModuleParameters(module);
	addParam(module, "FX Type", 0, 3);
	return module;
}

TPreampModule preampChangeType(unsigned mode)
{
	using P = PreampStage;
	switch(mode)
	{
		case 2: return {P::Crunch, P::DriveVolume};
		case 3: return {P::Lead, P::DriveVolume};
		default: return {P::Clean, P::CleanVolume};
	}
}

TModuleDescriptor makeMetronomeModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(METRONOME_MODULE, channel, moduleId, instanceId);
	initModuleParameters(module);
	addParam(module, "Metronome", 0, 1);
	addParam(module, "Tempo", 20, 240);
	addParam(module, "Volume", 0, 127);
	module.parameter[1].value = 120;
	module.parameter[2].value = 64;
	return module;
}
