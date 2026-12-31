#include "ports/indicators.h"
#include "ports/panel.h"
#include <u2_system.h>

#include "init.h"
#include "gui.h"
#include "ports/external_ports.h"
#include "fs_browser.h"
#include "preset_io.h"
#include "footswitch.h"
#include "tasks/dsp_service_task.h"

#include <cstring>

SystemState systemState;

namespace
{
// Existing STM32 system.ult layout. Offset 1 was ABI padding.
constexpr unsigned systemSize = 18;
constexpr char systemPath[] = "/system.ult";
}

void SystemState::connect(AbstractStage &gate, AbstractStage &metro, AbstractStage &master)
{
	gateSlot.stage = &gate;
	metroSlot.stage = &metro;
	masterSlot.stage = &master;
}

bool SystemState::save() const
{
	if(!writable) return false;
	const uint32_t ends = __atomic_load_n(&calibration, __ATOMIC_RELAXED);
	uint8_t bytes[systemSize] = {current, reserved, uint8_t(ends), uint8_t(ends >> 8),
		uint8_t(ends >> 16), uint8_t(ends >> 24), uint8_t(detected), mode, legacySwitch,
		legacyType, previous, channel, 0, 0, 0, 0, uint8_t(bypass), uint8_t(controller)};
	for(unsigned i = 0; i < 4; ++i) bytes[12+i] = gateData.parameter[i].value;
	if(!files().replaceImage(systemPath, bytes, systemSize)) return false;
	uint8_t check[systemSize];
	return files().readImage(systemPath, check, systemSize) == int(systemSize)
		&& !memcmp(bytes, check, systemSize);
}

bool SystemState::selectPreset(uint8_t number)
{
	if(!number || number > FS_PRESETS_COUNT) return false;
	if(number != current)
	{
		previous = current;
		current = number;
	}
	return save();
}

bool SystemState::initialize()
{
	uint8_t bytes[systemSize]{};
	const int n = files().readImage(systemPath, bytes, systemSize);
	const bool empty = n == 0 || n == FileSystem::Absent;
	writable = empty || n == int(systemSize);
	detected = Panel::pedalConnected();
	if(n == int(systemSize))
	{
		current = bytes[0] && bytes[0] <= FS_PRESETS_COUNT ? bytes[0] : 1;
		reserved = bytes[1];
		if(!setCalibration(bytes[2] | bytes[3]<<8, bytes[4] | bytes[5]<<8))
			__atomic_store_n(&calibration, 0, __ATOMIC_RELAXED);
		mode = bytes[7] <= 4 ? bytes[7] : 4;
		legacySwitch = bytes[8];
		legacyType = bytes[9];
		previous = bytes[10] && bytes[10] <= FS_PRESETS_COUNT ? bytes[10] : 1;
		channel = bytes[11] <= 15 ? bytes[11] : 0;
		for(unsigned i = 0; i < 4; ++i)
		{
			const int high = gateData.spec(i).max;
			gateData.parameter[i].value = bytes[12+i] > high ? high : bytes[12+i];
		}
		bypass = bytes[16] != 0;
		controller = bytes[17] != 0;
	}
	else if(empty) gateData.parameter[3].value = 10;
	ExpressionPort::configure(controller ? ExpressionPort::Mode::Switches : ExpressionPort::Mode::Pedal);
	dsp_service_task->request(gateSlot, AbstractStage::fullRefresh);
	dsp_service_task->request(masterSlot, AbstractStage::fullRefresh);
	SwitchPort::configure(mode == 2 ? SwitchPort::Mode::Midi : SwitchPort::Mode::Switches);
	return writable && (!empty || save());
}

void SystemState::enterTuner(bool fromSwitch)
{
	m_vol_fl = 1;
	while(m_vol_fl != 2);
	ind_clean = 1;
	while(!ind_clean1);
	proc_run = 0;
	display_task->TunInit();
	dsp_service_task->requestTunerCompressor(fromSwitch);
	tuner = true;
	// SpectrumBuffsUpdate is inside the proc_run guard.
	proc_run = 1;
	m_vol_fl = 0;
}

void SystemState::nextSwitchMode()
{
	mode = (mode + 1) % 5;
	SwitchPort::configure(mode == 2 ? SwitchPort::Mode::Midi : SwitchPort::Mode::Switches);
}

void SystemState::toggleExpressionPort()
{
	controller = !controller;
	ExpressionPort::configure(controller ? ExpressionPort::Mode::Switches : ExpressionPort::Mode::Pedal);
	if(controller)
	{
		Indicators::set(Indicators::Led::B2, false);
		Indicators::set(Indicators::Led::B1, false);
	}
	applyExpression(pedalAvailable(), ExpressionPort::position());
}

bool SystemState::setCalibration(uint16_t heel, uint16_t toe)
{
	if(heel == toe || heel > 4095 || toe > 4095) return false;
	__atomic_store_n(&calibration, heel | (uint32_t(toe) << 16), __ATOMIC_RELAXED);
	return true;
}

uint8_t SystemState::pedalPosition(uint16_t sample) const
{
	const auto pair = __atomic_load_n(&calibration, __ATOMIC_RELAXED);
	const int heel = pair & 0xffff, toe = pair >> 16;
	if(heel == toe) return 0;
	const int position = (int(sample)-heel)*127 / (toe-heel);
	return position < 0 ? 0 : position > 127 ? 127 : position;
}

void SystemState::toggleGlobalCab() { bypass = !bypass; }

void SystemState::adjustMidiChannel(bool increase)
{
	if(increase && channel < 15) ++channel;
	if(!increase && channel) --channel;
}
