#ifndef __GUI_H__
#define __GUI_H__

#include "appdefs.h"

#include "tasks/display_task.h"

typedef union
{
	int32_t val;
	struct
	{
		uint8_t im_0;
		uint8_t im_1;
		uint8_t im_2;
		uint8_t im_3;
	};
} imp_data_t;

#include "preset_bytes.h"

extern uint8_t encoder_fl1;
extern uint8_t encoder_but;
extern uint8_t edit_but;
extern uint8_t encoder_but_dub_short;
extern uint8_t encoder_but_dub_long;
extern uint8_t foot_sw_dub_short;
extern uint8_t foot_sw_dub_long;
extern uint8_t ext_but_long_fl;
extern uint8_t fs_but;
extern const uint8_t eq_list[][10];
extern volatile uint8_t impulse_flag;

extern int32_t del_p1;
extern uint16_t rev_pre;
extern float adc_delta;
extern float pream_vol;
extern float od_volume;
extern volatile uint8_t ind_clean;
extern volatile uint8_t ind_clean1;

class gui_task_t: public task_t
{
public:
	inline gui_task_t(const char *name, const int stack_size, const int priority, size_t update_count) :
			task_t(name, stack_size, priority, false)
	{
		update_request = new semaphore_counting_t(update_count, 0);
	}

	inline void update()
	{
		update_request->give();
	}

	void requestPreset(uint8_t number) { requestedPreset = number; update(); }
	void reloadPreset() { reload = true; update(); }
	void storageReady() { storage = Ready; update(); }
	void usbConnected() { storage = Usb; update(); }
	void storageBusy() { storage = Busy; }
	void notifyTap(uint16_t ticks) { tapPending = ticks; update(); }
	void notifyPedal(uint8_t value) { pedalValue = value; update(); }
	void ind_exp_on(uint8_t pos) { expression = pos; update(); }
	bool selectingPreset() const { return atHome; }
	bool metersEnabled() const { return meters; }
	void blinkIndicators(bool enabled);

	inline void right_ind(void)
	{
		right_ind_fl = 1;
	}
	inline void left_ind(void)
	{
		left_ind_fl = 1;
	}
	inline void right_ind_cl(void)
	{
		right_ind_fl = 0;
		gpioa.pin0_set();
	}
	inline void left_ind_cl(void)
	{
		left_ind_fl = 0;
		gpioa.pin1_set();
	}

	inline void gu_del(uint16_t tim)
	{
		delay(tim);
	}

private:
	void code();

	enum Storage : uint8_t { Busy, Ready, Usb };
	volatile Storage storage = Busy;
	volatile uint8_t requestedPreset = 0;
	volatile int8_t expression = -1;
	volatile int16_t pedalValue = -1;
	volatile uint16_t tapPending = 0;
	volatile bool atHome = false;
	volatile bool meters = false;
	volatile bool right_ind_fl = false;
	volatile bool left_ind_fl = false;
	bool reload = false;

	semaphore_counting_t *update_request;
};

extern gui_task_t *gui_task;

extern const float tap_tim_v[];

#endif /* __GUI_H__ */
