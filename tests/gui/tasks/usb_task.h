#pragma once
#include "appdefs.h"
namespace Usb {
enum class Mode { Serial, Storage, Audio };
inline bool cable = true;
inline bool cablePresent() { return cable; }
}
constexpr unsigned configTICK_RATE_HZ = 1000;
inline unsigned ticks;
inline unsigned xTaskGetTickCount() { return ticks; }
struct UsbMock {
    enum Phase {Idle, Choose, Requested, Cancelled, Active, Closed, Failed} state = Idle;
    Usb::Mode mode{};
    Phase phase() { return state; }
    void request(Usb::Mode m) { mode = m; state = Requested; }
    void cancel() { state = Cancelled; }
    void acknowledge() { state = Idle; }
};
using usb_task_t = UsbMock;
inline UsbMock usbMock, *usb_task = &usbMock;
