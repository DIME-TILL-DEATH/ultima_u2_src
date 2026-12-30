#include "nam_bench.h"
#ifndef U2_NAM_BENCH
#define U2_NAM_BENCH 0
#endif
#if U2_NAM_BENCH
#include "nam_a2lite.h"
#include <string.h>
#include "nam_bench_golden.h"
#ifndef U2_NAM_HISTORY_DTCM
#define U2_NAM_HISTORY_DTCM 1
#endif
#ifndef NAM_M7_ASM
#define NAM_M7_ASM 1
#endif
#ifndef NAM_U2_ITCM
#define NAM_U2_ITCM 0
#endif
#ifndef NAM_U2_FUSED
#define NAM_U2_FUSED 0
#endif
#ifndef NAM_U2_SCHED
#define NAM_U2_SCHED 0
#endif
#ifndef NAM_U2_PIPE
#define NAM_U2_PIPE 0
#endif
#ifndef NAM_U2_FOLD
#define NAM_U2_FOLD 0
#endif
#ifndef NAM_U2_T8
#define NAM_U2_T8 0
#endif
#ifndef NAM_REAL_MODEL
#define NAM_REAL_MODEL 0
#endif
#define B 16
#define BLOCKS 3000u
#define DTCM __attribute__((section(".dtcm_bss.nam"),aligned(32)))
#if U2_NAM_HISTORY_DTCM
#define HISTORY DTCM
#else
#define HISTORY __attribute__((aligned(32)))
#endif
static nam_a2lite_weights_t model DTCM;
static nam_a2lite_t engine DTCM;
static nam_a2lite_state_t state HISTORY;
#if !NAM_REAL_MODEL
static float raw[1871]; /* staging only, regular SRAM */
#if NAM_U2_FOLD
/* Fold-only diagnostic, not engine storage. SRAM (192000 bytes), not DTCM. */
static float folded_output[BLOCKS*B];
#endif
volatile u2_nam_bench_report_t g_u2_nam_bench;
#endif
#define CYCCNT (*(volatile uint32_t *)0xE0001004u)
static uint32_t irq_save(void) {
    uint32_t p;
    __asm__ volatile("mrs %0, primask\n\tcpsid i" : "=r"(p) :: "memory");
    return p;
}
static void irq_restore(uint32_t p) {
    __asm__ volatile("msr primask, %0" :: "r"(p) : "memory");
}
static uint32_t cycles(void) {
    __asm__ volatile("" ::: "memory");
    uint32_t n = CYCCNT;
    __asm__ volatile("" ::: "memory");
    return n;
}
static int finite32(float v) {
    uint32_t bits;
    memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
}
#if NAM_REAL_MODEL
#include "nam_real_bench_impl.h"
#else
#if NAM_U2_ITCM
/* Absolute linker symbols; use register-addressed loads/stores because ITCM
 * VMA can be zero (a C null pointer dereference is undefined behavior). */
extern const unsigned char __nam_itcm_load__[];
extern unsigned char __nam_itcm_run__[], __nam_itcm_end__[];
#define ITCMCR (*(volatile uint32_t *)0xE000EF90u)
#define ICIALLU (*(volatile uint32_t *)0xE000EF50u)
static inline uint32_t read_word(uint32_t addr) {
    uint32_t v;
    __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(addr) : "memory");
    return v;
}
static inline void write_word(uint32_t addr, uint32_t v) {
    __asm__ volatile("str %1, [%0]" :: "r"(addr), "r"(v) : "memory");
}
static inline void sync_code(void) {
    __asm__ volatile("dsb sy\n\tisb sy" ::: "memory");
}
static int prepare_itcm(volatile u2_nam_bench_report_t *r, const uint32_t addr[4]) {
    const uint32_t src=(uint32_t)(uintptr_t)__nam_itcm_load__;
    const uint32_t dst=(uint32_t)(uintptr_t)__nam_itcm_run__;
    const uint32_t end=(uint32_t)(uintptr_t)__nam_itcm_end__;
    r->itcmcr_before=ITCMCR;
    r->itcm_load_address=src; r->itcm_run_address=dst;
    if (end<=dst || end>0x4000u || ((src|dst|end)&3u) ||
        src<0x08000000u || src>=0x08100000u || end-dst>0x08100000u-src) return 0;
    r->itcm_bytes=end-dst;
    for (unsigned i=0; i<4; ++i) {
        uint32_t a=addr[i]&~1u;
        if (!(addr[i]&1u) || a<dst || a>=end) return 0;
    }
    sync_code();
    ITCMCR=ITCMCR|1u;
    sync_code();
    r->itcmcr_after=ITCMCR;
    if (!(r->itcmcr_after&1u)) return 0;
    uint32_t flash_hash=2166136261u, ram_hash=2166136261u;
    for (uint32_t off=0; off<r->itcm_bytes; off+=4) {
        uint32_t v=read_word(src+off);
        if (read_word(dst+off)!=v) ++r->itcm_mismatch_before;
        write_word(dst+off,v);
        flash_hash=(flash_hash^v)*16777619u;
    }
    sync_code();
    ICIALLU=0;
    sync_code();
    for (uint32_t off=0; off<r->itcm_bytes; off+=4) {
        uint32_t v=read_word(dst+off);
        if (v!=read_word(src+off)) ++r->itcm_mismatch_after;
        ram_hash=(ram_hash^v)*16777619u;
    }
    r->itcm_flash_hash=flash_hash; r->itcm_ram_hash=ram_hash;
    return r->itcm_mismatch_after==0 && flash_hash==ram_hash;
}
#endif
void u2_nam_bench_run(uint32_t cpu_hz) {
    volatile u2_nam_bench_report_t *r = &g_u2_nam_bench;
    memset((void *)r, 0, sizeof(*r));
    r->version=5; r->status=1; r->tile_frames=NAM_U2_T8?8:4; r->t8_layers_per_block=NAM_U2_T8?22:0; r->pipelined_enabled=NAM_U2_PIPE; r->folded_enabled=NAM_U2_FOLD; r->phase=1; r->scheduled_enabled=NAM_U2_SCHED; r->cpu_hz=cpu_hz;
    r->block_frames=B; r->budget_cycles=cpu_hz/3000u;
    r->asm_enabled=NAM_M7_ASM; r->history_dtcm=U2_NAM_HISTORY_DTCM;
    r->state_bytes=sizeof(state); r->weights_bytes=sizeof(model); r->instance_bytes=sizeof(engine);
    r->state_address=(uint32_t)(uintptr_t)&state;
    r->weights_address=(uint32_t)(uintptr_t)&model;
    r->instance_address=(uint32_t)(uintptr_t)&engine;
    r->hot_code_itcm=NAM_U2_ITCM; r->fused_enabled=NAM_U2_FUSED;
    uint32_t addr[4];
    nam_a2lite_hot_addresses(addr);
    r->k6_address=addr[0]; r->k15_address=addr[1];
    r->head_address=addr[2]; r->process_address=addr[3];
#if NAM_U2_ITCM
    r->phase=2;
    if (!prepare_itcm(r,addr)) { r->status=5; return; }
#endif
    r->phase=3;
    uint32_t output_hash=2166136261u;
    r->min_cycles=0xffffffffu;
    uint32_t start=cycles();
    for(unsigned i=0;i<64;i++) __asm__ volatile("nop");
    if(cycles()==start || !r->budget_cycles) { r->status=4; return; }
    for(unsigned i=0;i<1870;i++) raw[i]=((int)((i*37u+13u)%127u)-63)*(1.0f/512.0f);
    raw[1870]=0.5f;
    if(nam_a2lite_load_weights(&model,raw,1871)!=0) { r->status=3; return; }
    nam_a2lite_init(&engine,&model,&state);
    r->phase=4;
    nam_a2lite_prewarm(&engine);
    r->phase=5;
    float in[B], out[B];
    const float *ip[]={in};
    float *op[]={out};
    unsigned check=0;
    for(uint32_t b=0;b<BLOCKS;b++) {
        for(unsigned i=0;i<B;i++) in[i]=((int)(((b*B+i)*29u+17u)%257u)-128)*(1.0f/256.0f);
        uint32_t p=irq_save(), t=cycles();
        nam_a2lite_process(&engine,ip,op,B);
        uint32_t dt=cycles()-t;
        irq_restore(p);
        if(dt<r->min_cycles) r->min_cycles=dt;
        if(dt>r->max_cycles) r->max_cycles=dt;
        if(dt>=r->budget_cycles) r->over_budget++;
        if(dt>0xffffffffu-r->total_cycles) r->cycle_overflow=1;
        else r->total_cycles+=dt;
        for(unsigned i=0;i<B;i++) {
            float y=out[i];
#if NAM_U2_FOLD
            folded_output[b*B+i]=y;
#endif
            uint32_t word;
            memcpy(&word, &y, sizeof(word));
            output_hash=(output_hash ^ word)*16777619u;
            if(!finite32(y)) { r->nonfinite++; }
            else {
                float a=y<0.0f?-y:y;
                if(a>r->peak) r->peak=a;
            }
            if(check<sizeof(golden)/sizeof(golden[0]) && b*B+i==golden[check].index) {
                float e=y-golden[check].value;
                if(e<0.0f) e=-e;
                if(!finite32(y) || e>0.00005f) r->failed++;
                if(finite32(y) && e>r->max_abs_error) r->max_abs_error=e;
                r->checked++; check++;
            }
        }
        r->blocks=b+1;
    }
    r->output_hash=output_hash;
#if NAM_U2_PIPE && !NAM_U2_FOLD
    if(output_hash!=1064828003u) r->failed++;
#endif
#if NAM_U2_FOLD
    /* Untimed replay with folding disabled, same model. T8 dispatch also
     * turns off when fold_active is zero, so the reference is T4. */
    r->phase=7;
    engine.fold_active=0;
    nam_a2lite_reset(&engine);
    nam_a2lite_prewarm(&engine);
    double err2=0, ref2=0;
    uint32_t rh=2166136261u;
    for(uint32_t b=0;b<BLOCKS;b++) {
        for(unsigned i=0;i<B;i++) in[i]=((int)(((b*B+i)*29u+17u)%257u)-128)*(1.0f/256.0f);
        nam_a2lite_process(&engine,ip,op,B);
        for(unsigned i=0;i<B;i++) {
            float v=out[i], y=folded_output[b*B+i];
            uint32_t word; memcpy(&word,&v,sizeof(word)); rh=(rh^word)*16777619u;
            if(!finite32(v)||!finite32(y)) { r->failed++; continue; }
            double e=(double)y-v, ae=e<0?-e:e;
            if(ae>r->reference_max_abs_error) r->reference_max_abs_error=(float)ae;
            err2+=e*e; ref2+=(double)v*v;
            r->compared_samples++;
        }
    }
    r->reference_hash=rh;
    r->reference_esr=ref2>0?(float)(err2/ref2):1.0f;
    if(r->compared_samples!=BLOCKS*B || r->reference_max_abs_error>0.00005f ||
       r->reference_esr>1.0e-8f || rh!=1064828003u) r->failed++;
#endif
    r->phase=6;
    r->mean_cycles=r->total_cycles/BLOCKS;
    r->status=(!r->failed && !r->nonfinite && !r->cycle_overflow &&
        r->checked==sizeof(golden)/sizeof(golden[0]) && r->peak>0.0f)?2u:3u;
}
#endif /* !NAM_REAL_MODEL */
#endif /* U2_NAM_BENCH */
