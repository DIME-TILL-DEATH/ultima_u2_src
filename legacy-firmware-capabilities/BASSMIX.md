# BassMix FX — исторический функциональный контракт (G05–G07, G21)

Источники: ZIP amt_ultima_f7_bass/src/application/ (B: далее), [описание AMT v1.01.02](https://media.amtelectronics.ru/firmware-for-u-2/), [руководство RUS Rev.03](https://amtelectronics.ru/manuals/AMT-Ultima-U2_07-BassMixFX-FW-Manual_(RUS).pdf), pp.3,5–7. Архивный код не доказан как точный релизный бинарник. Сопоставлены исходники и публичная спецификация. Микшер Mixer1 вне scope; Input Mix/DI BassMix — сохраняемые функции.

## 1. DSP-топология
B/audio_process.cc:153–323, init.h:12–13. 8 samples/block, 48 kHz nominal; cab FIR 1024 taps.
IN L/R → linear crossfade IN Mix → split Dry DI (до DC block) → DC block и detector Gate → Wah → Compressor PRE (если выбран) → Phaser OR Chorus → CabSim/Dry → HPF → EQ → LPF → Presence → Compressor POST (если выбран) → gate gains global/preset → time effect → stereo sum / metronome → level/mute → OUT L/R. В OUT R может подставляться ранний Dry DI. No independent DSP per input: это смешивание двух физических входов в один mono тракт с последующим stereo FX. Не путать с двумя независимыми каналами Stereo CabSim или Insert.

## 2. G06 — Input Mix
B/audio_process.cc:178–184, gui.cc:251–259,1778–1818, init.cc:885.
- Пресетный параметр inp_m integer 0..126; default 63. UI L (126-v) / v R; края 126/000 и 000/126, центр 063/063. Историческое описание подтверждает линейный баланс (manual p.5).
- x = L*(126-v)/126 + R*v/126. Это linear amplitude blend, не equal-power panorama; суммарные коэффициенты 1, независимой регулировки gain каждого входа нет.
- Показатель clip input берёт max(abs(L),abs(R)) до смешивания (161–170).
- Сценарий: гитара/бас через splitter в два внешних preamp, оба возвращаются на IN L/R. Также можно смешивать clean и processed источники.
- FS L/R Mix: отдельное значение InpMix 0..126 и sel_inp. Off → v=InpMix; On → v=126-InpMix; центр 63 не переключает баланс. GUI:835–847,4227–4231,4283–4286. При param_set, если InpMix==63, присваивается текущий inp_m (238). Сохранить зеркальную семантику как контроллер, не считать двумя произвольными независимыми значениями. Механизм сглаживания при смене FS — будущая реализация.
- Конфликт с Insert: IN R занят Return. Не использовать Input Mix в режиме внешней петли без явного альтернативного решения.

## 3. G07 — OUT R Full Mix / Dry IN L+R
B/gui.h:54–73, gui.cc:126,331–340,1631–1647, audio_process.cc:184,314–323.
| Системный outR_sel | UI | OUT L | OUT R |
|---:|---|---|---|
| 0 (default) | Full Mix | processed L | processed R (stereo FX) |
| 1 | Dry IN L+R | processed L | x сразу после IN Mix, до DC block/gate/Wah/compressor/IR/FX |

Dry OUT R отличается от IR/Dry, который смешивает сигнал только вокруг CabSim и не обходит весь DSP. В архиве Dry не включает метроном и не проходит out_clip, но умножается на mute_mas * p_vol * mas_v, т.е. зависит от общих уровней и mute. Не считать полностью независимым аналоговым DI или unscaled raw ADC. В финальном требовании сохранить сухую точку съёма и управление выходом; отдельный DI level и clipping/headroom TBD. Настройка глобальная, сохраняется в /system.ult при выходе из меню. Не применять исходный struct layout как новый формат. OUT R зарезервирован Send при Insert, режимы взаимоисключающие; для stereo profile тоже не подменять второй канал без явно выбранного режима.

### Оригинальные фрагменты маршрутизации (B/audio_process.cc:178–184,314–316)
```cpp
inp_sample[i] = ccl[i] * 0.000000119f;
inp_sampleR[i] = ccr[i] * 0.000000119f;
inp_sample[i] = inp_sample[i] * ((126 - prog_data[inp_m]) * 0.0079365079365079f);
inp_sample[i] += inp_sampleR[i] * (prog_data[inp_m] * 0.0079365079365079f);
out_r_DI[i] = inp_sample[i];
// later: output mapping
ccl[i] = out_clip(inp_sample[i]) * 8388607.0f * mute_mas * p_vol * mas_v;
if(!system_file.outR_sel)ccr[i] = out_clip(inp_sampleR[i]) * 8388607.0f * mute_mas * p_vol * mas_v;
else ccr[i] = out_r_DI[i] * 8388607.0f * mute_mas * p_vol * mas_v;
```
Эти строки — reference формулы и места съёма, а не код для копирования в IRQ новой архитектуры.

## 4. G05 — Compressor position (историческая справка; отдельная функция исключена)

**Решение владельца: отдельные переключатели PRE/POST у эффектов не переносить.** Модуль имеет фиксированную позицию (например IR, Reverb) либо назначается в один из доступных слотов. Исторический PRE/POST — только описание старой маршрутизации, не параметр новой прошивки. Insert остаётся отдельным модулем внешней петли в совместимых моно-конфигурациях.
B/gui.cc:107,169–176,4793–4795; B/audio_process.cc:192,227–229. Manual p.7.
| raw compr_on | Mode | Position |
|---:|---|---|
| 0 | Off | bypass |
| 1 | Pre | после Wah, перед PH/CH |
| 2 | Post | после CabSim, HPF/EQ/LPF/Presence, перед gain Gate и DL/RV |

Один compressor state применяется в одном выбранном месте, не два компрессора одновременно. Исторический GUI список threshold, ratio, volume, attack, decay; defaults raw 50,127,84,0,10 (B/init.cc:887). B/compressor.cc:151–162 conversion: threshold -(24+36 sqrt(v/127)) dB; остальные параметры передаются Compressor_Change; не требуется повторять старую DSP реализацию, использовать подходящий общий модуль. FS mapping case 6 (B/gui.cc:905–915) переключает 0/1, не 2: публичный режим POST доступен в редакторе, а исходник не доказывает прямое переключение PRE/POST футсвитчем. В будущей схеме только enable и фиксированная позиция либо назначение в допустимый слот. Не переносить PRE/POST enum или FS-переключение позиции.

## 5. G21 — PH/CH slot, mono modulation
B/gui.cc:134–160,943–948,2805–2811; B/audio_process.cc:201–202. Переключаемый слот Off/Phaser/Chorus, только один из двух одновременно. FS может выбирать любую направленную пару между состояниями (Off→PH, Off→CH, PH→Off, CH→Off, PH→CH, CH→PH; 0 no assignment). Сохранять переключение эффектов и индивидуальные настройки; не переносить raw enum. Для моно-конфигураций с большим числом блоков порядок/ограничение слота может быть обобщён позже.
- Wah mono — B/moog.cc побайтово совпадает с pre_post/moog.cc (SHA256 e1de7404a05ad668c6a32b4e1df17b6a53552fa441c9799c4611a2c6aa9bfc8e). Те же 3 фильтра/источника, 7 LFO, 12 параметров. Использовать mono-режим общей реализации из Modulation/Pre-Post.
- Phaser mono: 4/6/8/12 stages, Mix/Rate/Center/Width/FDBK/Stage/HPF; defaults 63,49,0,55,0,0,0. B/phaser.cc SHA256 9e7310708f2c5164afde61ade30f64acb8f793ec03fee5afc4d23d359e889fbc. Использовать общий Phaser.
- Chorus mono: raw type 0 Chorus x1 (triangle, 1 tap), 1 Chorus x3 (sine, three taps 120°, sum*0.5). B/chorus.cc:7,26–43,64–118,139–159. Ring 2048 floats (8 KiB), interpolation, HPF in wet path, mix piecewise dry/wet. Defaults mix63/rate31/width74/delay4/type0/HPF0. Raw 0..127 except type. Rate .0000005+.0002*(v/127)^2, width 1023*(v/127)^2, delay floor(1024*v/127), HPF 20+980*v/127 Hz. Source SHA256 59b98859a74e822e9015d5894b6ccb16ece7f87805f076ae3aa78da91aa0639d. M/chorus.cc has both plus four modes; reuse shared mono variant, no need duplicate module. Compare actual mode semantics/rate/delay against reference.
- BassMix has no digital preamp or poweramp menu, so no requirement to remove either from other profiles; historical mono configuration is tailored to external preamps.

## 6. Other blocks / source conflicts
- Gate global/preset both compute from mixed mono after DC block (B/audio_process.cc:186–188), gains applied after POST compressor (228–229). Distinct from sidechain of historical IR CabSim/FX and Insert; preserve appropriate detector source per routing.
- CabSim FIR before HPF/EQ/LPF/Presence; mix x*(v/126)+FIR(x)*.3*cab_volume*(1-v/126), cab volume square; global IR disable. EQ 5 bands; low/high filter and presence, tuner, metronome. Defaults from init.cc:885–895, Cab on1, EQ off, preset vol127, cab vol110.
- Official BassMix manual p.3 specifies Delay OR Reverb with tails and ER for Delay. UI also has DL/RV, TAP divisions and filters (gui.cc:132–145,3508–3521). **But the supplied archive audio_process.cc:232 has if(1), so only Reverb branch executes, and line258 overwrites accumul with dry input.** Delay branch exists at 263–271 but not reachable in that build; pre-delay mix computed earlier is overwritten. This is a historical source/description discrepancy, NOT a bug of current firmware. Do not copy this routing; final spec preserves documented Delay/Reverb, ER/tails, and examines specialized DL/RV sources to obtain the algorithms. Do not assert archived BassMix proves working Delay.
- Historical presets 49 (src/include/platform_config.h:130). Persist semantic parameter settings, do not impose raw archive file layout on new format.

## 7. Controllers
B/gui.cc:95–99,127–131,143,153–155,830–1150. FS targets: L/R Mix, NG, NG THR, WH, WH Type, WH Rate, CM, CM THR, CM Ratio, PH/CH, PH Mix, PH Rate, CH Mix, CH Rate, IR, EQ, LPF, HPF, Presence, DL/RV, DL/RV Type, DL Volume, ER Volume, RV Volume, Tuner. Global footswitch modes Direct/Inverse/MIDI/2-Preamps/CTR A; internal CTRL/PRST and CTRL/TAP; A1/A2/B1/B2 assignments and EXP. Same shared controller architecture as other historical firmware; preserve semantic targets, not numeric slot layout.
- EXP (adc.cc:129–149): calibrated input t=adc_val/127; six min/max targets Preset Vol, PH Mix, CH Mix, DL Volume, RV Volume, DL/RV Time. Equal endpoints disable most mappings; Wah EXP independent shaped sweep pow(t*.5,1.5)*sqrt(2). Last target named DL/RV Time actually sets delay feedback via del_param(2) and rev_time; assignment rev_time unconditional in switch case. Record divergence rather than bake it into future UX. Decide intended time vs feedback mapping from specialized Delay/Reverb spec. Preset Vol EXP sets linear p_vol; encoder param_set square. Preserve capability, verify desired transfer curve.

## 8. Transfer and acceptance
G06/G07/G21 — mostly own implementation integrating shared DSP. Add reusable input blend, dry tap/output mode and modulation slot/mappings. G05 как отдельный переключатель исключён; положение определяется конфигурацией/слотом. Existing Modulation reference is richer than mono BassMix algorithms; no extra duplicate DSP source package for BassMix.
- Input blend tests at raw 0,31,63,95,126 using isolated L/R tones and in-phase signals; FS reverses weights, center unchanged; persist/reload.
- Dry tap test with Wah, gate, IR, time FX, tuner/metronome and level changes; R contains mixed dry before processing, L unaffected. Full Mix restores processed R. Test conflict policy for Insert (IN R/OUT R).
- Compressor работает в выбранной допустимой позиции/слоте; отдельного PRE/POST параметра нет. PH/CH FS pair permutations and separate parameters, EXP endpoints and disabled mapping; test channel isolation.
- Compare public DL/RV behavior with dedicated sources on next relevant stage; no expectation that unreachable archive code works.
No firmware code changed, no build/audio tests. Historical source observations are functional evidence, not work items for refactoring current firmware.

## Дополнение: выбор пространственного DSP
G09–G12 описаны в [STEREO_DELAY.md](STEREO_DELAY.md) и [STEREO_REVERB.md](STEREO_REVERB.md). Mono→stereo режим BassMix использует общую архитектуру, не копировать неактивную ветку архива. Исторический EXP DL/RV Time в BassMix фактически меняет feedback/rv time; новая схема должна назначать явные параметры, не сохранять двусмысленную метку. Функции исторически существовавшего браузера см. IR_BROWSER.md.
