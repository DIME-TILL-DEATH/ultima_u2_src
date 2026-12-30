#include "usb_task.h"

#include "usbd_storage_if.h"
#include "controls.h"
#include "fs_browser.h"
#include "gui.h"

#include "tasks/display_task.h"

usb_task_t *usb_task;

void usb_task_t::code()
{
	prev_device_state = undefined;
	start();

	while(1)
	{
		pcd_handler(&pcd);
		state_handler();
	}
}

void usb_task_t::start()
{
	usbd_init(&pcd, &usbd, &usbd_descriptors, full_speed);
	usbd_register_class(&usbd, &msc_usbd_class);
	usbd_msc_register_storage(&usbd, &usbd_msc_io);
	usbd_start(&usbd);

	resume();

	controls.usb_vbus_irq_disable();
}
void usb_task_t::stop()
{
	usbd_stop(&usbd);
	usbd_deinit(&usbd);

	// At boot with VBUS present the browser task has never run. Its entry
	// point mounts the volume before waiting for IR navigation requests.
	if(task_utilities_t::task_state(fs_browser_task->get_handle()) == eSuspended)
		fs_browser_task->resume();
	else
		fs_browser_task->start();
	controls.usb_vbus_irq_enable();
//	gui_task->preset_check();
//	gui_task->prog_ch();

	suspend();

}

void usb_task_t::state_handler()
{
	device_state_t curr_device_state = device_state();
	if((curr_device_state == configured) && (prev_device_state != configured))
	{
//		gui_task->suspend();
//		display_task->clear();
//		display_task->line_12x13(5, 0, "PC is connected", 0);
		gui_task->usbConnected();
	}
	if((curr_device_state != configured) && (prev_device_state == configured))
	{
		stop();
	}
	prev_device_state = curr_device_state;
}

