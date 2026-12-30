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

//enum
//{
//	start_screen,
//	men_edit,
//	men_edit1,
//	preamp_menu,
//	amp_menu,
//	equalis,
//	reverb_menu,
//	volum,
//	name_edit,
//	cab_onoff,
//	eq_para,
//	fs_para,
//	fs_proc,
//	filt_para,
//	ext_fs1,
//	ext_fs2,
//	save_men,
//	calibrate,
//	exspression_list,
//	od_menu,
//	eff_menu,
//	del_menu,
//	mas_vol,
//	early_menu,
//	od_t_menu,
//	browser_menu,
//	save_confirm_menu,
//	gate_menu,
//	system_menu,
//	compresss_men,
//	cab_vol_ind,
//	tap_del_menu,
//	metronome_menu,
//	tuner,
//	clear_menu,
//	over_menu,
//	phaz_edit,
//	flan_edit
//};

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
//extern uint8_t edit_fl;
//extern uint16_t ind_poin;
//extern const uint8_t rev_type_list[][10];
//extern const uint8_t menu_list[][16];
extern const uint8_t eq_list[][10];
//extern uint8_t imya[];
//extern uint8_t imya1[];
//extern uint8_t imya_t[];
//extern uint8_t imya1_t[];
//extern uint8_t imya_temp;
extern uint8_t prog;
//extern uint8_t prog1;
//extern uint8_t condish;
//extern uint8_t prog_flag;
extern volatile uint8_t impulse_flag;

// Shared preset/IR operations used by the legacy preset code and IrBrowserMenu.
//extern uint8_t load_i;
//uint8_t wav_read(char* path);
//void load_imp(void);
//extern uint8_t re_par[];
//extern const uint8_t eff_type[][7];
extern int32_t del_p1;
extern uint8_t prog_data[];
//extern float chor_rate;
extern uint16_t rev_pre;
extern float adc_delta;
extern float pream_vol;
extern float od_volume;
extern volatile uint8_t ind_clean;
extern volatile uint8_t ind_clean1;
//extern uint8_t right_ind_fl;
//extern uint8_t left_ind_fl;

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

//	void prog_ch(void);
//	void preset_check(void);
//	void preset_set(void);
	// Producers only publish requests. Navigation belongs to code().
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

//	inline void main_screen(uint8_t type)
//	{
//		encoder_fl1 = encoder_but = edit_but = edit_fl = 0;
//		ind_poin = 0;
//		display_task->line_5x7_clean(2, 0, (char*) imya);
//		display_task->line_5x7_clean(2, 1, (char*) imya);
//		display_task->line_5x7_clean(0, 2, (char*) "             ");
//		display_task->line_5x7_clean(0, 3, (char*) "             ");
//		display_task->line_5x7_clean(0, 4, (char*) "                     ");
//		display_task->line_5x7_clean(0, 5, (char*) "                     ");
//		display_task->line_5x7_clean(0, 6, (char*) "                     ");
//		display_task->line_5x7_clean(0, 7, (char*) "                     ");
//		if(!imya_temp)
//		{
//			display_task->line_5x7(2, 0, (char*) imya, 0);
//			display_task->line_5x7(2, 1, (char*) imya1, 0);
//		}
//		else
//		{
//			display_task->line_5x7(2, 0, (char*) imya_t, 0);
//			display_task->line_5x7(2, 1, (char*) imya1_t, 0);
//		}
//		if(!type)
//		{
//			display_task->prog_indic(prog, 1, prog_flag);
//			condish = start_screen;
//			display_task->icon_eff(0);
//		}
//		else
//		{
//			display_task->prog_indic(prog1, 1, prog_flag);
//			display_task->icon_eff(1);
//		}
//		display_task->line_12x13(16, 6, (char*) "IR CabSim/FX", 0);
//	}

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

//inline void clean_fl(void)
//{
//	encoder_fl1 = encoder_but = edit_but = encoder_but_dub_short = encoder_but_dub_long = foot_sw_dub_long = ext_but_long_fl = 0;
//}
extern gui_task_t *gui_task;

//extern uint8_t indic_impul;
//extern uint8_t del_men_fl;
extern const float tap_tim_v[];

#endif /* __GUI_H__ */
