#pragma once

#include "processing/audio_process.h"

// One editor (GuiTask). IRQs only sample the relevant scalars.
class SystemState final
{
public:
	SystemState() = default;
	SystemState(const SystemState&) = delete;
	SystemState& operator=(const SystemState&) = delete;

	void connect(AbstractStage &gate, AbstractStage &metro, AbstractStage &master);
	bool initialize();
	bool save() const;
	bool selectPreset(uint8_t number);
	uint8_t preset() const { return current; }
	uint8_t previousPreset() const { return previous; }

	TModuleRuntime &gate() { return gateSlot; }
	TModuleRuntime &metronome() { return metroSlot; }
	TModuleRuntime &master() { return masterSlot; }
	bool owns(const TModuleRuntime *slot) const
	{
		return slot == &gateSlot || slot == &metroSlot || slot == &masterSlot;
	}

	void enterTuner(bool fromSwitch);
	void leaveTuner() { tuner = false; }
	bool tunerActive() const { return tuner; }
	void nextSwitchMode();
	void toggleExpressionPort();
	bool setCalibration(uint16_t heel, uint16_t toe);
	void toggleGlobalCab();
	void adjustMidiChannel(bool increase);
	void pedalConnected(bool connected) { detected = connected; }

	uint8_t switchMode() const { return mode; }
	uint8_t midiChannel() const { return channel; }
	bool controllerPort() const { return controller; }
	bool pedalAvailable() const { return detected && !controller; }
	bool cabBypassed() const { return bypass; }
	uint8_t pedalPosition(uint16_t sample) const;

private:
	TModuleDescriptor gateData = makeNoiseGateModule(-3, 0);
	TModuleDescriptor metroData = makeMetronomeModule(-2, 0, STEREO_CHANNEL);
	TModuleDescriptor masterData = makeMasterLevelModule();
	TModuleRuntime gateSlot{&gateData, nullptr}, metroSlot{&metroData, nullptr}, masterSlot{&masterData, nullptr};

	// Both ordered endpoints are published together to the ADC interrupt.
	uint32_t calibration = 0;
	uint8_t current = 1, previous = 1, channel = 0, mode = 4;
	uint8_t legacySwitch = 0, legacyType = 0, reserved = 0;
	bool controller = true, bypass = false, detected = false;
	bool writable = true, tuner = false;
};

extern SystemState systemState;
