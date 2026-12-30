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
#include "processing/tone_stages.cc"
#include "processing/output_stages.cc"
#include "processing/volumestage.cc"
#include "processing/effects.cc"
#include "parameters.cc"
#include "footswitch.cc"
TPreset currentPreset;

PowerAmpStage amp_stage;
GateStage gate_pres;
CompressorStage compr;
PhaserStage phaser_stage;
FlangerStage flanger_stage;
TModuleRuntime moduleRuntime[PRESET_RUNTIME_COUNT], globalGateRuntime, metronomeRuntime;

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
	assert(preset.module[9].parameterCount == 17 && delay[1].value == 2730);
	assert(delay[12].value == 5 && delay[13].value == 1 && preset.module[11].parameter[0].value == EffectsStage::Delay);
	assert(reverb[5].value == 17 && reverb[6].value == 43);
	assert(!strcmp(reverb[5].name, "LPF") && !strcmp(reverb[6].name, "HPF"));
	assert(reverb[10].value == 50 && reverb[11].value == 61);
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
	assert(preset.module[11].parameter[0].value == EffectsStage::Reverb);
	assert(delay[1].value == 884 && delay[12].value == 4 && delay[13].value == 1);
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

	dsp_service_task = &service;
	config.preamp_vol = 0;
	config.preamp_on = 2;
	config.preamp_lo = uint8_t(-64);
	config.od_low = 23;
	config.ld_low = uint8_t(-31);
	config.pr_over_ld = 2;
	config.prh_gain = 97;
	config.eq_position = 1;
	config.q5 = uint8_t(-100);
	config.fr5 = 100;
	config.eq5 = 30;
	memcpy(prog_data, &config, sizeof(config));
	bindPreset(config);
	drain();
	service.applyReady();
	using P = PreampStage;
	auto &pre = *presetRuntime(PR_MODULE);
	auto &eq = *presetRuntime(EQ_MODULE);
	auto *p = pre.descriptor->parameter;
	assert(p[P::Clean + P::Low].value == -64 && p[P::Crunch + P::Low].value == 23);
	assert(p[P::Lead + P::Low].value == -31 && preampStage.mode == 2 && !gpioc.clean);
	assert(eqStage.post && eq.descriptor->parameter[EqStage::Q+4].value == -100);
	assert(EqStage::hz(4, eq.descriptor->parameter[EqStage::Frequency+4].value) == 11000);
	auto mode = parameterAddress(pre, P::Mode);
	auto result = setParameter(mode, 3, ParamSource::Footswitch);
	assert(result.status == ParamStatus::Accepted && gpioc.lead && !parameterApplied(result));
	assert(setParameter(mode, 3).status == ParamStatus::Unchanged);
	assert(setParameter(mode, 256).status == ParamStatus::OutOfRange);
	assert(pre.requestedRevision == result.revision && !m_vol_fl);
	drain();
	assert(preampStage.mode == 2 && !parameterApplied(result));
	service.applyReady();
	assert(preampStage.mode == 3 && preampStage.model == 2 && parameterApplied(result));
	assert(fabsf(pr_ga - (97 * 97 * 0.001178002f + 1.f)) < 0.00001f);
	auto band = parameterAddress(eq, EqStage::Q + 4);
	assert(setParameter(band, -101).status == ParamStatus::OutOfRange);
	assert(setParameter(band, 99).status == ParamStatus::Accepted);
	auto edit = setParameter(band, -42, ParamSource::External);
	assert(int8_t(prog_data[offsetof(TCabsimConfig,q5)]) == -42);
	auto bad = band;
	bad.type = PR_MODULE;
	assert(setParameter(bad, 0).status == ParamStatus::Invalid);
	assert(setParameter(parameterAddress(eq, 32), 0).status == ParamStatus::Invalid);
	auto globalAddress = parameterAddress(globalGateRuntime, GateStage::THRESHOLD);
	auto sys = setParameter(globalAddress, 37);
	assert(system_file.gat_thresh == 37);
	assert(modulateParameter(PR_MODULE, P::DriveVolume, 90));
	drain();
	service.applyReady();
	assert(od_volume == P::volume(90) && !p[P::DriveVolume].value);
	drain();
	service.applyReady();
	assert(parameterApplied(edit) && parameterApplied(sys));
	for(float value : coeff_eq) assert(std::isfinite(value));
	for(float value : coeff_preamp) assert(std::isfinite(value));
	memcpy(&config, prog_data, sizeof(config));
	bindPreset(config);
	assert(setParameter(band, 3).status == ParamStatus::Stale && !parameterApplied(edit));
	assert(parameterApplied(sys));
	drain();
	service.applyReady();
	assert(preampStage.mode == 3 && eq.descriptor->parameter[EqStage::Q+4].value == -42);

	// Every bank keeps its own tone and gain. Crunch and Lead share one file volume.
	for(unsigned modeId = 1; modeId <= 3; ++modeId)
	{
		auto channel = preampChangeType(modeId);
		setParameter(parameterAddress(pre, P::Mode), modeId);
		setParameter(parameterAddress(pre, channel.bank + P::Low), -10 * int(modeId));
		setParameter(parameterAddress(pre, channel.bank + P::Gain), 13 * modeId);
		setParameter(parameterAddress(pre, channel.volume), 17 * modeId);
		drain();
		service.applyReady();
		assert(preampStage.mode == modeId);
	}
	for(unsigned i = 0; i < 5; ++i)
	{
		setParameter(parameterAddress(eq, EqStage::Gain + i), i * 7);
		setParameter(parameterAddress(eq, EqStage::Frequency + i), int(i) * 50 - 100);
		setParameter(parameterAddress(eq, EqStage::Q + i), 99 - int(i) * 49);
	}
	auto phaserOn = parameterAddress(*presetRuntime(PH_MODULE), 0);
	assert(setParameter(phaserOn, 3).status == ParamStatus::OutOfRange);
	assert(setParameter(phaserOn, 2, ParamSource::Footswitch).value == 2);
	assert(prog_data[offsetof(TCabsimConfig,phaz_on)] == 2);
	assert(modulateParameter(PR_MODULE, P::DriveVolume, 120));
	TCabsimConfig fromFile{};
	static_assert(sizeof(config) == 236);
	memcpy(&fromFile, prog_data, 226);
	bindPreset(fromFile);
	drain();
	service.applyReady();
	assert(od_volume == P::volume(51) && pream_vol == P::volume(17));
	for(unsigned modeId = 1; modeId <= 3; ++modeId)
	{
		auto channel = preampChangeType(modeId);
		assert(p[channel.bank + P::Low].value == -10 * int(modeId));
		assert(p[channel.bank + P::Gain].value == 13 * int(modeId));
	}
	for(unsigned i = 0; i < 5; ++i)
	{
		auto *fields = eq.descriptor->parameter;
		assert(fields[EqStage::Gain+i].value == i * 7);
		assert(fields[EqStage::Frequency+i].value == int(i) * 50 - 100);
		assert(fields[EqStage::Q+i].value == 99 - int(i) * 49);
	}

	// Exercise all live fields through the same file projection as a 226-byte payload.
	static_assert(d_tim_hi == offsetof(TCabsimConfig, d_tim_hi));
	static_assert(d_tim_lo == offsetof(TCabsimConfig, d_tim_lo));
	static_assert(fx_type == offsetof(TCabsimConfig, fx_type));
	static_assert(er_on == offsetof(TCabsimConfig, er_on));
	static_assert(del_ex_tap == offsetof(TCabsimConfig, del_ex_tap));
	assert(currentPreset.moduleCount == MAX_PRESET_MODULES);
	for(auto &r : moduleRuntime)
	{
		assert(r.stage && r.descriptor && presetRuntime(r.descriptor->type) == &r);
		for(unsigned i = 0; i < r.descriptor->parameterCount; ++i)
		{
			const int offset = presetOffset(r.descriptor->type, i);
			assert(offset >= 0 && offset < 226);
			const auto &field = r.descriptor->parameter[i];
			assert(field.value >= field.min && field.value <= field.max);
		}
	}
	assert(phaser_stage.position == 2);
	auto &dl = *presetRuntime(DL_MODULE);
	auto &fx = *presetRuntime(FX_MODULE);
	auto fxMode = parameterAddress(fx, 0);
	auto time = parameterAddress(dl, DelayStage::Time);
	assert(setParameter(time, 9).status == ParamStatus::OutOfRange);
	assert(setParameter(time, 2731).status == ParamStatus::OutOfRange);
	setParameter(fxMode, EffectsStage::OffReverb);
	assert(!prog_data[er_on] && prog_data[fx_type]);
	drain();
	assert(!EffectsStage::ready());
	service.applyReady();
	assert(EffectsStage::ready() && !effectsStage.enabled() && effectsStage.reverb());
	memrev[123] = 1;
	setParameter(fxMode, EffectsStage::Delay);
	setParameter(parameterAddress(dl, DelayStage::Source), 4);
	assert(tap_ext_fl && prog_data[del_ex_tap] == 4);
	setParameter(parameterAddress(dl, DelayStage::Source), 0);
	assert(!tap_ext_fl);
	const unsigned expected[] = {500,333,250,166,125,1000};
	for(unsigned i = 0; i < 6; ++i)
	{
		setParameter(parameterAddress(dl, DelayStage::Division), i);
		setTapTicks(1500);
		assert(unsigned(dl.descriptor->parameter[DelayStage::Time].value) == expected[i]);
		assert(unsigned((prog_data[d_tim_hi] << 8) | prog_data[d_tim_lo]) == expected[i]);
		drain();
		service.applyReady();
		assert(delayMs == expected[i]);
	}
	assert(!memrev[123] && effectsStage.enabled() && !effectsStage.reverb());
	setTapTicks(8190);
	assert(dl.descriptor->parameter[DelayStage::Time].value == 2730);
	setTapTicks(1);
	assert(dl.descriptor->parameter[DelayStage::Time].value == 10);
	auto &level = *presetRuntime(PRESET_LEVEL_MODULE);
	setParameter(parameterAddress(level, VolumeStage::LEVEL), 64);
	auto &cab = *presetRuntime(IR_MODULE);
	setParameter(parameterAddress(cab, CabStage::ENABLED), 1);
	setParameter(parameterAddress(cab, CabStage::MIX), 126);
	drain();
	service.applyReady();
	assert(presetLevel.blockGain(false) == VolumeStage::scale(64));
	assert(presetLevel.blockGain(true) == 0);
	auto masterLevel = parameterAddress(masterRuntime, VolumeStage::LEVEL);
	assert(!masterLevel.generation && masterRuntime.descriptor->parameter[0].value == 127);
	auto masterChange = setParameter(masterLevel, 97);
	drain();
	service.applyReady();
	assert(parameterApplied(masterChange) && masterOutput.blockGain(false) == VolumeStage::scale(97));
	assert(prog_data[pres_lev] == 64 && presetLevel.blockGain(false) == VolumeStage::scale(64));
	float cabSamples[AbstractStage::audioBlockSize] = {0.5f};
	cabinet.process(cabSamples, nullptr);
	assert(cabSamples[0] == 0.5f);
	assert(FilterStage::frequency(false, 195) == 1000.f);
	assert(FilterStage::frequency(true, 0) == 20.f);
	assert(FilterStage::frequency(true, 255) == 1000.f);

	// Temporary sources share the setter and cannot overwrite one another on release.
	for(unsigned i = 0; i < 6; ++i)
	{
		prog_data[ex_pr_lo + 2*i] = 127;
		prog_data[ex_pr_hi + 2*i] = 1;
	}
	applyExpression(true, 0);
	drain();
	service.applyReady();
	assert(presetLevel.blockGain(false) == 1 && prog_data[pres_lev] == 64);
	auto &power = *presetRuntime(PA_MODULE);
	assert(power.expressionMask == 14 && pre.expressionMask == 12);
	applyExpression(true, 127);
	assert(power.modulation[PowerAmpStage::MASTER] == 1);
	auto master = parameterAddress(power, PowerAmpStage::MASTER);
	auto fs = setParameter(master, 88, ParamSource::SwitchModulation);
	applyExpression(false, 127);
	drain();
	service.applyReady();
	assert(parameterApplied(fs) && !pre.modulationMask);
	assert(presetLevel.blockGain(false) == VolumeStage::scale(64));
	releaseParameter(PA_MODULE, PowerAmpStage::MASTER);
	assert(!power.modulationMask && !parameterApplied(fs));
	assert(!modulateParameter(PA_MODULE, PowerAmpStage::PRESENCE, 128));
	prog_data[sel_pres] = prog_data[sel_ph] = prog_data[sel_amp_sl] = 3;
	prog_data[Presenc] = 1;
	prog_data[Phaz] = 3;
	prog_data[Amp_slave] = 10;
	prog_data[Amp_slave+1] = 87;
	const auto savedLevel = prog_data[amp_slave];
	controll_run(3, 0);
	assert(!prog_data[phaz_on] && !prog_data[pr_on]);
	controll_run(3, 1);
	drain();
	service.applyReady();
	assert(phaser_stage.position == 2 && prog_data[pr_on] && amp_stage.m_presenceEnabled);
	assert(power.modulation[PowerAmpStage::LEVEL] == 87 && prog_data[amp_slave] == savedLevel);
	for(auto &item : assignments)
	{
		assert(item.owner < pdCount && item.value < pdCount);
		if(item.value == Tu) continue;
		auto *r = presetRuntime(item.type);
		assert(r && item.field < r->descriptor->parameterCount);
	}
}
