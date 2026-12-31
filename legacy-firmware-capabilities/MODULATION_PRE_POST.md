# Modulation FX и Pre/Post FX — исторический функциональный контракт (первый подробный проход)

Статус: статическое исследование ZIP; не реализация. Все пути M=amt_ultima_f7_modulation/src/application/, P=amt_ultima_f7_pre_post/src/application/. Нумерация строк оригинальных файлов. [Описание AMT](https://media.amtelectronics.ru/firmware-for-u-2/) (Modulation 1.02.01, Pre/Post 1.02.11); [официальный Pre/Post manual](https://amtelectronics.ru/manuals/AMT-Pangaea-U2-Pre_Post-Firmware-ENG-(v.1).pdf), pp.1–2. Бинарная эквивалентность исходникам не доказана. Snapshot актуальной базы нужен только для обнаружения новых функций, не для поиска дефектов.

## 1. Исторические конфигурации и физическая топология

**Решение владельца: отдельные переключатели PRE/POST у эффектов не переносить.** Модуль имеет фиксированную позицию (например IR, Reverb) либо назначается в один из доступных слотов. Исторический PRE/POST — только описание старой маршрутизации, не параметр новой прошивки. Insert остаётся отдельным модулем внешней петли в совместимых моно-конфигурациях.

Решение владельца от 2026-12-31: Pre/Post переносится как модуль Insert для совместимых моно-конфигураций, НЕ как отдельный профиль. Ниже исторический контракт для обоснования; требования к новому модулю в [INSERT.md](INSERT.md).

### Modulation FX
M/audio_process.cc:105–192; M/init.h:11, M/gui.cc:110–150. block_samples=1, номинально 48 kHz. IN L и IN R — независимые сигналы; уровень компрессора определяется по каналу с большим abs(sample), одна gain envelope для обоих; Wah получает control от L и применяет общий коэффициент к двум независимым фильтрам; затем linked compressor → stereo Phaser → stereo Flanger → stereo Chorus → two-channel Delay → добавление метронома → выходной Tremolo → clip/выходы L/R. Phaser/Flanger/Chorus вызываются даже при выключении, учитывают enable через собственное сглаживание. Tremolo вызывается в proc_run, коэффициенты умножают выход и метроном. Wah on проверяется до вызова. Нет требования к сохранению такой организации IRQ (переносить функции, а не архитектуру старого кода).

AMT также заявляет global Noise Gate; в проверенном M/audio_process.cc:105–192 отдельный gate не вызывается, в M/gui.cc:114 список системных настроек без него, gt_on в enum есть. Считать заявленной возможностью, реализация в данном проекте не подтверждена; в финальном профиле предусмотреть gate как требование документации либо уточнить с владельцем. 2-Preamps тоже заявлен, но M/gui.cc:122 список fs_inv Direct/Inverse/MIDI/CTR A без этого режима; отдельная проверка switching. Не считать одни строки enum доказательством работы.

### G19: Pre/Post FX — внешний preamp loop (исторический reference для Insert)
P/audio_process.cc:185–215,217–288,322–332; manual pp.1–2. Два физических тракта, не stereo L/R одного алгоритма:
- PRE: IN L → DC block + detector gate (global/preset) → Wah PRE → Compressor → Phaser PRE → Flanger PRE → clean Preamp/EQ → OUT R.
- POST: IN R → IR/Dry mix → EQ → HPF → LPF → gate gains, рассчитанные с PRE-входа → Wah POST → Phaser POST → Flanger POST → Delay+ER или Reverb → OUT L. Метроном только в POST. Полярность PRE: в архиве ccl=out_clip(-inp_sample[i]) и DAC right; подтвердить электрическую полярность и уровни на железе, не переносить инверсию вслепую.
- P/gui.cc:133,486–487,4270–4343: Volume Pre и Volume Post раздельно, raw 0–127, gain пропорционален raw². Это два уровня пресета, не перемещение master volume между блоками. Manual: OUT L balanced, с TS unbalanced; выход регулируется от нуля до +4 dBV; IR on для line, off для amp return. Эти электрические характеристики не доказываются DSP-кодом.
- С внешним предусилителем: Guitar→IN L, OUT R→preamp input, preamp output→IN R, OUT L→усилитель/line. В двух Bricks mode выбор футсвитча одного предусилителя переводит второй в bypass и меняет preset U2; собственный FS U2 управляет контроллерами. Сохранить функциональность, не переносить GPIO/GUI как есть.
- Исторический Wah/Phaser/Flanger on enum: 0 Off,1 Pre,2 Post; именно выбор физического тракта, а не только перестановка в mono-chain. Не переносить этот enum как UI/параметр новой реализации. В M эти эффекты stereo on/off.
- Отличие от описания сайта: Pre/Post manual старее release notes; в архиве Wah тоже допускает POST, на странице описания помещён в PRE. Исторический режим доказан кодом; отдельный переключатель не переносится, доступность Wah в допустимых слотах определяет конфигурация.

## 2. Общие обозначения для параметров
v = исторический raw byte, обычно 0..127; categorical значения ниже. Все defaults извлечены из M/init.cc:846+ и P/init.cc:891+; не новые рекомендованные defaults. GUI bounds для Wah M/gui.cc:1338–1430, P:1903–1989; Phaser M:1431–1519, Flanger 1520–1588, Chorus 1589–1717, Tremolo 1718–1793. Формулы ниже — исторические, не гарантируют точную частоту/глубину на реальном железе. Для LFO с циклом phase 0..1: Hz≈48000*phase_increment, если вызывается один раз на отсчёт. Mix для всех указанных DSP в M/P (кроме особенностей выходного суммирования): v<=63 dry=1,wet=v/63; иначе wet=1,dry=(127-v)/64. Это не constant-power crossfade.

## 3. G01/G13 Wah — resonant ladder filter
M/moog.cc:21–178, P/moog.cc:21–150+, M/gui.cc:123–128, P:102–108. Кандидат на изоляцию ядра, глобальные переменные вынести в state. Stereo M — общий LFO/огибающая/EXP, состояние ladder раздельное.

| Поле (offset от moog_on) | UI raw | Default | DSP / режим |
|---|---|---:|---|
| Wah 0 | M 0/1; P 0/1/2 | 0 | Off/On либо Off/Pre/Post |
| Mix 1 | 0..127 | 127 | piecewise dry/wet выше; итог (wet*y - .5*dry*x)*volume, инверсию dry сохранить как reference и измерить |
| Type 2 | 0..2 | 0 | LPF/HPF/BPF: b4, feedback-adjusted input-b4, 3*(b3-b4) |
| Control 3 | 0..2 | 0 | LFO/DYN/EXP |
| LFO Rate 4 | 0..127 | 47 | step=.0003*(v/127)^2 (0..14.4 Hz nominal) |
| Low Freq 5 | 0..127 | 55 | lo=.001+.02*v/127 (internal normalized) |
| Hi Freq 6 | 0..127 | 52 | hi=.02+.24*v/127 (sweep span, не верхняя частота в Hz) |
| Resonance 7 | 0..127 | 85 | .1+.8*v/127 |
| Dyn TRH 8 | 0..127 | 80 | .1+8*v/127 envelope multiplier |
| DynAttack 9 | 0..127 | 11 | exp(-1/(48000*(.0001+.05*v/127))); 0.1..50.1 ms |
| DynDecay 10 | 0..127 | 66 | exp(-1/(48000*(.01+v/127))); 10..1010 ms |
| Volume 11 | 0..127 | 127 | .5+2*v/127 |
| LFO Type 12 | 0..6 | 0 | Triangle, Rand, Rand/2, Rand/3, Rand/4, Rand/6, Rand/8 |

LFO triangle folded 0..0.5; random generated at wraps/subdivisions and slew ±.001/sample. Rand/N selects new random values N times per cycle, despite slash label (phase1 threshold 1/N). DYN uses input as envelope source in historic code (signed, not abs), separate attack/release smoothing, a=min(.5,envelope*threshold). EXP direct sweep: M/adc.cc:128 pow(adc_val*.5,1.5)*.0009881193781703; P/adc.cc:131 formula uses normalized temp and 1.41421356. Filter coefficient a=lo+hi*(control/.5)^2, p=a+.8*a*(1-a), f=2*p-1, feedback q=resonance*(1+.5*(1-a)*(1-(1-a)+5.6*(1-a)^2)). Four stages, cubic soft clip last state. R uses same computed a. See source fragment and adaptation constraints in DSP_REFERENCE.
FS enable and type/control switching: M/gui.cc:89–93,2610–2621; P:136–141,859–864. All ordered pairs among LFO/DYN/EXP (off/off or six transitions), code order differs between M and P, do not reuse historical enum without semantic mapping.

## 4. G02/G13 Chorus / Detune / MidSide Doubler
M/chorus.cc:7–278; gui.cc:134–137,1589–1717; init.cc:83–86. Two 2048-float circular buffers and 2048-float detune window = 24 KiB DTCM plus states. HPF on each wet input; linear fractional delay reads, common phase, separate L/R buffers. Raw chorus mode 0..5 maps internal 1..6.
| Raw | Mode | DSP behavior |
|---:|---|---|
| 0 | Chorus X1 | single triangular tap, same delay modulation L/R |
| 1 | Chorus S | single triangular taps, complementary L/R phases |
| 2 | Chorus X3 | three sine taps (0/120/240 degrees), sum*.5 each |
| 3 | Chorus X3 S | X3, R wet polarity inverted |
| 4 | Detune | dual overlapping swept delay heads/channel, half-phase separation, opposite sweep directions L/R; sqrt triangle window det_w initialized at startup |
| 5 | MidSide Dub | fixed delay, wet path additional band filters, invert R wet; not a full M/S matrix in observed implementation |

| Field offset from chor_on | Raw | Default | Formula/semantics |
|---|---|---:|---|
| 0 enable | 0/1 | 0 | wet fade .0005/sample, dry restored when off |
| 1 Mix | 0..127 | 63 | piecewise dry/wet |
| 2 Rate / Detune | 0..127 | 31 | step=.0000005+.0002*(v/127)^2; divide by 3 for internal type>2 |
| 3 Width | 0..127 | 74 | 1023*(v/127)^2 samples; *1.5 for type>2 |
| 4 Delay | 0..127 | 4 | trunc(1024*v/127) samples; *.5 X3 modes |
| 5 Type | 0..5 | 0 | see table |
| 6 HPF | 0..127 | 0 | 20+980*v/127 Hz |

Mode UI hides width/delay for Detune and rate/width for MidSide Dub. M/chorus.cc:73–92 sets extra HPF 250 Hz/LPF 3600 Hz for MidSide; right channel in lines 127–134 uses different coefficient array from left for second filter, preserve as reference rather than assume this is intentional voicing. Delay sum may exceed ring capacity at high width/delay; constrain/read test in future adaptation. Detune uses varying delay and windows, not the Pitch1 FFT algorithm; do not treat as substitute for standalone pitch shifter. Source DSP suitable for adaptation, not drop-in.

## 5. G03/G20 Tremolo
M/tremolo.cc:24–102; M/gui.cc:138–142,1718–1793,2751–2775. Two LFOs phase separated by 0.5 cycle; mono uses same gain; stereo uses alternate gain. Output target gain=1.5-generator*intensity. Sine uses nonlinear shaping; square uses duty, sawtooth uses direction/exponent; square/saw gains slew ±.01/sample. Off sets both gains 1.0.
| Field offset from trem_on | Raw | Default | Formula/semantics |
|---|---|---:|---|
| 0 enable | 0/1 | 0 | on/off |
| 1 Intens. | 0..127 | 63 | 1.5*sqrt(v/127) |
| 2 Rate | 0..127 | 63 | step=.000001+.0003*(v/127)^2, approx .048..14.448 Hz |
| 3 LFO type | 0..2 | 0 | sinus/square/sawtooth |
| 4 LFO Mod | 0..127 | 0 | sinus shape=(1-v/127)^8*20+.0005; square duty=.1+.8*v/127; saw shape v/127, 0..0.5 falling, >=.5 rising with exponent |
| 5 Type | 0/1 | 0 | Mono/Stereo |
| 6 tr_tap | reserved field | 0 | no separate UI row in tr_list; do not infer dedicated mode |

TAP: M/gui.cc:2751–2775 accepts interval <72000 samples, applies d_tap_t factors 1,2/3,1/2,1/3,1/4,2 and caps 71999; delay_time=tap_global/48 ms; updates Tremolo via trem_par cases 6/7 (ms high/low; rate=1/(48*ms)). Shared Delay/Tremolo tempo behavior is additional functionality G20. Need check gating of taps, zero/too-short intervals, bypass mode and footswitch state machine. FS can switch intensity/rate/LFO/Mono-Stereo; EXP can map rate. Source self-contained except prog_data, fx_sin and math. Strong candidate for new isolated module.

## 6. G04/G13 Phaser
M/phaser.cc:41–120; P/phaser.cc; M/gui.cc:129–131,1431–1519, P:110–112. Stereo independent all-pass state arrays (14 floats each), shared triangle LFO and coefficients. HPF per wet input, feedback, first stage + N subsequent stages. Stage display 4,6,8,12 with raw index 0..3→offset 0,2,4,8 passed to Phaser_par→loop N=3,5,7,11. Compare loaded preset vs UI selection semantics before adaptation; reconstruct stable semantic enum based on intended stage count. Mix in historic source piecewise dry/wet; current effect may differ. 
| Offset from phaz_on | Raw | Default | DSP |
|---|---|---:|---|
| 0 enable | M 0/1; P 0..2 | 0 | stereo on/off or pre/post |
| 1 Mix | 0..127 | 63 | piecewise |
| 2 Rate | 0..127 | 49 | .0001*(v/127)^2, approx 0..4.8 Hz |
| 3 Center | 0..127 | 0 | .99*((127-v)/127)^.1 |
| 4 Width | 0..127 | 55 | v/127 |
| 5 FDBK | 0..127 | 0 | .9*sqrt(v/127) |
| 6 Stage | 0..3 | 0 | 4/6/8/12 |
| 7 HPF | 0..127 | 0 | 20+980*v/127 Hz |

Coefficient clamp 0..0.99; wet fade +/- .01 per sample; no cross-channel mixing. 12-stage option and stereo need preservation; prefer extend effect module used after parallel refactor rather than replace all implementation blindly.

## 7. G13 Flanger
M/flanger.cc:44–137; P/flanger.cc; M/gui.cc:132–133,1520–1588. Two 2048-float ring buffers = 16 KiB, independent HPF/feedback, shared phase. Single triangle/sine modulated fractional tap or sine x3 120-degree separated tap sum*.5. Feedback previous wet sample; wet fade ±.01/sample. Raw UI/default values:
| Offset from flan_on | Raw | Default | DSP |
|---|---|---:|---|
| 0 enable | M 0/1; P 0..2 | 0 | stereo on/off or pre/post |
| 1 Mix | 0..127 | 63 | piecewise |
| 2 LFO | 0..2 | 0 | Triangle/Sinus/Sinus X3 |
| 3 Rate | 0..127 | 31 | M .0002*(v/127)^2 (up to 9.6 Hz); P separate source |
| 4 Width | 0..127 | 74 | 1023*(v/127)^2 samples |
| 5 Delay | 0..127 | 0 | trunc(1024*v/127) samples |
| 6 FDBK | 0..127 | 0 | .9*v/127 |
| 7 HPF | 0..127 | 0 | 20+980*v/127 Hz |

P additionally has Poz menu; determine whether independent position state actually used vs enable PRE/POST. Stereo state and historical voicing are transfer targets, base has mono Flanger already. Shared LFO does not itself produce decorrelation for identical stereo input; test channel isolation.

## 8. Modulation Delay — G09 overlap, not a separate new effect
M/delay.cc:8–11,200–end: two 72000 int16 buffers=288000 B (~281.25 KiB); 1.5 s at 48k; separate input/feedback/filter states, shared modulated delay addresses; two taps, pan, reverse, tails. DSP called on both inputs at M/audio_process.cc:151–155. M/gui.cc:143–149 lists Delay on, Volume, Time, FDBK, LPF, HPF, DL Pan, DL2 Vol, DL2 Pan, DL>>DL2, DL Mdl, M Rate, Direct, Tail, TAP factors. Defaults raw from init.cc:846+: on0, vol64, fed37, LP/HP0, pan1=63, tap2vol0, pan2=63, relative63, modulation0/rate0, forward0, time=500ms (1,0xf4), tail0, d_tap_t0. Full topology, ranges, pan semantics and code comparison with standalone Stereo Delay deferred to G09 detailed pass; preserve stereo Delay in Modulation profile, not only standalone profile. DSP buffers for chorus+flanger+delay sum 328960 B (~321.25 KiB), excluding states/sine LUT; actual linker/CPU measurements needed later, no simultaneous operation with other profiles required.

## 9. Controllers G18/G20
M/gui.cc:89–93,113–122,2580–2733 and adc.cc:128–145.
- Internal + external A1/A2/B1/B2 assignments for WH enable/control; compressor enable/threshold/volume; Phaser enable/rate/feedback; Flanger enable/rate/feedback/delay; Chorus enable/rate; Delay enable/volume/feedback; Tremolo enable/intensity/rate/LFO/mono-stereo. Two values for off/on; categorical transitions for Wah/Tremolo. Preserve semantics, not raw index ordering.
- EXP simultaneously interpolates six assigned ranges: CM Vol, PH Rate, FL Rate, CH Rate, DL Volume, TR Rate; Wah EXP independently follows pedal position. P/gui.cc:158 has Preset Vol, CM Vol, PH Rate, FL Rate, DL FDBK, RV Time; P/adc.cc:131+ Wah EXP and controller mapping. Check actual preset volume target (UI and ADC separately), not assume both output levels.
- M internal FS modes CTRL/PRST, CTRL/TAP, BYPSS/TAP. P labels CTRL/PRST, CTRL/TAP, CTRL/Tun; P/gui.cc:1735 selection mask only toggles 0/1 in inspected handler, so CTRL/Tun cannot be asserted user-selectable from label alone. Further state-machine verification and physical bypass GPIO needed.
- P two-level preset controls are confirmed (G19). 49 presets for both (src/include/platform_config.h:130). Legacy parameter enum offsets differ between M and P; extract semantic maps in future, do not force raw compatibility across profiles.

## 10. Transfer checklist / tests
- G01 Wah: preserve 3 responses, three sources, seven LFO variants, ranges, wet/dry, controller pairs and mono/stereo use; place module in allowed slots; measure frequency response, resonance, EXP endpoints and envelope on positive/negative inputs; verify L/R isolation.
- G02 Chorus: all six modes with correct mode-dependent UI; test wet delay modulation, sweep direction, detune cents/window periodicity, fixed-band doubler, stereo phase, silence/reset, buffer wrap.
- G03 Tremolo: 3 shapes × 2 modes, shape controls, intensity/rate, shared TAP and switch mapping; measure waveform/rate/duty/pan and bypass. Check transient and click suppression.
- G04/G13: 4/6/8/12-stage phaser, stereo state, feedback and correct mix; flanger all LFOs, width/delay/interpolation and feedback; check memory and stability.
- G19: independent PRE and POST routing, external loop, output level/polarity, IR bypass, controller/preset change with Bricks. Do not mix the two paths unintentionally.
- G20: tap division and synchronization, BYPSS/TAP transitions; full confirmation later.
- Module sources and exact fragments: [DSP_REFERENCE.md](DSP_REFERENCE.md). No source files added to build, no hardware or compile tests. Remaining: detailed controller/bypass state machine, P extra position semantics, shared Delay comparison, ambiguity between public description and actual M global gate/2-Preamps. Then BassMix.

## Дополнение: сверка G09/G20 со специализированной Stereo Delay
См. [STEREO_DELAY.md](STEREO_DELAY.md) — подтверждены общий TAP Delay/Tremolo, short/long FS режимы, GPIO bypass в Modulation и различия dry/wet. Полный специализированный DSP сохранён в reference/spatial. Не переносить исторические коды позиций PRE/POST; использовать фиксированные модули/слоты. Аппаратное поведение bypass и качество звука в будущем проверить.
