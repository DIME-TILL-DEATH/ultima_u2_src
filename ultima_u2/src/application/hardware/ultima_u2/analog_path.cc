#include "sdk.h"
#include "panel.h"
#include "ports/analog_path.h"

void Board::initPreamp()
{
	gpioc.pin2_reset();                 // OwerDrive mute
	gpioc.pin2_mode_output();
	gpioc.pin2_output_type_pull_push();
	gpioc.pin2_pull_no();
	gpioc.pin2_output_speed_high();

	gpioc.pin3_reset();                 // OwerDrive type
	gpioc.pin3_mode_output();
	gpioc.pin3_output_type_pull_push();
	gpioc.pin3_pull_no();
	gpioc.pin3_output_speed_high();
}

void AnalogPath::selectPreamp(unsigned mode)
{
	if(mode < 2) gpioc.pin2_set();
	else
	{
		gpioc.pin2_reset();
		if(mode == 2) gpioc.pin3_reset();
		else gpioc.pin3_set();
	}
}
