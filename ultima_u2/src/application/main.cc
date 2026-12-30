#include "tasks/usb_task.h"
#include "gui.h"
//#include "display/sh1106.h"
#include "controls.h"
#include "fs_browser.h"
#include "spectrum.h"

#include "tasks/display_task.h"
#include "tasks/cc_task.h"
#include "tasks/dsp_task.h"
#include "tasks/dsp_service_task.h"

#include "preset.h"

void init(void);
//----------------------------------------------------------------------------
int main(void)
{
	init();

	memset(&currentPreset, 0, sizeof(currentPreset));

	display_task = new display_task_t("DisplayTask", 5 * configMINIMAL_STACK_SIZE, 0);

	bool usb_suspend = !controls.usb_vbus();

	if(usb_suspend)
		controls.usb_vbus_irq_enable();

	usb_task = new usb_task_t("UsbTask", 5 * configMINIMAL_STACK_SIZE, 0, usb_suspend);
	fs_browser_task = new fs_browser_task_t("FsBrowserTask", 10 * configMINIMAL_STACK_SIZE, 0, !usb_suspend);
	gui_task = new gui_task_t("GuiTask", 30 * configMINIMAL_STACK_SIZE, 0, 16);
	cc_task = new cc_task_t("CcTask", 5 * configMINIMAL_STACK_SIZE, 0);
	dsp_service_task = new dsp_service_task_t("DspServiceTask", 8 * configMINIMAL_STACK_SIZE, 1);
	dsp_task = new dsp_task_t("DspTask", 10 * configMINIMAL_STACK_SIZE, 2);
	spectrum_task = new spectrum_task_t("SpectrumTask", 5 * configMINIMAL_STACK_SIZE, 0);

	scheduler_t::start();

	return 0;
}
