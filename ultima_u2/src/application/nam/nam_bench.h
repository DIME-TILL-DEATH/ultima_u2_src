#ifndef U2_NAM_BENCH_H
#define U2_NAM_BENCH_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* status: 0 not run, 1 running, 2 synthetic checks pass, 3 fail, 4 DWT unavailable, 5 ITCM setup failed.
 * Read only after status >= 2. Kernel-only timing, before audio/RTOS start. */
typedef struct {
    uint32_t version, status, cpu_hz, block_frames, budget_cycles;
    uint32_t asm_enabled, history_dtcm, state_bytes, weights_bytes, instance_bytes;
    uint32_t state_address, weights_address, instance_address;
    uint32_t blocks, min_cycles, max_cycles, total_cycles, mean_cycles, over_budget;
    uint32_t checked, failed, nonfinite, cycle_overflow;
    float peak, max_abs_error;
    /* Version 2: appended fields; old field order unchanged. */
    uint32_t hot_code_itcm, fused_enabled;
    uint32_t k6_address, k15_address, head_address, process_address;
    uint32_t output_hash; /* rolling hash over FP32 words */
    /* Version 3: schedule experiment and explicit ITCM load diagnostics. */
    uint32_t scheduled_enabled, phase;
    uint32_t itcmcr_before, itcmcr_after, itcm_load_address, itcm_run_address, itcm_bytes;
    uint32_t itcm_mismatch_before, itcm_mismatch_after;
    uint32_t itcm_flash_hash, itcm_ram_hash;
    /* Version 4: independent optimization flags and full replay comparison. */
    uint32_t pipelined_enabled, folded_enabled, reference_hash, compared_samples;
    float reference_max_abs_error, reference_esr;
    /* Version 5: B16 regular-layer tile width; first folded layer stays T4. */
    uint32_t tile_frames, t8_layers_per_block;
} u2_nam_bench_report_t;
extern volatile u2_nam_bench_report_t g_u2_nam_bench;
void u2_nam_bench_run(uint32_t cpu_hz);
#ifdef __cplusplus
}
#endif
#endif
