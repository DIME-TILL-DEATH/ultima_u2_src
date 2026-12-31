#include "compressorstage.h"

#include "math.h"
#include "init.h"
#include <vdt/vdt.h>

void CompressorStage::prepareParams(const TModuleDescriptor &module, uint32_t mask)
{
	const auto *p = module.parameter;
	if(mask & (1u << ENABLED)) pending.enabled = p[ENABLED].value;
	if(mask & ((1u << THRESHOLD) | (1u << RATIO) | (1u << VOLUME)))
	{
		pending.threshold = -(sqrt_f32_main(p[THRESHOLD].value) * (36.0f / sqrt_f32_main(127.0f)) + 24.0f);
		float ratio = p[RATIO].value * (120.0f / 127.0f) + 7.0f;
		pending.ratio = (127 - p[RATIO].value) * (1.0f / 127.0f);
		int output = p[VOLUME].value * (20.0f / 127.0f);
		float makeup = -pending.threshold + pending.threshold / ratio;
		pending.output = (dB2rap(float(output)) * dB2rap(makeup)) * 0.01f;
	}
	if(mask & (1u << ATTACK))
		pending.attack = fast_exp(-1000.0f / ((p[ATTACK].value * (17.0f / 127.0f) + 0.5f) * fs));
	if(mask & (1u << DECAY))
		pending.release = fast_exp(-1000.0f / ((p[DECAY].value * (1000.0f / 127.0f) + 100.0f) * fs));
}

void CompressorStage::applyParams(uint32_t)
{
	m_enabled = pending.enabled;
	m_thres_db = pending.threshold;
	m_ratio = pending.ratio;
	m_outlevel = pending.output;
	m_coef_at = pending.attack;
	m_coef_rel = pending.release;
}

void CompressorStage::process(float* sampleL, float* sampleR)
{
	if(!m_enabled) return;

	for(uint8_t i=0; i<audioBlockSize; i++)
	{
		float bu_sum = fabsf(sampleL[i]);
		bu_sum += m_envelope.DC_OFFSET;
		m_keydB = rap2dB(bu_sum);
		float overdB = m_keydB - m_thres_db;	// delta over threshold
		if(overdB < 0.0f)
			overdB = 0.0f;
		overdB += m_envelope.DC_OFFSET;
		m_envelope.m_envdB = m_envelope.process(overdB, m_coef_at, m_coef_rel);
		overdB = m_envelope.m_envdB - m_envelope.DC_OFFSET;
		float gr = overdB * (m_ratio - 1.0f);
		gr = dB2rap(gr) * m_outlevel;
		sampleL[i] *= gr;

		if(sampleR != nullptr) sampleR[i] *= gr;
	}
}
