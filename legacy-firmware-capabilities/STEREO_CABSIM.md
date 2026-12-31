# IR Stereo CabSim — исторический функциональный контракт (G08)

Статус: статический аудит ZIP завершён, аппаратные испытания отложены до реализации. Источник S = amt_ultima_f7_stereocab/src/application/ внутри workspace_amt_ultima_f7.zip. Версия на стартовом экране S/gui.cc:634 — Ver.1.02.01. [Официальное описание AMT](https://media.amtelectronics.ru/firmware-for-u-2/) раздел 03: версия 1.02.01 от 01/05/2021, два mono WAV IR на пресет, параметрический EQ, HPF/LPF/Presence. Примечание к 1.0.1 от 24/07/2020 отдельно подтверждает сохранение независимых уровней L/R. Исходники не проверены на бинарное соответствие опубликованной прошивке. Современная реализация не исследуется на дефекты.

## 1. Новая функциональность относительно IR CabSim/FX
- Независимая обработка двух входов: IN L → IR L → LPF → EQ → Presence → HPF → OUT L; IN R → IR R → LPF → EQ → Presence → HPF → OUT R. Логические L/R в коде связаны с полями ADC/DAC; индикаторы используют противоположные имена (audio_process.cc:106–109,160–161), поэтому соответствие физических портов проверить на железе, не переносить перестановку по имени переменной. Нет суммирования или перекрёстного подмешивания.
- Два независимых IR, два отдельных уровня IR Volume. **Общий CabSim enable** (cab_on), переключение из любого L/R меню влияет на оба; независимый on/off не доказан и не является обязательной исторической функцией.
- **Общие настройки EQ/LPF/HPF/Presence**, но независимые состояния фильтров L/R. Нет отдельных EQ gain/frequency/Q и cutoff per channel в исходнике. Возможный unlink — новое требование, не историческая возможность.
- Один WAV используется в обоих каналах; два WAV распределяются по каналам. При отсутствии/невалидном IR — identity FIR. Общий Preset Level, Master Volume, Expression как общий volume.
- Нет преампа, poweramp, modulation, delay/reverb, gate или tuner в исполняемом аудиографе и основном меню. Не трактовать оставшиеся enum и функции из других проектов как реализованные блоки.
- PRE/POST EQ заявлен на сайте, но S/gui.h:22–24 нет eq_position, переход par_num 0→2 в gui.cc:1535–1540 пропускает Position, код audio_process.cc:136–151 выполняет EQ после FIR и LPF. Историческое описание отличается от архива; по актуальному решению владельца отдельный PRE/POST-переключатель не переносить, использовать фиксированную позицию или доступный слот.

## 2. Стерео DSP и ресурсы
S/init.h:12–15, S/init.cc:29–46,85–94; S/audio_process.cc:125–177.
- block_samples=8; номинальный Fs=48000 (WAV и filt.h). FIR 1024 taps, примерно 21.33 ms длина импульса, не задержка алгоритма; для двух каналов около 98.304 млн FIR MAC/s (1024*48000*2), без накладных расходов. Исторический дедлайн блока 166.7 us, не измерение.
- Два arm_fir_instance_f32 (cab_inst/cab_instr), коэффициенты 1024 floats на канал и history 1031 floats на канал; shared temporary coefficient array 1024 floats. Всего 20536 B (20.05 KiB) только эти пять массивов в DTCM. impulse_buf[4096] отдельно. Расчёт с sizeof(float)=4, не map/измерение.
- Два arm_biquad_casd_df1_inst_f32 EQ с одним coeff_eq[25], stage_eq[20], stage_eqr[20]; Presence одна coeff_presen[5], stage_presen[4], stage_presenr[4]. LPF/HPF используют разные history arrays fil_lp_in/out и fil_lp_inr/outr и аналогичные HPF; общие a0/a1/b1, a01/a11/b11 (filt.cc:22–36, filt.h:46–111).
- Original FIR + linked filter fragment (audio_process.cc:128–151; форматирование сокращено):
```cpp
if(prog_data[cab_on]) {
    arm_fir_f32(&cab_inst,inp_sample,out_sample,block_samples);
    for(uint8_t i=0;i<block_samples;i++)out_sample[i] *= cab_volume[0];
} else arm_copy_f32(inp_sample,out_sample,block_samples);
if(prog_data[lop_on])for(uint8_t i=0;i<block_samples;i++)out_sample[i] = filt_lp(out_sample[i]);
if(prog_data[eq_on])arm_biquad_cascade_df1_f32(&eq_instance,out_sample,out_sample,block_samples);
if(prog_data[pr_on])arm_biquad_cascade_df1_f32(&presen_instance,out_sample,out_sample,block_samples);
if(prog_data[hip_on])for(uint8_t i=0;i<block_samples;i++)out_sample[i] = filt_hp(out_sample[i]);
// second channel uses independent cab_instr, eq_instancer,
// presen_instancer, filt_lpr/filt_hpr, and cab_volume[1].
```
- Использовать общий CabSim DSP и фильтры с двумя экземплярами state и двумя IR-коэффициентами. Специального нового ядра FIR нет; библиотечные CMSIS вызовы, поэтому отдельную копию всего legacy audio_process/filt не сохраняем. Фрагмент — reference реализации и зависимости; новая интеграция самостоятельно, не переносить IRQ/GUI/FS.

## 3. Параметры, значения, преобразования
S/gui.h:22–24, init.cc:757–761, gui.cc:474–483,1387–1470,1519–1557,1622–1672,1719–1794,2058–2071; filt.h:65–78,115–127,144–157. Исторические raw индексы служат справкой для импорта, не новым ABI. 26 именованных полей pdCount=26. Все значения per preset, кроме runtime Master/EXP.

| Raw index | Name | Raw range | Default | DSP / UI |
|---|---|---|---|---|
| 0 | cab_on | 0/1 | 1 | общий IR bypass |
| 1 | pr_on | 0/1 | 0 | общий Presence |
| 2 | hip_on | 0/1 | 0 | общий HPF |
| 3 | lop_on | 0/1 | 0 | общий LPF |
| 4 | eq_on | 0/1 | 0 | общий EQ |
| 5–9 | eq1..eq5 | 0..30 | 15 each | gain = raw-15 dB, -15..+15 |
| 10–14 | fr1..fr5 | signed -100..100 | 0 each | offsets, see band table |
| 15–19 | q1..q5 | signed -100..99 | 0 each | displayed (v+100)*.1+.11; DSP alpha see below |
| 20 | presen_vol | 0..127 | 0 | shelf gain=31*v/127 dB, f=5000 Hz, slope=.3 |
| 21 | hip | 0..255 | 0 | 20+980*v/255 Hz, 20..1000 Hz |
| 22 | lop | 0..195 | 0 | 1000+19000*((195-v)/195)^2 Hz, 1000..20000 Hz; encoder direction reversed |
| 23 | cab_vol | 0..127 | 110 | independent IR volume L |
| 24 | cab_vol2 | 0..127 | 110 | independent IR volume R |
| 25 | pres_lev | 0..127 | 127 | common preset gain=(v/127)^2 |

| EQ band | Default Hz | Offset multiplier | Range Hz |
|---|---:|---:|---|
| 1 | 120 | 1 | 20–220 |
| 2 | 360 | 1 | 260–460 |
| 3 | 800 | 2 | 600–1000 |
| 4 | 2000 | 10 | 1000–3000 |
| 5 | 6000 | 50 | 1000–11000 |

EQ: A=10^((gain_dB)/40), w=2*pi*f/48000, internal filt_q=5*((100-v)/200)^3+.225; alpha=sin(w)*filt_q/2. UI Q label is not directly equal to inverse internal filt_q; preserve voicing/reference and determine future representation. LPF/HPF first order, one stage (6 dB/oct nominal), not multi-slope UI; coefficients bilinear without prewarp in filt.h:46–64. Use common filter modules, state independent per channel.

IR Volume observation: on load c=(v/127)^2 (gui.cc:475–476), live edit c=.01+.99*(v/127)^2 (1391,1413,1460,1469). In audio_process.cc:131,144 IR path multiplies by c, then lines170–171 multiply by c again before clipping (when FIR bypassed, output still multiplied once by c). Historical gain therefore c² when IR enabled vs c when disabled. This is a source-specific discrepancy, NOT requirement to duplicate attenuation or live/load mismatch. Required capability independent channel volumes; select consistent level law when integrating and compare reference sound/level. No wet/dry CabSim mix parameter in this historical profile, although common module can offer already-existing functionality elsewhere.

Master raw 0..127 default127, gain squared (gui.cc:607,864–877); EXP calibrated 0..127, square gain mas_v_exp (adc.cc:95–97,121–144) multiplies both outputs. Fade .01 per IRQ on input and output (audio_process.cc:69–86,121–122,170–171); preserve mute/load semantics, not exact fade curve. No per-effect EXP mapping in this firmware (commented code adc.cc:98–115).

## 4. IR file format and lifecycle

Решение владельца: явно сохранять имена выбранных IR-файлов (L/R либо один mono) в пресете. Если поля имени в старом пресете отсутствуют или пусты, автоматически обнаружить WAV в каталоге пресета по историческому правилу; один валидный IR используется для обоих каналов Stereo CabSim. При отсутствии валидного IR fallback identity/bypass. Не подменять явно указанное, но недоступное имя другим файлом молча (рекомендуемая политика: сообщить об ошибке, безопасный fallback). WAV Browser — общая функция CabSim, не отдельные реализации для профилей.
См. [IR_BROWSER.md](IR_BROWSER.md).
S/gui.cc:266–437,438–461,462–573,938–953,978–1064; S/fs_browser.cc:140–146,200–224,234–284.
- mono PCM RIFF/WAVE, 48000 Hz, 24-bit signed little-endian; fmt chunk size 16 or 18. 1024 samples (3072 bytes), short data zero-padded by truncate_wave; long data cropped. No support for interleaved stereo WAV or sample-rate conversion shown. Loader scales signed 24-bit by .000000119f and reverses order for CMSIS (coef[1023-i]). Example original fragment:
```cpp
impulse_data.im_1 = impulse_buf[i * 3];
impulse_data.im_2 = impulse_buf[i * 3 + 1];
impulse_data.im_3 = impulse_buf[i * 3 + 2];
impulse_data.im_0 = 0;
coef_cab_temp[temp--] = (float)(impulse_data.val >> 8) * 0.000000119f;
```
- On startup/preset switch search numbered directory for first and second *.wav via f_findfirst/f_findnext. 0 files → identity on both; 1 valid → copy same FIR both, invalid → both identity; 2 files → first FIR L, second FIR R, invalid channel identity while other is independently loaded. Only first two files considered; no explicit L/R tags or metadata, enumeration order is historical behavior, not reliable naming convention. Do not copy filesystem enumeration as new channel assignment; explicit L/R associations recommended.
- /Impulses browser, channel menus Left Channel/Right Channel: IR CabSim, IR Volume, WAV Browser. Left must be chosen first if no IR (gui.cc:942–949). Selecting L previews on both (wav_read num0), selecting R overrides only R (327–345). Thus new single IR defaults to both, then optional separate R. Right independent preview and save/copy of selected WAVs; load_i tracks 1 left,2 right,3 both. Cancel L reloads saved pair; cancel R copies L to R in observed code (1060–1063). Do not require old cancel quirk; ensure cancellation and preview semantics explicit. Save same/new preset writes parameters and copies WAV(s), no need reuse legacy storage code. Files are truncated by historical loader; new implementation should use nondestructive bounded chunk parsing, read into RAM, do not modify library WAV.
- Identity FIR uses coefficients 0 except last=1 (S/init.cc:91–94); does not necessarily mean unity output because volume/filter blocks remain. Test no IR and invalid one channel individually.
- Утверждено явное именование: L IR reference, optional R IR reference (if none, reuse L), common on/off, independent L/R gains. Explicitly document valid/invalid paths and channel assignment; no required change to modern code now.

## 5. Historical presets / controllers
- 49 presets (src/include/platform_config.h:130). /%2/preset_cabS.ult, 128 bytes: name0 15, name1 15, 98 parameter bytes, with indices 0..25 used (gui.h:22–24, fs_browser.cc:262–278, gui.cc:469–473,569–572); WAV files alongside preset. /system.ult raw system_file_t stores preset, EXP calibration/enable, FS mode, previous preset, MIDI channel. Import old data only if needed; not prescribe layout of refactored firmware.
- Internal footswitch toggles previous/current preset (gui.cc:759–765). External FS A Direct/Inverse/MIDI (gui.cc:94–96,782–849; init.cc:48–78,604–729); Direct/Inverse change encoder direction for external preset controls. MIDI Channel 1..16 displayed; UART5 PC 0..48 → preset 1..49 (cc.cc:30–49). No active effect assignment list proven: foot_switch_init/express_init commented gui.cc:199–243. EXP volume as above; use common control layer.
- Input/output level indicators for both channels; clip indicator and Master. No distinct tuner/metronome behavior in audio_process.cc. Do not add historical claims beyond observed features.

## 6. Requirements for future integration / acceptance
1. Independent stereo FIR paths, two IR refs and levels, one IR shared fallback; common on/off. Test mono impulse into L and R separately with distinct known FIRs and check no crosstalk. Test different IRs with identical input, individual channel volume, zero/identity/no/invalid WAV.
2. Linked filters with independent states; verify frequency response, EQ five bands, shared parameter updates, no state leakage. Separate parameter control optional new feature, not necessary for historical coverage.
3. Fixed IR placement and fixed/dedicated slots for remaining effects per profile. No PRE/POST selector. Insert disabled/unavailable during true stereo; physical ports in use.
4. Save/recall both IR references and levels, use explicit channel metadata; one→two→one transition, audition cancellation, copy preset, short/long/invalid WAV, wrong sample rate/format. Preserve input files; no unbounded scans.
5. Stereo volume and controller transitions, MIDI PC and previous preset. Check gain law and headroom against reference; avoid double attenuation ambiguity. Determine physical L/R mapping via test tones.
6. Measure CPU worst-case and DTCM/stack/Flash after implementation; 1024 taps each, no simultaneous operation with other profiles. Adapt common DSP, do not copy firmware scaffolding. No build, sound or hardware tests performed in this audit.

## Актуальное решение о хранении IR
L/R ссылаются на существующие WAV в /Impulses или в папке пресета; не копировать при сохранении, одинаковый ресурс допустим для обоих каналов. Полные логические ссылки должны различать директории и одинаковые имена. Legacy fallback по пустому полю остаётся. Исторический copy workflow выше не переносится. Формат ссылки согласовать с CP100FX и библиотекой NAM. См. IR_BROWSER.md и LEGACY_PRESET_STORAGE.md.
