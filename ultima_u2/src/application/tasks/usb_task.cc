#include "usb_task.h"
#include "gui.h"

usb_task_t *usb_task;

void usb_task_t::code()
{
    for (;;) {
        delay(10);
        if (!Usb::cablePresent()) continue;
        delay(30);
        if (!Usb::cablePresent()) continue;
        publish(Choose);
        gui_task->update();
        while (phase() == Choose && Usb::cablePresent()) delay(10);
        // Only GuiTask can leave Choose, including cancellation on unplug.
        while (phase() == Choose) {
            gui_task->update();
            delay(10);
        }
        if (phase() == Requested && Usb::cablePresent()) {
            const bool ok = Usb::start(profile);
            publish(ok ? Active : Failed);
            gui_task->update();
            while (Usb::cablePresent()) {
                if (ok) Usb::service();
                else delay(20);
            }
            if (ok) Usb::stop();
        }
        publish(Closed);
        gui_task->update();
        while (phase() != Idle) delay(10);
    }
}
