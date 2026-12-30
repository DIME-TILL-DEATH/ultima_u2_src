#ifndef U2_NAM_LISTEN_H
#define U2_NAM_LISTEN_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* phase 1 startup, 2 playing, 3 muted model change, 4 latched fault.
 * mode 0 clean, 1 crunch, 2 high gain. Read via SWD after stopping playback.
 * fault 1 model CRC/loader, 2 DWT, 3 DMA transfer/direct-mode error,
 * 4 RX half ordering/lost event, 5 unsafe TX write window,
 * 6 deadline, 7 nonfinite NAM output, 8 no RX IRQ, 9 SAI over/underrun. */
typedef struct {
    uint32_t blocks, min_kernel_cycles, max_kernel_cycles;
    uint32_t max_irq_cycles, over_budget;
    uint64_t kernel_cycles_sum;
    uint32_t adc_near_clip, dac_clip, nonfinite;
    float input_peak, nam_peak, dac_peak;
} u2_nam_listen_mode_t;
typedef struct {
    uint32_t version, phase, fault, cpu_hz, budget_cycles;
    uint32_t active_mode, requested_mode, paused, switches;
    uint32_t rx_blocks, silent_blocks, last_irq_cycle;
    uint32_t min_irq_interval, max_irq_interval, last_irq_cycles;
    uint32_t dma_errors, dma_fifo_flags, missed_events, tx_window_errors, sai_errors;
    uint32_t last_rx_flags, last_tx_flags, last_tx_ndtr, min_tx_guard_words;
    uint32_t weights_crc[3], last_load_cycles, max_load_cycles;
    uint32_t state_bytes, instance_bytes, weights_bytes, rx_bytes, tx_bytes;
    float output_gain;
    u2_nam_listen_mode_t mode[3];
    /* v2: coherent fault-8 snapshot, zero unless watchdog really expires. */
    uint32_t watchdog_now, watchdog_last_irq, watchdog_elapsed;
    uint32_t watchdog_rx_flags, watchdog_tx_flags, watchdog_rx_ndtr, watchdog_tx_ndtr;
} u2_nam_listen_report_t;
extern volatile u2_nam_listen_report_t g_u2_nam_listen;
#ifdef __cplusplus
}
#endif
#endif
