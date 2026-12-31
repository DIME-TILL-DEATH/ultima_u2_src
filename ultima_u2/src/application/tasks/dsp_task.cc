#include "dsp_service_task.h"
#include <u2_system.h>
#include "dsp_task.h"

#include "init.h"
#include "preset.h"
#include "processing/audio_process.h"
#include "processing/gatestage.h"
#include "processing/metronome.h"

dsp_task_t *dsp_task;

TModuleRuntime metronomeRuntime;

TModuleDescriptor globalGateDecriptor;
TModuleRuntime globalGateRuntime;

//------------------------------------------------------------------------------
void dsp_task_t::code()
{
	audioProcessInit();

	metronomeRuntime.stage = &metronome;
	metronomeRuntime.descriptor = &metronomeModuleDescriptor;
	dsp_service_task->request(metronomeRuntime, AbstractStage::fullRefresh);

	globalGateDecriptor = makeNoiseGateModule(-3, 0);

	extern GateStage gate_glob;
	globalGateRuntime.stage = &gate_glob;
	globalGateRuntime.descriptor = &globalGateDecriptor;

	while(1)
	{
		block_request->take_from_task();

		if(dsp_service_task->applyReady()) gui_task->update();
		audioProcessBlock();
	}
}
//------------------------------------------------------------------------------
