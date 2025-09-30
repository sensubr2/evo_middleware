/* wrapper of event.h on top of pan_mt.h */

#include "event.h"
#include "pan_mt.h"

void _event_timer_set(double ms, etimer_func_t func, void *data, const char * func_name)
{
    PAN_MT_DELAYED_CALL_H callH;
    event_timer_del(func, data);
    if (ms==0.0)
    {
        PAN_MT_CallByRef_debug((PAN_MT_CB)func, data, func_name);
    }
    else
    {
        PAN_MT_DelayedCallByRef_debug((PAN_MT_CB)func, data, (uint32_t)ms, &callH, func_name);
    }
}

void event_timer_del(etimer_func_t func, void *data)
{
    PAN_MT_DELAYED_CALL_H callH = PAN_MT_FindDelayedCallH((PAN_MT_CB)func, data);
    if(callH != PAN_MT_DELAYED_CALL_NULL)
    {
	PAN_MT_DelayedCallCancel(callH);
    }
}

