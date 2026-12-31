#ifndef __CONTROLS_H__
#define __CONTROLS_H__

#include "sdk.h"
#include "panel_input.h"

class controls_t
{
public:
	inline controls_t()
	{
		gpioa.pin(gpio_t::mode_t::pin9_t::input, gpio_t::pull_t::pin9_t::down);

		syscfg.clock_enable();
		exti.pin9_interrupt_masked();
		nvic.exti9_5_priority(configMAX_SYSCALL_INTERRUPT_PRIORITY);
		nvic.exti9_5_enable();
	}

	inline ~controls_t()
	{
	}

	inline bool usb_vbus()
	{
		return gpioa.input & gpio_t::b9;
	}

    PanelInput pending{};
    PanelInput takeInput()
    {
        const PanelInput snapshot = pending;
        pending = {};
        return snapshot;
    }
};

extern controls_t controls;
#endif
