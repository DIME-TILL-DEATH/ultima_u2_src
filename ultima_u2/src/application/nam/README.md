# Ultima U2 — experimental NAM A2-Lite B16

First hardware bring-up: a kernel-only FP32 benchmark, NOT an audio effect.
Branch based on dev d1ca5ee9205d52ebf6402a0c6220cbd9bc1296db. Clock profile, bootloader, DMA, audio routing and presets unchanged.

## Source and license

Vendored TONE3000 nam-a2-engine, commit 3f774b07bef20fdd96aa9b20f77849d231ce059b:
https://github.com/tone-3000/nam-a2-engine/tree/3f774b07bef20fdd96aa9b20f77849d231ce059b/engines/cortex-m7/a2lite-b16
MIT notice in LICENSE.tone3000. The C engine is unmodified; local header defaults to 16 frames (upstream 64).
The upstream compiler-generated and hand-written Thumb-2 FPv5 paths are selected with NAM_M7_ASM.
No FP32 SIMD on Cortex-M7; integer fixed-point is a separate future experiment.

## Build and target test

From ultima_u2/src use the existing SDK/toolchain. Clean between every configuration (make does not track command-line flag changes):
```sh
make cleans
make alls NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1
```
If using existing IDE build wrappers, pass the same make variables. Check the linked MAP before flashing: all .dtcm_data/.dtcm_bss must fit 128 KiB; state/model/instance addresses must be inside 0x20000000..0x2001ffff for the all-DTCM configuration. Do not flash on linker overflow.
Use your existing app flashing workflow (no new bootloader). On reset the benchmark runs from main before init(), before audio DMA/RTOS start. Set breakpoint just after u2_nam_bench_run or inspect g_u2_nam_bench after it completes. Resume for original firmware. Do not single-step during timing. DWT must be running (existing _init enables it). No flash writes, no heap, no user model, no audio output from the benchmark.

Report version 1:
- status 2 = numerical synthetic checks passed, NOT real-time pass; 3 = numerical/overflow failure, 4 = timer unavailable.
- cpu_hz from RCC calculation, budget_cycles = cpu_hz / 3000 for 16 frames at 48 kHz. Verify actual clock separately.
- blocks = 3000, checked = 19, failed/nonfinite/cycle_overflow = 0 expected.
- max_cycles and over_budget: max is observed kernel-only cost including timer overhead; IRQ masked only around individual timed block, restored afterwards. No cache invalidation; not worst-case audio timing.
- mean_cycles / 16 = mean cycles/sample. For 240 MHz budget=80000 cycles/block. Aim for <=64000 max to reserve 20%, subject to full audio timing later.
- Compare three clean builds: ASM+all DTCM, ASM+history SRAM (NAM_BENCH_HISTORY_DTCM=0), C+all DTCM (NAM_BENCH_ASM=0).
- Default NAM_BENCH=0 leaves main/audio unchanged and benchmark storage absent; engine is unreferenced and should be GC'd by normal linker flags. Check MAP.
- Code initially in Flash (I-cache enabled by existing clock profile). Do not assume Daisy timings with ITCM code transfer directly.
- Synthetic deterministic weights/input and independent float64 Core-order oracle at 19 points, including ring wrap and long history; abs tolerance 5e-5. This is a bring-up smoke test only, not trained-model ESR validation. No real capture packaged. Need a trained-model oracle, linker review, ISR timing and safe model activation before audio integration.

## Next steps

Measure the configurations first. Then add trained model conversion/reference checks (reuse our SHARC project), opt-in mono audio path, full DMA deadline counters. Investigate calibrated INT16 weights / INT32 history and SMLAWB/T, then SMLAD pair packing where dynamic range allows. Do not change clock or mix precision until baseline established.

## Reproduce the synthetic oracle and host C smoke test

From this directory on a PC with Python 3 and a native GCC/Clang:

```sh
python3 test_nam_bench.py --host-test
# To regenerate the independent FP64 golden header:
python3 test_nam_bench.py --regenerate
```
The script checks the 19 baked values and compares all 48,000 samples of the native C engine against the independent chronological scalar model. It does not test the ARM assembly, target linker layout or DWT timing. Run separately from the firmware make; no extra target dependencies.
