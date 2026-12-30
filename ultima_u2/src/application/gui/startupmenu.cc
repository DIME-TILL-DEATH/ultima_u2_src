#include "startupmenu.h"
#include "allFonts.h"

void StartupMenu::show(TShowMode mode)
{
	sh1106_clear();
	t12x13_line(14, 0, (uint8_t*) "AMT PANGAEA", 0);
	t12x13_line(28, 3, (uint8_t*) "ULTIMA U2", 0);
	t12x13_line(20, 6, (uint8_t*) "UNIVERSAL", 0);
	task_t::delay(1500);
	sh1106_clear();

	char version[16] = {};
	memcpy(version, "Ver.", 4);
	memcpy(version + 4, FIRMWARE_VER, 7);
	t12x13_line(21, 3, (uint8_t*) version, 0);
	task_t::delay(500);
}
