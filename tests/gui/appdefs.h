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
constexpr int eSetBits = 1, portMAX_DELAY = -1;
struct Idle {};
struct task_t
{
	task_t(const char *, int, int, bool) {}
	virtual void code() = 0;
	uint32_t bits = 0;
	task_t *get_handle() { return this; }
	void notify_wait(uint32_t, uint32_t clear, uint32_t *value, int)
	{
		if(!bits) throw Idle{};
		*value = bits;
		bits &= ~clear;
	}
	static void delay(int) {}
};
inline void xTaskNotify(task_t *task, uint32_t bits, int action)
{
	assert(action == eSetBits);
	task->bits |= bits;
}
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
	static void sprintf(std::string &out, const char *pattern, uint8_t n)
	{
		out = pattern;
		auto pos = out.find("%2");
		if(pos != std::string::npos) out.replace(pos, 2, std::to_string(100+n).substr(1));
	}
	template <class... Args> static void sprintf(std::string &s, const char *, Args...) { s = "123"; }
};
