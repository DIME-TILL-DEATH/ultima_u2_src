#pragma once
#include "memory_disk.h"
struct fs_browser_task_t : MemoryDisk
{
	int entry = 0;
	void readEntry() {}
	void browser_name(emb_string &name) { name = entry == 0 ? "dir" : entry == 1 ? "test.wav" : "bad.wav"; }
	void curr_path(emb_string &name) { name = "/Impulses"; }
	int status_path() { return entry == 0; }
	void next_notify() { entry = 2; }
	void prev_notify() { entry = 1; }
	void action_notify() { entry = 1; }
	void priority(unsigned long) {}
} fs, *fs_browser_task = &fs;
