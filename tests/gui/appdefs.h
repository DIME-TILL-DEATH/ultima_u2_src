#pragma once
#include <cstdint>
#include <cassert>
#include <string>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <vector>
#include <iostream>
using std::min;
using emb_string = std::string;
#define IRQ_HANDLER(x) void irq_##x()
#define FS_PRESETS_COUNT 49
struct Timer
{
	int counter = 0;
	bool flag = true;
	void update_interrupt_flag_clear() {}
	bool update_interrupt_flag() { return flag; }
	void enable() {}
	void disable() {}
} tim4, tim6, tim9;
struct Pin
{
	void pin0_set() {}
	void pin1_set() {}
	void pin0_reset() {}
	void pin1_reset() {}
	void pin2_set() {}
	void pin2_reset() {}
	void pin3_set() {}
	void pin3_reset() {}
	void pin13_set() {}
	bool pin3() { return true; }
} gpioa, gpioc, gpiod, gpioe;
struct task_t
{
	task_t(const char *, int, int, bool) {}
	virtual void code() = 0;
	static void delay(int) {}
};
void step();
struct semaphore_counting_t
{
	semaphore_counting_t(int, int) {}
	void give() {}
	void take_from_task() { step(); }
};
struct scheduler_t
{
	static void enter_critical() {}
	static void exit_critical() {}
};
struct emb_printf
{
	template <class... Args> static void sprintf(std::string &s, const char *, Args...) { s = "123"; }
};
