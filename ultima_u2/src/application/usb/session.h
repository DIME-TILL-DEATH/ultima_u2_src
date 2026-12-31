#pragma once
#include "tasks/usb_task.h"
#include "fs_browser.h"

// Called exclusively in GuiTask, between completed local operations.
// Never pass a menu or a file handle to UsbTask.
class UsbSession
{
public:
    enum Event { None, ShowChooser, Choosing, Wait, Drive, Return, Reload, MountFailed, StartFailed };

    bool select(Usb::Mode mode)
    {
        if (usb_task->phase() != usb_task_t::Choose) return false;
        if (mode == Usb::Mode::Storage && !files().beginExport()) return false;
        usb_task->request(mode);
        return true;
    }

    Event poll()
    {
        const auto phase = usb_task->phase();
        if (phase == usb_task_t::Choose) {
            if (!Usb::cablePresent()) {
                usb_task->cancel();
                return Wait;
            }
            if (chooser) return Choosing;
            chooser = true;
            return ShowChooser;
        }
        if (phase == usb_task_t::Requested || phase == usb_task_t::Cancelled) return Wait;
        if (phase == usb_task_t::Idle) return None;

        const bool returning = chooser;
        chooser = false;
        if (phase == usb_task_t::Active) {
            if (files().exported()) return returning ? Drive : Wait;
            return returning ? Return : None;
        }
        // Failed start and physical detach both guarantee the stack is stopped.
        const bool remount = files().exported();
        if (remount) files().endExport();
        if (phase == usb_task_t::Closed) usb_task->acknowledge();
        if (!files().available()) return returning || remount ? MountFailed : None;
        if (phase == usb_task_t::Failed && returning) return StartFailed;
        if (remount) return Reload;
        return returning ? Return : None;
    }
private:
    bool chooser = false;
};
