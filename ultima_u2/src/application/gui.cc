#include "ports/indicators.h"
#include "controls.h"
#include "usb/session.h"
#include "gui/startupmenu.h"
#include "gui.h"
#include "gui/mainmenu.h"
#include "ports/external_ports.h"
#include "gui/screens.h"
#include "init.h"
#include "u2_system.h"
#include "fs_browser.h"
#include "footswitch.h"
#include "preset_io.h"

gui_task_t *gui_task;

volatile uint8_t ind_clean = 0;
volatile uint8_t ind_clean1 = 0;


const float tap_tim_v[6] =
{ 1.0f, 0.6666f, 0.5f, 0.3333f, 0.25f, 2.0f };

void gui_task_t::blinkIndicators(bool enabled)
{
	if(right_ind_fl) Indicators::set(Indicators::Led::A2, enabled);
	if(left_ind_fl) Indicators::set(Indicators::Led::A1, enabled);
}

void gui_task_t::code()
{
	UsbSession usb;
	MainMenu root;
	bool initialized = false;
	StartupMenu startup;
	startup.show();
	if(!files().mount()) display_task->line_5x7(0, 0, "Mount failed", 0);
	start_irq();
	update();
	for(;;)
	{
		update_request->take_from_task();
		scheduler_t::enter_critical();
		const PanelInput event = controls.takeInput();
		const int8_t pedal = expression;
		const int position = pedalValue;
		pedalValue = -1;
		const uint16_t tap = tapPending;
		const uint8_t preset = requestedPreset;
		expression = -1;
		tapPending = 0;
		requestedPreset = 0;
		scheduler_t::exit_critical();

		if(pedal >= 0) systemState.pedalConnected(pedal);
		auto deliver = [&](bool choosing)
		{
			AbstractMenu& screen = root.activeMenu();
			// Several edges may be latched before one wakeup. Stop delivery
			// as soon as the original recipient requests a transition.
			auto dispatch = [&](bool pending, void (AbstractMenu::*handler)())
			{
				if(pending && !screen.transitionPending() && (choosing || (!reload && !requestedPreset)))
					(screen.*handler)();
			};
			if(!choosing)
			{
				dispatch(event.foot, &AbstractMenu::footswitchPressed);
				dispatch(pedal >= 0, &AbstractMenu::expressionChanged);
				if(tap && !preset) setTapTicks(tap);
				dispatch(tap, &AbstractMenu::tapChanged);
				dispatch(true, &AbstractMenu::task);
			}
			dispatch(event.direction == 1, &AbstractMenu::encoderCounterClockwise);
			dispatch(event.direction == 2, &AbstractMenu::encoderClockwise);
			dispatch(event.pressed, &AbstractMenu::encoderPressed);
			if(choosing)
			{
				// Encoder movement must cancel auto-connect even on the last tick.
				dispatch(!event.pressed, &AbstractMenu::task);
				return;
			}
			dispatch(event.released, &AbstractMenu::encoderDblPressed);
			dispatch(event.held, &AbstractMenu::encoderLongPressed);
			dispatch(event.footHeld, &AbstractMenu::footswitchLongPressed);
			dispatch(event.edit, &AbstractMenu::keyEditEsc);
		};

		const auto connection = usb.poll();
		switch(connection)
		{
		case UsbSession::ShowChooser:
			atHome = false;
			meters = false;
			if(systemState.tunerActive())
			{
				systemState.leaveTuner();
				delay(100);
				PresetIO::restoreProcessing();
			}
			else if(root.activeMenu().menuType() == MENU_IR_BROWSER) PresetIO::restoreImpulse();
			root.showChild(Screens::usb(usb));
			continue;
		case UsbSession::Choosing:
			deliver(true);
			continue;
		case UsbSession::Wait: continue;
		case UsbSession::Drive:
			root.showChild(Screens::usbDrive());
			continue;
		case UsbSession::MountFailed:
			root.closeChildren();
			display_task->clear();
			display_task->line_5x7(0, 0, "Mount failed", 0);
			continue;
		case UsbSession::Reload:
			initialized = false;
			reload = false;
			// Fall through to re-read both system.ult and the selected preset.
			[[fallthrough]];
		case UsbSession::StartFailed:
		case UsbSession::Return:
			root.closeChildren();
			break;
		case UsbSession::None: break;
		}
		if(!files().available()) continue;

		if(!initialized)
		{
			const bool settingsOk = systemState.initialize();
			PresetIO::load();
			initialized = true;
			root.show();
			if(!settingsOk) display_task->line_5x7(0, 7, "System file error", 0);
		}
		else if(reload || preset)
		{
			atHome = false;
			meters = false;
			if(systemState.tunerActive())
			{
				systemState.leaveTuner();
				delay(100);
			}
			root.closeChildren();
			if(preset && preset <= FS_PRESETS_COUNT) PresetIO::select(preset);
			else PresetIO::load();
			reload = false;
			root.show(AbstractMenu::ReturnShow);
		}
		else if(connection != UsbSession::None) root.show(AbstractMenu::ReturnShow);
		else
		{
			if(pedal >= 0 || position >= 0)
				applyExpression(systemState.pedalAvailable(), position >= 0 ? position : ExpressionPort::position());
			bool openTuner = false;
			if(event.foot)
			{
				openTuner = controll_run(event.selector, event.position) && !systemState.tunerActive();
			}

			if(openTuner)
			{
				meters = false;
				root.closeChildren();
				root.showChild(Screens::tuner(true));
			}
			else
			{
				deliver(false);
			}
			if(meters && root.activeMenu().transitionPending()) meters = false;
			root.finishEvent();
		}

		if(connection == UsbSession::StartFailed) display_task->line_5x7(0, 7, "USB start failed", 0);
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
