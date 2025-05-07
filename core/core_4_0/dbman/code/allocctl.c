/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: Allocation Control
*  File Name           :  allocctl.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Allocation states for scheduler.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:44:06  $
*
******************************************************************************/

#include <stdio.h>

#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pristack.h"
#include "schduler.h"
#include "allocwdg.h"
#include "allocctl.h"
#include "xt_t048.h"
#include "hdidemux.h"
#include "database.h"
#include "device.h"
#include "apisvm.h"
#include "xconn.h"
#include "filtctl.h"




/* SYSTEM PRIORITY ALLOCATION/DEALLOCATION */
/*******************************************************************************
 *
 *  Function Name : SchedulingSystemPriority
 *  Description   : Initiates retrieval of a system priority sub-table by
 *                : placing a request on the system priority pending queue and
 *                : setting the next scheduler event to cause allocation of a
 *                : filter (given appropriate conditions). If no filters are
 *                : currently available then the function tests whether the
 *                : filters are in use by high or normal priority sub-tables,
 *                : in which case an allocation event is also sent to the
 *                : scheduler; one of the lower priority sub-table will be
 *                : suspended from a filter in this case, on condition that
 *                : there is no acquisition conflict with another sub-table of
 *                : the same priority. If all filters are already in use by
 *                : system priority sub-table requests then the new request
 *                : will remain in the system pending queue. In summary, given
 *                : appropriate conditions, the sub-table will be passed to
 *                : filter control for possible allocation.
 *
 *  Parameters    : *sub_table  pointer to sub-table to be retrieved
 *  Changes       :
 *  Returns       : Returns condition for next transition of state machine
 *
 ******************************************************************************/
SCH_EVENT SchedulingSystemPriority(SUB_TABLE *sub_table)
{
  SCH_EVENT event;
  STATUS ps_status;

  ps_status = (*system_priority_stack.ScheduleSubTable)(&system_priority_stack, sub_table);

  if(ps_status == PS_SUB_TABLE_SCHEDULED)
  {
    if(scheduler.resource_available)
    {
      event = ALLOCATE_SYSTEM_PRIORITY;
    }
    else
    {
      if((*high_priority_stack.SubTableAllocated)(&high_priority_stack, NULL))
      {
        event = ALLOCATE_SYSTEM_PRIORITY;
      }
      else if((*normal_priority_stack.SubTableAllocated)(&normal_priority_stack, NULL))
      {
        event = ALLOCATE_SYSTEM_PRIORITY;
      }
      else
      {
        event = SCHEDULE_COMPLETE;
      }
    }
  }
  else
  {
    event = SCHEDULE_FAILED;
  }
  return(event);
}


/*******************************************************************************
 *
 *  Function Name : DeschedulingSystemPriority
 *  Description   : Removes a system priority sub-table retrieval request.
 *                : This involves removing the retrieval request from the
 *                : pending, allocated or suspended queue (whichever currently
 *                : contains the sub-table association). If the sub-table is in
 *                : the allocated queue, the sub-table is de-allocated by
 *                : setting the next.event appropriately
 *                : (DEALLOCATE_SYSTEM_PRIORITY).
 *
 *  Parameters    : *sub_table  pointer to sub-table to be de-scheduled
 *  Changes       :
 *  Returns       : Returns condition for next transition of state machine
 *
 ******************************************************************************/
 SCH_EVENT DeschedulingSystemPriority(SUB_TABLE *sub_table)
{
  SCH_EVENT event;
  BOOLEAN sub_table_allocated;
  STATUS ps_status;

  sub_table_allocated = (*system_priority_stack.SubTableAllocated)(&system_priority_stack, sub_table);
  ps_status = (*system_priority_stack.DescheduleSubTable)(&system_priority_stack, sub_table);

  if(ps_status == PS_SUB_TABLE_DESCHEDULED)
  {
    if(sub_table_allocated)
    {
      event = DEALLOCATE_SYSTEM_PRIORITY;
    }
    else
    {
      event = DESCHEDULE_COMPLETE;
    }
  }
  else
  {
    event = DESCHEDULE_FAILED;
  }
  return(event);
}


/*******************************************************************************
 *
 *  Function Name : AllocatingSystemPriority
 *  Description   : Requests that a sub-table be allocated a resource by filter
 *                : control. If any filters are still available after this
 *                : allocation and there is a retrieval request in one of the
 *                : pending queues, then the state machine transition
 *                : condition is set so as to proceed with the filter
 *                : allocation required for the sub-table retrieval on return
 *                : from this function.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Returns condition for next scheduler state transition
 *                  (or ALLOCATION_COMPLETE flag if no further tasks are to
 *                  be triggered)
 *
 ******************************************************************************/
SCH_EVENT AllocatingSystemPriority(SUB_TABLE *sub_table)
{
	SCH_EVENT event;
	STATUS filter_status;

	filter_status = (*filter_control.method->AllocateResource)(sub_table, SYSTEM_PRIORITY);

	if(filter_status == RESOURCE_AVAILABLE)
	{
    	scheduler.resource_available = TRUE;

    	if((*system_priority_stack.SubTablePending)(&system_priority_stack))
    	{
    		event = ALLOCATE_SYSTEM_PRIORITY;
    	}
    	else if((*high_priority_stack.SubTablePending)(&high_priority_stack))
    	{
    		event = ALLOCATE_HIGH_PRIORITY;
    	}
    	else if((*normal_priority_stack.SubTablePending)(&normal_priority_stack))
    	{
			event = ALLOCATE_NORMAL_PRIORITY;
    	}
    	else
    	{
    		event = ALLOCATION_COMPLETE;
    	}
  	}
  	else
  	{
  		scheduler.resource_available = FALSE;
  		event = ALLOCATION_COMPLETE;
  	}

	return(event);
}


/*******************************************************************************
 *
 *  Function Name : DeallocatingSystemPriority
 *  Description   : Removes a sub-table from its allocation by calling the
 *                : de-allocation function (method) of the filter control
 *                : object. Further, if any filters are available after this
 *                : de-allocation and there is a retrieval request in one
 *                : of the pending queues, then the state machine transition
 *                : condition is set so as to proceed with the filter
 *                : allocation required for the sub-table retrieval on return
 *                : from this function.
 *
 *  Parameters    : void
 *  Changes        :
 *  Returns       : Returns condition for next scheduler state transition
 *                  (or DEALLOCATION_COMPLETE flag if no further tasks are to
 *                  be triggered)
 *
 ******************************************************************************/
SCH_EVENT DeallocatingSystemPriority(SUB_TABLE *sub_table)
{
  	SCH_EVENT event;
  	STATUS filter_status;

  	filter_status = (*filter_control.method->DeallocateResource)(sub_table);

  	if(filter_status == RESOURCE_AVAILABLE)
  	{
  		scheduler.resource_available = TRUE;

  		if((*system_priority_stack.SubTablePending)(&system_priority_stack))
  		{
  			event = ALLOCATE_SYSTEM_PRIORITY;
  		}
  		else if((*high_priority_stack.SubTablePending)(&high_priority_stack))
  		{
  			event = ALLOCATE_HIGH_PRIORITY;
  		}
  		else if((*normal_priority_stack.SubTablePending)(&normal_priority_stack))
  		{
  			event = ALLOCATE_NORMAL_PRIORITY;
  		}
  		else
  		{
  			event = DEALLOCATION_COMPLETE;
  		}
	}

  	else
  	{
  		scheduler.resource_available = FALSE;
  		event = DEALLOCATION_COMPLETE;
  	}

	return(event);
}


/* HIGH PRIORITY ALLOCATION/DEALLOCATION */
/*******************************************************************************
 *
 *  Function Name : SchedulingHighPriority
 *  Description   : Initiates retrieval of a high priority sub-table by placing
 *                : a request on the high priority pending queue and setting
 *                : the next scheduler event to cause allocation of a filter
 *                : (given appropriate conditions). If no filters are currently
 *                : available then the function tests whether the filters are
 *                : in use by normal priority sub-tables, in which case an
 *                : allocation event is also sent to the scheduler; one of the
 *                : lower priority sub-table will be suspended from a filter in
 *                : this case, on condition that there is no acquisition
 *                : conflict with another sub-table of the same priority. If all
 *                : filters are already in use by system or high priority
 *                : sub-table requests then the new request will remain in the
 *                : high pending queue. Allocation of a filter for sub-table
 *                : acquisition is inhibited if a system priority sub-table is
 *                : in the system priority pending queue. In summary, given
 *                : appropriate conditions, the sub-table will be passed to
 *                : filter control for possible allocation.
 *
 *  Parameters    : *sub_table  pointer to sub-table to be retrieved
 *  Changes       :
 *  Returns       : Returns condition for next transition of state machine
 *
 ******************************************************************************/
SCH_EVENT SchedulingHighPriority(SUB_TABLE *sub_table)
{
  SCH_EVENT event;
  STATUS ps_status;

  ps_status = (*high_priority_stack.ScheduleSubTable)(&high_priority_stack, sub_table);

  if(ps_status == PS_SUB_TABLE_SCHEDULED)
  {
    if(scheduler.resource_available)
    {
      if(!(*system_priority_stack.SubTablePending)(&system_priority_stack))
      {
        event = ALLOCATE_HIGH_PRIORITY;
      }
      else
      {
        event = SCHEDULE_COMPLETE;
      }
    }
    else
    {
      if((*normal_priority_stack.SubTableAllocated)(&normal_priority_stack, NULL))
      {
        event = ALLOCATE_HIGH_PRIORITY;
      }
      else
      {
        event = SCHEDULE_COMPLETE;
      }
    }
  }
  else
  {
    event = SCHEDULE_FAILED;
  }
  return(event);
}


/*******************************************************************************
 *
 *  Function Name : DeschedulingHighPriority
 *  Description   : Removes a high priority sub-table retrieval request. This
 *                : involves removing the retrieval request from the pending,
 *                : allocated or suspended queue (whichever currently contains
 *                : the sub-table association). If  the sub-table is in the
 *                : allocated queue, the sub-table is de-allocated by setting
 *                : the next.event appropriately (DEALLOCATE_HIGH_PRIORITY).
 *
 *  Parameters    : *sub_table  pointer to sub-table to be de-scheduled
 *  Changes       :
 *  Returns       : Returns condition for next transition of state machine
 *
 ******************************************************************************/
SCH_EVENT DeschedulingHighPriority(SUB_TABLE *sub_table)
{
  SCH_EVENT event;
  BOOLEAN sub_table_allocated;
  STATUS ps_status;

  sub_table_allocated = (*high_priority_stack.SubTableAllocated)(&high_priority_stack, sub_table);
  ps_status = (*high_priority_stack.DescheduleSubTable)(&high_priority_stack, sub_table);

  if(ps_status == PS_SUB_TABLE_DESCHEDULED)
  {
    if(sub_table_allocated)
    {
      event = DEALLOCATE_HIGH_PRIORITY;
    }
    else
    {
      event = DESCHEDULE_COMPLETE;
    }
  }
  else
  {
    event = DESCHEDULE_FAILED;
  }
  return(event);
}


/*******************************************************************************
 *
 *  Function Name : AllocatingHighPriority
 *  Description   : Requests that a sub-table be allocated a resource by
 *                : filter control. If any filters are still available after
 *                : this allocation and there is a retrieval request in the
 *                : high or normal priority pending queue, then the state
 *                : machine transition condition is set so as to proceed with the
 *                : filter allocation required for the sub-table retrieval on
 *                : return from this function.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Returns condition for next scheduler state transition (or
 *                : ALLOCATION_COMPLETE flag if no further tasks are to be
 *                : triggered)
 *
 ******************************************************************************/
SCH_EVENT AllocatingHighPriority(SUB_TABLE *sub_table)
{
	SCH_EVENT event;
	STATUS filter_status;

  	filter_status = (*filter_control.method->AllocateResource)(sub_table, HIGH_PRIORITY);

	if(filter_status == RESOURCE_AVAILABLE)
	{
		scheduler.resource_available = TRUE;

		if((*high_priority_stack.SubTablePending)(&high_priority_stack))
		{
			event = ALLOCATE_HIGH_PRIORITY;
		}
		else if((*normal_priority_stack.SubTablePending)(&normal_priority_stack))
		{
			event = ALLOCATE_NORMAL_PRIORITY;
		}
		else
		{
			event = ALLOCATION_COMPLETE;
		}
	}
	else
	{
		scheduler.resource_available = FALSE;
		event = ALLOCATION_COMPLETE;
	}

	return(event);
}


/*******************************************************************************
 *
 *  Function Name : DeallocatingHighPriority
 *  Description   : Removes a sub-table from its allocation by calling the
 *                : de-allocation function (method) of the filter control
 *                : object. Further, if any filters are available after this
 *                : de-allocation, and a system priority allocation is not
 *                : pending, and there is a retrieval request in the high or
 *                : normal priority pending queue, then the state machine
 *                : transition condition is set so as to proceed with the
 *                : filter allocation required for the sub-table retrieval on
 *                : return from this function.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Returns condition for next scheduler state transition
 *                : (or DEALLOCATION_COMPLETE flag if no further tasks are to
 *                : be triggered)
 *
 ******************************************************************************/
SCH_EVENT DeallocatingHighPriority(SUB_TABLE *sub_table)
{
	SCH_EVENT event;
	STATUS filter_status;

  	filter_status = (*filter_control.method->DeallocateResource)(sub_table);

	if(filter_status == RESOURCE_AVAILABLE)
  	{
  		scheduler.resource_available = TRUE;

  		if((*system_priority_stack.SubTablePending)(&system_priority_stack))
  		{
  			event = DEALLOCATION_COMPLETE;
  		}
  		else if((*high_priority_stack.SubTablePending)(&high_priority_stack))
  		{
  			event = ALLOCATE_HIGH_PRIORITY;
  		}
  		else if((*normal_priority_stack.SubTablePending)(&normal_priority_stack))
  		{
  			event = ALLOCATE_NORMAL_PRIORITY;
  		}
  		else
  		{
  			event = DEALLOCATION_COMPLETE;
  		}
  	}
  	else
  	{
  		scheduler.resource_available = FALSE;
  		event = DEALLOCATION_COMPLETE;
  	}

	return(event);
}


/* NORMAL PRIORITY ALLOCATION/DEALLOCATION */
/*******************************************************************************
 *
 *  Function Name : SchedulingNormalPriority
 *  Description   : Initiates retrieval of a normal priority sub-table by
 *                : placing a request on the normal priority pending queue and
 *                : setting the next scheduler event to cause allocation of a
 *                : filter (given appropriate conditions). If all filters are
 *                : already in use then the new request will remain in the
 *                : normal pending queue. Allocation of a filter for sub-table
 *                : acquisition is inhibited if a system or high priority
 *                : sub-table is in the associated pending queue.
 *
 *  Parameters    : *sub_table  pointer to sub-table to be retrieved
 *  Changes       :
 *  Returns       : Returns condition for next transition of state machine
 *
 ******************************************************************************/
SCH_EVENT SchedulingNormalPriority(SUB_TABLE *sub_table)
{
  SCH_EVENT event;
  STATUS ps_status;

  ps_status = (*normal_priority_stack.ScheduleSubTable)(&normal_priority_stack, sub_table);

  if(ps_status == PS_SUB_TABLE_SCHEDULED)
  {
    if(scheduler.resource_available)
    {
      if(!(*system_priority_stack.SubTablePending)(&system_priority_stack) &&
        !(*high_priority_stack.SubTablePending)(&high_priority_stack))
      {
        event = ALLOCATE_NORMAL_PRIORITY;
      }
      else
      {
        event = SCHEDULE_COMPLETE;
      }
    }
    else
    {
      event = SCHEDULE_COMPLETE;
    }
  }
  else
  {
    event = SCHEDULE_FAILED;
  }
  return(event);
}


/*******************************************************************************
 *
 *  Function Name : DeschedulingNormalPriority
 *  Description   : Removes a normal priority sub-table retrieval request.
 *                : This involves removing the retrieval request from the
 *                : pending, allocated or suspended queue (whichever currently
 *                : contains the sub-table association). If the sub-table is
 *                : in the allocated queue, the sub-table is de-allocated by
 *                : setting the next.event appropriately
 *                : (DEALLOCATE_NORMAL_PRIORITY).
 *
 *  Parameters    : *sub_table  pointer to sub-table to be de-scheduled
 *  Changes       :
 *  Returns       : Returns condition for next transition of state machine
 *
 ******************************************************************************/
SCH_EVENT DeschedulingNormalPriority(SUB_TABLE *sub_table)
{
  SCH_EVENT event;
  BOOLEAN sub_table_allocated;
  STATUS ps_status;

  sub_table_allocated = (*normal_priority_stack.SubTableAllocated)(&normal_priority_stack, sub_table);
  ps_status = (*normal_priority_stack.DescheduleSubTable)(&normal_priority_stack, sub_table);

  if(ps_status == PS_SUB_TABLE_DESCHEDULED)
  {
    if(sub_table_allocated)
    {
      event = DEALLOCATE_NORMAL_PRIORITY;
    }
    else
    {
      event = DESCHEDULE_COMPLETE;
    }
  }
  else
  {
    event = DESCHEDULE_FAILED;
  }
  return(event);
}


/*******************************************************************************
 *
 *  Function Name : AllocatingNormalPriority
 *  Description   : Requests that a sub-table be allocated a resource by
 *                : filter control. If any filters are still available after
 *                : this allocation and there is a retrieval request in the
 *                : normal priority pending queue, then the statemachine
 *                : transition condition is set so as to proceed with the
 *                : filter allocation required for the sub-table retrieval on
 *                : return from this function.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Returns  condition for next scheduler state transition (or
 *                : ALLOCATION_COMPLETE flag if no further tasks are to be
 *                : triggered)
 *
 ******************************************************************************/
SCH_EVENT AllocatingNormalPriority(SUB_TABLE *sub_table)
{
	SCH_EVENT event;
	STATUS filter_status;

	filter_status = (*filter_control.method->AllocateResource)(sub_table, NORMAL_PRIORITY);

	if(filter_status == RESOURCE_AVAILABLE)
	{
		scheduler.resource_available = TRUE;
		if((*normal_priority_stack.SubTablePending)(&normal_priority_stack))
		{
			event = ALLOCATE_NORMAL_PRIORITY;
		}
		else
		{
			event = ALLOCATION_COMPLETE;
		}
	}
	else
	{
		scheduler.resource_available = FALSE;
		event = ALLOCATION_COMPLETE;
	}

	return(event);
}


/*******************************************************************************
 *
 *  Function Name : DeallocatingNormalPriority
 *  Description   : Removes a sub-table from its allocation by calling the
 *                : de-allocation function (method) of the filter control
 *                : object. Further, if any filters are available after this
 *                : de-allocation, and a system or high priority allocation is
 *                : not pending, and there is a retrieval request in the normal
 *                : priority pending queue, then the state machine transition
 *                : condition is set so as to proceed with the filter allocation
 *                : required for the sub-table retrieval on return from this
 *                : function.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Returns condition for next scheduler state transition (or
 *                : DEALLOCATION_COMPLETE flag if no further tasks are to be
 *                : triggered)
 *
 ******************************************************************************/
SCH_EVENT DeallocatingNormalPriority(SUB_TABLE *sub_table)
{
	SCH_EVENT event;
	STATUS filter_status;

  	filter_status = (*filter_control.method->DeallocateResource)(sub_table);

	if(filter_status == RESOURCE_AVAILABLE)
	{
		scheduler.resource_available = TRUE;

		if((*system_priority_stack.SubTablePending)(&system_priority_stack))
		{
			event = DEALLOCATION_COMPLETE;
		}
		else if((*high_priority_stack.SubTablePending)(&high_priority_stack))
		{
			event = DEALLOCATION_COMPLETE;
		}
		else if((*normal_priority_stack.SubTablePending)(&normal_priority_stack))
		{
			event = ALLOCATE_NORMAL_PRIORITY;
		}
		else
		{
			event = DEALLOCATION_COMPLETE;
		}
	}
	else
	{
		scheduler.resource_available = FALSE;
		event = DEALLOCATION_COMPLETE;
	}

	return(event);
}


/*******************************************************************************
 *
 *  Function Name : DeallocatingSubTable
 *  Description   : Releases a data filter which is being used for retrieval of
 *                : a sub-table by calling the de-allocation function (method)
 *                : of the filter control object. Unlike the system/high/normal
 *                : priority de-allocation functions, this function is not
 *                : specific to a priority level. Called from the function
 *                : Deallocate in SCHDULER.C. Also updates the
 *                : resource_available member of the global scheduler object
 *                : to indicate whether there are any free filters after the
 *                : deallocation.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Returns DEALLOCATION_COMPLETE unconditionally
 *
 ******************************************************************************/
SCH_EVENT DeallocatingSubTable(SUB_TABLE *sub_table)
{
  	STATUS filter_status;

  	filter_status = (*filter_control.method->DeallocateResource)(sub_table);

	if(filter_status == RESOURCE_AVAILABLE)
	{
		scheduler.resource_available = TRUE;
	}
	else
	{
		scheduler.resource_available = FALSE;
	}

	return(DEALLOCATION_COMPLETE);
}

