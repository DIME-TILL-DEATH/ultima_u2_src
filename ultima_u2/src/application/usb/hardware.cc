#include "tinyusb_sdk.h"
#include "hardware/ultima_u2/panel.h"

void Board::initCableDetection()
{
    gpioa.clock_enable();
    gpioa.pin(gpio_t::mode_t::pin9_t::input, gpio_t::pull_t::pin9_t::down);
    exti.pin9_interrupt_masked();
}

extern "C" void usb_irq_enable() { nvic.otg_fs_enable(); }
extern "C" void usb_irq_disable() { nvic.otg_fs_disable(); }
IRQ_HANDLER(otg_fs) { tud_int_handler(0); }
extern "C" uint32_t tusb_time_millis_api()
{
    return (cpu_exception_num() ? xTaskGetTickCountFromISR() : xTaskGetTickCount()) * portTICK_PERIOD_MS;
}
namespace Usb {
bool cablePresent() { return (gpioa.input & gpio_t::b9) != 0; }
void hardwareInit()
{
    rcc.usbfs_enable();
    rcc.usbfs_reset();
    syscfg.clock_enable();
    gpioa.clock_enable();
    gpioa.pin(gpio_t::mode_t::pin11_t::alternate_function,
              gpio_t::mode_t::pin12_t::alternate_function,
              gpio_t::output_speed_t::pin11_t::very_high,
              gpio_t::output_speed_t::pin12_t::very_high,
              gpioa_t::af_t::pin11_t::otgfs_dm,
              gpioa_t::af_t::pin12_t::otgfs_dp);
    nvic.otg_fs_disable();
    nvic.otg_fs_priority(configMAX_SYSCALL_INTERRUPT_PRIORITY);
}
void hardwareStop()
{
    nvic.otg_fs_disable();
    rcc.usbfs_reset();
    rcc.usbfs_disable();
}
}
extern "C" void usb_serial_number(char out[25])
{
    // STM32F765: 96-bit unique device ID. Stable across USB profiles.
    const volatile uint32_t* uid = reinterpret_cast<const volatile uint32_t*>(0x1FF0F420u);
    static const char hex[] = "0123456789ABCDEF";
    for (unsigned word = 0; word < 3; ++word) {
        const uint32_t v = uid[word];
        for (unsigned n = 0; n < 8; ++n)
            out[word * 8 + n] = hex[(v >> (28 - n * 4)) & 15u];
    }
    out[24] = 0;
}
