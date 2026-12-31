#include "hardware/ultima_u2/panel.h"
#include <u2_system.h>
#include "sdk.h"
#include "ports/external_ports.h"
#include "gui.h"
#include "init.h"
#include "filt.h"

namespace {
volatile uint16_t adc_val, rawSample;
volatile bool sampling;
}

uint16_t ExpressionPort::calibrationSample()
{
	return rawSample;
}

uint16_t ExpressionPort::position()
{
	return adc_val;
}
void ExpressionPort::configure(Mode mode)
{
	Board::enableSwitchInputs(false);
	sampling = false;
	adc.converter_1.clock_enable();
	adc.converter_1.eoc_interrupt_disable();
	adc.converter_1.power_off();
	gpiob.clock_enable();
	gpiob.pin0_mode_input();
	gpiob.pin0_pull_no();
	gpiob.pin1_mode_input();
	gpiob.pin1_pull_no();
	gpioc.clock_enable();
	gpioe.clock_enable();
	// R21D and R20D provide switched 10k bias via PC5 and PE11.
	if(mode == Mode::Switches)
	{
		gpioc.pin5_set();
		gpioe.pin11_set();
	}
	else
	{
		gpioc.pin5_reset();
		gpioe.pin11_reset();
	}
	gpioc.pin5_mode_output();
	gpioc.pin5_output_type_pull_push();
	gpioc.pin5_pull_no();
	gpioc.pin5_output_speed_high();
	gpioe.pin11_mode_output();
	gpioe.pin11_output_type_pull_push();
	gpioe.pin11_pull_no();
	gpioe.pin11_output_speed_high();
	if(mode == Mode::Switches)
	{
		Board::enableSwitchInputs(true);
		return;
	}
	nvic.adc_enable();
	nvic.adc_priority(configMAX_SYSCALL_INTERRUPT_PRIORITY + 2);

	gpiob.pin(gpio_t::mode_t::pin0_t::analog);

	gpiob.pin1_set();
	gpiob.pin1_mode_output();
	gpiob.pin1_output_type_pull_push();
	gpiob.pin1_pull_no();
	gpiob.pin1_output_speed_very_high();

	adc.reset();

	adc.converter_1.power_off();
	adc.converter_1.regular_sequence_1_converion_channel(8);
	adc.converter_1.regular_sequence_length(1);
	adc.converter_1.channel_8_sampling_time_cycles_480();
	adc.converter_1.scan_mode_enable();
	adc.converter_1.continuous_conversion_disable();
	sampling = true;
	adc.converter_1.eoc_interrupt_enable();
	adc.converter_1.power_on();
	adc.converter_1.conversion_regular_channels_start();
}

uint16_t adc_buff[32];
volatile uint8_t adc_po;
volatile uint16_t adc_bu1[2];

uint16_t mediann(uint16_t *array, int length)  // массив и его длина
{
	uint16_t slit = length / 2;
	for(uint16_t i = 0;i < length;i++)
	{
		uint16_t s1 = 0, s2 = 0;
		uint16_t val = array[i];
		for(int j = 0;j < length;j++)
		{
			if(array[j] < val)
			{
				if(++s1 > slit)
					goto aaa;
			}
			else if(array[j] > val)
			{
				if(++s2 > slit)
					goto aaa;
			}
		}
		return val;
		aaa: ;
	}
	return 0;  // чистая формальность, досюда исполнение никогда не доходит
}

volatile uint8_t adc_old;

extern uint16_t light_per_po;
IRQ_HANDLER(adc)
{
	adc.converter_1.regular_channel_eoc_clear();
	if(!sampling) return;
	rawSample = adc.converter_1.regular_data;
	adc_val = systemState.pedalPosition(rawSample);
	adc_buff[adc_po++] = adc_val;
	if(adc_po == 32)
		adc_po = 0;
	adc_val = mediann(adc_buff, 32);
	if(adc_val != adc_bu1[0])
	{
		if((adc_val != adc_bu1[1]))
		{
			if(systemState.pedalAvailable() && (adc_val != adc_old))
			{
				gui_task->notifyPedal(adc_val);
				adc_old = adc_val;
				light_per_po = adc_val >> 1;
			}
		}
	}
	adc.converter_1.conversion_regular_channels_start();
}
