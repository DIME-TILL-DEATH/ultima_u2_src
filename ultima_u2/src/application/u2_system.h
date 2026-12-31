#ifndef U2_SYSTEM_H_
#define U2_SYSTEM_H_

#include "appdefs.h"

struct system_file_t
{
	uint8_t preset_num;
	uint16_t exp_calib_lo;
	uint16_t exp_calib_hi;
	uint8_t exp_On_Off;
	uint8_t fs_inver = 4;
	uint8_t fs_singl_duble;
	uint8_t extFS_type;
	uint8_t preset_old;
	uint8_t midi_ch;
	uint8_t gat_on = 0;
	uint8_t gat_thresh = 0;
	uint8_t gat_att = 0;
	uint8_t gat_dec = 10;
	uint8_t glob_cab = 0;
	uint8_t f_sw_exp = 1;
	// сюда дописывать чего угодно и сколько угодно
};

extern system_file_t system_file;

namespace System
{
void initialize();
void enterTuner(bool fromSwitch);
void nextSwitchMode();
void toggleExpressionPort();
void setCalibration(uint16_t low, uint16_t high);
void toggleGlobalCab();
void adjustMidiChannel(bool increase);
bool save();
}


#endif /* U2_SYSTEM_H_ */
