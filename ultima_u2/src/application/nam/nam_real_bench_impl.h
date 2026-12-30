/* Included only by nam_bench.c for the isolated trained-model targets.
 * Uses the same DTCM storage and DWT/IRQ helpers as the synthetic test. */
#include "nam_real_bench.h"
#include "real_fixtures/input.h"
#if NAM_REAL_MODEL == 1
#include "real_fixtures/clean.h"
#elif NAM_REAL_MODEL == 2
#include "real_fixtures/crunch.h"
#elif NAM_REAL_MODEL == 3
#include "real_fixtures/highgain.h"
#else
#error "Unsupported NAM_REAL_MODEL"
#endif
#if !NAM_U2_FOLD || !NAM_U2_SCHED || !NAM_M7_ASM || !U2_NAM_HISTORY_DTCM || NAM_U2_PIPE || NAM_U2_T8 || NAM_U2_ITCM
#error "Trained benchmark requires the frozen Scheduled Flash DTCM Fold T4 baseline"
#endif
#if NAM_REAL_SAMPLES != 48000 || NAM_REAL_MODEL_ID != NAM_REAL_MODEL
#error "Wrong generated fixture"
#endif
_Static_assert(sizeof(nam_real_weights)/sizeof(float)==1871,"invalid weight count");
_Static_assert(sizeof(nam_real_input)/sizeof(float)==NAM_REAL_SAMPLES,"invalid input count");
_Static_assert(sizeof(nam_real_oracle)/sizeof(float)==NAM_REAL_SAMPLES,"invalid oracle count");
_Static_assert(sizeof(float)==4,"FP32 required");
volatile u2_nam_real_report_t g_u2_nam_real;
/* Ordinary SRAM, also the SWD-exportable folded result. No second 192k buffer. */
float g_u2_nam_real_output[NAM_REAL_SAMPLES] __attribute__((aligned(32)));
static const uint32_t segment_ends[6]={4096,12288,20480,28672,40960,48000};
typedef struct { double e2,r2; } real_acc_t;
static real_acc_t real_acc[3][U2_NAM_REAL_METRICS];

static uint32_t real_crc32(const void *p, size_t n) {
    const uint8_t *b=(const uint8_t *)p;
    uint32_t c=0xffffffffu;
    while(n--) {
        c^=*b++;
        for(unsigned j=0;j<8;j++) c=(c>>1)^(0xedb88320u & (0u-(c&1u)));
    }
    return ~c;
}
static uint32_t real_word(float x) {
    uint32_t w; memcpy(&w,&x,sizeof(w)); return w;
}
static void real_compare_one(unsigned kind, unsigned slot, float y, float ref) {
    volatile u2_nam_real_error_t *r=&g_u2_nam_real.comparison[kind][slot];
    real_acc_t *a=&real_acc[kind][slot];
    r->samples++;
    if(!finite32(y)||!finite32(ref)) { r->nonfinite++; r->sample_failures++; return; }
    if(real_word(y)!=real_word(ref)) r->different_bits++;
    const double e=(double)y-(double)ref;
    const double ae=e<0?-e:e, ar=ref<0?-(double)ref:(double)ref;
    if(ae>r->max_abs_error) r->max_abs_error=(float)ae;
    if(ae>1.0e-5+1.0e-4*ar) r->sample_failures++;
    a->e2+=e*e; a->r2+=(double)ref*(double)ref;
}
static void real_compare(unsigned kind,unsigned segment,float y,float ref) {
    real_compare_one(kind,0,y,ref);
    real_compare_one(kind,segment+1,y,ref);
}

void u2_nam_bench_run(uint32_t cpu_hz) {
    volatile u2_nam_real_report_t *r=&g_u2_nam_real;
    memset((void *)r,0,sizeof(*r)); memset(real_acc,0,sizeof(real_acc));
    r->version=1; r->status=1; r->phase=1; r->model_id=NAM_REAL_MODEL;
    r->cpu_hz=cpu_hz; r->block_frames=B; r->budget_cycles=cpu_hz/3000u;
    r->samples=NAM_REAL_SAMPLES;
    r->state_bytes=sizeof(state); r->weights_bytes=sizeof(model); r->instance_bytes=sizeof(engine);
    for(unsigned i=0;i<6;i++) r->segment_end[i]=segment_ends[i];
    r->input_crc=real_crc32(nam_real_input,sizeof(nam_real_input));
    r->weights_crc=real_crc32(nam_real_weights,sizeof(nam_real_weights));
    r->oracle_crc=real_crc32(nam_real_oracle,sizeof(nam_real_oracle));
    if(r->input_crc!=NAM_REAL_INPUT_CRC || r->weights_crc!=NAM_REAL_WEIGHT_CRC ||
       r->oracle_crc!=NAM_REAL_ORACLE_CRC ||
       nam_a2lite_load_weights(&model,nam_real_weights,1871)!=0) { r->status=5; return; }
    uint32_t start=cycles();
    for(unsigned i=0;i<64;i++) __asm__ volatile("nop");
    if(cycles()==start || !r->budget_cycles) { r->status=4; return; }
    nam_a2lite_init(&engine,&model,&state);
    float in[B],out[B];
    const float *ip[]={in}; float *op[]={out};
    for(unsigned mode=0;mode<2;mode++) {
        volatile u2_nam_real_variant_t *v=&r->variant[mode];
        r->phase=2+2*mode;
        engine.fold_active=(mode==0);
        nam_a2lite_reset(&engine);
        nam_a2lite_prewarm(&engine);
        r->phase=3+2*mode;
        uint32_t hash=2166136261u;
        v->min_cycles=0xffffffffu;
        unsigned seg=0;
        for(uint32_t b=0;b<BLOCKS;b++) {
            memcpy(in,nam_real_input+b*B,sizeof(in));
            uint32_t p=irq_save(),t=cycles();
            nam_a2lite_process(&engine,ip,op,B);
            uint32_t dt=cycles()-t;
            irq_restore(p);
            if(dt<v->min_cycles) v->min_cycles=dt;
            if(dt>v->max_cycles) v->max_cycles=dt;
            if(dt>=r->budget_cycles) v->over_budget++;
            if(dt>0xffffffffu-v->total_cycles) v->cycle_overflow=1;
            else v->total_cycles+=dt;
            for(unsigned i=0;i<B;i++) {
                const uint32_t idx=b*B+i;
                while(seg+1<6 && idx>=segment_ends[seg]) seg++;
                const float y=out[i];
                hash=(hash^real_word(y))*16777619u;
                if(!finite32(y)) v->nonfinite++;
                else { float a=y<0?-y:y; if(a>v->peak) v->peak=a; }
                real_compare(mode,seg,y,nam_real_oracle[idx]);
                if(mode==0) g_u2_nam_real_output[idx]=y;
                else real_compare(2,seg,g_u2_nam_real_output[idx],y);
            }
            v->blocks=b+1;
        }
        v->mean_cycles=v->total_cycles/BLOCKS;
        v->output_hash=hash;
    }
    r->folded_output_crc=real_crc32(g_u2_nam_real_output,sizeof(g_u2_nam_real_output));
    unsigned fail=0;
    for(unsigned kind=0;kind<3;kind++) for(unsigned slot=0;slot<U2_NAM_REAL_METRICS;slot++) {
        volatile u2_nam_real_error_t *m=&r->comparison[kind][slot];
        const real_acc_t *a=&real_acc[kind][slot];
        const uint32_t expected=slot==0?NAM_REAL_SAMPLES:
            segment_ends[slot-1]-(slot==1?0:segment_ends[slot-2]);
        m->esr=a->r2>0?(float)(a->e2/a->r2):-1.0f;
        m->reference_mean_square=(float)(a->r2/expected);
        m->error_mean_square=(float)(a->e2/expected);
        if(m->samples!=expected || m->sample_failures || m->nonfinite) fail=1;
        /* Global ESR gate; quiet/silent segments also report ESR, but
           near-zero denominators do not independently fail the test. */
        if(slot==0 && (a->r2<=0 || a->e2>1.0e-8*a->r2)) fail=1;
    }
    for(unsigned mode=0;mode<2;mode++) {
        volatile u2_nam_real_variant_t *v=&r->variant[mode];
        if(v->nonfinite || v->cycle_overflow || v->blocks!=BLOCKS || !(v->peak>0)) fail=1;
    }
    r->phase=6; r->status=fail?3u:2u;
}
