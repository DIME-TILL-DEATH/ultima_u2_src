#include "exti.h"
#include "ports/external_ports.h"

void SwitchPort::configure(Mode mode)
{
	gpiob.clock_enable();
	exti.pin10_interrupt_masked();
	exti.pin12_interrupt_masked();
	exti.pin12_falling_trigger_disable();
	exti.pin12_rising_trigger_disable();
	exti.pin10_falling_trigger_disable();
	exti.pin10_rising_trigger_disable();
	Board::acknowledge<10>();
	Board::acknowledge<12>();
	if(mode == Mode::Switches)
	{
		syscfg.exti10_pb();
		syscfg.exti12_pb();
		gpiob.pin10_mode_input();
		gpiob.pin10_pull_no();
		gpiob.pin12_mode_input();
		gpiob.pin12_pull_no();
		// uTX feeds PB_TX via R1D. Release the driver, keep UART idle high.
		gpiob.pin13_pull_up();
		gpiob.pin13_mode_input();
		exti.pin12_falling_trigger_enable();
		exti.pin10_falling_trigger_enable();
		exti.pin12_interrupt_unmasked();
		exti.pin10_interrupt_unmasked();
	}
	else
	{
		gpiob.pin12_mode_alternate_function();
		gpiob.pin12_output_type_pull_push();
		gpiob.pin12_pull_no();
		gpiob.pin12_output_speed_very_high();
		gpiob.pin12_af_uart5_rx();
		gpiob.pin13_mode_alternate_function();
		gpiob.pin13_output_type_pull_push();
		gpiob.pin13_pull_no();
		gpiob.pin13_output_speed_very_high();
		gpiob.pin13_af_uart5_tx();
	}
}
