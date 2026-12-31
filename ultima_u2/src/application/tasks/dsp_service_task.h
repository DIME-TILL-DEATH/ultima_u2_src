#pragma once

#include "processing/audio_process.h"

// Only the GUI task submits edits. The audio task submits initial globals
// before GUI startup. No descriptor writes or service calls from IRQs.
class dsp_service_task_t final : public task_t
{
public:
	dsp_service_task_t(const char *name, int stack, int priority)
		: task_t(name, stack, priority, false) {}

	void request(TModuleRuntime &runtime, uint32_t mask);
	void invalidatePreset();
	void preparePreset();
	void requestTunerCompressor(bool fromSwitch);
	void applyReady();
	bool routePending() const { return __atomic_load_n(&routeHeld, __ATOMIC_ACQUIRE); }

private:
	void code() override;
	uint32_t ready = 0, routeHeld = 0;
	enum class TunerMode { Off, Enable, Fixed };
	TunerMode tunerMode = TunerMode::Off;
};

extern dsp_service_task_t *dsp_service_task;
