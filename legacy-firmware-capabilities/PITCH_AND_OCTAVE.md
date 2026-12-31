# G14 Pitch Shifter и G17 Octaver — исторический аудит и будущие требования

Решение владельца: Pitch1 исследовать и довести до пригодной реализации, Octaver реализовать самостоятельно, не переносить незавершённый oct1. Только спецификация, не разработка. P=amt_ultima_f7_pitch1/src/application/, O=amt_ultima_f7_oct1/src/application/ в ZIP. Проект Pitch1 сам показывает Ver.test (P/gui.cc:249); опубликованный релиз не подтверждён. Полный оригинал DSP [reference/pitch](reference/pitch/README.md).

## 1. Подтверждённый тракт Pitch1
P/audio_process.cc:90–197: IN L → float normalize → smbPitchShift(pitch_val1,in_l,inp_sample) → clip*mute_mas → OUT L и OUT R с одинаковым processed mono сигналом. Не true stereo. Pitch volume реально применяется внутри overlap-add (P/smbPitchShift.cc:174), pitch_mute применяется и там, и в audio_process.cc:186–187. Нет цифрового смешивания dry/wet в этом прототипе. Параметр Direct управляет PC14/PC15, вероятно аппаратной маршрутизацией; точный электрический тракт без схемы/железа не установлен. GUI инвертирует label Direct: dir_on=0 показывает On, dir_on=1 Off (gui.cc:434–445). Не переносить raw GPIO и инверсию как новую спецификацию. Требуемые функции: pitch shift, gliss, volume, понятный direct/bypass, FS и EXP управление. Отдельный dry/wet и выбор mono→stereo — предложения, не исторические доказательства.

## 2. Интервалы и коэффициенты (P/gui.cc:59,71–72)
| Signed raw pitch_shift | Interval label | Semitones | Historical ratio |
|---:|---|---:|---:|
| -7 | Octave | -12 | .5 |
| -6 | Fifth | -7 | .6672 |
| -5 | Forth | -5 | .749 |
| -4 | Major third | -4 | .7935 |
| -3 | Minor third | -3 | .8404 |
| -2 | Major sec | -2 | .890699983 |
| -1 | Minor sec | -1 | .943599999 |
| 0 | Unison | 0 | 1 |
| 1 | Minor sec | +1 | 1.0591 |
| 2 | Major sec | +2 | 1.122 |
| 3 | Minor third | +3 | 1.189 |
| 4 | Major third | +4 | 1.2594 |
| 5 | Forth | +5 | 1.3344 |
| 6 | Fifth | +7 | 1.498 |
| 7 | Octave | +12 | 2 |

15 discrete positions, not all semitones. Raw -7..7 is an index, not semitone offset. Recommend new semantic semitone value and exact ratio 2^(n/12) if equal temperament intended; preserve listed intervals, full chromatic range is possible extension, not existing requirement. Old coefficient approximations documented to compare reference.

## 3. Parameters and control
P/gui.h:9–10; gui.cc:91–121,344–445,541–715; init.cc:715; adc.cc:95–131. P/prog_init+1 used by check_preset (gui.cc:231); first byte enable state stored separately. 
| Payload idx | Name | Raw / default | Semantics |
|---:|---|---|---|
| — (file byte 0) | fs_but | 0/1;0 | active latch persisted |
| 0 | Pitch | signed -7..7;0 | ratio from table |
| 1 | Gliss | 0..127;0 | d=0.1*((128-v)/128)^4+0.0005, per DSP block (live editor divisor sometimes127) |
| 2 | Gliss dir | 0/1/2;0 | On Off / On / Off (glide in both transitions, activation only, deactivation only) |
| 3 | Volume | 0..127;100 | pitch_volume=(v/127)^2 in parameter edit/load |
| 4 | Direct | 0/1;0 | raw0 UI On, raw1 UI Off; GPIO + pitch_mute |
| 5,6 | Pitch vol EXP low/high | u8 values;0,0 | both zero disables; expression min/max volume |
| 7 | Pitch EXP | 0/1;0 | pedal changes target pitch ratio from unity to preset interval |

FS press toggles latch, not momentary press/release by default (P/init.cc:472–515). On: fs_but=1, pitch_mute=1, then pitch_val1 moves to target. Off: fs_but=0, ratio tends to unity, pitch_mute becomes zero when unity reached if dir_on=0; raw dir_on=1 keeps processed unity signal. Gliss on/off selection uses condition on each transition; step d for positive interval, d/2 for negative, update once per block of 64. Target changes via EXP may change direction; old code bases branch on stored interval sign. No hard ms guarantee: d is ratio step, duration depends on interval, block rate and starting ratio. Recommend perceptually smooth bounded semitone ramp in future, time in explicit units; preserve activation/deactivation options, avoid clicks and overshoot. 
EXP pitch target ratio = 1+(R-1)*(adc_val/4096)^2 (P/adc.cc:100–104). Pitch-volume expression implementation uses adc_val/1024, interpolated raw cast to u8 then /4096, differs from squared base volume; ADC recalibration path also uses 127 vs startup4096. Treat those as experimental historical discrepancies, not requirements; new mapping must be consistent normalized endpoints, handle polarity and FS/EXP priority. Old Direct routing not confirmed electrically. Preset save/recall includes fs_but, two names and params, details LEGACY_PRESET_STORAGE.md.

## 4. DSP kernel, performance and blocks
P/init.h:9–10 block_samples=64, FFT_SIZE=1024. P/smbPitchShift.cc:12–60 osamp=16, hop N/osamp=64, periodic Hann w[n]=.5-.5*cos(2*pi*n/N); declared sampleRate=37000.0f. Hardware PLL differs from other historical 48k projects (P/init.cc:210–223 pll_sai_q_div2, config0x24004800; O and Delay div1, config0x24003100). Actual measured sample rate not available; do not assert 48k nor 37k exactly. Use target Fs as explicit parameter when adapting.
- Analysis: collect input FIFO, Hann window, CMSIS radix4 complex FFT 1024, magnitude*2, atan2 phase, phase difference minus expected bin phase advance, unwrap, instantaneous frequency estimate (P/smbPitchShift.cc:63–121).
- Remap positive bins: index=floor(k*ratio); sum magnitude at target bin, assign shifted true frequency (last bin wins if collision); synthesize phase with shifted frequency, phase accumulation, zero negative frequency bins, IFFT, window and overlap-add, hop output FIFO shift (124–183). This is a phase vocoder, not direct resampling. Polyphonic behavior possible in principle, quality not proven.
- FIFO algorithmic latency N-hop=960 samples = 20ms at 48k, ~25.95ms at declared 37k, before I/O, buffering, scheduling and actual attack smearing. 48k would require 750 FFT/IFFT pairs/s, 37k ~578.1 pairs/s. No CPU benchmark. High cost and latency relative to real-time guitar; compare candidate alternative algorithms before approving.
- Buffers DTCM: gInFIFO,gOutFIFO 2*N floats; six (N/2+1) arrays LastPhase/SumPhase/AnaFreq/AnaMagn/SynFreq/SynMagn → 5126 floats = 20504 B. Regular RAM: gFFTworksp[2N],gOutputAccum[2N],wind_[N] = 5120 floats=20480 B. Total 40984 B ≈40.02 KiB, excludes FFT tables/state/audio/stack. Other profiles need not be allocated simultaneously.

### Critical suitability blockers of the historical prototype (NOT issues in current firmware)
Original P/smbPitchShift.cc:129–134:
```cpp
for (k = 0; k <= fftFrameSize2; k++)
{
    index = k * pitchShift;
    gSynMagn[index] += gAnaMagn[k];
    gSynFreq[index] = gAnaFreq[k] * pitchShift;
}
```
gSynMagn and gSynFreq allocated only N/2+1=513; at ratio 2 index can reach1024. No bound check. For ANY upward shift some bins exceed Nyquist; memory write outside array is a blocker. Do not execute/copy this kernel unmodified. Proper bounded remap/discard out-of-band, anti-alias behavior, valid positive ratios; pitch_val1 starts 0 (audio_process.cc:39) rather than unity, so initial conditions/reset need explicit. Overlapping memcpy gInFIFO from shifted self (line182) must become safe shift/ring; accumulator move copies N floats only (line179), inspect cleanup/window normalization; no proven reset on preset change (gui.cc:83–126); no phase locking/transient handling or validated pitch quality. Multiple bins overwrite freq; choose remap/interpolation/phase strategy. FFT init per transform and all state global; isolate typed DSP state, make init/reset and Fs/hop explicit, pre-init FFT, profile cost, clamp target. The original source includes no clear license header, function/name suggest Bernsee-style implementation but provenance/license not established; verify rights before production reuse. Preserved only reference, not endorsed as production-ready. 
- Tests: unity gain/polarity/time alignment, single-tone pitch cents vs target, guitar/bass chords, upper frequency/Nyquist and boundary canaries, silence/reset/retrigger, transients, downward/upward octaves, gliss exact target and both directions, EXP endpoints and FS/Direct priority, end-to-end latency/CPU worst case, audio discontinuities, RAM, artifact listening; compare alternative low-latency approaches. Do not claim polyphonic quality until measured.

## 5. G17 Octaver — new implementation required
O/init.h:9 block_samples=4096, FFT_SIZE leftover 1024; O/audio_process.cc:112–135 decimates by picking in_l[i*2] into inp_sample[i] on half transfer or inp_sample[i+1] on other half; destinations overlap, then copies whole input array into out_sample and both DACs. No proven continuous pitch tracker, phase vocoder, interpolation, anti-alias or octave algorithm, no active gui.cc/fs_browser.cc. This experiment is not viable as effect. No original oct1 DSP archived as usable module. 
Future functional specification proposal (NOT approved exact features): octave down -12, up +12, optional -24; independent dry/sub/up mix; choose mono note tracking vs polyphonic pitch shifting, guitar and bass lowest notes, acceptable latency and tracking envelope. For mono suboctave consider robust note/fundamental detector + phase/frequency divider with hysteresis and smooth envelope, reject noisy/unvoiced input and manage attacks. For polyphonic octave use bounded validated pitch engine; compare time-domain/granular and spectral approach (quality/cost/latency); do not assume same Pitch1 kernel meets octave requirements. Decide whether one/two voices simultaneous, allowed slots and channel mode per profile, controls/EXP/bypass. 
Acceptance: octave accuracy for swept sine, low E bass and single guitar notes, tracking attacks/legato/decay, octave stability and dropouts, chord handling only if polyphonic claimed, dry/voice levels, alias rejection, noise/silence/reset, bypass no clicks, CPU/RAM and latency. Define targets with owner before implementation, no promise of chosen algorithm. Both G14/G17 remain future development; no source files added to build.
