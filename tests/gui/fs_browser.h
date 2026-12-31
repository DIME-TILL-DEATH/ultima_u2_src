#pragma once
#include "memory_disk.h"
struct FileSystem : MemoryDisk
{
	int entry = 0;
	void readEntry() {}
	void browser_name(emb_string &name) { name = entry == 0 ? "dir" : entry == 1 ? "test.wav" : "bad.wav"; }
	void curr_path(emb_string &name) { name = "/Impulses"; }
	int status_path() { return entry == 0; }
	void next() { entry = 2; }
	void prev() { entry = 1; }
	void action() { entry = 1; }
    bool host = false, fault = false, mounted = false;
    bool mount() { host = false; return mounted = !fault; }
    bool exported() { return host; }
    bool available() { return mounted; }
    bool beginExport() { if (fault) return false; mounted = false; return host = true; }
    bool endExport() { return mount(); }
} fs;
inline auto &files() { return fs; }
