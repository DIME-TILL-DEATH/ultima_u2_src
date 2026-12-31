# Stereo Delay + Early Reflections (G09, G20) — исторический контракт

Источники D=amt_ultima_f7_delay/src/application/, M=amt_ultima_f7_modulation/src/application/, B=amt_ultima_f7_bass/src/application/, P=amt_ultima_f7_pre_post/src/application/ в ZIP. [AMT: Stereo Delay v1.0, 01/05/2021](https://media.amtelectronics.ru/firmware-for-u-2/) — stereo I/O, ER и TAP; архив D/gui.cc:287 выводит Ver.1.02.01, связь конкретного бинарника с архивом не доказана. Никаких изменений firmware, только спецификация/оригиналы.

## 1. DSP-топология и отличия
D/audio_process.cc:97–138, D/delay.cc:67–177. Независимые входы L/R, независимые int16 ring buffers, shared write pointer, reverse pointer, LFO и параметры. Основной delay tap и второй tap для каждого канала, независимые feedback/HPF/LPF histories. Нет crossfeed или ping-pong между L/R в этом коде. Pan управляет коэффициентами L/R wet tap, а не физически перемещает левый вход на правый. С mono input в общей конфигурации можно подавать один источник в обе ветви и сохранять stereo panorama.
- Специализированный D: ADC 24-bit → 16-bit delay input, normalized output wet; если eff_on: ER обрабатывает dry input + delay wet раздельно по каналам, затем суммируется с delay wet. **Прямое добавление dry на выход не наблюдается** (D/audio_process.cc:107–127). Это исторический reference wet-only, не обязательный UX; для финальной интеграции dry/wet и bypass определить явно, существующий mono chain сохранять.
- M: true stereo, два ring buffers 72000 samples/channel, normalized DSP chain → delay int16 input → wet добавляется к dry, M/audio_process.cc:151–155. Нет отдельного ER в Modulation. M/delay.cc:200–345 почти тот же двухканальный алгоритм, другая шкала wet и tap2, другой filter wrapper, out_clip вместо soft_clip_v2.
- B: один ring (int16 alias memrev), taps формируют stereo выход из mono, B/delay.cc:8,133–239. Исторический call недостижим в предоставленном BassMix из-за if(1) (B/audio_process.cc:232,263–271); публичное требование Delay/Reverb сохраняем.
- P: один float ring alias memrev, mono POST output, P/delay.cc:8,130–229; отдельный PRE/POST профиль не переносится, Insert + допустимые позиции.
- Snapshot IR CabSim/FX уже имеет mono→stereo Delay/ER. Не исследовать текущие баги, не требовать замены общего ядра; новый true stereo вариант должен сохранять общий набор функций.

## 2. Алгоритм Delay
D/delay.cc:67–153: phase+=rate, sine LUT modulates read address by width. Linear interpolation between adjacent samples modulo active delay length. Reverse read from decreasing pointer with fade factor min(1,abs(write-reverse)/128); reverse меняет tap1 playback, tap2 и feedback остаются forward. Tap2 read offset = p2, p2=floor(p1*v/127); фактическое время эха зависит от направления write/read (при increasing write: tap2 earlier by p2 relative to main delay); p2=0 или p1 отключает второй tap. Три LP/HP filter state per channel: feedback, tap1, tap2; общие коэффициенты. Feedback wet scaled to normalized, soft clipped, restored to int16 range; input fade+feedback writes ring. D/filter_lphp.h:12–55 first-order bilinear filter (48 kHz), states per instance. Рекомендуется адаптировать к типизированным параметрам, sample rate, state per channel; явные пределы кольца, saturation и безопасные transitions, не копировать global IRQ.
Original fragment (D/delay.cc:91–94,122–126,136–153; selected lines):
```cpp
del_acc_fed = del_acc1 = del_buf[d_p % del_p1] * (1.0f - fr) + del_buf[(d_p + 1) % del_p1] * fr;
del_acc_fed1 = del_acc11 = del_buf1[d_p % del_p1] * (1.0f - fr) + del_buf1[(d_p + 1) % del_p1] * fr;
// second tap
d_p = del_p2 + d_p;
del_acc2 = del_buf[d_p % del_p1] * (1.0f - fr) + del_buf[(d_p + 1) % del_p1] * fr;
del_acc21 = del_buf1[d_p % del_p1] * (1.0f - fr) + del_buf1[(d_p + 1) % del_p1] * fr;
// after filtering
del_accL += del_acc2 * panL2 * del_vo1;
del_accR += del_acc21 * panR2 * del_vo1;
// after feedback scaling and clipping
del_buf[del_p] = in * del_vo + del_acc_fed;
del_buf1[del_p] = in1 * del_vo + del_acc_fed1;
if(++del_p >= del_p1)del_p = 0;
if(!del_p_rev)del_p_rev = del_p1;
del_p_rev--;
```

## 3. Parameters (historical raw; v=byte)
D/gui.h:11–19, gui.cc:72–78,546–690,708–838, init.h:194–266, D/init.cc prog_init, D/delay.cc:182–213, D/early.cc:151–159. UI default and raw layout not new ABI; tail raw inverted.
| Raw idx | Label | UI raw | Default | DSP meaning |
|---|---|---|---|---|
| 0 eff_on | On | 0/1 | 0 | input fade d_on_off, ER enabled by eff_on |
| 14 d_vol | Volume | 0..127 | 70 | wet=(v/127)^1.5 (M squared) |
| 16 d_fed | FDBK | 0..127 | 63 | v/127 |
| 17 d_lp | LPF | 0..127 | 0 | 1000+19000*((127-v)/127)^2 Hz; 0 bypass |
| 18 d_hp | HPF | 0..127 | 0 | 20+980*((v+.001)/127)^2 Hz; 0 bypass |
| 19 d_pan | DL Pan | 0..126 | 63 | balance: L=1 if v<=63 else (127-v)/63, R=v/63 if v<63 else 1; asymmetry at 126 (not zero L) |
| 20 dp_vol | DL2 Vol | 0..127 | 0 | 1.5*(v/127)^1.5 (M v/127) |
| 21 dp_pan | DL2 Pan | 0..126 | 63 | independent tap2 balance |
| 22 dp_d | DL>>DL2 | 0..127 | 63 | relative tap position p2=floor(v*p1/127), endpoints silence tap2 |
| 23 d_mod | DL Mdl | 0..127 | 0 | 510*(v/127)^2 samples |
| 24 d_ra | M Rate | 0..127 | 0 | phase step=.00001+.0002*(v/127)^2, nominal .48..10.08 Hz |
| 25 d_dir | Direct | 0/1 | 0 | Forward/Reverse |
| 26–27 d_tim_hi/lo | Time | 10..1754 ms | 500 ms (1,244) | p1=48*ms, 84192 capacity |
| 28 d_tap_t | TAP subdivision | 0..5 | 0 | 1/1,1/1.5,1/2,1/3,1/4,2/1 |
| 29 d_tail | Tail | 0/1 | 0 | 0 UI On = natural tails; 1 UI Off = quick fade & clear |
| 42 early_vol | ER Vol | 0..127 | 0 | er_wet=(v/127)^2 |
| 43 ear_siz | ER Size | 0..127 | 0 | size=.3+2.11891*v/127 |
| 46 del_ex_tap | Ext.F.SW.TAP | 0..4 | 0 | Off/A1/A2/B1/B2 |

Raw time slot 15 unused, r_* placeholders not active algorithms. Encoder accelerated time steps (1/10/30/60/100 ms). M max 1500 ms (72000 samples), D max 1754 ms; existing mono family uses larger one-buffer delay (up to 2730 ms in snapshot). Do not promise max stereo time identical to mono; preserve 1754ms historical goal subject to memory/performance. Raw defaults from D/init.cc prog_init, M defaults in MODULATION_PRE_POST.md. Gain laws differ; decide common parameter scale from intended behavior, not blindly inherit old mismatch.

## 4. Early Reflections
D/early.cc:6–159. Two 9048 float rings (.dtcm_data), shared decrementing pointer, channel selector, 3 serial allpass-like stages (feedback -/+0.7007874), 15 weighted early taps per channel with different offsets/coefficients, short output smoothing network. Table early_ind_def has 30 specified values in 38 slots, remaining zeros; only 30 read in early1. Size scales tap indices only, max base 3638*2.41891 ≈8800 samples (183.3ms nominal), fixed allpass offsets unchanged. Actual perceived room size not ms. Original code preserved in archive, including tap weights and routing. Input *2, output *er_wet. ER input dry + delayed wet, separate L/R states. Unlike Gold Verb, this is primarily early-reflection tap network, not long comb feedback reverb. B/M/P differ in ER availability/routing; no requirement that ER be separate global effect; preserve adjustable ER with Delay.

## 5. Tails, TAP, bypass and controllers
- Tail UI inverted (raw0 = On): d_on_off true ramps del_vo +.001/sample and sets tail_vol=1; off ramps input to zero, existing feedback remains; raw1 fades wet -.01/sample and clears memory. D/delay.cc:159–175. At nominal 48 kHz: input fade ~20.8 ms, wet fast fade ~2.08 ms. Historical preset change and accepted TAP call del_clean_mem, no cross-preset tails guarantee. New implementation: explicitly define spillover on effect bypass vs preset/profile change; no raw enum compatibility mandate.
- D/gui.cc:1606–1627, audio_process.cc:67: sample counter interval accepted <84191, multiplied by subdivision [1,.6666,.5,.3333,.25,2], capped 84191. Display ms floor(samples/48). Updates delay length and p2. Long internal FS toggles TAP mode (D/init.cc:829+), short release in TAP sets interval else enable toggles (552–573); ext A1/A2 via init.cc:672–678,750–756; B1/B2 via adc.cc:182–188,230–236 (gated tap_fs_fl). Preserve ability to assign TAP, subdivision, LED tempo, and safe interval limits; don't copy historical guard inconsistency. Dedicated FS mode selection through common control layer, not old GUI.
- M/gui.cc:2751–2778: accepts tap<72000, clears buffers, scales same division, cap71999, sets delay_time floor, writes Tremolo time high/low via trem_par (see M/tremolo.cc:99–100). Thus shared TAP synchronizes both Delay and Tremolo period (not phase lock: no phase reset shown). M/gui.cc:603–637 CTRL/PRST long previous preset; CTRL/TAP long enters/exits TAP with delay enabled. M/gui.cc:638–667 BYPSS/TAP long conditional on not an_bypass, source branches by current screen (not identical toggle to CTRL/TAP). M/gui.cc:2577–2597 short BYPSS/TAP fades, toggles PC14/PC15, sets an_bypass; clearly GPIO bypass path, exact electrical relay topology unverified. M/init.cc:565–589 short release TAP vs controller. Preserve logical bypass/tap functionality in shared control system; no specific old screen quirks. Tremolo-only TAP not demonstrated by this gate (delay must be on); possible independent tempo mapping new option, not historical claim.
- D/adc.cc:130–145 EXP 3 min/max simultaneous assignments: Volume, Feedback, Mod depth; both bounds zero disables. D/gui.cc:149–171. External A Direct/Inverse/MIDI/CTR A labels; MIDI PC and preset controls common. No need preserve raw assignment arrays.
- D presets /%2/preset_del.ult 128B (15+15+98); 49 presets. Save stores semantic params including per-preset TAP division/assignment, not force same legacy raw schema.

## 6. Resource and integration
D 2×84192×2 = 336768 B (328.875 KiB) int16 delay rings; 2×9048×4 = 72384 B (70.6875 KiB) ER, combined 409152 B (399.5625 KiB) before filters, LUT, state, stacks. M 2×72000×2 = 288000 B (281.25 KiB) plus chorus/flanger etc. Historical sample-per-IRQ block=1 (init.h:12) at nominal 48 kHz, ≈20.83µs; not target requirement. Profile switching enables memory reuse; no requirement to allocate both Delay and Reverb state simultaneously. Reserve target buffers according to selected configuration, quantify real CPU/RAM using final linker map and measurements later.
- Candidate reuse: complete [delay.cc, early.cc, filter_lphp.h](reference/spatial/delay-original.tar.gz), fx_sin.h from reference/modulation (same SHA256). Original DSP packed and verified; not buildable independently. Dependencies: appdefs/init/gui globals, fast_powf, soft_clip_v2 (D/init.h:287–296), out_clip, hardware-specific memory sections; provide neutral sample/state API, preserve original code in reference. Reuse shared filter/limiter if equivalent.
- Test: impulse L-only/R-only with two taps, pan/extremes/center, max feedback and input saturation, reverse envelope, modulation frequency/depth, ER taps/size/gain and stereo isolation; bypass/tails, dry mix (specify before implementation), TAP divisions and controller mapping, timing transitions, memory bounds and worst-case CPU.
- No build/audition/target timing. Source anomalies documented only as historical divergence. Separate PRE/POST switches excluded; use allowed positions/slots. No migration of old firmware code into production.
