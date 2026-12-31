#include "gui.h"
#include "gui/mainmenu.h"
#include "adc.h"
#include "tasks/dsp_service_task.h"
#include "gui/screens.h"
#include "init.h"
#include "u2_system.h"
#include "fs_browser.h"
#include "footswitch.h"
#include "preset_io.h"

gui_task_t *gui_task;

uint8_t encoder_fl = 0;
uint8_t encoder_fl1 = 0;
uint8_t encoder_but = 0;
uint8_t encoder_but_dub_short = 0;
uint8_t encoder_but_dub_long = 0;
uint8_t edit_but = 0;
uint8_t foot_sw_dub_short = 0;
uint8_t foot_sw_dub_long = 0;
uint8_t ext_but_long_fl = 0;
uint8_t fs_but;
volatile uint8_t ind_clean = 0;
volatile uint8_t ind_clean1 = 0;
uint8_t f_sw_sel = 7;

const float tap_tim_v[6] =
{ 1.0f, 0.6666f, 0.5f, 0.3333f, 0.25f, 2.0f };

void gui_task_t::blinkIndicators(bool enabled)
{
	if(right_ind_fl)
	{
		if(enabled) gpioa.pin0_reset();
		else gpioa.pin0_set();
	}
	if(left_ind_fl)
	{
		if(enabled) gpioa.pin1_reset();
		else gpioa.pin1_set();
	}
}

namespace
{
struct PanelInput
{
	uint8_t direction;
	bool pressed, released, held, edit, foot, footHeld;
	uint8_t selector, position;
};

PanelInput takeInput()
{
	// Caller masks the input interrupts only while taking the snapshot.
	PanelInput event = { uint8_t(encoder_fl1 ? encoder_fl : 0), bool(encoder_but || ext_but_long_fl),
			bool(encoder_but_dub_short), bool(encoder_but_dub_long), bool(edit_but),
			bool(foot_sw_dub_short), bool(foot_sw_dub_long), f_sw_sel, fs_but };
	encoder_fl1 = encoder_but = ext_but_long_fl = edit_but = 0;
	encoder_but_dub_short = encoder_but_dub_long = 0;
	foot_sw_dub_short = foot_sw_dub_long = 0;
	return event;
}
}

void gui_task_t::code()
{
	MainMenu root;
	bool initialized = false;
	Storage previous = Busy;
	for(;;)
	{
		update_request->take_from_task();
		const auto applied = dsp_service_task->takeApplied();
		scheduler_t::enter_critical();
		const Storage state = storage;
		const PanelInput event = takeInput();
		const int8_t pedal = expression;
		const int position = pedalValue;
		pedalValue = -1;
		const uint16_t tap = tapPending;
		const uint8_t preset = requestedPreset;
		expression = -1;
		tapPending = 0;
		requestedPreset = 0;
		scheduler_t::exit_critical();

		if(pedal >= 0) system_file.exp_On_Off = pedal;
		if(state != Ready)
		{
			atHome = false;
			meters = false;
			if(state == Usb && previous != Usb)
			{
				tuner_use = 0;
				root.closeChildren();
				root.showChild(Screens::usb());
			}
			previous = state;
			continue;
		}

		if(!initialized)
		{
			System::initialize();
			PresetIO::load();
			start_irq();
			dsp_service_task->request(masterRuntime, AbstractStage::fullRefresh);
			initialized = true;
			root.show();
		}
		else if(previous != Ready || reload || preset)
		{
			atHome = false;
			meters = false;
			if(tuner_use)
			{
				tuner_use = 0;
				delay(100);
			}
			root.closeChildren();
			if(preset && preset <= FS_PRESETS_COUNT) PresetIO::select(preset);
			else PresetIO::load();
			reload = false;
			root.show(AbstractMenu::ReturnShow);
		}
		else
		{
			if(pedal >= 0 || position >= 0)
				applyExpression(system_file.exp_On_Off && !system_file.f_sw_exp, position >= 0 ? position : adc_get_val());
			bool openTuner = false;
			if(event.foot)
			{
				openTuner = controll_run(event.selector, event.position) && !tuner_use;
			}

			if(openTuner)
			{
				meters = false;
				root.closeChildren();
				root.showChild(Screens::tuner(true));
			}
			else
			{
				AbstractMenu& screen = root.activeMenu();
				if(applied) screen.parametersApplied(applied);
				// Several edges may be latched before one wakeup. Stop delivery
				// as soon as the original recipient requests a transition.
				auto dispatch = [&](bool pending, void (AbstractMenu::*handler)())
				{
					if(pending && !screen.transitionPending() && !reload && !requestedPreset)
						(screen.*handler)();
				};
				dispatch(event.foot, &AbstractMenu::footswitchPressed);
				dispatch(pedal >= 0, &AbstractMenu::expressionChanged);
				if(tap && !preset) setTapTicks(tap);
				dispatch(tap, &AbstractMenu::tapChanged);
				dispatch(true, &AbstractMenu::task);
				dispatch(event.direction == 1, &AbstractMenu::encoderCounterClockwise);
				dispatch(event.direction == 2, &AbstractMenu::encoderClockwise);
				dispatch(event.pressed, &AbstractMenu::encoderPressed);
				dispatch(event.released, &AbstractMenu::encoderDblPressed);
				dispatch(event.held, &AbstractMenu::encoderLongPressed);
				dispatch(event.footHeld, &AbstractMenu::footswitchLongPressed);
				dispatch(event.edit, &AbstractMenu::keyEditEsc);
			}
			if(meters && root.activeMenu().transitionPending()) meters = false;
			root.finishEvent();
		}

		previous = state;
		atHome = &root.activeMenu() == &root;
		meters = root.activeMenu().usesMeters();
	}
}

IRQ_HANDLER(tim4)
{
	tim4.update_interrupt_flag_clear();

	AbstractMenu::blinkRoutine();

	gui_task->update();
}
