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
extern float ear_vol;
float dl_wet, del_fe, del_vo1, panL1, panR1, panL2, panR2, del_wh, del_ra;
uint8_t hpf_fl, lpf_fl;
uint32_t direc;
int32_t del_p, del_p_rev, del_p1, del_p2;
FirstOrderFilter del_lp1, del_lp2, del_lp3, del_hp1, del_hp2, del_hp3, rev_lp, rev_hp;
float rv_wet, rev_time, filt_fed1, filt_fed2, ph_rev_in, rev_diff;
uint16_t rev_pre;
void prepareSpring(int,float*) {}
void applySpring(const float*) {}
void prepareEarly(float,uint32_t*) {}
void applyEarly(const uint32_t*) {}
#include "processing/effects.cc"
#include "parameters.cc"
#include "footswitch.cc"
TPreset currentPreset;
#include "preset_v1.cc"
#include "preset_io.cc"
#include "u2_system.cc"

void roundTrip()
{
	uint8_t file[PresetV1::capacity];
	auto length = PresetV1::encode(file, currentPreset, {}, 1);
	TPreset candidate;
	PresetV1::Resource ir;
	uint32_t generation;
	assert(length && PresetV1::decode(file, length, candidate, ir, generation) == PresetV1::Status::Valid);
	activatePreset(candidate);
}

PowerAmpStage amp_stage;
GateStage gate_pres;
CompressorStage compr;
PhaserStage phaser_stage;
FlangerStage flanger_stage;
TModuleRuntime moduleRuntime[PRESET_RUNTIME_COUNT];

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

void testStorage()
{
	using namespace PresetV1;
	assert(crc(reinterpret_cast<const uint8_t*>("123456789"), 9) == 0xcbf43926);
	const char *a = "/01/U2A.PST", *b = "/01/U2B.PST";
	auto &legacyFile = disk.files["/01/preset_cab.ult"];
	legacyFile.resize(256);
	memcpy(legacyFile.data(), "Legacy", 6);
	legacyFile[30 + q5] = uint8_t(-57);
	legacyFile[30 + pres_lev] = 87;
	const auto original = legacyFile;
	auto &wav = disk.files["/01/test.wav"];
	wav.resize(44+3075);
	memcpy(wav.data(), "RIFF", 4);
	put32(wav.data()+4, wav.size()-8);
	memcpy(wav.data()+8, "WAVEfmt ", 8);
	put32(wav.data()+16, 16);
	put32(wav.data()+20, 0x10001);
	put32(wav.data()+24, 48000);
	put32(wav.data()+32, 0x180003);
	memcpy(wav.data()+36, "data", 4);
	put32(wav.data()+40, 3075);
	wav[46] = 0x80;
	const auto source = wav;
	assert(systemState.preset() == 1);
	PresetIO::load();
	assert(!strcmp(currentPreset.name, "Legacy") && currentPreset.module[7].parameter[EqStage::Q+4].value == -57);
	assert(currentPreset.presetVolume.parameter[0].value == 87 && coef_cab[1023] < -0.99f);
	assert(!currentPreset.switches[36].owner);
	assert(setAssignment(36, 4, 1, 0));
	assert(setAssignment(7, 1, 8, 92));
	assert(setAssignment(12, 3, 9, 10));
	assert(setAssignment(20, 2, 12, 15));
	assert(setAssignment(21, 5, 23, 24));
	assert(setExpression(5, 97, 3));
	assert(!setAssignment(37, 1, 0, 0) && !setExpression(5, 128, 0));
	setInternalSwitch(1);
	assert(PresetIO::save(1));
	assert(original == legacyFile && source == wav);
	auto first = disk.files.at(a);
	assert(u32(first.data()+64) == irCapacity);
	assert(!memcmp(first.data()+first.size()-irCapacity, source.data()+44, irCapacity));
	disk.files.erase("/01/test.wav");
	disk.files.erase("/01/preset_cab.ult");
	PresetIO::load();
	assert(currentPreset.switches[36].owner == 4 && currentPreset.switches[7].ends[1] == 92);
	assert(currentPreset.switches[12].owner == 3 && currentPreset.switches[20].owner == 2);
	assert(currentPreset.switches[21].owner == 5 && currentPreset.expression[5][0] == 97);
	assert(currentPreset.internalSwitch == 1 && impulse_flag && coef_cab[1023] < -0.99f);
	assert(PresetIO::preview(1) && !strcmp(PresetIO::previewInfo().name, "Legacy"));
	auto &preview = disk.files["demo.wav"];
	preview = source;
	preview[46] = 0x40;
	char path[] = "demo.wav";
	assert(PresetIO::previewImpulse(path) && coef_cab[1023] > 0);
	PresetIO::restoreImpulse();
	assert(coef_cab[1023] < 0);
	assert(PresetIO::previewImpulse(path));
	PresetIO::selectPreview(true);
	strcpy(currentPreset.name, "New");
	disk.interrupt = true;
	assert(!PresetIO::save(1) && disk.files.at(a) == first && !strcmp(currentPreset.name, "New"));
	disk.interrupt = false;
	assert(PresetIO::preview(1) && !strcmp(PresetIO::previewInfo().name, "Legacy"));
	assert(PresetIO::save(1));
	PresetIO::load();
	assert(!strcmp(currentPreset.name,"New") && !strcmp(currentPreset.irPath,path) && coef_cab[1023] > 0);
	auto &second = disk.files.at(b);
	second.back() ^= 1;
	PresetIO::load();
	assert(!strcmp(currentPreset.name,"Legacy") && PresetIO::loadWarning());
	disk.unreadable = true;
	const auto number = systemState.preset();
	PresetIO::select(2);
	assert(number == 1 && systemState.preset() == number && !strcmp(currentPreset.name, "Legacy"));
	assert(!PresetIO::save(1) && disk.files.at(a) == first);
	PresetIO::load();
	assert(!strcmp(currentPreset.name, "Legacy") && impulse_flag);
	disk.unreadable = false;
	second[0] = 'X';
	assert(!PresetIO::save(1));
	second[0] = 'U';
	second[4] = 2;
	assert(!PresetIO::save(1));
	second[4] = 1;
	assert(PresetIO::erase());
	PresetIO::load();
	assert(!impulse_flag && !currentPreset.switches[36].owner);

	TPreset candidate;
	Resource ir;
	uint32_t generation;
	auto rejected = [&](unsigned size) {
		return decode(first.data(), size, candidate, ir, generation) != Status::Valid;
	};
	for(unsigned n = 0; n < first.size(); ++n) assert(rejected(n));
	for(unsigned i = 0; i < first.size(); ++i)
	{
		first[i] ^= 0x80;
		assert(rejected(first.size()));
		first[i] ^= 0x80;
	}
	put32(first.data()+52, UINT32_MAX);
	put32(first.data()+96, 0);
	put32(first.data()+96, crc(first.data(), headerSize));
	assert(rejected(first.size()));

	// Largest V1 record, including all 43 bindings and the longest path.
	candidate = currentPreset;
	memset(candidate.irPath, 'a', resourcePathLimit);
	for(auto &s : candidate.switches) s = {5,{1,0}};
	for(auto &e : candidate.expression) e[1] = 127;
	uint8_t largest[capacity];
	auto size = encode(largest, candidate, {source.data()+44,irCapacity}, 9);
	assert(size == 4380);
	assert(decode(largest, size, candidate, ir, generation) == Status::Valid);
	assert(generation == 9 && ir.size == irCapacity && strlen(candidate.irPath) == resourcePathLimit);
	assert(candidate.switches[36].owner == 5 && candidate.expression[5][1] == 127);
}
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
	probe.applied = 0;
	service.request(slot, 3);
	drain();
	service.applyReady();
	assert(probe.applied == 3 && slot.appliedRevision == 3);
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
	systemState.connect(global, metronome, masterOutput);
	auto &gate = *systemState.gate().descriptor;
	gate.parameter[GateStage::THRESHOLD].value = 127;
	service.request(systemState.gate(), AbstractStage::fullRefresh);
	service.request(f, AbstractStage::fullRefresh);
	drain();
	service.invalidatePreset();
	service.applyReady();
	assert(systemState.gate().appliedRevision == 1 && f.appliedRevision == 129);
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
	importLegacy(preset, config);
	attachPreset(preset);
	auto *delay = preset.module[9].parameter, *reverb = preset.module[8].parameter;
	assert(preset.module[9].parameterCount == 17 && delay[1].value == 2730);
	assert(delay[12].value == 5 && delay[13].value == 1 && preset.module[11].parameter[0].value == EffectsStage::Delay);
	assert(reverb[5].value == 17 && reverb[6].value == 43);
	assert(!strcmp(preset.module[8].spec(5).name, "LPF") && !strcmp(preset.module[8].spec(6).name, "HPF"));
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
	importLegacy(preset, config);
	attachPreset(preset);
	assert(preset.module[11].parameter[0].value == EffectsStage::Reverb);
	assert(delay[1].value == 884 && delay[12].value == 4 && delay[13].value == 1);
	service.preparePreset();
	drain();
	service.applyReady();

	auto *params = systemState.metronome().descriptor->parameter;
	assert(params[1].value == 120 && params[2].value == 64);
	params[0].value = 1;
	params[1].value = 20;
	service.request(systemState.metronome(), AbstractStage::fullRefresh);
	drain();
	service.applyReady();
	float right[16]{};
	for(int i = 0; i < 5000; ++i) metronome.process(samples, right);
	assert(metronome.temp_counter == 80000 && metronome.metronom_int == 144000);
	params[1].value = 240;
	service.request(systemState.metronome(), 2);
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
	importLegacy(preset, config);
	activatePreset(preset);
	drain();
	service.applyReady();
	using P = PreampStage;
	auto &pre = *presetRuntime(PR_MODULE);
	auto &eq = *presetRuntime(EQ_MODULE);
	auto *p = pre.descriptor->parameter;
	assert(p[P::Clean + P::Low].value == -64 && p[P::Crunch + P::Low].value == 23);
	assert(p[P::Lead + P::Low].value == -31 && preampStage.mode == 2 && TestBoard::preamp == 2);
	assert(eqStage.post && eq.descriptor->parameter[EqStage::Q+4].value == -100);
	assert(EqStage::hz(4, eq.descriptor->parameter[EqStage::Frequency+4].value) == 11000);
	auto mode = parameterAddress(pre, P::Mode);
	auto result = setParameter(mode, 3, ParamSource::Footswitch);
	assert(result.status == ParamStatus::Accepted && TestBoard::preamp == 3 && !parameterApplied(result));
	assert(setParameter(mode, 3).status == ParamStatus::Unchanged);
	assert(setParameter(mode, 256).status == ParamStatus::OutOfRange);
	assert(pre.requestedRevision == result.revision && service.routePending());
	drain();
	assert(preampStage.mode == 2 && !parameterApplied(result) && service.routePending());
	service.applyReady();
	assert(preampStage.mode == 3 && preampStage.model == 2 && parameterApplied(result) && !service.routePending());
	assert(fabsf(pr_ga - (97 * 97 * 0.001178002f + 1.f)) < 0.00001f);
	// A normal fade-in also ends in state 2. A second route supersedes the
	// prepared bank before audio preempts the service.
	m_vol_fl = 2;
	auto older = setParameter(mode, 1);
	drain();
	auto newer = setParameter(mode, 3);
	service.applyReady();
	assert(service.routePending() && !parameterApplied(older) && !parameterApplied(newer));
	drain();
	service.applyReady();
	assert(!service.routePending() && parameterApplied(newer) && !parameterApplied(older));
	auto band = parameterAddress(eq, EqStage::Q + 4);
	assert(setParameter(band, -101).status == ParamStatus::OutOfRange);
	assert(setParameter(band, 99).status == ParamStatus::Accepted);
	auto edit = setParameter(band, -42, ParamSource::External);
	assert(eq.descriptor->parameter[EqStage::Q+4].value == -42);
	auto bad = band;
	bad.type = PR_MODULE;
	assert(setParameter(bad, 0).status == ParamStatus::Invalid);
	assert(setParameter(parameterAddress(eq, 32), 0).status == ParamStatus::Invalid);
	auto globalAddress = parameterAddress(systemState.gate(), GateStage::THRESHOLD);
	auto sys = setParameter(globalAddress, 37);
	assert(gate.parameter[GateStage::THRESHOLD].value == 37);
	assert(modulateParameter(PR_MODULE, P::DriveVolume, 90));
	drain();
	service.applyReady();
	assert(od_volume == P::volume(90) && !p[P::DriveVolume].value);
	drain();
	service.applyReady();
	assert(parameterApplied(edit) && parameterApplied(sys));
	for(float value : coeff_eq) assert(std::isfinite(value));
	for(float value : coeff_preamp) assert(std::isfinite(value));
	roundTrip();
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
	assert(phaserOn.runtime->descriptor->parameter[0].value == 2);
	assert(modulateParameter(PR_MODULE, P::DriveVolume, 120));
	static_assert(sizeof(config) == 236);
	roundTrip();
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
			assert(field.value >= r.descriptor->spec(i).min && field.value <= r.descriptor->spec(i).max);
		}
	}
	assert(phaser_stage.position == 2);
	auto &dl = *presetRuntime(DL_MODULE);
	auto &fx = *presetRuntime(FX_MODULE);
	auto fxMode = parameterAddress(fx, 0);
	auto time = parameterAddress(dl, DelayStage::Time);
	assert(setParameter(time, 9).status == ParamStatus::OutOfRange);
	assert(setParameter(time, 2731).status == ParamStatus::OutOfRange);
	const bool sameRoute = effectsStage.reverb();
	setParameter(fxMode, EffectsStage::OffReverb);
	assert(fx.descriptor->parameter[0].value == EffectsStage::OffReverb);
	drain();
	assert(EffectsStage::ready() == sameRoute);
	service.applyReady();
	assert(EffectsStage::ready() && !effectsStage.enabled() && effectsStage.reverb());
	memrev[123] = 1;
	setParameter(fxMode, EffectsStage::Delay);
	setParameter(parameterAddress(dl, DelayStage::Source), 4);
	assert(tap_ext_fl == 4);
	setParameter(parameterAddress(dl, DelayStage::Source), 0);
	assert(!tap_ext_fl);
	const unsigned expected[] = {500,333,250,166,125,1000};
	for(unsigned i = 0; i < 6; ++i)
	{
		setParameter(parameterAddress(dl, DelayStage::Division), i);
		setTapTicks(1500);
		assert(unsigned(dl.descriptor->parameter[DelayStage::Time].value) == expected[i]);
		assert(setParameter(time, expected[i]).status == ParamStatus::Unchanged);
		drain();
		service.applyReady();
		assert(del_p1 == int(expected[i]*48));
	}
	assert(!memrev[123] && effectsStage.enabled() && !effectsStage.reverb());
	const float oldWet = dl_wet;
	setParameter(parameterAddress(dl, DelayStage::Volume), 96);
	setParameter(parameterAddress(*presetRuntime(RV_MODULE), ReverbStage::Volume), 64);
	drain();
	assert(EffectsStage::ready() && dl_wet == oldWet);
	service.applyReady();
	assert(dl_wet == volume(96) && rv_wet == volume(64));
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
	auto masterLevel = parameterAddress(systemState.master(), VolumeStage::LEVEL);
	assert(!masterLevel.generation && systemState.master().descriptor->parameter[0].value == 127);
	auto masterChange = setParameter(masterLevel, 97);
	drain();
	service.applyReady();
	assert(parameterApplied(masterChange) && masterOutput.blockGain(false) == VolumeStage::scale(97));
	assert(level.descriptor->parameter[0].value == 64 && presetLevel.blockGain(false) == VolumeStage::scale(64));
	float cabSamples[AbstractStage::audioBlockSize] = {0.5f};
	cabinet.process(cabSamples, nullptr);
	assert(cabSamples[0] == 0.5f);
	assert(FilterStage::frequency(false, 195) == 1000.f);
	assert(FilterStage::frequency(true, 0) == 20.f);
	assert(FilterStage::frequency(true, 255) == 1000.f);

	// Temporary sources share the setter and cannot overwrite one another on release.
	for(unsigned i = 0; i < 6; ++i)
	{
		assert(setExpression(i, 127, 1));
	}
	applyExpression(true, 0);
	drain();
	service.applyReady();
	assert(presetLevel.blockGain(false) == 1 && level.descriptor->parameter[0].value == 64);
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
	assert(setAssignment(30, 3, 1, 0));
	assert(setAssignment(3, 3, 3, 0));
	assert(setAssignment(24, 3, 10, 87));
	const auto savedLevel = power.descriptor->parameter[PowerAmpStage::LEVEL].value;
	controll_run(3, 0);
	assert(!phaserOn.runtime->descriptor->parameter[0].value && !power.descriptor->parameter[PowerAmpStage::PRESENCE_ENABLED].value);
	controll_run(3, 1);
	drain();
	service.applyReady();
	assert(phaser_stage.position == 2 && power.descriptor->parameter[PowerAmpStage::PRESENCE_ENABLED].value && amp_stage.m_presenceEnabled);
	assert(power.modulation[PowerAmpStage::LEVEL] == 87 && power.descriptor->parameter[PowerAmpStage::LEVEL].value == savedLevel);
	for(auto &item : assignments)
	{
		if(item.action == SwitchAction::Tuner) continue;
		auto *r = presetRuntime(item.type);
		assert(r && item.field < r->descriptor->parameterCount);
	}
	auto &room = *presetRuntime(RV_MODULE);
	auto feedback = parameterAddress(room, ReverbStage::PreFeedback);
	setParameter(parameterAddress(room, ReverbStage::PreDelay),20);
	const auto revision = room.requestedRevision;
	assert(setParameter(feedback,7,ParamSource::External).status == ParamStatus::Unavailable);
	assert(room.requestedRevision == revision);
	setParameter(parameterAddress(room, ReverbStage::PreDelay),21);
	assert(setParameter(feedback,7,ParamSource::External).status == ParamStatus::Accepted);
	setParameter(parameterAddress(room, ReverbStage::Type),4);
	assert(setParameter(parameterAddress(room,ReverbStage::Size),5).status == ParamStatus::Unavailable);
	testStorage();
	assert(systemState.setCalibration(3600,400));
	assert(!systemState.setCalibration(2000,2000));
	assert(systemState.pedalPosition(3600)==0 && systemState.pedalPosition(400)==127);
	assert(systemState.save());
	const auto image = disk.files.at("/system.ult");
	assert(image.size()==18 && image[13]==37);
	assert(image[2]==0x10 && image[3]==0x0e && image[4]==0x90 && image[5]==1);
	disk.unreadable = true;
	assert(!systemState.initialize() && !systemState.save());
	disk.unreadable = false;
	assert(disk.files.at("/system.ult")==image);
	assert(systemState.setCalibration(400,3600));
	assert(systemState.initialize());
	assert(systemState.pedalPosition(350)==127 && systemState.pedalPosition(3900)==0);
	assert(systemState.pedalPosition(2000)==63);
	disk.files.at("/system.ult").resize(8);
	assert(!systemState.initialize() && !systemState.save());
	assert(disk.files.at("/system.ult").size()==8);
	disk.files.at("/system.ult")=image;
	assert(systemState.initialize());
	disk.interrupt=true;
	assert(!systemState.save());
	disk.interrupt=false;
	assert(systemState.save());

	// Loading and changing modes must address the same logical ports.
	const auto beforeCycle = disk.files.at("/system.ult");
	assert(beforeCycle[6] == TestBoard::connected);
	for(unsigned i = 0; i < 6; ++i)
	{
		assert(TestBoard::switchMode == (systemState.switchMode() == 2 ?
			SwitchPort::Mode::Midi : SwitchPort::Mode::Switches));
		if(i < 5) systemState.nextSwitchMode();
	}
	for(unsigned i = 0; i < 3; ++i)
	{
		assert(TestBoard::expressionMode == (systemState.controllerPort() ?
			ExpressionPort::Mode::Switches : ExpressionPort::Mode::Pedal));
		if(i < 2) systemState.toggleExpressionPort();
	}
	assert(systemState.save() && disk.files.at("/system.ult") == beforeCycle);
}
