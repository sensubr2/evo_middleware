#include <stdlib.h>
#include "navitypes.h"
#include "navigator_port.h"

//TODO :- we need to find a way to simulate the actual callback function as well..


void* NAV_PORT_SetAlarm(NAV_ULONG delay, NAV_ALARM_CALLBACK_FN alarm_callback_fn)
{
	int *ptr;
	ptr = (int *)malloc(sizeof(int));

    return (void *)ptr;
}

void NAV_PORT_CancelAlarm(void* tmr_hdl)
{
	free(tmr_hdl);
}