#pragma once
#include "processing/audio_process.h"
struct DspMock
{
	uint32_t takeApplied() { return 0; }
	void request(TModuleRuntime &r, uint32_t mask)
	{
		r.changedParams |= mask;
		++r.requestedRevision;
	}
	void requestTunerCompressor(bool) {}
	void invalidatePreset() {}
	void preparePreset() {}
} mockService, *dsp_service_task = &mockService;
