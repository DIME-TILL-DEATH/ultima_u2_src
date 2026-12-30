# Ultima U2 — experimental NAM A2-Lite B16

First hardware bring-up: a kernel-only FP32 benchmark, NOT an audio effect.
Branch based on dev d1ca5ee9205d52ebf6402a0c6220cbd9bc1296db. Default 240 MHz clock profile values, bootloader, DMA, audio routing and presets unchanged. Experimental 264 MHz profile selectable for isolated benchmarks only.

## Source and license

Vendored TONE3000 nam-a2-engine, commit 3f774b07bef20fdd96aa9b20f77849d231ce059b:
https://github.com/tone-3000/nam-a2-engine/tree/3f774b07bef20fdd96aa9b20f77849d231ce059b/engines/cortex-m7/a2lite-b16
MIT notice in LICENSE.tone3000. The C engine is unmodified; local header defaults to 16 frames (upstream 64).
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

Eclipse CDT: all seven NAM targets are registered in the tracked `ultima_u2/.cproject` (Build Targets under the project root), with the same Gnu Make Builder settings as `./alls`. Pull the branch and refresh the project (F5); if CDT retains its cached target list, close/reopen the project or restart Eclipse. Double-click one target to clean and build. Existing four targets are preserved. `.settings/` remains ignored. For a manually created target, use the exact name from the table as both the displayed name and make goal at the project root. For CLI: `make nam_asm_dtcm`. Use `make nam_normal` to restore the normal build instead of incremental alls after a benchmark. Check the linked MAP before flashing: all .dtcm_data/.dtcm_bss must fit 128 KiB; state/model/instance addresses must be inside 0x20000000..0x2001ffff for the all-DTCM configuration. Do not flash on linker overflow.
Use your existing app flashing workflow (no new bootloader). On reset the benchmark runs as a standalone application at both 240 and 264 MHz. Only `main.cc`, `stdimpl.cc`, `nam/nam_a2lite.c` and `nam/nam_bench.c` are compiled from application; the existing SDK startup/runtime libraries and linker script remain unchanged. No normal init(), DMA/audio, GUI, USB, preset/FX storage or RTOS tasks are started. The application stays in a loop after publishing the report at either frequency. Set a breakpoint on the loop after `u2_nam_bench_run` or suspend after the test has finished; inspect `g_u2_nam_bench` via SWD (not USB). Restore the usual application with `nam_normal` and reflash. Do not single-step during timing. DWT must be running (existing _init enables it). No flash writes, no dynamic allocation by the benchmark, no user model, no audio output. SDK startup still initializes its normal heap; its existing SRAM pool is retained for now.

Report version 1:
- status 2 = numerical synthetic checks passed, NOT real-time pass; 3 = numerical/overflow failure, 4 = timer unavailable.
- cpu_hz from RCC calculation, budget_cycles = cpu_hz / 3000 for 16 frames at 48 kHz. Verify actual clock separately.
- blocks = 3000, checked = 19, failed/nonfinite/cycle_overflow = 0 expected.
- max_cycles and over_budget: max is observed kernel-only cost including timer overhead; IRQ masked only around individual timed block, restored afterwards. No cache invalidation; not worst-case audio timing.
- mean_cycles / 16 = mean cycles/sample. For 240 MHz budget=80000 cycles/block; for 264 MHz budget=88000. Aim for <=64000 max to reserve 20%, subject to full audio timing later.
- Compare three clean builds: ASM+all DTCM, ASM+history SRAM (NAM_BENCH_HISTORY_DTCM=0), C+all DTCM (NAM_BENCH_ASM=0).
- Default NAM_BENCH=0 restores all original application sources and excludes the benchmark and engine sources. `nam_normal` cleans with the normal source list (and explicitly removes NAM objects) before rebuilding. Check MAP.
- Code initially in Flash (I-cache enabled by existing clock profile). Do not assume Daisy timings with ITCM code transfer directly.
- Synthetic deterministic weights/input and independent float64 Core-order oracle at 19 points, including ring wrap and long history; abs tolerance 5e-5. This is a bring-up smoke test only, not trained-model ESR validation. No real capture packaged. Need a trained-model oracle, linker review, ISR timing and safe model activation before audio integration.

## Next steps

Measure the configurations first. Then add trained model conversion/reference checks (reuse our SHARC project), opt-in mono audio path, full DMA deadline counters. Investigate calibrated INT16 weights / INT32 history and SMLAWB/T, then SMLAD pair packing where dynamic range allows. Establish the 240 MHz baseline before trying the 264 MHz targets. Do not mix precision until baseline established.

## Reproduce the synthetic oracle and host C smoke test

From this directory on a PC with Python 3 and a native GCC/Clang:

```sh
python3 test_nam_bench.py --host-test
# To regenerate the independent FP64 golden header:
python3 test_nam_bench.py --regenerate
```
The script checks the 19 baked values and compares all 48,000 samples of the native C engine against the independent chronological scalar model. It does not test the ARM assembly, target linker layout or DWT timing. Run separately from the firmware make; no extra target dependencies.

## Experimental clock

The obsolete misnamed 216 MHz profile is renamed 240 MHz without changing register values. The broken inactive 300 MHz profile is replaced by 264 MHz: HSE 16 MHz, M=8, N=264, P=2, Q=11, VCO=528 MHz, nominal PLL48=48 MHz, AHB=/1, APB1=/8 (33 MHz), APB2=/4 (66 MHz), Flash wait_9, scale1/overdrive, caches enabled. VCO and HCLK exceed DS11532 ratings; PLL lock, Flash timing and numerical stability are unverified. PLLM also affects auxiliary PLL clocking, and the existing audio configuration assumes the old PLLM. 264 MHz is therefore compile-time restricted to the isolated NAM benchmark, which stops after the benchmark without calling normal init(). No USB/audio/RTOS operation is claimed. Keep SWD reset/recovery available; first test at 240 MHz, and recover using the normal profile if PLL startup hangs. The normal clock remains 240 MHz (itself already over specification). Bootloader unchanged.
