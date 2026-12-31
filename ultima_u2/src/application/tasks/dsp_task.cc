#include "dsp_service_task.h"
#include <u2_system.h>
#include "dsp_task.h"

#include "init.h"
#include "preset.h"
#include "processing/audio_process.h"
#include "processing/gatestage.h"
#include "processing/metronome.h"
#include "processing/volumestage.h"

dsp_task_t *dsp_task;

void dsp_task_t::code()
{
	audioProcessInit();

	extern GateStage gate_glob;
	systemState.connect(gate_glob, metronome, masterOutput);
	dsp_service_task->request(systemState.metronome(), AbstractStage::fullRefresh);

	while(1)
	{
		block_request->take_from_task();

		dsp_service_task->applyReady();
		audioProcessBlock();
	}
}
//------------------------------------------------------------------------------
