#include "device.h"
#include "tinyusb_sdk.h"
#include "semphr.h"

namespace {
Usb::Mode selected = Usb::Mode::Serial;
SemaphoreHandle_t wake;
bool initialized;
}

namespace Usb {
void hardwareInit();
void hardwareStop();

Mode mode() { return selected; }

bool start(Mode value)
{
    selected = value;
    if (!wake) wake = xSemaphoreCreateBinary();
    if (!wake) return false;

    serialReset();
    storageReset();
    audioReset();
    hardwareInit();

    const tusb_rhport_init_t init = {TUSB_ROLE_DEVICE, TUSB_SPEED_FULL};
    if (!tusb_init(0, &init)) {
        if (tud_inited()) tud_deinit(0);
        hardwareStop();
        return false;
    }

    initialized = true;
    return true;
}

void service()
{
    if (!initialized) return;

    // Drain queued IRQ events without waiting inside TinyUSB. The event
    // semaphore wakes us promptly for ISO transfers even between RTOS ticks.
    tud_task_ext(0, false);
    if (selected == Mode::Serial) serialService();
    else if (selected == Mode::Audio) {
        if (!tud_mounted()) audioReset();
        else audioService();
    }

    xSemaphoreTake(wake, 1);
}

void stop()
{
    audioReset();
    if (!initialized) return;

    tud_deinit(0);
    hardwareStop();
    initialized = false;
}

}

extern "C" uint8_t usb_profile()
{
    return static_cast<uint8_t>(Usb::mode());
}

extern "C" bool usb_storage_mode()
{
    return Usb::mode() == Usb::Mode::Storage;
}

extern "C" void tud_event_hook_cb(uint8_t, uint32_t, bool inIsr)
{
    if (!wake) return;
    if (inIsr) {
        BaseType_t woken = pdFALSE;
        xSemaphoreGiveFromISR(wake, &woken);
        portYIELD_FROM_ISR(woken);
    } else {
        xSemaphoreGive(wake);
    }
}

extern "C" void tud_mount_cb()
{
    Usb::serialReset();
    Usb::audioReset();
}

extern "C" void tud_umount_cb()
{
    Usb::serialReset();
    Usb::audioReset();
}
