#include "sdk.h"
#include "panel.h"
#include "ports/indicators.h"

void Board::initIndicators()
{
	gpioa.pin0_set();
	gpioa.pin0_mode_output();
	gpioa.pin0_output_type_open_drain();
	gpioa.pin0_pull_no();
	gpioa.pin0_output_speed_very_high();

	gpioa.pin1_set();
	gpioa.pin1_mode_output();
	gpioa.pin1_output_type_open_drain();
	gpioa.pin1_pull_no();
	gpioa.pin1_output_speed_very_high();

	gpioe.pin0_set();
	gpioe.pin0_mode_output();
	gpioe.pin0_output_type_open_drain();
	gpioe.pin0_pull_no();
	gpioe.pin0_output_speed_very_high();

	gpioe.pin1_set();
	gpioe.pin1_mode_output();
	gpioe.pin1_output_type_open_drain();
	gpioe.pin1_pull_no();
	gpioe.pin1_output_speed_very_high();

	gpioc.pin13_set();
	gpioc.pin13_mode_output();
	gpioc.pin13_output_type_open_drain();
	gpioc.pin13_pull_no();
	gpioc.pin13_output_speed_high();

	gpiod.pin13_set();
	gpiod.pin13_mode_output();
	gpiod.pin13_output_type_open_drain();
	gpiod.pin13_pull_no();
	gpiod.pin13_output_speed_high();            // TAP LED
}

void Indicators::set(Led led, bool on)
{
	switch(led)
	{
	case Led::A1: if(on) gpioa.pin1_reset(); else gpioa.pin1_set(); break;
	case Led::A2: if(on) gpioa.pin0_reset(); else gpioa.pin0_set(); break;
	case Led::B1: if(on) gpioe.pin1_reset(); else gpioe.pin1_set(); break;
	case Led::B2: if(on) gpioe.pin0_reset(); else gpioe.pin0_set(); break;
	case Led::Tap: if(on) gpiod.pin13_reset(); else gpiod.pin13_set(); break;
	case Led::Effect: if(on) gpioc.pin13_reset(); else gpioc.pin13_set(); break;
	}
}
