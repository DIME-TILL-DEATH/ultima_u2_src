# NAM A2-Lite — archived experiment and validation record

**Historical record only.** This is the pre-cleanup documentation from [10620cc](https://github.com/DIME-TILL-DEATH/ultima_u2_src/tree/10620cc373af3653f580e5637eb11099aee8bfa7/ultima_u2/src/application/nam). Old build goals, test reports, experimental flags, local generators and next-step proposals below describe that revision and are NOT available in the cleaned project. For current API and decisions see README.md. Reproduce historical tests only from that exact revision. No new performance or hardware measurement is claimed after cleanup.

# Ultima U2 — experimental NAM A2-Lite B16

First hardware bring-up: a kernel-only FP32 benchmark, NOT an audio effect.
Branch based on dev d1ca5ee9205d52ebf6402a0c6220cbd9bc1296db. Default 240 MHz clock profile values, bootloader, DMA, audio routing and presets unchanged. Experimental 264 MHz profile selectable for isolated benchmarks only.

## Source and license

Vendored TONE3000 nam-a2-engine, commit 3f774b07bef20fdd96aa9b20f77849d231ce059b:
https://github.com/tone-3000/nam-a2-engine/tree/3f774b07bef20fdd96aa9b20f77849d231ce059b/engines/cortex-m7/a2lite-b16
MIT notice in LICENSE.tone3000. The upstream FP32 baseline remains available; local header defaults to 16 frames (upstream 64). Ultima U2 adds opt-in ITCM and fused tile experiments.
The upstream compiler-generated and hand-written Thumb-2 FPv5 paths are selected with NAM_M7_ASM.
No FP32 SIMD on Cortex-M7; integer fixed-point is a separate future experiment.

## Build and target test

From ultima_u2 (project root) or ultima_u2/src, use the existing SDK/toolchain. Each named target performs a clean and then builds with consistent flags, using the normal out/ ELF/HEX/BIN paths. Select one target at a time; save each result before rebuilding.

| Make target | MHz | Kernel | History |
|---|---:|---|---|
| nam_asm_dtcm | 240 | original ASM reference | DTCM |
| nam_asm_dtcm_sched | 240 | selected scheduled ASM | DTCM |
| nam_asm_dtcm_sched_itcm | 240 | scheduled ASM, ITCM diagnostic | DTCM |
| nam_asm_dtcm_fold | 240 | scheduled + first-layer folding | DTCM |
| nam_real_clean | 240 | frozen T4 Fold + Non-Fold, clean | DTCM |
| nam_real_crunch | 240 | frozen T4 Fold + Non-Fold, crunch | DTCM |
| nam_real_highgain | 240 | frozen T4 Fold + Non-Fold, high gain | DTCM |
| nam_listen | 240 | real audio, frozen T4 Fold, three captures | DTCM |
| nam_normal | 240 | disabled | normal firmware |

Eclipse CDT: all NAM targets are registered in the tracked `ultima_u2/.cproject` (Build Targets under the project root), with the same Gnu Make Builder settings as `./alls`. Pull the branch and refresh the project (F5); if CDT retains its cached target list, close/reopen the project or restart Eclipse. Double-click one target to clean and build. Existing four targets are preserved. `.settings/` remains ignored. For a manually created target, use the exact name from the table as both the displayed name and make goal at the project root. For CLI: `make nam_asm_dtcm`. Use `make nam_normal` to restore the normal build instead of incremental alls after a benchmark. Check the linked MAP before flashing: all .dtcm_data/.dtcm_bss must fit 128 KiB; state/model/instance addresses must be inside 0x20000000..0x2001ffff for the all-DTCM configuration. Do not flash on linker overflow.
Use your existing app flashing workflow (no new bootloader). On reset the benchmark runs as a standalone application at both 240 and 264 MHz. Only `main.cc`, `stdimpl.cc`, `nam/nam_a2lite.c` and `nam/nam_bench.c` are compiled from application; the existing SDK startup/runtime libraries remain unchanged; linker script exports the actual ITCM load address for the opt-in test. No normal init(), DMA/audio, GUI, USB, preset/FX storage or RTOS tasks are started. The application stays in a loop after publishing the report at either frequency. Set a breakpoint on the loop after `u2_nam_bench_run` or suspend after the test has finished; inspect `g_u2_nam_bench` via SWD (not USB). Restore the usual application with `nam_normal` and reflash. Do not single-step during timing. DWT must be running (existing _init enables it). No flash writes or dynamic allocation by the benchmark, no audio output. Synthetic targets do not load user models; trained targets use one private local fixture. SDK startup still initializes its normal heap; its existing SRAM pool is retained for now.

Report version 5 (v1–v4 field order unchanged; new fields appended):
- status 2 = numerical synthetic checks passed, NOT real-time pass; 3 = numerical/overflow failure, 4 = timer unavailable, 5 = ITCM setup/verification failed.
- cpu_hz from RCC calculation, budget_cycles = cpu_hz / 3000 for 16 frames at 48 kHz. Verify actual clock separately.
- blocks = 3000, checked = 19, failed/nonfinite/cycle_overflow = 0 expected.
- max_cycles and over_budget: max is observed kernel-only cost including timer overhead; IRQ masked only around individual timed block, restored afterwards. No cache invalidation; not worst-case audio timing.
- mean_cycles / 16 = mean cycles/sample. For 240 MHz budget=80000 cycles/block; for 264 MHz budget=88000. Aim for <=64000 max to reserve 20%, subject to full audio timing later.
- Compare original ASM and fused ASM with all data in DTCM. The historical SRAM/C tests are preserved below but their dedicated build goals are retired.
- Default NAM_BENCH=0 restores all original application sources and excludes the benchmark and engine sources. `nam_normal` cleans with the normal source list (and explicitly removes NAM objects) before rebuilding. Check MAP.
- Baseline code in Flash (I-cache enabled by existing clock profile). ITCM goals now use explicit verified load in the isolated benchmark.
- Synthetic deterministic weights/input and independent float64 Core-order oracle at 19 points, including ring wrap and long history; abs tolerance 5e-5. This is a bring-up smoke test only, not trained-model ESR validation. No real capture packaged. Need a trained-model oracle, linker review, ISR timing and safe model activation before audio integration.

## First real STM32F765 hardware results (owner report, 2026-12-30)

Firmware baseline: [711c934](https://github.com/DIME-TILL-DEATH/ultima_u2_src/commit/711c93446d6c7499449169d61ad076a1ffd454cc), isolated synthetic benchmark report version 1. Owner supplied the following four completed debugger reports. Clock values are RCC-derived, not independently measured. No other effects, normal audio DMA or GUI/USB/RTOS tasks running. The 3000 blocks represent 48000 samples of signal, processed unpaced. The following are observed results, not WCET or a long-duration overclock qualification.

| Target | CPU Hz | Budget/block | Min | Max | Total cycles | Mean (integer field) | Over budget |
|---|---:|---:|---:|---:|---:|---:|---:|
| nam_asm_dtcm | 240000000 | 80000 | 62371 | 64611 | 189882137 | 63294 | 0 |
| nam_asm_sram | 240000000 | 80000 | 66746 | 69346 | 203402795 | 67800 | 0 |
| nam_c_dtcm | 240000000 | 80000 | 76188 | 78366 | 230972589 | 76990 | 0 |
| nam_asm_dtcm_264 | 264000000 | 88000 | 62339 | 64704 | 189940663 | 63313 | 0 |

All reports: version=1, status=2, block_frames=16, blocks=3000, checked=19, failed=0, nonfinite=0, cycle_overflow=0, peak=0.0858652219, max_abs_error=3.91155481e-08. ASM flag 1/1/0/1 and history_dtcm 1/0/1/1 in table order. Matching reported peak/error is not proof of bit-exact equality across all samples. All 48000 outputs were checked for finiteness; 19 for numerical error against the synthetic FP64 oracle.

| Target | Mean cycles/sample (total / 48000) | Mean load | Observed peak load | Spare cycles/block at peak | Peak time, us |
|---|---:|---:|---:|---:|---:|
| nam_asm_dtcm | 3955.88 | 79.12% | 80.76% | 15389 | 269.21 |
| nam_asm_sram | 4237.56 | 84.75% | 86.68% | 10654 | 288.94 |
| nam_c_dtcm | 4811.93 | 96.24% | 97.96% | 1634 | 326.53 |
| nam_asm_dtcm_264 | 3957.10 | 71.95% | 73.53% | 23296 | 245.09 |

History in DTCM reduces mean cycles by 6.65% vs SRAM; ASM reduces mean cycles by 17.79% vs C with DTCM. ASM DTCM at 264 MHz changes mean cycles by +0.031% compared with 240 MHz. Owner elected not to run the two other 264 MHz variants; they are not measured. Historical build targets are recorded here; obsolete goals were retired after round 1.

Memory in every build: state=84808 B, weights=7488 B, instance=1120 B; total 93416 B (91.23 KiB, excluding alignment, staging and stack). All-DTCM builds: state=0x20000000, instance=0x20014B60, weights=0x20014FC0. Last exclusive byte of weights=0x20016D00, so the occupied span is 93440 B including padding, leaving 37632 B to the end of DTCM before other allocations. SRAM history build: state=0x20021DA0, instance=0x20000000, weights=0x20000460. These address ranges confirm the intended placement.

**Baseline conclusion:** FP32 A2-Lite B16 runs within the nominal 48 kHz isolated kernel budget on real F765 at both tested clocks, without changing model precision. At 240 MHz the observed peak narrowly exceeds the planned 80% target (64611 vs 64000); at 264 MHz there is 26.47% raw headroom (23296 cycles/block), or 5696 cycles below an 80% total budget. Do not equate this with available production effect capacity. At official 216 MHz the same observed 64611 cycles would imply 89.74% of the 72000-cycle budget, an extrapolation only. Normal firmware previously overflowed RAM when combined with the engine; full integration still needs a memory plan and paced DMA measurements.

## FP32 optimization round 1 (owner hardware report, 2026-12-30)

Firmware [0aacc02](https://github.com/DIME-TILL-DEATH/ultima_u2_src/commit/0aacc022581c327819bd0b64fa7a0b7f986ca496), report v2, 240 MHz, 16 samples/block, DTCM history/weights/instance, 3000 blocks, nominal budget 80000 cycles/block. Original and fused code in Flash. The fused tile retains all twelve activations in FP registers and uses grouped transfers; weight/history formats and FMA order are unchanged.

| Target | Min | Max | Total cycles | Mean (integer field) | Over budget | Hash |
|---|---:|---:|---:|---:|---:|---:|
| nam_asm_dtcm | 62353 | 64664 | 189943676 | 63314 | 0 | 1064828003 |
| nam_asm_dtcm_fused | 58029 | 60527 | 177285202 | 59095 | 0 | 1064828003 |

Both: version=2, status=2, cpu_hz=240000000, block_frames=16, budget_cycles=80000, asm_enabled=1, history_dtcm=1, state_bytes=84808, weights_bytes=7488, instance_bytes=1120, state_address=536870912, weights_address=536956864, instance_address=536955744, blocks=3000, checked=19, failed=0, nonfinite=0, cycle_overflow=0, peak=0.0858652219, max_abs_error=3.91155481e-08, hot_code_itcm=0. Baseline fused_enabled=0, addresses K6/K15/head/process=134223669/134220229/134219501/134226501; fused_enabled=1, addresses=134223509/134220229/134219501/134226153.

| Target | Mean cycles/sample | Mean load | Observed peak load |
|---|---:|---:|---:|
| original | 3957.16 | 79.14% | 80.83% |
| fused | 3693.44 | 73.87% | 75.66% |

Fused saves 6.66% mean cycles and 6.40% observed max cycles. Identical 32-bit rolling output hash and numerical metrics are strong evidence of matching synthetic output, not proof of bit equality or trained-model accuracy. Fused is the selected engine. Predicted (not measured) peak load at 264 MHz is 68.78%. Target at 264 MHz is 44000–52800 cycles/block (50–60%); still need to save 7727 cycles from the observed 60527 to reach 60%, assuming similar cycle counts.

### ITCM experiment: failed, goals retired

Both historical `nam_asm_dtcm_itcm` and `nam_asm_dtcm_fused_itcm` faulted. Owner reported stack trace: armv7e_m::hard_fault_exception_handler_c at 0x080067f6, EXC_RETURN 0xffffffe9, nam_la0_layer_k6 at 0x00000fb0, then 0x12345678. The last value equals the SDK RAM fill pattern (and may be an unwinder artifact). Actual fault cause is not confirmed without CFSR/HFSR, stacked PC/LR, ELF and memory dump. One likely startup issue: SDK `options.mk` enables `__ITCM_RAM__` only if `ITCM_RAM_SIZE` is defined; the F765 chip make stanza does not define it, while the app linker script declares the ITCM region and `stm32++.h::crt_init()` copies .itcm_data only under that define. Thus linked ITCM addresses do not by themselves establish that startup copied valid instructions. Also check ITCMCR and actual load address before retry. No SDK startup fix was attempted in round 1 cleanup; its named goals forced NAM_BENCH_ITCM=0. Round 2 below adds a verified local loader and restores the fused ITCM experiment.

### Active targets

After round 1, only four NAM targets remained in the root/src GNUmakefiles and Eclipse .cproject: original 240 MHz reference, fused 240 MHz, fused 264 MHz, and normal firmware. C/SRAM/old 264/ITCM named goals retired; historical source paths and measurement records preserved. Manual benchmark defaults to fused; reference target explicitly selects original. Normal build and original four CDT targets unchanged. Report v2 was unchanged, including output_hash. Round 2 restores only the useful ITCM comparison and adds scheduled targets.

## FP32 optimization round 2

Three new Eclipse/Make goals at 240 MHz: `nam_asm_dtcm_fused_itcm` (same round-1 fused kernel, explicit ITCM load), `nam_asm_dtcm_sched` (round-2 scheduling + bulk mirror in Flash), `nam_asm_dtcm_sched_itcm` (both changes). Baseline `nam_asm_dtcm_fused` remains unchanged mathematically, `nam_asm_dtcm_fused_264` remains for clock comparison. No extra C/SRAM variants. All use identical synthetic fixture and DWT timing boundary.

Scheduled tile: hoist foff load out of each tap loop, remove PLD on TCM history, load eight weights with VLDMIA and ninth into s24 after its first group is consumed, move integer pointer/loop update before final FMA group. Per-accumulator FMA order unchanged. Full four-frame tiles write the contiguous primary output span; after the layer completes, copy the low prefix to mirror and wrapped suffix to primary once. Non-multiple-of-four blocks use original mirror logic; scalar tails and prewarm unchanged. No weight/state size changes.

ITCM: symbols are defined in the canonical SDK template `SDK_embedded/scripts/ld/ld_flash.m4` inside the `ITCM_SRAM_SIZE` block and mirrored in the generated application `.ld`. SDK `cleans` removes the generated script, so editing only the `.ld` does not survive a named target clean/build. Linker symbol `__nam_itcm_load__ = LOADADDR(.itcm_data)` gives actual LMA; ADDR and SIZEOF define the entire runtime section including any linker-generated padding/stubs. Before any hot function call, benchmark validates bounds/Thumb addresses, sets ITCMCR.EN, explicitly copies each word from Flash to ITCM via register-addressed assembly (including VMA zero), synchronizes DSB/ISB and invalidates I-cache, then compares every word and hashes the two spans. No normal startup or clock modification. `status=5` on validation/copy mismatch. If a hardware fault still occurs inspect phase, ITCMCR, addresses, CFSR/HFSR and stacked PC/LR. `phase`: 1 report setup, 2 ITCM preparation, 3 fixture load/init, 4 prewarm, 5 timed blocks, 6 finished. `itcm_mismatch_before` can be nonzero (startup did not copy); `itcm_mismatch_after=0`, matching flash/ram hashes, and ITCMCR bit0=1 are required. The report's output_hash should remain 1064828003 for the synthetic fixture; check all usual metrics. Host-side structural checks: weight/FMA dependency trace identical for convolution and residual, 9540 combinations of valid ring write positions and complete-tile sizes tested against per-frame mirror logic. At implementation time, no complete ARM build or target execution had been performed. Owner hardware results follow.

### Round 2 hardware results (owner reports, 2026-12-30)

Firmware [663b1f3](https://github.com/DIME-TILL-DEATH/ultima_u2_src/commit/663b1f35ada58b8ef784795c74f7d165d0cd3597) includes the linker-template fix. All three new v3 tests completed on the owner's F765 board at RCC-reported 240 MHz, B16, DTCM data, 3000 blocks, nominal budget 80000 cycles/block. Same synthetic weights and input as round 1.

| Target | Min | Max | Total cycles | Mean (integer field) | Over budget | Hash |
|---|---:|---:|---:|---:|---:|---:|
| nam_asm_dtcm_sched | 57168 | 58913 | 173537561 | 57845 | 0 | 1064828003 |
| nam_asm_dtcm_fused_itcm | 57908 | 60405 | 176883417 | 58961 | 0 | 1064828003 |
| nam_asm_dtcm_sched_itcm | 57212 | 58842 | 173586695 | 57862 | 0 | 1064828003 |

All three: version=3, status=2, phase=6, cpu_hz=240000000, block_frames=16, budget_cycles=80000, asm_enabled=1, history_dtcm=1, fused_enabled=1, state_bytes=84808, weights_bytes=7488, instance_bytes=1120, state_address=536870912, weights_address=536956864, instance_address=536955744, blocks=3000, checked=19, failed=0, nonfinite=0, cycle_overflow=0, peak=0.0858652219, max_abs_error=3.91155481e-08. Scheduled flag 1/0/1 and ITCM flag 0/1/1 in table order.

| Diagnostic | Scheduled Flash | Fused ITCM | Scheduled ITCM |
|---|---:|---:|---:|
| k6_address | 134220229 | 4009 | 729 |
| k15_address | 134224773 | 729 | 5273 |
| head_address | 134219501 | 1 | 1 |
| process_address | 134229929 | 6653 | 10429 |
| itcmcr_before | 0 (not sampled) | 115 | 115 |
| itcmcr_after | 0 (not sampled) | 115 | 115 |
| itcm_load_address | 0 | 134251088 | 134251552 |
| itcm_run_address | 0 | 0 | 0 |
| itcm_bytes | 0 | 7504 | 11288 |
| itcm_mismatch_before | 0 | 1876 | 2637 |
| itcm_mismatch_after | 0 | 0 | 0 |
| itcm_flash_hash | 0 | 1116080273 | 1042675798 |
| itcm_ram_hash | 0 | 1116080273 | 1042675798 |

ITCMCR=0x73 before and after indicates ITCM was already enabled. Before explicit copying, 1876/1876 and 2637/2822 words differed from the Flash image. After copying all words match and both tests pass, strongly supporting missing/incorrect startup relocation as the previous fault cause. Thumb function addresses (including low bit) verify placement; head_address=1 means execution at address zero in Thumb state. ITCM fields are not sampled in Flash tests. The local loader is validated on this fixture, not a general SDK startup fix.

| Configuration | Mean cycles/sample | Mean CPU at 240 MHz | Observed peak CPU at 240 MHz | Projected peak CPU at 264 MHz |
|---|---:|---:|---:|---:|
| Original Flash (v2) | 3957.16 | 79.14% | 80.83% | 73.48% |
| Fused Flash (v2) | 3693.44 | 73.87% | 75.66% | 68.78% |
| Fused ITCM | 3685.07 | 73.70% | 75.51% | 68.64% |
| Scheduled Flash | 3615.37 | 72.31% | 73.64% | 66.95% |
| Scheduled ITCM | 3616.39 | 72.33% | 73.55% | 66.87% |

Scheduled Flash saves 2.11% mean and 2.67% maximum cycles compared with Fused Flash, 8.64% mean and 8.89% maximum compared with original v2 ASM. Fused ITCM saves about 0.23% mean and 0.20% maximum vs Fused Flash. Scheduled ITCM has about 0.028% higher mean and 0.12% lower observed max vs Scheduled Flash. These small differences do not establish a repeatable advantage or WCET bound. ITCM allocation is 45.8%/68.9% of 16 KiB, respectively.

Selected next optimization baseline: **Scheduled Flash + DTCM**, mean 57845 (integer report field), observed max 58913, hash 1064828003. Preserve ITCM experiment for eventual mixed audio workload/cache-pressure comparison. No goals or engine source changes in this measurement update. At 264 MHz the projected peak is 66.95%, requiring 6113 fewer cycles/block (10.38%) to reach 60%; the scheduled kernel has not yet been measured at 264 MHz. At 240 MHz, reaching 60% requires 10913 fewer cycles (18.52%). Preserve FP32 and per-accumulator ordering where possible; use full-waveform tests for any rounding changes. All measurements are isolated, warm-cache synthetic kernel tests with IRQ masked during each timed block, not production audio timing.

## FP32 optimization round 3

Selected Scheduled Flash + DTCM. Pipeline experiment preloads next tap pointer and weight groups using freed FP registers during current tap FMAs, K-1 steady iterations plus final drain, no tap overread. Per-output FMA order unchanged; expected synthetic hash 1064828003 (pipeline-only test checks it explicitly). Next weight groups use VLDMIA with writeback, while the next tap input load remains at the end of the steady iteration. Weight and input loads remain partly serialized; extra instructions and FPU interlocks may offset the gain. Symbolic instruction-dataflow checks for K6 and K15 matched the scheduled accumulator expressions and checked every tap/weight read for bounds. The folded tile's 72 FMA expressions (four frames) matched the mono convolution formula. These are structural checks, not full ARM execution. First-layer folding computes 18 coefficients in double once at bind, then rounds to FP32: W'[k,i]=sum_j W[k,j,i]*R[j]. Mono history reuses existing l0 allocation, original rechannel product retained in residual; original weight format unchanged. First-layer convolution 54 to 18 MAC/sample, saves 576 MAC/block; additional instance storage ~96 B (check report). Fold may change FP32 rounding and output hash. Fold diagnostic stores all 48000 samples in ordinary SRAM (192000 B) and replays original first layer after timing; compare reference_hash=1064828003, compared_samples=48000, reference_max_abs_error<=5e-5, reference_esr<=1e-8 (energy ratio, -80 dB). Phase 7 is untimed reference replay. This extra buffer is diagnostic only; check MAP before flashing, no production RAM claim. Timed boundary unchanged; output store outside timing can affect cache conditions. All three new goals use Flash and 240 MHz, independently selectable. Retired earlier fused-only named goals; source and historical reports preserved. Manual benchmark defaults to scheduled. At implementation time, target performance was unmeasured; owner hardware results follow.

### Round 3 hardware results (owner reports, 2026-12-30)

Firmware [4b44c7f](https://github.com/DIME-TILL-DEATH/ultima_u2_src/commit/4b44c7f9bca21c1f0a0b64c6a5ffce7c8982a2bf), report v4. All three tests ran successfully on F765 at RCC-reported 240 MHz, B16, Flash code and DTCM data, 3000 timed blocks, nominal budget 80000 cycles/block.

| Target | Min | Max | Total cycles | Mean (integer field) | Over budget | Hash |
|---|---:|---:|---:|---:|---:|---:|
| nam_asm_dtcm_fold | 56349 | 58210 | 171043689 | 57014 | 0 | 1064828003 |
| nam_asm_dtcm_pipe | 61906 | 63745 | 187692575 | 62564 | 0 | 1064828003 |
| nam_asm_dtcm_pipe_fold | 61000 | 63031 | 185172816 | 61724 | 0 | 1064828003 |

All three: version=4, status=2, phase=6, cpu_hz=240000000, block_frames=16, budget_cycles=80000, asm_enabled=1, history_dtcm=1, fused_enabled=1, scheduled_enabled=1, hot_code_itcm=0, state_bytes=84808, weights_bytes=7488, state_address=536870912, instance_address=536955744, blocks=3000, checked=19, failed=0, nonfinite=0, cycle_overflow=0, peak=0.0858652219, max_abs_error=3.91155481e-08. All ITCM diagnostics zero (not sampled).

| Diagnostic | Fold | Pipe | Pipe + Fold |
|---|---:|---:|---:|
| pipelined_enabled | 0 | 1 | 1 |
| folded_enabled | 1 | 0 | 1 |
| instance_bytes | 1216 | 1120 | 1216 |
| weights_address | 536956960 | 536956864 | 536956960 |
| k6_address | 134221213 | 134220229 | 134221213 |
| k15_address | 134227777 | 134224941 | 134227945 |
| head_address | 134220485 | 134219501 | 134220485 |
| process_address | 134232933 | 134230269 | 134233273 |
| reference_hash | 1064828003 | 0 | 1064828003 |
| compared_samples | 48000 | 0 | 48000 |
| reference_max_abs_error | 0 | 0 (not sampled) | 0 |
| reference_esr | 0 | 0 (not sampled) | 0 |

| Configuration | Mean cycles/sample | Mean cycle reduction vs scheduled | Peak CPU at 240 MHz | Projected peak CPU at 264 MHz |
|---|---:|---:|---:|---:|
| Scheduled Flash (v3) | 3615.37 | reference | 73.64% | 66.95% |
| Scheduled + Fold | 3563.41 | 1.44% | 72.76% | 66.15% |
| Scheduled + Pipe | 3910.26 | -8.16% | 79.68% | 72.44% |
| Scheduled + Pipe + Fold | 3857.77 | -6.70% | 78.79% | 71.63% |

**Recommended next baseline: Scheduled Flash + DTCM + Fold**, mean 57014 (integer report field), observed max 58210, hash 1064828003. Folding saves 703 peak cycles (1.19%) and 1.44% mean cycles vs scheduled. Both folding variants matched all 48000 reference samples exactly in this fixture; trained weights may introduce different FP32 rounding. Instance grew by 96 bytes, original history allocation retained. Diagnostic replay buffer remains 192000 bytes in ordinary SRAM, not required for production. The mono first-layer history could later save 296 bytes if physically resized and the nonfold reference fallback accommodated separately.

Reject the tested cross-tap pipeline schedule for performance: 8.16% more mean cycles and 8.20% more observed maximum cycles than scheduled. Correctness passed. Extra dynamic instructions (K6 290 vs 283, K15 713 vs 688 in the structural instruction-count model) and possible FPU/load interlocks are plausible explanations, not measured cycle attribution. Preserve experimental sources and reports; no build goal or source changes in this measurement-only commit.

At 264 MHz, projected fold peak is 66.15%; need 5410 fewer cycles/block (9.29%) to reach 60%. At 240 MHz need 10210 fewer cycles (17.54%). The folded engine has not yet been measured at 264 MHz. All results remain isolated warm-cache synthetic tests, not production audio timing or WCET.

## FP32 optimization round 4 — final optimization experiment for this stage

Owner requested T8 as the final optimization before real trained-model and listening tests. Baseline is Scheduled Flash + DTCM + Fold (T4, mean 57014, max 58210). `nam_asm_dtcm_t8` selects T8 for the 22 regular layers at B16 (two tiles per layer); first folded layer remains T4, prewarm, smaller blocks and nonfold reference replay remain T4. Each T8 tap uses 24 live accumulators, 3 weight registers and 4 input registers; each weight group is reused across eight frames. Grouped weight loads with writeback, strided input gathers in groups of four; no accumulator spills in the convolution loop. Post-convolution, the upper 12 accumulators are saved to 48-byte stack scratch while the lower 12 run through the verified scheduled postprocessing, then the upper half is restored and processed. Bulk ring mirrors remain one per layer. No persistent engine/weight/state size change. Extra load instructions and register pressure can outweigh the benefit; no hardware speed claim yet. Structural validation executed the actual T4/T8 inline-assembly instruction strings in a symbolic dataflow model for K6/K15, both tile offsets (0/8), and residual present/absent (8 cases). All head and residual expressions matched two consecutive T4 tiles, all reads were in bounds for the fixture. The symbolic dynamic instruction count (including visited local labels, excluding caller/compiler code; not cycles) for eight frames with residual is K6 824 -> 905, K15 1634 -> 1841. Grouped T4 input loads are cheaper in instruction count; real DWT measurements decide whether fewer tap loops/weight reads offset T8 gathers. No full ARM build or hardware test performed by the author.

Report v5 appends `tile_frames` (8 in T8 build, 4 otherwise) and `t8_layers_per_block` (22/0 for the B16 timed path). The existing full 48000-sample folding replay now disables T8 as well, so it compares the new T8+Fold output to T4 without folding; expected reference hash 1064828003 and previous zero error/ESR on this fixture. Timing excludes replay. T8 and fold flags are independent of historical pipe sources, but the T8 build rejects pipe. Both unsuccessful named Pipe goals retired in make/CDT, source retained. Manual benchmark defaults to scheduled fold T4. Compare T8 to the existing `nam_asm_dtcm_fold` measurement; repeat that target if compiler/code layout affects comparison. No clock or normal firmware changes.

### Round 4 hardware result (owner report, 2026-12-30)

Firmware [9a40050](https://github.com/DIME-TILL-DEATH/ultima_u2_src/commit/9a40050e2d325cf27ff37d96ff90d1669f3a8ab7), report v5, F765, RCC-reported 240 MHz, B16, 3000 timed blocks, nominal budget 80000 cycles/block.

| Target | Min | Max | Total cycles | Mean (integer field) | Over budget | Hash |
|---|---:|---:|---:|---:|---:|---:|
| nam_asm_dtcm_t8 | 57857 | 59465 | 175518456 | 58506 | 0 | 1064828003 |

Report: version=5, status=2, phase=6, cpu_hz=240000000, block_frames=16, budget_cycles=80000, asm_enabled=1, history_dtcm=1, state_bytes=84808, weights_bytes=7488, instance_bytes=1216, state_address=536870912, weights_address=536956960, instance_address=536955744, blocks=3000, checked=19, failed=0, nonfinite=0, cycle_overflow=0, peak=0.0858652219, max_abs_error=3.91155481e-08, hot_code_itcm=0, fused_enabled=1, scheduled_enabled=1, k6_address=134221213, k15_address=134229921, head_address=134220485, process_address=134235077, output_hash=1064828003, pipelined_enabled=0, folded_enabled=1, reference_hash=1064828003, compared_samples=48000, reference_max_abs_error=0, reference_esr=0, tile_frames=8, t8_layers_per_block=22. ITCM fields all zero (not sampled).

T8 is correct for the synthetic fixture but slower than T4 Fold: mean cycles +2.62%, observed maximum +2.16%; peak load 74.33% at 240 MHz, projected 67.57% at 264 MHz. Reject for the current stage. Strided gathers and additional instruction count are plausible causes, not measured cycle attribution.

**Frozen performance baseline for trained-model validation: Scheduled Flash + DTCM + Fold + T4** (nam_asm_dtcm_fold, owner round-3 report, 57014 mean / 58210 observed max, 3563.41 mean cycles/sample, output hash 1064828003). Persistent NAM storage: 84808 + 7488 + 1216 = 93512 bytes, excluding alignment and stack. Observed peak load 72.76% at 240 MHz; projected 66.15% at 264 MHz (not tested for this kernel). The desired 50–60% load has not been achieved. This is a deliberate end to kernel optimization for this stage, not a production deadline qualification. Peak cycles reduced 25.72% vs initial C and 9.98% vs original ASM v2. Retire T8 named build goal in both makefiles and Eclipse, retain source and flags for reproducibility. No kernel changes.

## Next steps

Kernel optimization is closed for this stage. Use the frozen T4 Fold baseline and retain T4 nonfold/independent references. Next phase: trained-model validation and listening. Select real A2-Lite captures (clean, crunch, high gain), verify 48 kHz architecture and raw weight ordering, preserve model provenance and capture gain. Generate an independent reference using the matching NAM Core version, with identical prewarm and input. Compare full-length output from the actual F765 kernel against the reference, with folded vs nonfold comparisons, ESR/max error, silence, weak signals, impulses, guitar DI and long-duration ring wraps. Then run paced audio DMA tests on the board, record output and perform level/latency-matched A/B listening. Do not equate synthetic exactness with trained-model equivalence. No model fixtures or audio-path changes in this commit. Treat folding as an FP32 rounding change and validate against the original. Retain the verified ITCM loader for mixed-workload cache-pressure tests. Keep original numerical baseline. After performance tuning, test trained clean/crunch/high-gain models against an independent NAM reference with the same warmup and inputs; compare full output ESR, max error, weak signals, impulses, transients, silence and ring wraps. Finally perform paced DMA/audio tests, listening A/B with matched levels and latency, memory integration and peripheral clock qualification. Fixed-point deferred while FP32 can meet the target.

## Trained-model regression (real profiles, no audio/DMA yet)

The owner provided NAMs.tar.xz. Three local Lite models selected: clean = No cab/[AMP] UBER.BLUE-Mar412-CLEAN Cookie - DI.nam (Lite gain 0.066412); crunch = No cab/Soldano SLO-100 Crunch di.nam (0.291324); highgain = With cab/Full Rig Peavey 5150 MXR Mesa OS SM57 - jp_is_out_of_tune.nam (0.816158). All 48 kHz, NAM 0.7.0 SlimmableContainer, max_value 0.5 WaveNet 1871 weights, exactly the 23-layer A2-Lite topology. Highgain includes cab, clean/crunch are DI amp captures. No automatic gain normalization.

Private weights and output vectors are not in Git. From the supplied nam_real_tests.zip, copy only the directory real_fixtures/ into this nam/ directory (ignored by Git). The bundle also includes exact selected Lite .nam, input and oracle raw little-endian FP32/WAV, manifest SHA256/CRC32, and prepare_real_tests.py for regeneration from the original owner archive (Python + NumPy). Each firmware selects exactly one model: ~391,484 bytes of const fixture data in Flash (input+oracle+weights), 192,000 bytes for the folded output in ordinary SRAM, same 93,512 bytes of persistent NAM data in DTCM as before. Inspect MAP; do not assume fit before actual link. Do not copy model files into tracked directories. Clean/build each goal separately; normal/synthetic targets need no private fixtures.

Run `nam_real_clean`, `nam_real_crunch`, `nam_real_highgain` at 240 MHz, B16. Each performs two measured 3000-block passes, Fold then Non-Fold, with reset + 6347-sample equivalent prewarm separately. Same 48000 exact input samples. Timed region is still only process() with IRQ masked. Input copy from Flash, checks, CRC and replay are outside timing. No audio I/O, no resampling, no cab IR, no effect processing. Read **g_u2_nam_real** (version 1, distinct from synthetic g_u2_nam_bench), after phase=6. Status 2 numerical pass, 3 fail, 4 timer, 5 fixture CRC/loader. variant[0]=fold, [1]=nonfold; comparison[0]=fold vs independent FP64 oracle, [1]=nonfold vs oracle, [2]=fold vs nonfold; second index 0 entire probe, 1..6 segments. CRC32 identifies fixture, hash identifies output. All comparisons over all samples. Provisional gates from the SHARC validation: abs(error) <= 1e-5 + 1e-4*abs(reference) for every sample; global ESR <= 1e-8 (-80 dB), finite, nonzero output, no timer overflow. Per-segment ESR may be undefined (-1 for exact zero reference energy), reported but not independently gated. Over_budget and cycle counts are reported separately; status 2 does not qualify audio deadlines.

| Segment | Frame range (end exclusive) | Purpose |
|---|---|---|
| silence | 0..4096 | Settled output/DC |
| impulses | 4096..12288 | Polarity, block boundaries, transient response |
| level steps | 12288..20480 | -60/-30/-12/-2 dBFS peak sine |
| chirp/multitone | 20480..28672 | Frequency response and nonlinear interaction |
| synthetic pluck | 28672..40960 | Harmonic attack and decay; not recorded DI |
| quiet decay | 40960..48000 | Quiet input decay and final silence |

Export the folded result with GDB after phase=6:
```
dump binary memory clean_mcu.f32 &g_u2_nam_real_output[0] &g_u2_nam_real_output[48000]
```
Use corresponding names for crunch/highgain. Exactly 192000 bytes per model. The archive's compare_outputs.py produces per-segment numerical metrics and a float32 WAV of the MCU output. The oracle was calculated independently in chronological Core weight order (FP64, weights rounded to FP32, 6347 zero prewarm); it matched the 19 existing synthetic golden points within 5e-13. **This is not execution of official NeuralAmpModelerCore.** The NumPy FP32 non-FMA comparison is a host sanity check only, not a Cortex-M7 result. Obtain official Core/plugin render of the same selected Lite .nam and probe.wav at 48 kHz, raw gains, no normalization, no IR, no resampling, exact latency/alignment, and compare separately with compare_outputs.py. Use a matching Core 0.7.0-compatible build (SHARC reference pinned 98e6836298529c130241c3a54fc990a2c841f3ec). For listening, provide a recorded guitar DI, run full signal through Core and target; apply the same external IR to clean/crunch only (never add a second cab to highgain). Level-match only the listening copies, not numerical fixtures. No target execution, official Core render or listening result yet.


Host fixture preparation on 2026-12-30: all three generated C headers were compiled with native C11 and their CRCs verified against the manifest. Input CRC32 0x81585cfb; weight/oracle CRCs: clean 0x6bd479a6/0x06f50a02, crunch 0x50543eb1/0x22e21aac, highgain 0x62a397d1/0x0ed1db31. NumPy FP32 vs independent FP64 host sanity check (max absolute error / ESR): clean 2.98e-7 / 1.75e-13; crunch 9.28e-7 / 1.31e-12; highgain 6.82e-6 / 2.21e-11; zero sample tolerance failures. Comparison script self-test with identical raw/WAV fixture passed. These checks do not compile or execute the firmware engine or official Core. The local bundle contains the generator and comparator; neither private weights nor generated signals are committed. Full ARM link, MAP, board output and official Core render remain to be verified.

### Trained-model MCU dump verification (owner files, 2026-12-30)

The owner supplied clean_mcu.f32, crunch_mcu.f32 and high_gain_mcu.f32 from the trained test phase. Each file was exactly 192000 bytes (48000 little-endian FP32 words); all samples finite. Compared on the host using the fixture bundle's compare_outputs.py, against the independently generated chronological FP64 oracle rounded to FP32, with no delay/gain/DC fitting. Oracle CRCs matched the manifest. The following CRCs are calculated from the supplied dumps, not independently confirmed against the MCU report's folded_output_crc.

| Model | Dump CRC32 | Max abs error | ESR | ESR dB | Error RMS dBFS | Sample failures |
|---|---|---:|---:|---:|---:|---:|
| Clean | 0xb55b0038 | 2.23517418e-7 | 1.13614914e-13 | -129.45 | -148.34 | 0 |
| Crunch | 0x11778c51 | 5.66244125e-7 | 7.58362807e-13 | -121.20 | -140.04 | 0 |
| High gain | 0x87266bbb | 5.89201227e-6 | 1.23816022e-11 | -109.07 | -124.74 | 0 |

All 144000 samples pass the predetermined absolute+relative tolerance, and all three global ESR values pass 1e-8. Output peaks: 0.554308414, 0.509155810, 0.657337010. No bit-exact equality to the FP64 oracle is required.

| Segment ESR (dB) | Clean | Crunch | High gain |
|---|---:|---:|---:|
| Silence | -75.26 | -90.51 | -90.98 |
| Impulses | -112.55 | -110.16 | -107.24 |
| Level steps | -128.82 | -120.01 | -111.77 |
| Chirp/multitone | -131.68 | -128.94 | -125.02 |
| Pluck | -130.15 | -118.77 | -111.83 |
| Quiet decay | -102.67 | -97.98 | -100.42 |

The clean silence ESR is worse than -80 dB because its reference energy is tiny; silence absolute max error is 3.42515705e-9, RMS error -169.31 dBFS, all samples pass. Per-segment ESR was diagnostic, not a gate. The worst high-gain sample is at frame 44250 (quiet decay), absolute error 5.89201227e-6. No normalization, clipping or gain adjustment applied to the comparison. Private host package contains matching 48 kHz mono float WAVs, unscaled differences, JSON reports, and probe WAV; not committed.

**Numerical comparison of the supplied target outputs against the independent oracle: PASS.** This does not establish a Fold/Non-Fold comparison for these trained models: the raw dumps contain only the exported output, not the nonfold samples, report, timing counters or fixture CRC fields. Collect g_u2_nam_real for each target (status, variant[0..1], comparison[0..2][0], CRCs); verify folded_output_crc matches the dump. Official NAM Core comparison, actual guitar DI, audio DMA/deadline/memory integration and listening remain open. No kernel changes.

## Standalone real-guitar listening firmware

Owner selected the frozen Scheduled Flash + DTCM + Fold + T4 algorithm and requested a live listening target, not more Fold/Non-Fold testing. `nam_listen` is separate from all synthetic/real regression goals and normal firmware. From the existing private real_fixtures/ directory run `python3 prepare_listen_weights.py` in this nam directory (or copy the supplied listen_weights.h into real_fixtures/). This creates a weight-only header with three exact 1871-FP32 captures (clean 0x6bd479a6, crunch 0x50543eb1, highgain 0x62a397d1), no test input/oracle arrays. The header is ignored; the generator is tracked. All three raw arrays are const in Flash (22452 bytes); load/pack only the selected model into a single DTCM weights/state/engine allocation, validate CRC at every load. No model content committed.

Build the Eclipse goal `nam_listen` after Pull/refresh; restore via `nam_normal`. Isolated application sources are nam_listen.cc, nam_a2lite.c and stdimpl.cc only; SDK startup and existing OLED driver/library retained. No RTOS tasks/scheduler, USB, filesystem, presets, external controls or legacy DSP effects. Existing 240 MHz RCC/PLLSAI, codec SPI6 register words, SAI1 A/B mode, 32-bit stereo framing, signed 24-bit left input and nominal 48 kHz B16 scaling are reused from init.cc and audio_process.cc. Analog overdrive disabled (PC2 set, same as normal preamp 0/1); existing bypass/LED GPIO defaults retained. No change to normal source or clock profile. Output NAM mono to both DAC channels, common fixed 0.5 digital gain (-6.02 dB) for listening headroom, linear fade only on transitions, saturation only at DAC limits; no soft clip, gain normalization, gate, EQ, cab IR or other effect. Clean/Crunch are raw DI amps; only High Gain has embedded cab. Use external cab monitoring for first two if wanted, not a second cab for the third.

Audio serviced directly in the existing RX DMA2 stream5 HT/TC interrupt (not the legacy DSP task), one engine call per completed 16-frame RX half. TX DMA2 stream1 uses four B16 blocks, writes slot (RX sequence + 3) modulo 4 rather than old two-half same-index write, giving an additional nominal block of scheduling margin (about 0.333 ms) for FIFO read-ahead. RX still two halves; TX 512 bytes, RX 256 bytes, both DTCM. Check HT/TC order, DMA errors, actual TX NDTR forward distance before copying a completed block, SAI over/underrun and elapsed DWT time. Fail closed: latch diagnostic fault, hold codec PDN low until reset. This is a new unqualified audio integration, not yet tested on hardware; exact TX/RX alignment and latency must be measured. Both DMA streams configured before enabling SAI B then A; codec release uses existing initialization words. No 264 MHz audio test.

OLED uses the existing SH1106 driver and font, a single line CLEAN UBER.BLUE / CRUNCH SLO-100 / HIGH GAIN 5150 CAB. Encoder TIM3 CC1 follows existing direction semantics, cycles 0/1/2. Model switch: ramp down over 128 frames, ISR acknowledges paused after last faded block, foreground validates/loads/resets/prewarms model, ISR queues zeros throughout, display updated then resume ramp. No long interrupt masking (only short atomic resume/codec release publication), no concurrent engine access, no multiple full model histories. Rapid turns coalesce; no flash erase/write. Fault display NAM AUDIO ERROR. Start with amplifier/monitor volume low.

Read `g_u2_nam_listen` via SWD after a listening run (halting debugger while audio is playing itself interrupts DMA service; reset before subsequent listening). Phase 2 playing, 3 muted switch, 4 fault; fault=0 expected. active_mode 0/1/2, requested_mode, switches, CRCs, min_irq_interval/max_irq_interval, min_tx_guard_words >=8, dma_errors/missed_events/tx_window_errors/sai_errors zero, per-mode blocks/min/max/sum kernel cycles and max_irq_cycles/over_budget, input_peak/nam_peak/dac_peak, ADC near clip/DAC clip and nonfinite. Kernel average = kernel_cycles_sum/blocks; budget 80000 at nominal 240 MHz/48 kHz. DWT IRQ timing starts at C handler entry and ends after TX copy, excluding final report stores, exception entry/exit and pre-entry latency; not a formal WCET proof. Guard check is a safety margin, not proof of DMA phase under all loads. No full ARM build or physical listening verified by author; check MAP, start low output volume and collect report after each model, rapid mode changes, sustained playing and silence. If fault occurs send full report including last flags/NDTR, do not resume without reset. Previous numerical dumps already passed, so do not repeat nonfold tests just to select algorithm.

### Listening startup watchdog fix (owner report, 2026-12-30)

First live target run on e555254: report v1 phase=4 fault=8, rx_blocks=5, silent_blocks=2, last_irq_cycle=1479842, min/max IRQ interval=80199/80250, last IRQ cycles=59165, DMA errors=0, FIFO flags=1, missed_events=0, TX window errors=0, SAI errors=0, last RX/TX flags=1024/3072, last TX NDTR=71, min TX guard=38 words, model load=471514 cycles. Three active blocks completed, final C-handler timing 73.96% of nominal budget. The single FIFO flag remains diagnostic; long-run stability is not established.

The v1 foreground expression cycles()-last_irq_cycle could read CYCCNT before an intervening RX ISR publishes a newer timestamp, producing a near-UINT32_MAX elapsed time and a false watchdog fault. This is a concrete race and a plausible explanation for the report, not yet hardware-confirmed. v2 explicitly reads last_irq_cycle first, then CYCCNT; a suspected timeout is rechecked with a short PRIMASK critical section before latching. Normal polling never masks IRQs; the 100 ms timeout and all other protections are unchanged. Unsigned elapsed arithmetic handles DWT wrap. New appended fields watchdog_now, watchdog_last_irq, watchdog_elapsed, watchdog_rx_flags, watchdog_tx_flags, watchdog_rx_ndtr, watchdog_tx_ndtr record a confirmed fault-8 snapshot (zero otherwise). OLED includes the numerical fault code. No kernel, model, clock, DMA layout, timing budget or target changes. Retry nam_listen with the same weights. Owner hardware verification follows.

### Live guitar listening validation (owner report, 2026-12-30)

Firmware [4d2c768](https://github.com/DIME-TILL-DEATH/ultima_u2_src/commit/4d2c76804b15d1e7b5aea616c7c5bc750053cb43), report v2. After the watchdog fix, the owner reports good sound, stable playback without clicks or other audible problems, and fast, clean model switching. This is a successful subjective live listening test, not a controlled level-matched Core ABX comparison.

| Parameter | Result |
|---|---:|
| phase / fault | 2 / 0 |
| cpu_hz / budget_cycles | 240000000 / 80000 |
| active_mode / requested_mode / paused | 2 / 2 / 0 |
| switches | 5 |
| rx_blocks / silent_blocks | 2046673 / 37 |
| last_irq_cycle | 1034070654 |
| min/max IRQ interval (cycles) | 80207 / 80288 |
| last IRQ cycles | 58562 |
| DMA errors / FIFO flag count | 0 / 1 |
| missed_events / tx_window_errors / sai_errors | 0 / 0 / 0 |
| last_rx_flags / last_tx_flags | 1024 / 3072 |
| last_tx_ndtr / min_tx_guard_words | 103 / 38 |
| last_load_cycles / max_load_cycles | 471836 / 472980 |
| state / instance / weights bytes | 84808 / 1216 / 7488 |
| RX / TX bytes | 256 / 512 |
| output_gain | 0.5 |

All seven watchdog snapshot fields are zero. Array contents weights_crc[3] and mode[3] were not expanded in the supplied report, so per-model peak/mean timing, clipping counts and full CRC values are not available. Successful model loads are gated by CRC in firmware.

Received 32746768 audio frames, of which 2046636 blocks ran NAM. Duration approximately 684 seconds (11 min 24 s) using measured IRQ intervals and RCC-reported clock, or 682.22 seconds at nominal 48 kHz. Last measured C-handler load 73.2025% of nominal budget, 21438 cycles remaining; not a maximum or formal WCET. Maximum model-load time 1.97075 ms at reported CPU clock, excluding fades and OLED update. Minimum TX guard 38 words (threshold 8). One nonfatal FIFO flag also appeared in the initial short test; startup origin is plausible but not proven. No further watchdog fault observed; this run validates the practical fix, not every possible ISR interleaving.

IRQ interval 80207..80288 cycles vs nominal 80000 suggests actual frame rate about 47828..47876 Hz if CPU clock is exactly 240 MHz. The inherited SAI clock profile and actual MCLK/LRCLK should be checked when qualifying production audio. No clock changes in this documentation update.

**Standalone NAM real-guitar listening: PASS (owner subjective assessment and observed DMA/SAI stability).** Retain frozen Scheduled Flash + DTCM + Fold + T4, B16, existing audio clock profile and all protections. No further kernel tuning or Fold/Non-Fold tests required for algorithm selection. Next stage is integration into normal Ultima U2 firmware: memory placement/reuse of existing effect buffers, full-chain timing with representative effects and UI traffic, NAM model storage/loading and preset/application controls. Official Core comparison and controlled recorded A/B remain unperformed. The standalone run does not qualify the full effects chain or establish maximum per-model CPU load. No source or build-target changes.

## Reproduce the synthetic oracle and host C smoke test

From this directory on a PC with Python 3 and a native GCC/Clang:

```sh
python3 test_nam_bench.py --host-test
# To regenerate the independent FP64 golden header:
python3 test_nam_bench.py --regenerate
```
The script checks the 19 baked values and compares all 48,000 samples of the native C engine against the independent chronological scalar model. It does not test the ARM assembly, target linker layout or DWT timing. Run separately from the firmware make; no extra target dependencies.

## Experimental clock

The obsolete misnamed 216 MHz profile is renamed 240 MHz without changing register values. The broken inactive 300 MHz profile is replaced by 264 MHz: HSE 16 MHz, M=8, N=264, P=2, Q=11, VCO=528 MHz, nominal PLL48=48 MHz, AHB=/1, APB1=/8 (33 MHz), APB2=/4 (66 MHz), Flash wait_9, scale1/overdrive, caches enabled. VCO and HCLK exceed DS11532 ratings; Initial PLL startup and synthetic calculation succeeded on the owner's board (see above); independent frequency measurement, sustained Flash timing and numerical stability remain unqualified. PLLM also affects auxiliary PLL clocking, and the existing audio configuration assumes the old PLLM. 264 MHz is therefore compile-time restricted to the isolated NAM benchmark, which stops after the benchmark without calling normal init(). No USB/audio/RTOS operation is claimed. Keep SWD reset/recovery available; first test at 240 MHz, and recover using the normal profile if PLL startup hangs. The normal clock remains 240 MHz (itself already over specification). Bootloader unchanged.
