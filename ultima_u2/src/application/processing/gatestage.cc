#include "gatestage.h"

#include "math.h"
#include <vdt/vdt.h>

#include "init.h"

GateStage::GateStage()
{
	env = 0.0f;
	gate = 0.0f;

	state = CLOSED;
	t_level = dB2rap(-50.0f);
	a_rate = 1000.0f / fs;
	d_rate = 10.0f / fs;
}

GateStage::~GateStage() = default;

void GateStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	if(mask & (1u << ENABLED)) pending.enabled = p[ENABLED].value;
	if(mask & (1u << THRESHOLD))
	{
		int threshold = -((127 - p[THRESHOLD].value) * (70.0f / 127.0f) + 17.0f);
		pending.threshold = dB2rap(float(threshold));
	}
	if(mask & (1u << ATTACK)) pending.attack = 1000.0f / ((p[ATTACK].value * 10 + 1) * fs);
	if(mask & (1u << DECAY)) pending.decay = 1000.0f / ((p[DECAY].value * 10 + 10) * fs);
}

void GateStage::applyParams(uint32_t)
{
	m_enabled = pending.enabled;
	t_level = pending.threshold;
	a_rate = pending.attack;
	d_rate = pending.decay;
}

void GateStage::process(float* sampleL, float* sampleR)
{
	if(!m_enabled) return;

	for(uint8_t i=0; i<audioBlockSize; i++)
	{
		sampleL[i] *= reductionData[i];

		if(sampleR != nullptr) sampleR[i] *= reductionData[i];
	}
}

void GateStage::sense(float* sample)
{
	for(uint8_t i=0; i<audioBlockSize; i++)
	{
		float sum = dcBlock(sample[i]);
		sum = fabsf(sum);
		if(sum > env)
			env = sum;
		else
			env = 0.0f;
		//------------------------------------------------------------------
		if(state == CLOSED)
		{
			if(env >= t_level)
				state = OPENING;
		}
		else
		{
			if(state == OPENING)
			{
				gate += a_rate;
				if(gate >= 1.0f)
				{
					gate = 1.0f;
					state = OPEN;
				}
			}
			else
			{
				if(state == OPEN)
				{
					if(env < t_level)
						state = CLOSING;
				}
				else
				{
					if(state == CLOSING)
					{
						gate -= d_rate;
						if(env >= t_level)
							state = OPENING;
						else
						{
							if(gate <= 0.0f)
							{
								gate = 0.0f;
								state = CLOSED;
							}
						}
					}
				}
			}
		}
		reductionData[i] = gate;
	}
}
