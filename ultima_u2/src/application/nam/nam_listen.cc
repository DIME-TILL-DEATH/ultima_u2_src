/* Standalone guitar listening application; only selected by nam_listen.
 * Hardware setup extracted from this branch's normal init.cc and audio I/O
 * scaling from processing/audio_process.cc. No normal GUI/RTOS/effects.
 */
#if defined(U2_NAM_LISTEN) && U2_NAM_LISTEN
#include "appdefs.h"
#include "SN1106.h"
#include "SystemFont5x7.h"
#include "nam_a2lite.h"
#include "nam_listen.h"
#include "real_fixtures/listen_weights.h"
#include <string.h>

#if !NAM_U2_FOLD || !NAM_U2_SCHED || !NAM_U2_FUSED || !NAM_M7_ASM || NAM_U2_PIPE || NAM_U2_T8 || NAM_U2_ITCM || U2_NAM_BENCH || U2_CPU_MHZ != 240
#error "Listening requires frozen Scheduled Flash T4 Fold at the existing 240 MHz audio clock"
#endif
static constexpr unsigned B=16;
static_assert(NAM_A2LITE_MAX_BUFFER_SIZE==B,"B16 engine required");
static_assert(sizeof(float)==4,"FP32 required");
static constexpr unsigned RX_WORDS=B*4, TX_WORDS=B*8, WORDS_PER_BLOCK=B*2;
static constexpr unsigned TX_BLOCKS=4, FADE_SAMPLES=128, MIN_TX_GUARD=8;
static constexpr float ADC_SCALE=0.000000119f; // existing audioCaptureBlock scaling
static constexpr float OUTPUT_GAIN=0.5f; // common -6.02 dB, not model normalization
struct StereoWord { uint32_t left,right; };
static_assert(sizeof(StereoWord)==8,"SAI stereo layout");
#define NAM_DTCM static __attribute__((section(".dtcm_bss.nam"),aligned(32)))
NAM_DTCM volatile StereoWord adc_data[B*2];
NAM_DTCM volatile StereoWord dac_data[B*TX_BLOCKS];
NAM_DTCM nam_a2lite_weights_t model;
NAM_DTCM nam_a2lite_t engine;
NAM_DTCM nam_a2lite_state_t state;

extern "C" { volatile u2_nam_listen_report_t g_u2_nam_listen; }
static const float *const captures[3]={nam_listen_clean,nam_listen_crunch,nam_listen_highgain};
static const uint32_t expected_crc[3]={NAM_LISTEN_CLEAN_CRC,NAM_LISTEN_CRUNCH_CRC,NAM_LISTEN_HIGHGAIN_CRC};
static const char *const names[3]={"CLEAN UBER.BLUE     ","CRUNCH SLO-100      ","HIGH GAIN 5150 CAB  "};
static_assert(sizeof(nam_listen_clean)==1871*4 && sizeof(nam_listen_crunch)==1871*4 &&
              sizeof(nam_listen_highgain)==1871*4,"wrong capture size");

static float fade=0.0f; // ISR-owned, linear 128-sample ramp
static bool streams_started=false; // main only
static inline volatile uint32_t &dma_reg(unsigned offset) {
    return *reinterpret_cast<volatile uint32_t*>(0x40026400u+offset);
}
static constexpr uint32_t RX_HT=1u<<10,RX_TC=1u<<11;
static constexpr uint32_t DMA_ERR=(1u<<8)|(1u<<9),DMA_FE=1u<<6;
static constexpr uint32_t DMA_FLAGS=DMA_ERR|DMA_FE|RX_HT|RX_TC;
static inline uint32_t cycles() {
    __asm__ volatile("" ::: "memory");
    uint32_t n=*reinterpret_cast<volatile uint32_t*>(0xE0001004u);
    __asm__ volatile("" ::: "memory");
    return n;
}
static inline void barrier() { __asm__ volatile("dmb sy" ::: "memory"); }
static inline uint32_t irq_save() {
    uint32_t p;
    __asm__ volatile("mrs %0, primask\n\tcpsid i" : "=r"(p) :: "memory");
    return p;
}
static inline void irq_restore(uint32_t p) {
    __asm__ volatile("msr primask, %0" :: "r"(p) : "memory");
}
static void resume_audio_if_ready() {
    const uint32_t p=irq_save();
    if(!g_u2_nam_listen.fault &&
       g_u2_nam_listen.requested_mode==g_u2_nam_listen.active_mode) {
        g_u2_nam_listen.phase=2;
        barrier();
        g_u2_nam_listen.paused=0;
    }
    irq_restore(p);
}
static uint32_t crc32(const void *p,size_t n) {
    const uint8_t *b=static_cast<const uint8_t*>(p);
    uint32_t c=0xffffffffu;
    while(n--) {
        c^=*b++;
        for(unsigned j=0;j<8;j++) c=(c>>1)^(0xedb88320u&(0u-(c&1u)));
    }
    return ~c;
}
static inline bool finite32(float v) {
    uint32_t bits; memcpy(&bits,&v,4);
    return (bits&0x7f800000u)!=0x7f800000u;
}
static inline float abs32(float v) { return v<0?-v:v; }
static inline void peak(volatile float &p,float v) { v=abs32(v); if(v>p)p=v; }
static void latch_fault(uint32_t code) {
    // Fault is terminal until reset; never resume model or emit stale samples.
    // PDN is the same active-low codec reset used by normal init().
    if(!g_u2_nam_listen.fault) g_u2_nam_listen.fault=code;
    g_u2_nam_listen.phase=4;
    gpiod.pin7_reset();
    barrier();
}
/* Read the IRQ timestamp before CYCCNT. If preempted between reads,
 * the snapshot is merely older, never in the future. Unsigned subtraction
 * also handles normal 32-bit DWT wrap. Only a suspected timeout needs
 * a short atomic recheck, to avoid racing a newly arrived IRQ. */
static void check_audio_watchdog() {
    volatile u2_nam_listen_report_t &r=g_u2_nam_listen;
    if(!streams_started || r.fault) return;
    const uint32_t last=r.last_irq_cycle;
    const uint32_t now=cycles();
    const uint32_t limit=r.cpu_hz/10u;
    if((uint32_t)(now-last)<=limit) return;

    const uint32_t p=irq_save();
    const uint32_t confirmed_last=r.last_irq_cycle;
    const uint32_t confirmed_now=cycles();
    const uint32_t elapsed=confirmed_now-confirmed_last;
    if(!r.fault && elapsed>limit) {
        r.watchdog_now=confirmed_now;
        r.watchdog_last_irq=confirmed_last;
        r.watchdog_elapsed=elapsed;
        r.watchdog_rx_flags=dma_reg(0x04)&DMA_FLAGS;
        r.watchdog_tx_flags=dma_reg(0x00)&DMA_FLAGS;
        r.watchdog_rx_ndtr=dma_reg(0x8c);
        r.watchdog_tx_ndtr=dma_reg(0x2c);
        latch_fault(8);
    }
    irq_restore(p);
}

static bool load_model(unsigned mode) {
    const uint32_t t=cycles();
    if(mode>=3) return false;
    const uint32_t crc=crc32(captures[mode],1871u*4u);
    g_u2_nam_listen.weights_crc[mode]=crc;
    if(crc!=expected_crc[mode] || nam_a2lite_load_weights(&model,captures[mode],1871)!=0) return false;
    nam_a2lite_init(&engine,&model,&state);
    nam_a2lite_prewarm(&engine);
    const uint32_t dt=cycles()-t;
    g_u2_nam_listen.last_load_cycles=dt;
    if(dt>g_u2_nam_listen.max_load_cycles)g_u2_nam_listen.max_load_cycles=dt;
    return true;
}
static void show_line(const char *text) {
    Arsys_line(0,3,reinterpret_cast<const uint8_t*>(text),0);
}
static void init_pins() {
	gpioe.clock_enable();
	gpioe.pin2_mode_alternate_function();
	gpioe.pin2_output_type_pull_push();
	gpioe.pin2_pull_no();
	gpioe.pin2_output_speed_very_high();
	gpioe.pin2_af_sai1_mclk_a();

	gpioe.pin3_mode_alternate_function();
	gpioe.pin3_output_type_pull_push();
	gpioe.pin3_pull_no();
	gpioe.pin3_output_speed_very_high();
	gpioe.pin3_af_sai1_sd_b();

	gpioe.pin4_mode_alternate_function();
	gpioe.pin4_output_type_pull_push();
	gpioe.pin4_pull_no();
	gpioe.pin4_output_speed_very_high();
	gpioe.pin4_af_sai1_fs_a();

	gpioe.pin5_mode_alternate_function();
	gpioe.pin5_output_type_pull_push();
	gpioe.pin5_pull_no();
	gpioe.pin5_output_speed_very_high();
	gpioe.pin5_af_sai1_sck_a();

	gpioe.pin6_mode_alternate_function();
	gpioe.pin6_output_type_pull_push();
	gpioe.pin6_pull_no();
	gpioe.pin6_output_speed_very_high();
	gpioe.pin6_af_sai1_sd_a();
//----------------------------------------------------LEDS-----------------------------------------
	gpioa.clock_enable();
	gpioa.pin0_set();
	gpioa.pin0_mode_output();
	gpioa.pin0_output_type_open_drain();
	gpioa.pin0_pull_no();
	gpioa.pin0_output_speed_very_high();

	gpioa.pin1_set();
	gpioa.pin1_mode_output();
	gpioa.pin1_output_type_open_drain();
	gpioa.pin1_pull_no();
	gpioa.pin1_output_speed_very_high();

	gpioe.pin0_set();
	gpioe.pin0_mode_output();
	gpioe.pin0_output_type_open_drain();
	gpioe.pin0_pull_no();
	gpioe.pin0_output_speed_very_high();

	gpioe.pin1_set();
	gpioe.pin1_mode_output();
	gpioe.pin1_output_type_open_drain();
	gpioe.pin1_pull_no();
	gpioe.pin1_output_speed_very_high();

//  gpiod.pin4_mode_output();
//  gpiod.pin4_output_type_pull_push();
//  gpiod.pin4_pull_no();
//  gpiod.pin4_output_speed_very_high();

	gpiob.clock_enable();
//  gpiob.pin7_mode_output();
//  gpiob.pin7_output_type_pull_push();
//  gpiob.pin7_pull_no();
//  gpiob.pin7_output_speed_high();
//-------------------------------------------------conf pins codec SPI6--------------------------
	gpiob.pin3_mode_alternate_function();
	gpiob.pin3_output_type_pull_push();
	gpiob.pin3_pull_no();
	gpiob.pin3_output_speed_very_high();
	gpiob.pin3_af_spi6_sck();

	gpiob.pin5_mode_alternate_function();
	gpiob.pin5_output_type_pull_push();
	gpiob.pin5_pull_no();
	gpiob.pin5_output_speed_very_high();
	gpiob.pin5_af_spi6_mosi();

	gpioa.pin4_set();
	gpioa.pin4_mode_output();
	gpioa.pin4_output_type_pull_push();
	gpioa.pin4_pull_no();
	gpioa.pin4_output_speed_very_high();                        // Codec CS*/
//------------------------------------------------------------------------------------------
	gpiod.clock_enable();
	gpiod.pin7_reset();                // codec PDN
	gpiod.pin7_mode_output();
	gpiod.pin7_output_type_pull_push();
	gpiod.pin7_pull_no();
	gpiod.pin7_output_speed_high();

	gpioc.clock_enable();
	gpioc.pin14_set();                 // Bypass L Mute
	gpioc.pin14_mode_output();
	gpioc.pin14_output_type_open_drain();
	gpioc.pin14_pull_up();
	gpioc.pin14_output_speed_high();

	gpioc.pin15_mode_output();
	gpioc.pin15_set();                // Bypass R Mute
	gpioc.pin15_output_type_open_drain();
	gpioc.pin15_pull_up();
	gpioc.pin15_output_speed_high();

	gpioc.pin13_mode_output();
	gpioc.pin13_set();                // eff swith
	gpioc.pin13_output_type_open_drain();
	gpioc.pin13_pull_no();
	gpioc.pin13_output_speed_high();

	gpioc.pin2_set();                   // disable analog overdrive (normal preamp mode 0/1)
	gpioc.pin2_mode_output();
	gpioc.pin2_output_type_pull_push();
	gpioc.pin2_pull_no();
	gpioc.pin2_output_speed_high();

	gpioc.pin3_reset();                 // OwerDrive type
	gpioc.pin3_mode_output();
	gpioc.pin3_output_type_pull_push();
	gpioc.pin3_pull_no();
	gpioc.pin3_output_speed_high();


}
static void init_codec_spi() {
	spi6.clock_enable();
	spi6.reset();
	spi6.boud_rate_fpclk_div_128();
	spi6.clock_polarity_hight();
	spi6.clock_phase_second_clock();
	spi6.frame_first_msb();
	spi6.mode_selection_master();
	spi6.fifo_reception_threshold_1div4();
	spi6.data_size_16_bits();
	spi6.ss_output_enable();
	spi6.nss_pulse_management_enable();
	spi6.crc_polynomial = 7;
	spi6.enable();

}
static void init_encoder() {
	gpioc.clock_enable();
	gpioc.pin6_mode_alternate_function();
	gpioc.pin6_pull_up();
	gpioc.pin6_af_tim3_ch1();

	gpioc.pin7_mode_alternate_function();
	gpioc.pin7_pull_up();
	gpioc.pin7_af_tim3_ch2();

	tim3.clock_enable();
	tim3.cc1_selection_inpit_capture_internal_trigger_1();
	tim3.ic1_filter_fck_n8();
	tim3.cc2_selection_inpit_capture_internal_trigger_2();
	tim3.ic2_filter_fck_n8();
	tim3.slave_mode_encoder_mode_3();
	tim3.auto_reload = 0xffff;
	tim3.update_event_enable();
	tim3.cc1_enable();
	tim3.cc2_enable();
	tim3.cc1_interrupt_enable();
	tim3.counter = 0;
	tim3.cc1_interrupt_flag_clear();
	nvic.tim3_priority(configMAX_SYSCALL_INTERRUPT_PRIORITY + 2);
	nvic.tim3_enable();
	tim3.enable();


}
static void start_audio() {
    /* Same PLLSAI, SAI A/B format and DMA channels as normal firmware.
     * RX remains two halves. TX is four B16 slots to allow for SAI FIFO
     * read-ahead and one extra block of scheduling margin. */
	rcc.pll_sai_on();
	rcc.pll_sai_q();
	rcc.pll_sai_q_div1();
	rcc.sai1_clock_selection_pllsai();
	rcc.pll_sai_config.write(0x24003100);

	sai1.clock_enable();
	sai1.block_a.data_size_bits32();
	sai1.block_a.output_drive_when_sai_enable();
	sai1.block_a.clock_strobing_edge_fall();
	sai1.block_a.master_clock_divider_div4();
	sai1.block_a.master_clock_divider_state_enable();
	sai1.block_a.frame_configuration.write(0x51f3f);
	sai1.block_a.slots.write(0xffff0180);
	sai1.block_a.mode_master_tx();
	sai1.block_a.synchronization_async();
	sai1.block_a.state_disable();
	sai1.block_a.dma_enable();

	sai1.block_b.data_size_bits32();
	sai1.block_b.output_drive_when_sai_enable();
	sai1.block_b.clock_strobing_edge_fall();
	sai1.block_b.master_clock_divider_div4();
	sai1.block_b.frame_configuration.write(0x51f3f);
	sai1.block_b.slots.write(0xffff0180);
	sai1.block_b.mode_slave_rx();
	sai1.block_b.synchronization_internal_audio();
	sai1.block_b.state_disable();
	sai1.block_b.dma_enable();


	dma2.clock_enable();

	dma2_stream5.channel_sai1_b();
	dma2_stream5.number_of_data = RX_WORDS;
	dma2_stream5.peripheral_address = ((uint32_t) &sai1.block_b.data);
	dma2_stream5.memory0_address = ((uint32_t) adc_data);
	dma2_stream5.direction_peripheral_to_memory();
	dma2_stream5.peripheral_increment_mode_disable();
	dma2_stream5.memory_increment_mode_enable();
	dma2_stream5.peripheral_data_size_word();
	dma2_stream5.memory_data_size_word();
	dma2_stream5.circular_mode_enable();
	dma2_stream5.disable();
	dma2_stream5.half_transfer_interrupt_enable();
	dma2_stream5.transfer_complete_interrupt_enable();
	nvic.dma2_stream5_priority(configMAX_SYSCALL_INTERRUPT_PRIORITY);

	dma2_stream1.channel_sai1_a();
	dma2_stream1.number_of_data = TX_WORDS;
	dma2_stream1.peripheral_address = ((uint32_t) &sai1.block_a.data);
	dma2_stream1.memory0_address = ((uint32_t) dac_data);
	dma2_stream1.direction_memory_to_peripheral();
	dma2_stream1.peripheral_increment_mode_disable();
	dma2_stream1.memory_increment_mode_enable();
	dma2_stream1.peripheral_data_size_word();
	dma2_stream1.memory_data_size_word();
	dma2_stream1.circular_mode_enable();
	dma2_stream1.disable();


    // Clear stale flags; enable RX transfer/direct-mode error interrupt.
    dma_reg(0x08)=DMA_FLAGS; // LIFCR stream1
    dma_reg(0x0c)=DMA_FLAGS; // HIFCR stream5
    dma_reg(0x88)=dma_reg(0x88)|(1u<<1)|(1u<<2); // stream5 CR DMEIE/TEIE
    g_u2_nam_listen.last_irq_cycle=cycles();
    nvic.dma2_stream5_enable();
    barrier();
    dma2_stream1.enable();
    dma2_stream5.enable();
    // Synchronous slave receiver must be ready before master clocks start.
    sai1.block_b.state_enable();
    sai1.block_a.state_enable();
}
static void release_codec() {
	nop_while(0xffff);
	const uint32_t p=irq_save();
	if(!g_u2_nam_listen.fault)gpiod.pin7_set();
	irq_restore(p);
	if(g_u2_nam_listen.fault)return;
	nop_while(0xff);

	const uint16_t fff[4] =
	{ 0xa007, 0xa103, 0xa265, 0xa82f };
	for(int i = 0;i < 4;i++)
	{
		gpioa.pin4_reset();
		spi6.wait_tx_empty();
		spi6.half_data = fff[i];
		spi6.wait_not_busy();
		gpioa.pin4_set();
		nop_while(0xff);
	}
	nop_while(0xfff);

    // Clear startup flags before enabling actual NAM audio.
    sai1.block_a.clear.write(0x77u);
    sai1.block_b.clear.write(0x77u);
}

IRQ_HANDLER(tim3) {
    tim3.cc1_interrupt_flag_clear();
    if(g_u2_nam_listen.fault) return;
    unsigned m=g_u2_nam_listen.requested_mode;
    // Same increment direction as the normal encoder handler.
    g_u2_nam_listen.requested_mode=(m+(tim3.direction()?1u:2u))%3u;
}

IRQ_HANDLER(dma2_stream5) {
    const uint32_t t=cycles();
    volatile u2_nam_listen_report_t &r=g_u2_nam_listen;
    const uint32_t rx=dma_reg(0x04)&DMA_FLAGS,tx=dma_reg(0x00)&DMA_FLAGS;
    dma_reg(0x0c)=rx;
    dma_reg(0x08)=tx&(DMA_ERR|DMA_FE); // TX HT/TC are not used
    if(r.fault)return;
    r.last_rx_flags=rx; r.last_tx_flags=tx;
    if((rx|tx)&DMA_ERR) { r.dma_errors++; latch_fault(3); return; }
    if((rx|tx)&DMA_FE)r.dma_fifo_flags++;
    const unsigned seq=r.rx_blocks;
    const uint32_t expected=(seq&1u)?RX_TC:RX_HT;
    if((rx&(RX_HT|RX_TC))!=expected) { r.missed_events++; latch_fault(4); return; }
    const uint32_t interval=t-r.last_irq_cycle;
    if(seq) {
        if(interval<r.min_irq_interval)r.min_irq_interval=interval;
        if(interval>r.max_irq_interval)r.max_irq_interval=interval;
    }
    r.last_irq_cycle=t;
    r.rx_blocks=seq+1;
    // Startup SAI flags are cleared before audio release. In playing/switch
    // mode a hardware overrun/underrun is terminal and visible in the report.
    if(sai1.block_a.overrun_underrun() || sai1.block_b.overrun_underrun()) {
        sai1.block_a.overrun_underrun_clear();
        sai1.block_b.overrun_underrun_clear();
        if(r.phase!=1) { r.sai_errors++; latch_fault(9); return; }
    }
    const unsigned half=seq&1u;
    const unsigned slot=(seq+3u)&(TX_BLOCKS-1u);
    uint32_t words[B]={};
    const bool playing=!r.paused;
    bool stop_after_block=false;
    const unsigned mode=r.active_mode;
    if(playing) {
        volatile u2_nam_listen_mode_t &m=r.mode[mode];
        float in[B],out[B];
        for(unsigned i=0;i<B;i++) {
            // Original signed 24-bit left-channel extraction.
            const int32_t x=static_cast<int32_t>(adc_data[half*B+i].left)>>8;
            in[i]=x*ADC_SCALE;
            if(x>7600000 || x<-7600000)m.adc_near_clip++;
            peak(m.input_peak,in[i]);
        }
        const float *ip[]={in}; float *op[]={out};
        const uint32_t k0=cycles();
        nam_a2lite_process(&engine,ip,op,B);
        const uint32_t kd=cycles()-k0;
        m.blocks++;
        m.kernel_cycles_sum+=kd;
        if(kd<m.min_kernel_cycles)m.min_kernel_cycles=kd;
        if(kd>m.max_kernel_cycles)m.max_kernel_cycles=kd;
        const bool switching=r.requested_mode!=mode;
        for(unsigned i=0;i<B;i++) {
            const float y=out[i];
            if(!finite32(y)) { m.nonfinite++; latch_fault(7); return; }
            peak(m.nam_peak,y);
            if(switching) {
                if(fade>0.0f)fade-=1.0f/FADE_SAMPLES;
            } else if(fade<1.0f)fade+=1.0f/FADE_SAMPLES;
            float v=y*OUTPUT_GAIN*fade;
            if(v>1.0f) { v=1.0f; m.dac_clip++; }
            else if(v<-1.0f) { v=-1.0f; m.dac_clip++; }
            peak(m.dac_peak,v);
            // Shift unsigned representation: no signed-left-shift UB.
            words[i]=static_cast<uint32_t>(static_cast<int32_t>(v*8388607.0f))<<8;
        }
        stop_after_block=switching && fade==0.0f;
    } else r.silent_blocks++;
    // Do not write a slot already being read by TX DMA, or one too close
    // to the next DMA fetch. Check actual NDTR, not only ISR parity.
    const uint32_t ndtr=dma_reg(0x2c);
    r.last_tx_ndtr=ndtr;
    const uint32_t guard=(slot*WORDS_PER_BLOCK-(TX_WORDS-ndtr))&(TX_WORDS-1u);
    if(ndtr>TX_WORDS || guard<MIN_TX_GUARD || guard>TX_WORDS-WORDS_PER_BLOCK) {
        r.tx_window_errors++; latch_fault(5); return;
    }
    if(guard<r.min_tx_guard_words)r.min_tx_guard_words=guard;
    if(dma_reg(0x04)&(RX_HT|RX_TC)) { r.missed_events++; latch_fault(4); return; }
    for(unsigned i=0;i<B;i++) {
        dac_data[slot*B+i].left=words[i];
        dac_data[slot*B+i].right=words[i];
    }
    barrier();
    const uint32_t dt=cycles()-t;
    r.last_irq_cycles=dt;
    if(playing) {
        volatile u2_nam_listen_mode_t &m=r.mode[mode];
        if(dt>m.max_irq_cycles)m.max_irq_cycles=dt;
        if(dt>=r.budget_cycles) { m.over_budget++; latch_fault(6); return; }
    } else if(dt>=r.budget_cycles) { latch_fault(6); return; }
    if(stop_after_block) {
        // Publish acknowledgement only after the last faded-out block is
        // queued and engine access has finished. Main owns it until release.
        barrier();
        r.paused=1;
    }
}

int main(void) {
    volatile u2_nam_listen_report_t &r=g_u2_nam_listen;
    memset((void*)&r,0,sizeof(r));
    memset((void*)adc_data,0,sizeof(adc_data));
    memset((void*)dac_data,0,sizeof(dac_data));
    r.version=2; r.phase=1; r.paused=1;
    r.cpu_hz=rcc.sys_clock_freq(); r.budget_cycles=r.cpu_hz/3000u;
    r.state_bytes=sizeof(state); r.instance_bytes=sizeof(engine); r.weights_bytes=sizeof(model);
    r.rx_bytes=sizeof(adc_data); r.tx_bytes=sizeof(dac_data); r.output_gain=OUTPUT_GAIN;
    r.min_irq_interval=r.min_tx_guard_words=0xffffffffu;
    for(unsigned i=0;i<3;i++)r.mode[i].min_kernel_cycles=0xffffffffu;
    init_pins();
    init_codec_spi();
    void disp_init(void);
    disp_init(); // existing OLED DMA driver; no legacy display task
    uint32_t t=cycles();
    for(unsigned i=0;i<64;i++)__asm__ volatile("nop");
    if(cycles()==t || !r.budget_cycles)latch_fault(2);
    else if(!load_model(0))latch_fault(1);
    if(!r.fault) {
        show_line(names[0]);
        init_encoder();
        start_audio();
        streams_started=true;
        if(!r.fault)release_codec();
        resume_audio_if_ready();
    }
    bool fault_shown=false;
    for(;;) {
        check_audio_watchdog();
        if(r.fault) {
            gpiod.pin7_reset();
            r.phase=4;
            if(!fault_shown) {
                char message[]="NAM AUDIO ERROR 0   ";
                message[16]=static_cast<char>('0'+r.fault);
                show_line(message);
                fault_shown=true;
            }
            __asm__ volatile("nop");
            continue;
        }
        if(r.paused) {
            // ISR still services DMA with zeros; no lock or long IRQ mask.
            r.phase=3;
            const unsigned next=r.requested_mode;
            if(next!=r.active_mode) {
                if(!load_model(next)) { latch_fault(1); continue; }
                if(r.fault)continue;
                r.active_mode=next;
                r.switches++;
                show_line(names[next]);
            }
            if(r.fault)continue;
            // An encoder turn during loading remains pending; stay muted
            // until the most recent request has been loaded.
            resume_audio_if_ready();
        }
        __asm__ volatile("nop");
    }
}
#endif /* U2_NAM_LISTEN */
