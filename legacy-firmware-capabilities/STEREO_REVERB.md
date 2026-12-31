# Stereo Reverb (G10, G11, G12) — historical functional contract

R=amt_ultima_f7_reverb/src/application/ in ZIP. [AMT Stereo Reverb 1.02.01 (01/05/2020)](https://media.amtelectronics.ru/firmware-for-u-2/) lists seven types; R/gui.cc:292 shows Ver.1.02.01. Exact release binary equivalence untested. This is source-based specification, no current-code bug audit. Full original DSP archived [reference/spatial](reference/spatial/README.md).

## 1. Signal flow and new functionality
R/audio_process.cc:97–127, R/Reverb/reverb.cc:238–339. Separate ADC L/R → 16-bit float format predelay rings per channel (vcs2ht/vch2st in fpv4-sp-d16-instr.h:26,43) → independent HPF/LPF state/shared settings → input level/fade → algorithm (Gold comb/allpass or stereo networks) → wet*tail*freeze gain → DAC L/R. In archived dedicated audio_process, no explicit direct dry summing or master gain at output; proc_run false suppresses new processing but no proven digital dry path. Do not equate this with a required wet-only user mode: final common effect/graph should specify dry mix and bypass; preserve existing mono→stereo Reverb/ER and add true stereo input variant. Stereo paths mostly independent state with distinct L/R timings/weights (no requirement to crossmix inputs). Separate buffers remain distinct even under linked controls.
- eff_list contains Stereo Delay label, but audio_process dispatches only rev_out; not evidence of combined Delay/Reverb profile. Profiles switched, not simultaneous effects required.
- Fixed Reverb position per owner, no PRE/POST selector.

## 2. Seven modes
| Raw r_typ | UI | DSP / primary reference | Freeze UI |
|---|---|---|---|
| 0 | Gold Verb | R/Reverb/reverb.cc:122–229,250–274: 8 parallel comb + 4 serial allpass per channel, input modulated short delay, distinct lengths | yes, explicit feedback hold |
| 1 | Hall | hall.cc:59+, reverb_.cc:42–64; diffusers, modulated delay networks, damped feedback & weighted taps | yes, max time + gate |
| 2 | Room | room.cc:59+; separate tap/delay plan, damped feedback | yes, max time + gate |
| 3 | Plate | plate.cc:57+; separate tap plan, diffusers and feedback | yes, max time + gate |
| 4 | Spring | spring.cc:14–205; fixed address network, seven time-dependent coefficients, input ×10 | no |
| 5 | Gate | reverse.cc:12–27,61+; gated-shaped weighted taps | no |
| 6 | Reverse | same reve() with different tap offsets and weights; ascending weighting, not reverse PCM playback | no |

Hall/Room/Plate/Spring/Gate/Reverse exist in snapshot mono family; preserve stereo variant and historical voicing without requiring exact replacement of refactored shared modules. Gold Verb **is a different algorithm from Early Reflections** (snapshot type 0 early1); preserve both algorithm types in the unified feature catalog, mapping by semantic IDs not raw r_typ. Dedicated stereo archive omits Early Reflections as selectable Reverb type, but Delay ER exists separately. Gate/Reverse share reve(), with mode-specific feedback/pre-filter and weighting. Reverse taps [.094488,.19685,.346457,.503937] vs Gate [.503937,.299213,.19685,.299213] (reverse.cc:109–129), different offset arrays (lines9–10,25–26). This creates reverse-like envelope, not backwards audio buffer algorithm.

## 3. Gold Verb (G11) candidate DSP
R/Reverb/reverb.cc:9–22,122–229,250–274.
- Comb tuning [1116,1188,1277,1356,1422,1491,1557,1617]; allpass [225,341,441,556]. Two banks; right lengths get +23 for indices i>REV_COMBS or REV_APS (note first right element excluded by strict >). Lengths scaled by roomsize and fSAMPLE_RATE/24000, min10, rounded. setroomsize maps incoming 24..80 to exponent (size-64)/64, positive ×2, pow(10,exponent). This is algorithmic size, not meters.
- settime: t=pow(60,Ptime/127)-.97, range .03..59.03 in internal time expression. Negative comb feedback = -exp(comblen/fSAMPLE_RATE*ln(.001)/t). **fSAMPLE_RATE=24000 in source, while SAI config matches 48k nominal other firmware; actual decay seconds not established.** Use measured RT60 and explicit Fs when porting. Don't claim 59s calibrated physical time.
- Damp: setlohidamp input mapped 0..115 by raw^.2, clamps below 64 to 64; lohifb=((Plohidamp-64)/64.1)^2 if nonzero. Per-comb one-pole smoothing in feedback. Eight comb outputs sum, four serial allpass using .7 coefficient. Detune input modulates short 256 float buffers L/R with complementary triangle phase, interpolation (rev.cc:252–273); distinct state. Gold diffusion control hidden in UI.
- Original core (R/Reverb/reverb.cc:205–229):
```cpp
inline void processmono (int ch)
{
    float fbout;
    outbuf[ch] = 0.0f;
    for (int j = REV_COMBS * ch; j < REV_COMBS * (ch + 1); j++)
    {
        int ck = combk[j];
        float out = comb[j][ck];
        if(freez_fl_fb)fbout = -out;
        else fbout = out * combfb[j];
        fbout = fbout * (1.0f - lohifb) + (lpcomb[j] * lohifb);
        lpcomb[j] = fbout;
        comb[j][ck] = inputbuf + fbout;
        outbuf[ch] += out;
        if ((++ck) >= comblen[j])ck = 0;
        combk[j] = ck;
    }
    for (int j = REV_APS * ch; j < REV_APS * (1 + ch); j++)
    {
        float tmp = ap[j][apk[j]];
        ap[j][apk[j]] = 0.7f * tmp + outbuf[ch];
        outbuf[ch] = (tmp - 0.7f * ap[j][apk[j]]);
        if ((++apk[j]) >= aplen[j])apk[j] = 0;
    }
}
```
Original formatting normalized. Candidate isolate Gold as new shared algorithm supporting mono input distribution or true stereo. State/roomsize/decay, damping, detune and Freeze explicit. Check comb lengths vs capacities, polarity, RT60 and stability, particularly Freeze damping.

## 4. Shared parameters
R/gui.h:11–19, gui.cc:64–67,98–119,570–743, R/init.cc:821+ prog_init, Reverb/reverb.cc:359–375. Historical raw v; defaults as supplied; don't copy packed command IDs as ABI.
| Index | Label | Raw range | Default | DSP meaning |
|---|---|---|---|---|
| 0 eff_on | On | 0/1 | 0 | r_on_off input fade except Freeze mode |
| 2 r_vol | Volume | 0..127 | 41 | rv_wet=.1*v/127; unnormalized internal PCM scale |
| 3 r_typ | Type | 0..6 | 0 | Gold/Hall/Room/Plate/Spring/Gate/Reverse |
| 4 r_time | Time | 0..127 | 60 | Gold formula above; Hall/Room/Plate rev_time=1.00242937*(v/127)^.4 for v>0; Spring spring_tim(v); Gate/Reverse UI disabled |
| 5 r_size | Size | 0..127 | 60 | Gold roomsize input int 24+56*sqrt(v/127); input level=(Proomsize-24)*1.5/80+.5; other rev_n=.3+.99*(v/127)^2, rescales address plans; Spring hidden |
| 6 r_dump | Damp | 0..127 | 0 | Gold setlohidamp as above; others filt_fed1=1-v/127, filt_fed2=v/127; Spring hidden |
| 7 r_lp | LPF | 0..127 | 0 | 1000+19000*((127-v)/127)^2 Hz coefficient target |
| 8 r_hp | HPF | 0..127 | 0 | 20+980*(v/127)^2 Hz coefficient target |
| 9 r_det | Detune | 0..127 | 30 | phase increment=.0000001+.00005*v/127; Gold triangle cycle length1, network phase cycle length2. Spring/Gate/Reverse hidden |
| 10 r_diff | Diffus | 0..127 | 0 | rev_diff=.7*(1-v/127), Gold/Spring hidden |
| 11 r_pre | PreDL | 0..127 | 0 | 18094*v/127 samples, max ~376.96 ms nominal 48k |
| 12 r_tail | Tail | 0/1 | 0 | UI On when 0; Off when 1 (clear + fast fade) |
| 13 r_freez | Freeze | 0/1 | 0 | changes FS behavior; only types 0..3 |
| 45 fsw_typ | SW Type | 0/1 | 0 | Latching/Momentary, only Freeze enabled |

HPF/LPF always called on wet input (reverb.cc:248–249), unlike D zero bypass; coefficients computed with w=2*24000 (340–357); target cutoff values are internal converter, actual response verify at Fs. No predelay feedback or no-predelay control in dedicated UI; existing mono Reverb has them, not remove. Time/size changes recompute/clear large buffers, verify transitions. Spring time specific 7 coefficients (spring.cc:14–23); complete source saved. Gate/Reverse time hidden, Size/Damp/LPF/HPF/Diffus/PreDL active. Historic Dry/Wet volume conventions differ from mono; do not copy .1 multiplier without scale comparison.

## 5. Freeze (G12) state and controls
R/gui.cc:630–743, R/init.cc:518–614,792–817, R/Reverb/reverb.cc:213,277–339. Freeze enable and switch type per preset; Gold/Hall/Room/Plate only, not Spring/Gate/Reverse. Freeze not itself an algorithm type; a state/command of Reverb.
- Freeze Off: normal FS toggles enable/r_on_off, wet input ramp. Tail raw0 retains natural decay, raw1 fast fade and cleanup.
- Freeze On, Momentary: FS press sets fs_but, sets time to raw127, freez_fl=freez_fl_fb=1; release clears freeze flags, restores stored r_time. Freeze On, Latching: short release toggles hold flags and time127/restored time. LED/display indicates HOLD/Freez. In latched hold, long press initiates wet fade/clears/reloads capture while held (foot_but_long_fl, freez_long_fl, freez_out_rel), then release resets long flags/re-enables held feedback (init.cc:558–567,812–816; reverb.cc:321–335). Treat long press recapture as historical behavior to validate, not guaranteed final gesture assignment.
- rev_out uses freez_out and outvolume ramps: when hold active normally input fades down while wet output fades up; when not held, input opens for capture and wet fades down then cleanup. When recapture long, feedback flag cleared and old tail fades then buffer cleanup, input and wet restore for capture. See exact source for transition flags. New controller mapping should expose semantic Hold/Release and optional Recapture; don't bind DSP to GPIO or old GUI flags.
- Gold has explicit feedback magnitude 1 while freez_fl_fb (negative sign; damping still applied). For Hall/Room/Plate their source networks do not read freez_fl_fb; hold primarily uses settime(127) → near-1 rev_time and input suppression. Thus **true indefinitely sustained Freeze for all four is NOT established**. Gold damping may also decay high frequencies. Preserve audible freeze feature and latching/momentary; decide infinite vs long decay, clipping/energy normalization, capture while held, release tails with owner/future tests. Avoid unbounded growth at 1.0024 internal feedback.
- Sample-based smoothing (typ .001/.01 per sample; freez_out_rel .0005 or .001). Do not prescribe old curve; ensure no click and no runaway when toggling. Preset load clears state and flags (gui.cc:175–207); no requirement for Freeze surviving profile change.
- EXP R/adc.cc:82–98: three min/max mappings RV Volume, RV Time, RV Detune; bounds both zero disables; interaction Time during Freeze needs explicit priority (historical converter can be called while held). External A Direct/Inverse/MIDI; common PC/preset navigation. /%2/preset_rev.ult 128B (two names + params), 49 presets; don't impose binary format on new firmware.

## 6. Resource sharing and reuse
R/Reverb/reverb.cc:15–43,105–120, R/Reverb/reverb_.h:4, init.h:12. 
- predelay two uint16[18096] = 72384 B DTCM.
- comb float[16][5262] = 336768 B normal RAM, aliases memrev/memrev1 each 42096 floats for other six networks (not extra allocation).
- allpass float[8][1817] = 58144 B DTCM; DTCM subtotal 130528 B ≈127.47 KiB (very close to nominal 128 KiB region of snapshot, without other allocations).
- detune float[256]×2 = 2048 B ITCM; total major arrays 469344 B ≈458.34 KiB, not including filter states, metadata, stack or other code. Historical nominal block_samples=1, same SAI config as Delay; actual sample rate, CPU and linker map untested.
- Modes mutually exclusive; allocate state according to selected profile/mode, memory reuse across profiles only; no requirement to run all seven or Delay concurrently. Resource measurement on post-refactor build mandatory.
- Full original DSP files stored in [reverb-original.tar.gz](reference/spatial/reverb-original.tar.gz), including DSP_inst.h low-level dual-memory op helpers, reverb.cc Gold/front end, reverb_.cc/h dispatcher and stereo network API, hall/room/plate/spring/reverse.cc, fpv4-sp-d16-instr.h target conversion. Candidate adapt Gold, freeze controller and stereo variants; other types may use shared refactored kernels with explicit dual states. Preserve tables and coefficients for comparison, do not directly couple to old globals or memory aliases. Confirm rights/license before copying to production.
- Acceptance: impulse tests independent channels and stereo response for all seven, Gold distinct from ER, actual RT60 and frequency decay, predelay timing, room size/detune, Gate vs Reverse envelope, Spring character, output/dry/bypass, Freeze capture/hold/release (both SW modes), long recapture, disabled modes, long-held energy/headroom, EXP interactions, tail on/off, save/recall, worst-case CPU/RAM, transitions without clicks. Need audition and hardware tests, not performed. Historical code evidence does not establish exact published binary behavior.
