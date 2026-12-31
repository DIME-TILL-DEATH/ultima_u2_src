#pragma once
#include "appdefs.h"
#include "usb/device.h"

// Only GuiTask requests attachment, after releasing any local volume.
// Closed is acknowledged after remount, even for a rapid reconnect.
class usb_task_t : public task_t
{
public:
    using task_t::task_t;
    enum Phase : uint8_t { Idle, Choose, Cancelled, Requested, Active, Failed, Closed };
    Phase phase() const { return __atomic_load_n(&state, __ATOMIC_ACQUIRE); }
    void request(Usb::Mode mode) { profile = mode; publish(Requested); }
    void cancel() { publish(Cancelled); }
    void acknowledge() { publish(Idle); }
private:
    Phase state = Idle;
    Usb::Mode profile = Usb::Mode::Serial;
    void publish(Phase value) { __atomic_store_n(&state, value, __ATOMIC_RELEASE); }
    void code() override;
};
extern usb_task_t *usb_task;
