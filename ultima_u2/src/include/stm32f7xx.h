#pragma once
/* DWC2 FS port for the SDK_embedded interrupt controller. */
#include <stdint.h>
typedef int IRQn_Type;
#define OTG_FS_IRQn 67
#define USB_OTG_FS_PERIPH_BASE 0x50000000u
#define SystemCoreClock sys_clock_freq_c()
uint32_t sys_clock_freq_c(void);
void usb_irq_enable(void);
void usb_irq_disable(void);
#define NVIC_EnableIRQ(n) ((void)(n), usb_irq_enable())
#define NVIC_DisableIRQ(n) ((void)(n), usb_irq_disable())
#define __NOP() __asm volatile("nop")
