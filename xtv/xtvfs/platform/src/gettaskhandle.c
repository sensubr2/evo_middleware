#include <nucleus.h>
#include "xtvporting.h"

int XTV_OS_PriorityGet(unsigned long task)
{
	STATUS			stat;
	CHAR			name[16]; 
    DATA_ELEMENT	status;
	UNSIGNED		scheduled_count;
    OPTION			priority = ORIGINAL_PRIORITY;
	OPTION			preempt;
    UNSIGNED		time_slice;
	VOID *			stack_base;
    UNSIGNED		stack_size;
	UNSIGNED		minimum_stack;
	
	stat = NU_Task_Information((NU_TASK *)task, name, &status, &scheduled_count, &priority,
               &preempt, &time_slice, &stack_base, &stack_size, &minimum_stack);
	return priority;
}

/* priority1 higher then priority2 */
int XTV_OS_PriorityHigher(int priority1, int priority2)
{
	return priority1 < priority2; /* in NUCLEUS the less the higher */
}


void PrioritySet(unsigned long task, int priority)
{
#ifdef DEBUG
/*	XDBG_Printf(" SZ@NDS PrioritySet: priority set to %d for task %u  \n", priority, task);*/
#endif
	NU_Change_Priority((NU_TASK *)task, priority);
}
