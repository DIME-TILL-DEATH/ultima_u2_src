#include "controls.h"
#include "panel_contacts.h"
#include "ports/indicators.h"
#include "ports/panel.h"
#include <u2_system.h>
#include "cc_task.h"
#include "init.h"

#include "tasks/display_task.h"

cc_task_t *cc_task;
volatile uint8_t ind_flag = 0;
//volatile uint8_t uart_flag = 0;
static volatile uint8_t uart_flag = 0;

//------------------------------------------------------------------------------
cc_task_t::cc_task_t(const char *name, const int stack_size, const int priority) :
		task_t(name, stack_size, priority, false)
{

}
//------------------------------------------------------------------------------

namespace {
bool publishSwitch(uint8_t selector, uint8_t &position, Indicators::Led led)
{
	if(tap_ext_fl == selector - 1)
	{
		tap_temp_global();
		return false;
	}
	position = !position;
	Indicators::set(led, position);
	controls.pending.selector = selector;
	controls.pending.position = position;
	controls.pending.foot = true;
	return true;
}
}

void cc_task_t::code()
{
	PanelContacts contacts;
	for(;;)
	{
		scheduler_t::enter_critical();
		const auto number = uart_flag;
		uart_flag = 0;
		const auto frame = Panel::read();
		if(!(frame.fresh & Panel::B1)) contacts.disconnectB();
		contacts.sample(frame, xTaskGetTickCount() * portTICK_PERIOD_MS);
		bool wake = contacts.take(Panel::Edit);
		if(wake) controls.pending.edit = true;
		// Keep the second press latched until GuiTask consumes the first.
		if(!controls.pending.foot)
		{
			if(contacts.take(Panel::B1))
				wake |= publishSwitch(4, ext_fsw_b1, Indicators::Led::B1);
			else if(contacts.take(Panel::B2))
				wake |= publishSwitch(5, ext_fsw_b2, Indicators::Led::B2);
		}
		scheduler_t::exit_critical();
		if(wake) gui_task->update();
		if(number) gui_task->requestPreset(number);
		const bool connected = Panel::pedalConnected();
		if(ind_flag != connected)
		{
			ind_flag = connected;
			gui_task->ind_exp_on(ind_flag);
		}
		delay(1);
	}
}

IRQ_HANDLER(uart5)
{
//	uart5.tx_data = uart5.rx_data;
	static uint8_t midi_id = 0;
	const uint8_t data = uart5.rx_data;
	uart5.tx_data = data;
	switch(midi_id)
	{
	case 0:
		if(data == (systemState.midiChannel() | 0xc0))
			midi_id = 1;
		break;
	case 1:
//		if(uart5.rx_data < FS_PRESETS_COUNT)
		if(data < FS_PRESETS_COUNT)
		{
//			prog1 = (uart5.rx_data + 1);
//			{
//				uart_flag = 1;
//			}
			if(data + 1 != systemState.preset()) uart_flag = data + 1;
		}
		midi_id = 0;
		break;
	}
	uart5.rx_data_flush_request_enable();
}
