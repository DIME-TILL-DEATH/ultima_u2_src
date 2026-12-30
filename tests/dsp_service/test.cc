#include "dsp_service_task.cc"
#include "processing/amp_imp.cc"
// Inspect the active bank and delay line without adding firmware accessors.
#define private public
#include "processing/flangerstage.cc"
#include "processing/powerampstage.cc"
#include "processing/metronome.cc"
#include "processing/gatestage.cc"
#undef private

#include "processing/abstractstage.cc"
#include "processing/compressorstage.cc"
#include "processing/phaserstage.cc"
#include "module.cc"
#include "cabsim_config.cc"

PowerAmpStage amp_stage;
GateStage gate_pres;
CompressorStage compr;
PhaserStage phaser_stage;
FlangerStage flanger_stage;
TModuleRuntime moduleRuntime[MAX_PRESET_MODULES], globalGateRuntime, metronomeRuntime;

// Model the higher-priority audio task waking up midway through preparation.
struct PreemptedStage : AbstractStage
{
	dsp_service_task_t *service{};
	unsigned applied = 0;
	void prepareParams(const TModuleDescriptor&, uint32_t) override
	{
		service->applyReady();
		assert(applied == 0);
	}
	void applyParams(uint32_t mask) override { applied = mask; }
};

int main()
{
	dsp_service_task_t service("DspServiceTask", 512, 1);
	auto drain = [&] {
		try { static_cast<task_t&>(service).code(); }
		catch(Idle&) {}
	};
	PreemptedStage probe;
	probe.service = &service;
	TModuleDescriptor probeParams{};
	auto &slot = moduleRuntime[2];
	slot = {&probeParams, &probe};
	service.request(slot, 1);
	drain();
	service.request(slot, 2);
	drain();
	service.applyReady();
	assert(probe.applied == 3 && slot.appliedRevision == 2);
	slot = {};

	FlangerStage flanger;
	PowerAmpStage amp;
	const auto initialResets = firResets;
	TModuleDescriptor fl{}, pa{};
	auto &f = moduleRuntime[0], &a = moduleRuntime[1];
	f = {&fl, &flanger};
	a = {&pa, &amp};
	fl.parameter[FlangerStage::ENABLED].value = 1;
	pa.parameter[PowerAmpStage::TYPE].value = 1;
	service.preparePreset();
	drain();
	assert(f.preparedRevision == 1 && f.appliedRevision == 0);
	service.applyReady();
	assert(f.appliedRevision == 1 && firResets == initialResets + 1);
	float samples[16] = {1};
	flanger.process(samples, nullptr);
	auto pos = flanger.m_pos;
	assert(pos && flanger.s_buffer[2047] == 1);
	for(int i = 0; i <= 127; ++i)
	{
		fl.parameter[FlangerStage::MIX].value = i;
		service.request(f, 1u << FlangerStage::MIX);
	}
	drain();
	assert(flanger.m_mix == 0 && f.preparedRevision == 129);
	service.applyReady();
	assert(flanger.m_mix == 1 && flanger.m_pos == pos && flanger.s_buffer[2047] == 1);
	auto bank = amp.m_ampInst.coefficients;
	pa.parameter[PowerAmpStage::LEVEL].value = 127;
	service.request(a, 1u << PowerAmpStage::LEVEL);
	drain();
	service.applyReady();
	assert(firResets == initialResets + 1 && amp.m_ampInst.coefficients == bank);
	pa.parameter[PowerAmpStage::TYPE].value = 2;
	service.request(a, 1u << PowerAmpStage::TYPE);
	drain();
	service.request(a, 1u << PowerAmpStage::MASTER);
	drain();
	assert(amp.m_ampInst.coefficients == bank && bank[127] == PP_6L6[0]);
	service.applyReady();
	assert(firResets == initialResets + 2 && amp.m_ampInst.coefficients != bank);
	assert(amp.m_ampInst.coefficients[126] == PP_EL34[1]);
	GateStage global;
	auto gate = makeNoiseGateModule(-3, 0);
	gate.parameter[GateStage::THRESHOLD].value = 127;
	globalGateRuntime = {&gate, &global};
	service.request(globalGateRuntime, AbstractStage::fullRefresh);
	service.request(f, AbstractStage::fullRefresh);
	drain();
	service.invalidatePreset();
	service.applyReady();
	assert(globalGateRuntime.appliedRevision == 1 && f.appliedRevision == 129);
	service.preparePreset();
	drain();
	service.applyReady();
	assert(f.appliedRevision == f.requestedRevision && flanger.m_pos == 0);

	TPreset preset{};
	TCabsimConfig config{};
	config.d_tim_hi = 2730 >> 8;
	config.d_tim_lo = 2730 & 255;
	config.d_tap_t = 5;
	config.d_tail = 1;
	config.r_lp = 17;
	config.r_hp = 43;
	config.rev_fed = 50;
	config.rev_nofed = 61;
	config.er_on = 1;
	config.ir_mix = 126;
	config.cab_vol = 85;
	loadCabsimConfig(preset, config);
	auto *delay = preset.module[9].parameter, *reverb = preset.module[8].parameter;
	assert(preset.module[9].parameterCount == 15 && delay[14].value == 2730);
	assert(delay[12].value == 5 && delay[13].value == 1 && delay[0].value == 1);
	assert(!reverb[0].value && reverb[6].value == 17 && reverb[7].value == 43);
	assert(!strcmp(reverb[6].name, "lpf") && !strcmp(reverb[7].name, "hpf"));
	assert(reverb[12].value == 50 && reverb[13].value == 61);
	assert(preset.module[6].parameter[1].value == 126 && preset.module[6].parameter[2].value == 85);
	service.preparePreset();
	drain();
	service.applyReady();
	assert(global.t_level > gate_pres.t_level);
	const float globalLevel = global.t_level;
	preset.module[0].parameter[GateStage::THRESHOLD].value = 64;
	service.request(moduleRuntime[0], 1u << GateStage::THRESHOLD);
	drain();
	service.applyReady();
	assert(global.t_level == globalLevel && global.t_level > gate_pres.t_level);
	auto &cm = preset.module[1];
	const auto threshold = cm.parameter[CompressorStage::THRESHOLD].value;
	service.requestTunerCompressor(false);
	drain();
	service.applyReady();
	assert(cm.parameter[CompressorStage::THRESHOLD].value == threshold);
	assert(!cm.parameter[CompressorStage::ENABLED].value);
	service.requestTunerCompressor(true);
	drain();
	service.applyReady();
	assert(!cm.parameter[CompressorStage::ENABLED].value);
	service.invalidatePreset();
	config.d_tim_hi = 3;
	config.d_tim_lo = 116;
	config.d_tap_t = 4;
	config.fx_type = 1;
	loadCabsimConfig(preset, config);
	assert(!delay[0].value && reverb[0].value);
	assert(delay[14].value == 884 && delay[12].value == 4 && delay[13].value == 1);
	service.preparePreset();
	drain();
	service.applyReady();

	metronomeRuntime = {&metronomeModuleDescriptor, &metronome};
	auto *params = metronomeModuleDescriptor.parameter;
	assert(params[1].value == 120 && params[2].value == 64);
	params[0].value = 1;
	params[1].value = 20;
	service.request(metronomeRuntime, AbstractStage::fullRefresh);
	drain();
	service.applyReady();
	float right[16]{};
	for(int i = 0; i < 5000; ++i) metronome.process(samples, right);
	assert(metronome.temp_counter == 80000 && metronome.metronom_int == 144000);
	params[1].value = 240;
	service.request(metronomeRuntime, 2);
	drain();
	service.applyReady();
	metronome.process(samples, right);
	assert(metronome.temp_counter == 15 && metronome.metronom_int == 12000);
}
