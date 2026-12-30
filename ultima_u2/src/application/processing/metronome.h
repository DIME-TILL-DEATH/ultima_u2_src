#ifndef METRONOME_H_
#define METRONOME_H_

#include "abstractstage.h"

class Metronome : public AbstractStage
{
public:
	Metronome();
	~Metronome() {};

	void process(float* sampleL, float* sampleR) override;
	void prepareParams(const TModuleDescriptor &module, uint32_t mask) override;
	void applyParams(uint32_t mask) override;

private:
	struct
	{
		bool enabled;
		uint32_t interval;
		uint8_t volume;
	} pending{};


	uint32_t metronom_start;
	uint8_t metronom_fl;
	uint8_t metronom_vol;

	uint16_t metronom_counter{0};
	uint32_t temp_counter{0};
	uint32_t metronom_int{0};
};

extern Metronome metronome;
extern TModuleDescriptor metronomeModuleDescriptor;
extern const uint16_t metronom_cod[3935];

#endif /* METRONOME_H_ */
