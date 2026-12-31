#include "sdk.h"
#include "panel.h"
#include "ports/panel.h"

void Board::initPanel()
{
	syscfg.exti11_pd();
	syscfg.exti7_pa();

	gpiod.clock_enable();
	gpiod.pin11_mode_input();
	gpiod.pin11_pull_up();
	exti.pin11_falling_trigger_enable();

	gpiod.pin8_mode_input();
	gpiod.pin8_pull_up();

	gpioa.clock_enable();
	gpioa.pin7_mode_input();
	gpioa.pin7_pull_up();
	exti.pin7_falling_trigger_enable();

	gpioa.pin3_mode_input();
	gpioa.pin3_pull_no();
}

bool Panel::pedalConnected()
{
	return gpioa.pin3();
}

namespace {
volatile bool switchesReady;
}

void Board::enableSwitchInputs(bool enabled)
{
	switchesReady = enabled;
}

Panel::Sample Panel::read()
{
	Sample result{0, Edit};
	if(!gpiod.pin8()) result.pressed |= Edit;
	if(switchesReady)
	{
		result.fresh |= B1 | B2;
		if(!gpiob.pin0()) result.pressed |= B1;
		if(!gpiob.pin1()) result.pressed |= B2;
	}
	return result;
}
