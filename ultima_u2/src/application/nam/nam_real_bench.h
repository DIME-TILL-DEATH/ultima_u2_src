#ifndef U2_NAM_REAL_BENCH_H
#define U2_NAM_REAL_BENCH_H
#include <stdint.h>
/* Separate report from synthetic v5. Status: 0 not run, 1 running,
 * 2 numerical PASS, 3 numerical FAIL, 4 DWT unavailable, 5 fixture invalid.
 * phase: 1 validation, 2/4 prewarm, 3/5 timed passes, 6 finished.
 * All timings are isolated kernel-only; not DMA deadline qualification. */
#define U2_NAM_REAL_SEGMENTS 6
#define U2_NAM_REAL_METRICS 7 /* index 0 entire probe, 1..6 segments */
typedef struct {
    uint32_t blocks, min_cycles, mean_cycles, max_cycles, total_cycles;
    uint32_t over_budget, cycle_overflow, nonfinite, output_hash;
    float peak;
} u2_nam_real_variant_t;
typedef struct {
    uint32_t samples, sample_failures, nonfinite, different_bits;
    float max_abs_error, esr, reference_mean_square, error_mean_square;
} u2_nam_real_error_t;
typedef struct {
    uint32_t version, status, phase, model_id, cpu_hz, block_frames, budget_cycles;
    uint32_t samples, state_bytes, weights_bytes, instance_bytes;
    uint32_t input_crc, weights_crc, oracle_crc, folded_output_crc;
    uint32_t segment_end[U2_NAM_REAL_SEGMENTS];
    /* variant[0] folded, variant[1] nonfold, both Scheduled Flash T4. */
    u2_nam_real_variant_t variant[2];
    /* comparison[0] fold vs oracle, [1] nonfold vs oracle,
       [2] fold vs nonfold; second index 0 total, 1..6 probe segments.
       ESR is energy ratio; -1 means undefined (zero reference energy). */
    u2_nam_real_error_t comparison[3][U2_NAM_REAL_METRICS];
} u2_nam_real_report_t;
extern volatile u2_nam_real_report_t g_u2_nam_real;
extern float g_u2_nam_real_output[48000];
#endif
