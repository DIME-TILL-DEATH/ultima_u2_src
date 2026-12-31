#include "customparam.h"
#include "init.h"
#include "format.h"
#include "processing/output_stages.h"

void CustomParam::printParam(uint8_t row)
{
	auto x = m_xDisplayPosition;
	int value = m_descriptor->value;
	if(display == DelayTime) return display_task->del_time_ind(x, row, value, 1);
	if(display == Mix) return display_task->mix_indic(x, row, value, 1);
	if(display == Frequency)
	{
		value = FilterStage::frequency(!inverse(), value);
		display_task->line_5x7(115, row, "Hz", 0);
	}
	emb_string text;
	emb_printf::sprintf(text, "%1", unsigned(value));
	display_task->line_5x7_clean(x, row, "     ");
	display_task->line_5x7(x, row, text.c_str(), 0);
}

void CustomParam::increaseParam()
{
	if(display == DelayTime) adjustTime(true);
	else BaseParam::increaseParam();
}

void CustomParam::decreaseParam()
{
	if(display == DelayTime) adjustTime(false);
	else BaseParam::decreaseParam();
}

void CustomParam::adjustTime(bool increase)
{
	int delay_time = m_descriptor->value;
	if(increase ? delay_time >= 2730 : delay_time <= 10) return;
	int step = 1;
	if(!tim6.update_interrupt_flag())
	{
		// Preserve the effective asymmetric acceleration of the panel.
		if(tim6.counter > 0x1fff) step = (increase ? delay_time < 2720 : delay_time > 20) ? 10 : 1;
		else if(!increase) step = delay_time > 110 ? 100 : 1;
		else if(tim6.counter > 0xfff) step = delay_time < 2690 ? 30 : 1;
		else if(tim6.counter > 0x7ff) step = delay_time < 2630 ? 60 : 1;
		else step = delay_time < 2530 ? 100 : 1;
	}
	delay_time += increase ? step : -step;
	writeValue(delay_time);
	tim6.counter = 0;
	tim6.update_interrupt_flag_clear();
	tim6.enable();
}
