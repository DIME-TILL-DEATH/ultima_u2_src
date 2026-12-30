#ifndef SDK_STM32F765_ITCM_LOAD_H
#define SDK_STM32F765_ITCM_LOAD_H
#include <stdint.h>
/* Explicit checked loader extracted from the hardware-verified NAM ITCM
 * experiment. STM32F765 16 KiB ITCM / 1 MiB Flash only.
 * Call from Flash before executing ITCM code; ensure no interrupt can
 * execute ITCM while copying. Not a general CRT/startup replacement. */
#ifdef __cplusplus
extern "C" {
#endif
extern const unsigned char __nam_itcm_load__[];
extern unsigned char __nam_itcm_run__[], __nam_itcm_end__[];
#ifdef __cplusplus
}
#endif
static inline uint32_t stm32f765_itcm_read_word(uint32_t addr) {
    uint32_t v;
    __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(addr) : "memory");
    return v;
}
static inline void stm32f765_itcm_write_word(uint32_t addr, uint32_t v) {
    __asm__ volatile("str %1, [%0]" :: "r"(addr), "r"(v) : "memory");
}
static inline void stm32f765_itcm_sync(void) {
    __asm__ volatile("dsb sy\n\tisb sy" ::: "memory");
}
/* 1 = verified copy (or empty section), 0 = invalid range/copy mismatch.
 * Register-addressed operations avoid null-pointer UB at ITCM VMA 0. */
static inline int stm32f765_itcm_load(void) {
    const uint32_t src=(uint32_t)(uintptr_t)__nam_itcm_load__;
    const uint32_t dst=(uint32_t)(uintptr_t)__nam_itcm_run__;
    const uint32_t end=(uint32_t)(uintptr_t)__nam_itcm_end__;
    if (end<dst || end>0x4000u || ((src|dst|end)&3u) ||
        src<0x08000000u || src>=0x08100000u || end-dst>0x08100000u-src) return 0;
    if (end==dst) return 1;
    volatile uint32_t *const itcmcr=(volatile uint32_t*)0xE000EF90u;
    volatile uint32_t *const iciallu=(volatile uint32_t*)0xE000EF50u;
    stm32f765_itcm_sync();
    *itcmcr|=1u;
    stm32f765_itcm_sync();
    if (!(*itcmcr&1u)) return 0;
    for (uint32_t off=0; off<end-dst; off+=4)
        stm32f765_itcm_write_word(dst+off,stm32f765_itcm_read_word(src+off));
    stm32f765_itcm_sync();
    *iciallu=0;
    stm32f765_itcm_sync();
    for (uint32_t off=0; off<end-dst; off+=4)
        if (stm32f765_itcm_read_word(dst+off)!=stm32f765_itcm_read_word(src+off)) return 0;
    return 1;
}
#endif
