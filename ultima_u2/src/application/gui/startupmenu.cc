#include "startupmenu.h"
#include "tasks/display_task.h"

void StartupMenu::show(TShowMode mode)
{
	display_task->clear();
	display_task->line_12x13(14, 0, "AMT PANGAEA", 0);
	display_task->line_12x13(28, 3, "ULTIMA U2", 0);
	display_task->line_12x13(20, 6, "UNIVERSAL", 0);
	task_t::delay(1500);
	display_task->clear();

	char version[16] = {};
	memcpy(version, "Ver.", 4);
	memcpy(version + 4, FIRMWARE_VER, 7);
	display_task->line_12x13(21, 3, version, 0);
	task_t::delay(500);
}
