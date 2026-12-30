# Ultima U2 — NAM A2-Lite FP32 engine

**Frozen hardware-validated algorithm: Scheduled Flash + DTCM + Fold + T4.** Experimental porting, optimization and standalone listening stage closed 2026-12-30. This directory is a library, not a running effect in the normal firmware. Production integration is separate.

## Source and build

MIT-licensed [TONE3000 nam-a2-engine, commit 3f774b07](https://github.com/tone-3000/nam-a2-engine/tree/3f774b07bef20fdd96aa9b20f77849d231ce059b/engines/cortex-m7/a2lite-b16). Keep LICENSE.tone3000. Cortex-M7 FPv5 Thumb-2, -O2 (normal application makefile). Only scheduled four-frame convolution tiles, folded first layer, and short-block/scalar tails remain; the head FIR retains its original eight-frame C tile. Both ASM tile headers are unchanged from the successful hardware-tested revision. No experimental flags or targets, baked-in weights, or diagnostic buffers. API version 3 fixes B16 and folded layout; the diagnostic fold_active member was removed (expected ARM32 size unchanged due to alignment). Do not mix previous ABI objects.

## Model / API contract

- Mono input/output, nominal 48 kHz, max 16 frames/call, preferably exactly 16. A2-Lite WaveNet, 3 channels, 23 layers (21 K6, 2 K15), LeakyReLU slope .01, 16-tap 3-to-1 head. NAM 0.7.0 SlimmableContainer Lite max_value=0.5; 1871 raw FP32 weights in Core order. Caller validates topology and sample rate; no JSON parser or Full support.
- Caller owns state (84808 bytes), packed weights (7488), instance (1216 expected ARM32), all in DTCM, aligned 32 bytes. Total 93512 bytes before inter-object padding and stack. Hot code Flash + I-cache. No static history allocation or automatic memory placement in core.
- Load with nam_a2lite_load_weights (0 success, -1 wrong count), nam_a2lite_init, nam_a2lite_prewarm outside callback. For switching, stop/mute and synchronize engine ownership, load/pack, nam_a2lite_set_weights, nam_a2lite_reset and prewarm. Do not modify active weights/history concurrently. Prewarm equivalent 6347 silent frames. No gain normalization, IR, resampling, clipping.
- Folding computes W'[k,i]=sum_j W[k,j,i]*R[j] in double then stores FP32. Residual still uses original rechannel product. First conv 54 -> 18 MAC/sample, whole network 1722 -> 1686 MAC/sample. Existing ring allocation intentionally unchanged. Fused activation/head/residual, scheduled loads and bulk mirror copies retained.

## Accepted hardware results (before cleanup)

240 MHz reported, B16, nominal 48 kHz, synthetic 3000 blocks: mean 57014, observed max 58210 cycles; 3563.41 mean cycles/sample, 72.76% nominal peak budget. Original ASM max 64664, C max 78366. At 264 MHz projected peak 66.15%; no full audio qualification at that frequency. Goal 50–60% not met; optimization deliberately ended.

| Real capture | Max absolute error vs independent FP64 | ESR (dB) |
|---|---:|---:|
| UBER.BLUE Clean DI | 2.24e-7 | -129.45 |
| Soldano SLO-100 Crunch DI | 5.66e-7 | -121.20 |
| Peavey 5150 full rig with cab | 5.89e-6 | -109.07 |

All 144000 samples passed tolerance. Standalone live guitar listening: 2046673 RX blocks (~11 min 24 s), 5 model switches, no faults, missed DMA events, SAI overruns or TX window errors, subjective stable sound/no clicks. Last C-handler 58562 cycles, not a maximum. One diagnostic FIFO flag; actual LRCLK still to verify. Full history and limitations in VALIDATION.md.

## Optimization decisions — do not repeat

| Variant | Mean cycles | Max cycles | Decision |
|---|---:|---:|---|
| C, DTCM | 76990 | 78366 | Rejected: slower |
| Original ASM, SRAM history | 67800 | 69346 | Rejected: slower than DTCM |
| Original ASM, DTCM | 63314 | 64664 | Superseded |
| Fused Flash | 59095 | 60527 | Retained within scheduled kernel |
| Fused ITCM | 58961 | 60405 | Rejected: negligible gain for scarce ITCM |
| Scheduled Flash | 57845 | 58913 | Retained |
| Scheduled ITCM | 57862 | 58842 | Rejected: negligible gain, 11288 bytes ITCM |
| Scheduled + Fold T4 | 57014 | 58210 | **Selected** |
| Scheduled + Pipe | 62564 | 63745 | Rejected: +8.16% mean vs Scheduled |
| Scheduled + Pipe + Fold | 61724 | 63031 | Rejected |
| Scheduled + Fold T8 | 58506 | 59465 | Rejected: +2.62% mean vs T4 Fold |

All at reported 240 MHz; compare matching configurations. Pipeline increased instruction count and likely FPU/load interlocks. T8 increased strided gathers/register pressure. Both numerically correct but slower. ITCM initially HardFaulted due to uninitialized contents; explicit copy verified on hardware but negligible speed benefit. Do not revisit these variants absent materially different hardware or algorithm. Fixed-point, head-FIR redesign and other untested optimizations were not selected for this stage.

## ITCM and integration

Canonical SDK ld_flash.m4 and generated Ultima linker script retain __nam_itcm_load__, __nam_itcm_run__, __nam_itcm_end__ from LOADADDR/ADDR/SIZEOF. The checked explicit copy helper is in SDK_embedded/libs/common/arch/stm32f7/itcm_load.h; call from Flash before executing copied ITCM code and prevent IRQ execution of ITCM during copying. No automatic startup change; Flash NAM does not need it. Normal firmware does not yet instantiate NAM or route audio through it. Future integration: DTCM/FX memory sharing, full-chain timing, model storage/presets, app protocol, actual audio clock verification. Controlled official Core render/ABX remains unperformed, not a blocker for closing this stage. Historical test code and reproducibility instructions are at [10620cc](https://github.com/DIME-TILL-DEATH/ultima_u2_src/tree/10620cc373af3653f580e5637eb11099aee8bfa7/ultima_u2/src/application/nam). Private fixtures not committed.
