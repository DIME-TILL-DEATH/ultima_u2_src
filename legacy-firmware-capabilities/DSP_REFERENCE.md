# Historical DSP references — not integrated source code

The user supplied workspace_amt_ultima_f7.zip. These are original source fragments and locator hashes for candidate modules, not newly implemented or tested modules. Do not compile them as part of this branch. Full original files can be recovered from ZIP using the exact paths. Source SHA-256 recorded on extracted bytes, before line-ending conversion. License and ownership not verified; keep attribution, confirm permission before incorporating. M and P refer to the full directories below.

| ID | Archive path (under amt_ultima_f7_) | SHA-256 | Reuse assessment |
|---|---|---|---|
| G01/G13 | modulation/src/application/moog.cc | 729d87bd7f0ba8ca7da868740c11e9632fa8cd6c9bb7b6c7ebea5b6475cc04b1 | candidate, extract ladder/control state |
| G02 | modulation/src/application/chorus.cc | 03b8cc54e76ae67217a6b66aa39257e307ff8fdb722cd26ff85694d649e91f4a | candidate, adapt ring and mode state |
| G04/G13 | modulation/src/application/phaser.cc | f05fe4026a8657ff259558a2583f86f0ec6c05b809de6b95cd059634cf169c7c | candidate for stereo/stage extension |
| G13 | modulation/src/application/flanger.cc | c625e66dd6d8968d4d9b21da806419822709c6888ed9593657a6d381b2b5b8e6 | candidate for stereo extension |
| G03 | modulation/src/application/tremolo.cc | ab19c2faaef5ce5a0950a0446b88ad1b9262256e3b22c3299efa7182b1c37dd6 | strong candidate; isolate state and sine math |
| G01 | pre_post/src/application/moog.cc | e1de7404a05ad668c6a32b4e1df17b6a53552fa441c9799c4611a2c6aa9bfc8e | mono reference |
| G04 | pre_post/src/application/phaser.cc | e918920d40a63fcb3935177adfe9bfcb70a5cd56169997c65232f0b5deaf5b81 | mono reference |
| G13 | pre_post/src/application/flanger.cc | 2e249007986927a05b812884834e4001ffd76d07d38ad1f0d9fe094f7ddaf6a0 | mono reference |

## Original fragments

### Wah ladder (modulation/moog.cc:92–117)
```cpp
moog_filt_temp = a = (a*a) * (hi/(0.5f*0.5f)) + lo;
q = 1.0f - a;
p = a + 0.8f * a * q;
f = p + p - 1.0f;
q = moog_resonance * (1.0f + 0.5f * q * (1.0f - q + 5.6f * q * q));
a = in;
a -= q * b4;
t1 = b1;
b1 = (a + b0) * p - b1 * f;
t2 = b2;
b2 = (b1 + t1) * p - b2 * f;
t1 = b3;
b3 = (b2 + t2) * p - b3 * f;
b4 = (b3 + t1) * p - b4 * f;
b4 = b4 - b4 * b4 * b4 * 0.166667f;
b0 = a;
switch(moog_type_filt){
case 0:a = b4;break;
case 1:a = a - b4;break;
case 2:a = 3.0f * (b3 - b4);break;
}
return (a * moog_wet - in * moog_dry * 0.5f) * moog_vol;
```
Comments/spacing omitted. Control generator 24–91, R ladder 119–147, parameter converter 150–179. Extract per-channel b0..b4, shared modulator phase/envelope and explicit coefficients; replace global srand/rand with local deterministic PRNG, retain reference slew. Test frequency response/voicing and stability, preserve three modes. Do not assume raw envelope should be signed in final product; decide via tests/reference.

### Phaser allpass chain (modulation/phaser.cc:68–76)
```cpp
phaser[13] = accu = in_ph + accum_phas * phas_fed;
phaser[11] = accu * -phaser_mod + phaser[12];
phaser[12] = phaser[11] * phaser_mod + phaser[13];
for (int i = 0;i < phas_type;i++)
{
  phaser[13] = phaser[11];
  accum_phas = phaser[11] = phaser[13] * -phaser_mod + phaser[i];
  phaser[i] = phaser[11] * phaser_mod + phaser[13];
}
```
R chain 77–85. State per channel, phase/width/center shared. Use explicit stage counts (4,6,8,12) rather than original array scratch indexes; compare against post-refactor module.

### Flanger fractional tap (modulation/flanger.cc:63–64,77–82)
```cpp
memflan[posfl] = in_f + accum_f * fl_f;
memflan_r[posfl] = in_r_f + accum_f_r * fl_f;
// excerpt: LFO selection and initialization omitted
pos_fl = val_f[0] * fl_with;
pos = pos_fl;
fra = pos_fl - pos;
pos += fl_dela;
accum_f = memflan[(posfl + pos) & 0x7ff] * (1.0f - fra) + memflan[(posfl + pos +1) & 0x7ff] * fra;
accum_f_r = memflan_r[(posfl + pos) & 0x7ff] * (1.0f - fra) + memflan_r[(posfl + pos +1) & 0x7ff] * fra;
```
Rest of triple tap 83–99, ring step 100–101, bypass and output 103–115. Use per-channel state/ring and explicit delay limits, shared phase once per stereo frame.

### Chorus detune two-head wet path (modulation/chorus.cc:158–180)
```cpp
pos_fl = phase * 2047.0f;
pos = pos_fl;
fra = pos_fl - pos;
accum_chorR = (memchor_r[(poschor + pos) & 0x7ff] * (1.0f - fra) + memchor_r[(poschor + pos+1) & 0x7ff] * fra) * det_w[pos];
phase1 = phase + 0.5f;
if(phase1 > 1.0f)phase1 = phase1 - 1.0f;
pos_fl = phase1 * 2047.0f;
pos = pos_fl;
fra = pos_fl - pos;
accum_chorR += (memchor_r[(poschor + pos) & 0x7ff] * (1.0f - fra) + memchor_r[(poschor + pos+1) & 0x7ff] * fra) * det_w[pos];
```
L uses 1-phase and second head offset .5. Window in modulation/init.cc:85–86:
```cpp
for(int i = 0 ; i < 1024 ; i++)det_w[i] = sqrt_f32_main(i) * (1.0f / sqrt_f32_main(1023.0f));
for(int i = 0 ; i < 1024 ; i++)det_w[i + 1024] = sqrt_f32_main(1023 - i) * (1.0f / sqrt_f32_main(1023.0f));
```
Preserve six modes, no forced reuse of globals; test overlap gain, detune cents, stereo coherence. Source excerpts are not complete functions.

### Tremolo waveform and control (modulation/tremolo.cc:24–35,60–65,88–102)
```cpp
inline float dist_sin(float in)
{
  return ((trem_dist + 1.0f) * (in / (fabsf(in) + trem_dist)) + 1.0f) * 0.5f;
}
// Inside trem():
tr_phase += tr_rate;
if(tr_phase > 1.0f)tr_phase = 0.0f;
tr_phase1 = tr_phase + 0.5f;
if(tr_phase1 > 1.0f)tr_phase1 = tr_phase1 - 1.0f;
// after generating tr_gen1/tr_gen2:
trem_vlt = 1.5f - tr_gen1 * trem_int;
trem_vrt = 1.5f - tr_gen2 * trem_int;
```
Full waveform switch 37–58 and smoothing/off behavior 63–84. Parameter converter:
```cpp
void trem_par(uint32_t val)
{
  uint32_t va = val >> 8;
  val &= 0xff;
  switch(val & 0xff){
  case 1:trem_int = sqrt_f32_main(va) * (1.5f/sqrt_f32_main(127.0f));break;
  case 2:tr_rate = powf(va,2.0f) * (0.0003/powf(127.0f,2.0f)) + 0.000001f;break;
  case 3:tr_lfo = va;break;
  case 4:trem_dist = powf((127.0f - va),8.0f) * (20.0f / powf(127.0f,8.0f)) + 0.0005f;
         tri_form = va * (1.0f/127.0f);sq_form = va * (0.8f/127.0f) + 0.1f;break;
  case 5:tr_typ = va;break;
  case 6:ra_temp = va << 8;break;
  case 7:ra_temp |= va;tr_rate = 1.0f / 48.0f / ra_temp;break;
  }
}
```
Formatting normalized. Candidate standalone module inputs: sample rate, enable, intensity, LFO shape, shape modifier, channel mode, explicit rate or TAP ms. State: phase, smoothed gains; no need to pass GUI enum/packed commands or global prog_data.

## Dependencies and future integration
Original modules include appdefs.h, init.h, math.h, vdt/vdt.h; Chorus/Flanger/Tremolo also fx_sin.h (shared sine lookup). Hardware-specific sections .dtcm_data and helper sqrt_f32_main, FILT_PI, fast_powf/fast_expf; some read prog_data directly. Preserve DSP arithmetic as reference, expose typed configuration and reset/process functions independent of GUI, settings, ADC/DAC and IRQ. Per-channel state, ring allocation and sample rate explicit; share phase across stereo frame. Validate bounds (including sine lookup endpoint, delay wrap, stage mapping), bypass transition and mode-change recalculation against reference before port. Not compiled or auditioned. Routing and controllers are new integration, not source reuse.

## Полные оригинальные файлы
По решению владельца пять DSP-модулей Modulation сохранены без редактирования в [reference/modulation/dsp-original.tar.gz](reference/modulation/dsp-original.tar.gz). [Манифест и инструкция](reference/modulation/README.md). Исторический fx_sin.h идентичен blob текущего снимка и сохранён рядом. Это reference, не адаптированный API и не часть сборки. Delay исследуется отдельно вместе со Stereo Delay; compressor не является новой функцией, но linked stereo semantics и mono/stereo адаптация описаны в MODULATION_PRE_POST.md.

## Ограничение для будущей интеграции
**Решение владельца: отдельные переключатели PRE/POST у эффектов не переносить.** Модуль имеет фиксированную позицию (например IR, Reverb) либо назначается в один из доступных слотов. Исторический PRE/POST — только описание старой маршрутизации, не параметр новой прошивки. Insert остаётся отдельным модулем внешней петли в совместимых моно-конфигурациях. Сохранённые оригиналы не редактировать; при адаптации отделить enable от исторического кода выбора позиции.

## Spatial effects (G09–G12)
Полные неизменённые DSP-оригиналы специализированных Stereo Delay и Stereo Reverb сохранены в [reference/spatial](reference/spatial/README.md) с контрольными суммами. Спецификации [STEREO_DELAY](STEREO_DELAY.md), [STEREO_REVERB](STEREO_REVERB.md). Общий Delay можно адаптировать к mono→stereo/true stereo; Gold Verb — отдельный алгоритм. Не подключать архивы к сборке. Не считать wet-only поведение и старые масштабы PCM обязательными для новой интеграции.

## Pitch1 prototype (G14)
[reference/pitch](reference/pitch/README.md) содержит неизменённый smbPitchShift.cc.gz. Это phase-vocoder reference, не проверенный пригодный production-код. Спектральный remap без проверки index<=N/2 — критический блокер исторического прототипа при повышении тона; права/лицензия не подтверждены. Сначала подобрать/проверить алгоритм и устранить ограничения; спецификация [PITCH_AND_OCTAVE](PITCH_AND_OCTAVE.md). Oct1 не архивируется как рабочий DSP.
