#include "processing/tone_stages.h"
#include "module.h"

static constexpr void addParam(TModuleSchema &schema, const char *name, int16_t low = 0, int16_t high = 127)
{
	schema.fields[schema.count++] = {name, low, high};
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
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Gate", 0, 1);
		addParam(fields, "Threshold", 0, 127);
		addParam(fields, "Attack", 0, 127);
		addParam(fields, "Decay", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeCompressorModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(CM_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Compress.", 0, 1);
		addParam(fields, "Threshold", 0, 127);
		addParam(fields, "Ratio", 0, 127);
		addParam(fields, "Volume", 0, 127);
		addParam(fields, "Attack", 0, 127);
		addParam(fields, "Decay", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makePreampModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(PR_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		static_assert(PreampStage::Count <= MAX_MODULE_PARAMS);
		addParam(fields, "Preamp", 0, 3);
		addParam(fields, "Position", 0, 1);
		addParam(fields, "Volume");
		addParam(fields, "Volume");
		for(unsigned bank = 0; bank < 3; ++bank)
		{
			addParam(fields, "Model", 0, 2);
			addParam(fields, "Gain");
			addParam(fields, "Low", -64, 63);
			addParam(fields, "Mid", -64, 63);
			addParam(fields, "High", -64, 63);
		}
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeAmpModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(PA_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "PwAmp", 0, 1);
		addParam(fields, "Master", 0, 127);
		addParam(fields, "Presenc", 0, 127);
		addParam(fields, "Level", 0, 127);
		addParam(fields, "Type", 0, 14);
		addParam(fields, "Presence", 0, 1);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeFilterModule(uint8_t moduleId)
{
	auto module = makeEmptyModule(FT_MODULE, MONO_CHANNEL, moduleId, 0);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "LPF", 0, 3);
		addParam(fields, "Frequency", 0, 195);
		addParam(fields, "HPF", 0, 3);
		addParam(fields, "Frequency", 0, 255);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeMasterLevelModule()
{
	auto module = makeEmptyModule(MASTER_LEVEL_MODULE, STEREO_CHANNEL, -4, 0);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Master vol", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	module.parameter[0].value = 127;
	return module;
}

TModuleDescriptor makePresetLevelModule(uint8_t moduleId)
{
	auto module = makeEmptyModule(PRESET_LEVEL_MODULE, STEREO_CHANNEL, moduleId, 0);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Preset Level", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeCabModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(IR_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "IR", 0, 1);
		addParam(fields, "IR/Dry", 0, 126);
		addParam(fields, "IR volume", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeEqModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(EQ_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		static_assert(EqStage::Count <= MAX_MODULE_PARAMS);
		addParam(fields, "Equalizer", 0, 1);
		addParam(fields, "Position", 0, 1);
		for(unsigned i = 0; i < 5; ++i) addParam(fields, "Gain", 0, 30);
		for(unsigned i = 0; i < 5; ++i) addParam(fields, "Frequency", -100, 100);
		for(unsigned i = 0; i < 5; ++i) addParam(fields, "Bandwidth(Q)", -100, 99);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makePhaserModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(PH_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Phaser", 0, 2);
		addParam(fields, "Mix", 0, 127);
		addParam(fields, "Rate", 0, 127);
		addParam(fields, "Width", 0, 127);
		addParam(fields, "Center", 0, 127);
		addParam(fields, "FDBK", 0, 127);
		addParam(fields, "Stage", 0, 2);
		addParam(fields, "HPF", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeFlangerModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(FL_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Flanger", 0, 2);
		addParam(fields, "Mix", 0, 127);
		addParam(fields, "LFO", 0, 2);
		addParam(fields, "Rate", 0, 127);
		addParam(fields, "Width", 0, 127);
		addParam(fields, "Delay", 0, 127);
		addParam(fields, "FDBK", 0, 127);
		addParam(fields, "HPF", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeReverbModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(RV_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Volume", 0, 127);
		addParam(fields, "Type", 0, 6);
		addParam(fields, "Time", 0, 127);
		addParam(fields, "Size", 0, 127);
		addParam(fields, "Damp", 0, 127);
		addParam(fields, "LPF", 0, 127);
		addParam(fields, "HPF", 0, 127);
		addParam(fields, "Detune", 0, 127);
		addParam(fields, "Diffus", 0, 127);
		addParam(fields, "PreDL", 0, 127);
		addParam(fields, "PreFDB", 0, 127);
		addParam(fields, "NoPrDL", 0, 127);
		addParam(fields, "Tail", 0, 1);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeDelayModule(uint8_t moduleId, uint8_t instanceId, TModuleChannel channel)
{
	TModuleDescriptor module = makeEmptyModule(DL_MODULE, channel, moduleId, instanceId);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Volume", 0, 127);
		addParam(fields, "Time", 10, 2730);
		addParam(fields, "FDBK", 0, 127);
		addParam(fields, "LPF", 0, 127);
		addParam(fields, "HPF", 0, 127);
		addParam(fields, "DL Pan", 0, 126);
		addParam(fields, "DL2 Vol", 0, 127);
		addParam(fields, "DL2 Pan", 0, 126);
		addParam(fields, "DL>>DL2", 0, 127);
		addParam(fields, "DL Mdl", 0, 127);
		addParam(fields, "M Rate", 0, 127);
		addParam(fields, "Direct", 0, 1);
		addParam(fields, "TAP", 0, 5);
		addParam(fields, "Tail", 0, 1);
		addParam(fields, "Ext.F.SW TAP", 0, 4);
		addParam(fields, "ER Vol.", 0, 127);
		addParam(fields, "ER Size", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	return module;
}

TModuleDescriptor makeEffectsModule(uint8_t moduleId)
{
	TModuleDescriptor module = makeEmptyModule(FX_MODULE, MONO_CHANNEL, moduleId, 0);
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "FX Type", 0, 3);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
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
	static constexpr auto schema = [] {
		TModuleSchema fields{};
		addParam(fields, "Metronome", 0, 1);
		addParam(fields, "Tempo", 20, 240);
		addParam(fields, "Volume", 0, 127);
		return fields;
	}();
	module.schema = &schema;
	module.parameterCount = schema.count;
	module.parameter[1].value = 120;
	module.parameter[2].value = 64;
	return module;
}
