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
| nam_asm_dtcm | 240 | ASM | DTCM |
| nam_asm_sram | 240 | ASM | SRAM |
| nam_c_dtcm | 240 | C | DTCM |
| nam_asm_dtcm_264 | 264 | ASM | DTCM |
| nam_asm_sram_264 | 264 | ASM | SRAM |
| nam_c_dtcm_264 | 264 | C | DTCM |
| nam_normal | 240 | disabled | normal firmware |

Eclipse CDT: all NAM targets are registered in the tracked `ultima_u2/.cproject` (Build Targets under the project root), with the same Gnu Make Builder settings as `./alls`. Pull the branch and refresh the project (F5); if CDT retains its cached target list, close/reopen the project or restart Eclipse. Double-click one target to clean and build. Existing four targets are preserved. `.settings/` remains ignored. For a manually created target, use the exact name from the table as both the displayed name and make goal at the project root. For CLI: `make nam_asm_dtcm`. Use `make nam_normal` to restore the normal build instead of incremental alls after a benchmark. Check the linked MAP before flashing: all .dtcm_data/.dtcm_bss must fit 128 KiB; state/model/instance addresses must be inside 0x20000000..0x2001ffff for the all-DTCM configuration. Do not flash on linker overflow.
Use your existing app flashing workflow (no new bootloader). On reset the benchmark runs as a standalone application at both 240 and 264 MHz. Only `main.cc`, `stdimpl.cc`, `nam/nam_a2lite.c` and `nam/nam_bench.c` are compiled from application; the existing SDK startup/runtime libraries and linker script remain unchanged. No normal init(), DMA/audio, GUI, USB, preset/FX storage or RTOS tasks are started. The application stays in a loop after publishing the report at either frequency. Set a breakpoint on the loop after `u2_nam_bench_run` or suspend after the test has finished; inspect `g_u2_nam_bench` via SWD (not USB). Restore the usual application with `nam_normal` and reflash. Do not single-step during timing. DWT must be running (existing _init enables it). No flash writes, no dynamic allocation by the benchmark, no user model, no audio output. SDK startup still initializes its normal heap; its existing SRAM pool is retained for now.

Report version 2 (version 1 field order unchanged; new fields appended):
- status 2 = numerical synthetic checks passed, NOT real-time pass; 3 = numerical/overflow failure, 4 = timer unavailable.
- cpu_hz from RCC calculation, budget_cycles = cpu_hz / 3000 for 16 frames at 48 kHz. Verify actual clock separately.
- blocks = 3000, checked = 19, failed/nonfinite/cycle_overflow = 0 expected.
- max_cycles and over_budget: max is observed kernel-only cost including timer overhead; IRQ masked only around individual timed block, restored afterwards. No cache invalidation; not worst-case audio timing.
- mean_cycles / 16 = mean cycles/sample. For 240 MHz budget=80000 cycles/block; for 264 MHz budget=88000. Aim for <=64000 max to reserve 20%, subject to full audio timing later.
- Compare three clean builds: ASM+all DTCM, ASM+history SRAM (NAM_BENCH_HISTORY_DTCM=0), C+all DTCM (NAM_BENCH_ASM=0).
- Default NAM_BENCH=0 restores all original application sources and excludes the benchmark and engine sources. `nam_normal` cleans with the normal source list (and explicitly removes NAM objects) before rebuilding. Check MAP.
- Baseline code in Flash (I-cache enabled by existing clock profile). ITCM targets relocate only four hot functions; compare separately.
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

History in DTCM reduces mean cycles by 6.65% vs SRAM; ASM reduces mean cycles by 17.79% vs C with DTCM. ASM DTCM at 264 MHz changes mean cycles by +0.031% compared with 240 MHz. Owner elected not to run the two other 264 MHz variants; they are not measured. Keep all existing build targets.

Memory in every build: state=84808 B, weights=7488 B, instance=1120 B; total 93416 B (91.23 KiB, excluding alignment, staging and stack). All-DTCM builds: state=0x20000000, instance=0x20014B60, weights=0x20014FC0. Last exclusive byte of weights=0x20016D00, so the occupied span is 93440 B including padding, leaving 37632 B to the end of DTCM before other allocations. SRAM history build: state=0x20021DA0, instance=0x20000000, weights=0x20000460. These address ranges confirm the intended placement.

**Baseline conclusion:** FP32 A2-Lite B16 runs within the nominal 48 kHz isolated kernel budget on real F765 at both tested clocks, without changing model precision. At 240 MHz the observed peak narrowly exceeds the planned 80% target (64611 vs 64000); at 264 MHz there is 26.47% raw headroom (23296 cycles/block), or 5696 cycles below an 80% total budget. Do not equate this with available production effect capacity. At official 216 MHz the same observed 64611 cycles would imply 89.74% of the 72000-cycle budget, an extrapolation only. Normal firmware previously overflowed RAM when combined with the engine; full integration still needs a memory plan and paced DMA measurements.

## FP32 optimization round 1

Owner selected ASM FP32, 48 kHz, B16, DTCM weights/state. No quantization or clock change in this round. Target maximum observed kernel cost: 50–60% CPU (at 240 MHz: 40000–48000 cycles/block; at 264 MHz: 44000–52800). Existing baseline maximum is 64611/64704 respectively.

All four comparison goals below use 240 MHz, identical synthetic model, state, inputs, compiler optimization settings and DWT timing boundary. All are registered in Eclipse.

| Target | Code | Four-frame tile |
|---|---|---|
| nam_asm_dtcm | Flash | upstream baseline |
| nam_asm_dtcm_itcm | ITCM | upstream baseline |
| nam_asm_dtcm_fused | Flash | new fused tile |
| nam_asm_dtcm_fused_itcm | ITCM | new fused tile |

ITCM option relocates K6, K15, head and process into the existing executable `.itcm_data.nam_hot` (initialized ITCM section copied by startup). No linker region expansion. Check image.map, ITCM size (16 KiB), Thumb addresses in report; code address < 0x4000 after clearing bit 0. If link overflows, report map rather than changing ITCM size.

Fused option (`nam_u2_fused_tile.h`) retains the original FMA order and activation, with identical weight and history formats: loads 12 contiguous inputs per tap once via VLDMIA, reuses all three input channels, loads six weights together plus the last three, retains 12 activations in s0–s11 for head and residual, eliminates the intermediate act[] store/reload, and writes head/residual using VSTMIA. The final layer skips residual as before; split-ring tiles retain the scratch/scatter fallback. Scalar tails/prewarm remain original. These are experimental performance changes, not yet measured. Run all four at 240 MHz first; only the winner needs a 264 MHz retest.

New report fields: hot_code_itcm, fused_enabled, k6_address, k15_address, head_address, process_address, output_hash. The rolling 32-bit hash over all 48000 FP32 output words (seed 2166136261, xor word then multiply 16777619 modulo 2^32) is computed outside timed kernel calls. Re-run baseline once to obtain a comparison hash; matching hash is a strong smoke check, not a proof of bit equality or trained-model accuracy. Compare also 19 oracle points, peak, nonfinite, over_budget, min/mean/max_cycles. If any numerical difference appears, investigate before accepting speed improvements. All baseline sources remain selectable. ITCM/fused variants require target validation; no performance claim yet.

## Next steps

Measure the four FP32 configurations. Then use cycle profiling and inspect disassembly to select additional scheduling, address/mirror, head, first-layer folding and data placement improvements. Keep original numerical baseline. After performance tuning, test trained clean/crunch/high-gain models against an independent NAM reference with the same warmup and inputs; compare full output ESR, max error, weak signals, impulses, transients, silence and ring wraps. Finally perform paced DMA/audio tests, listening A/B with matched levels and latency, memory integration and peripheral clock qualification. Fixed-point deferred while FP32 can meet the target.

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
