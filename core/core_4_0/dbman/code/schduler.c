/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Scheduler
*  File Name           :  schduler.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Methods to schedule and deschedule
*                         the acquisition of the tables with different
*                         priorities.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:26  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pristack.h"
#include "schduler.h"
#include "allocctl.h"
#include "allocwdg.h"
#include "filtctl.h"    /* for deallocate all resource */
#include "dbman.h"


static SCH_EVENT SchedulerControl(SCH_EVENT event, SUB_TABLE *sub_table);

static STATUS ScheduleSubTable(SUB_TABLE *sub_table, SCH_PRIORITY priority);
static STATUS DescheduleSubTable(SUB_TABLE *sub_table);

static void AllocationGranted(SUB_TABLE *sub_table, SCH_PRIORITY priority);
static void AllocationSuspended(SUB_TABLE *sub_table, SCH_PRIORITY priority);
static void AllocationComplete(SUB_TABLE *sub_table, SCH_PRIORITY priority, TABLE *table);

static SCH_EVENT Deallocate(void);

static SCH_EVENT ScheduleNormalPriority(void);
static SCH_EVENT ScheduleHighPriority(void);
static SCH_EVENT ScheduleSystemPriority(void);

static SCH_EVENT DescheduleNormalPriority(void);
static SCH_EVENT DescheduleHighPriority(void);
static SCH_EVENT DescheduleSystemPriority(void);

static SCH_EVENT AllocateNormalPriority(void);
static SCH_EVENT AllocateHighPriority(void);
static SCH_EVENT AllocateSystemPriority(void);

static SCH_EVENT DeallocateNormalPriority(void);
static SCH_EVENT DeallocateHighPriority(void);
static SCH_EVENT DeallocateSystemPriority(void);

static STATUS DescheduleAllSubTables(XCONNECTION xconnection);
static void AllocatePendingRequest (void);

/* state definition */

typedef STATE_TRANSITION STATE[];

extern const STATE scheduler_idle;
extern const STATE deallocating;
extern const STATE scheduling_system_priority;
extern const STATE allocating_system_priority;
extern const STATE descheduling_system_priority;
extern const STATE deallocating_system_priority;
extern const STATE scheduling_high_priority;
extern const STATE allocating_high_priority;
extern const STATE descheduling_high_priority;
extern const STATE deallocating_high_priority;
extern const STATE scheduling_normal_priority;
extern const STATE allocating_normal_priority;
extern const STATE descheduling_normal_priority;
extern const STATE deallocating_normal_priority;

/* SCHEDULER IDLE STATE */

const STATE scheduler_idle =
{
    {DEALLOCATE,                    Deallocate,                 (STATE_TRANSITION *)deallocating},
    {SCHEDULE_NORMAL_PRIORITY,      ScheduleNormalPriority,     (STATE_TRANSITION *)scheduling_normal_priority},
    {SCHEDULE_HIGH_PRIORITY,        ScheduleHighPriority,       (STATE_TRANSITION *)scheduling_high_priority},
    {SCHEDULE_SYSTEM_PRIORITY,      ScheduleSystemPriority,     (STATE_TRANSITION *)scheduling_system_priority},
    {DESCHEDULE_NORMAL_PRIORITY,    DescheduleNormalPriority,   (STATE_TRANSITION *)descheduling_normal_priority},
    {DESCHEDULE_HIGH_PRIORITY,      DescheduleHighPriority,     (STATE_TRANSITION *)descheduling_high_priority},
    {DESCHEDULE_SYSTEM_PRIORITY,    DescheduleSystemPriority,   (STATE_TRANSITION *)descheduling_system_priority},
    {ALLOCATE_SYSTEM_PRIORITY,      AllocateSystemPriority,     (STATE_TRANSITION *)allocating_system_priority},
    {ALLOCATE_HIGH_PRIORITY,        AllocateHighPriority,       (STATE_TRANSITION *)allocating_high_priority},
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

/* DEALLOCATING A COMPLETE SUB-TABLE */

const STATE deallocating =
{
    {DEALLOCATION_COMPLETE,         NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

/* SYSTEM PRIORITY STATES */

const STATE scheduling_system_priority =
{
    {ALLOCATE_SYSTEM_PRIORITY,      AllocateSystemPriority,     (STATE_TRANSITION *)allocating_system_priority},
    {SCHEDULE_COMPLETE,             NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCHEDULE_FAILED,               NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE allocating_system_priority =
{
    {ALLOCATE_SYSTEM_PRIORITY,      AllocateSystemPriority,     (STATE_TRANSITION *)allocating_system_priority},
    {ALLOCATE_HIGH_PRIORITY,        AllocateHighPriority,       (STATE_TRANSITION *)allocating_high_priority},
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {ALLOCATION_COMPLETE,           NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {ALLOCATION_FAILED,             AllocateHighPriority,       (STATE_TRANSITION *)allocating_high_priority},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE descheduling_system_priority =
{
    {DEALLOCATE_SYSTEM_PRIORITY,    DeallocateSystemPriority,   (STATE_TRANSITION *)deallocating_system_priority},
    {DESCHEDULE_COMPLETE,           NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {DESCHEDULE_FAILED,             NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE deallocating_system_priority =
{
    {ALLOCATE_SYSTEM_PRIORITY,      AllocateSystemPriority,     (STATE_TRANSITION *)allocating_system_priority},
    {ALLOCATE_HIGH_PRIORITY,        AllocateHighPriority,       (STATE_TRANSITION *)allocating_high_priority},
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {DEALLOCATION_COMPLETE,         NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

/* HIGH PRIORITY STATES */

const STATE scheduling_high_priority =
{
    {ALLOCATE_HIGH_PRIORITY,        AllocateHighPriority,       (STATE_TRANSITION *)allocating_high_priority},
    {SCHEDULE_COMPLETE,             NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCHEDULE_FAILED,               NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE allocating_high_priority =
{
    {ALLOCATE_HIGH_PRIORITY,        AllocateHighPriority,       (STATE_TRANSITION *)allocating_high_priority},
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {ALLOCATION_COMPLETE,           NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {ALLOCATION_FAILED,             AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE descheduling_high_priority =
{
    {DEALLOCATE_HIGH_PRIORITY,      DeallocateHighPriority,     (STATE_TRANSITION *)deallocating_high_priority},
    {DESCHEDULE_COMPLETE,           NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {DESCHEDULE_FAILED,             NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE deallocating_high_priority =
{
    {ALLOCATE_HIGH_PRIORITY,        AllocateHighPriority,       (STATE_TRANSITION *)allocating_high_priority},
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {DEALLOCATION_COMPLETE,         NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

/* NORMAL PRIORITY STATES */

const STATE scheduling_normal_priority =
{
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {SCHEDULE_COMPLETE,             NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCHEDULE_FAILED,               NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE allocating_normal_priority =
{
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {ALLOCATION_COMPLETE,           NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {ALLOCATION_FAILED,             NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE descheduling_normal_priority =
{
    {DEALLOCATE_NORMAL_PRIORITY,    DeallocateNormalPriority,   (STATE_TRANSITION *)deallocating_normal_priority},
    {DESCHEDULE_COMPLETE,           NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {DESCHEDULE_FAILED,             NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

const STATE deallocating_normal_priority =
{
    {ALLOCATE_NORMAL_PRIORITY,      AllocateNormalPriority,     (STATE_TRANSITION *)allocating_normal_priority},
    {DEALLOCATION_COMPLETE,         NULL,                       (STATE_TRANSITION *)scheduler_idle},
    {SCH_EV_NONE,                   NULL,                       NULL}
};

/* scheduler object instantiation */

SCHEDULER_CLASS scheduler_class =
{
    ScheduleSubTable,
    DescheduleSubTable,
    AllocationGranted,
    AllocationSuspended,
    AllocationComplete,
    DescheduleAllSubTables
};

SCHEDULER scheduler =
{
    &scheduler_class,
    TRUE,
    (STATE_TRANSITION *)scheduler_idle,
    NULL
};

/*******************************************************************************
 *
 *  Function Name : SchedulerControl
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Implements the state machine which handles allocation of the
 *                  PSI filters for sub-table acquisition. The initial state is
 *                  defined as `scheduler_idle` in the initialisation of the
 *                  scheduler object at the head of SCHDULER.C. The functions
 *                  called from here are those defined in the second fields of
 *                  the const STATE initialisations at the head of SCHDULER.C.
 *                  DMV : Filter control handles allocation to the psi filters.
 *                  The state machine always returns to the scheduler_idle
 *                  state. This state machine handles the scheduling of
 *                  sub-tables to filter control.
 *  Parameters    : event       condition for first state transition
 *                  *sub_table  pointer to table to be scheduled for acquisition
 *  Changes       :
 *  Returns       : Status indicating whether scheduling was successful
 *
 ******************************************************************************/
static SCH_EVENT SchedulerControl(SCH_EVENT event, SUB_TABLE *sub_table)
{
    SCH_EVENT next_event = SCH_EV_NONE; /* Initialise next_event to a random value,
                                           so as to guarantee that the final loop
                                           never tests an uninitialised variable. */
    BOOLEAN found_condition;
    STATE_TRANSITION *transition;

    scheduler.current_sub_table = sub_table;
    do
    {
        transition = scheduler.current_state;
        found_condition = FALSE;
        while (transition->condition != SCH_EV_NONE)
        {
            if (transition->condition == event)  /* found condition */
            {
                found_condition = TRUE;
                if (transition->Transition != NULL)
                {
                    next_event = (*transition->Transition)();
                    event = next_event;
                }
                else
                {
                    next_event = SCH_EV_NONE;
                }
                scheduler.current_state = transition->next_state;
                break; /* from while loop */
            }
            else
            {
                transition++; /* try next condition */
            }
        }
    }
    while (found_condition && (next_event != SCH_EV_NONE));
    return (event);
}

 /*******************************************************************************
 *
 *  Function Name : ScheduleSubTable
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to SchedulerControl by calling it
 *                  with the appropriate scheduling priority level for the
 *                  sub-table to be acquired. The result is to request retrieval
 *                  of the sub-table pointed to by the input argument by
 *                  scheduling it for acquisition.
 *
 *  Parameters    : *sub_table  pointer to sub-table to be scheduled for
 *                              acquisition
 *                  priority    importance of the sub-table acquisition request
 *                              (one of three levels)
 *  Changes       :
 *  Returns       : The last event in current scheduler sequence run translated
 *                  into a status
 *
 ******************************************************************************/
static STATUS ScheduleSubTable(SUB_TABLE *sub_table, SCH_PRIORITY priority)
{
    SCH_EVENT last_event;

    if (!STATUS_SET (sub_table->status, ST_SUPPLEMENTARY))
    {
        (*sub_table->class->SetPriority)(sub_table, priority);

        /* Carry on only if xconnection is valid. We allow tables to be requested
        even if there is no xconnection running but they cannot be scheduled */
        if ((*sub_table->class->GetXconnection)(sub_table) != XCONNECTION_INVALID)
        {
            switch (priority)
            {
                case SYSTEM_PRIORITY:
                    last_event = SchedulerControl(SCHEDULE_SYSTEM_PRIORITY, sub_table);
                    break;
                case HIGH_PRIORITY:
                    last_event = SchedulerControl(SCHEDULE_HIGH_PRIORITY, sub_table);
                    break;
                case NORMAL_PRIORITY:
                    last_event = SchedulerControl(SCHEDULE_NORMAL_PRIORITY, sub_table);
                    break;
                default:
                    last_event = SCHEDULE_FAILED;
                    break;
            }
            if (last_event != SCHEDULE_FAILED)
            {
                return (SCH_SUCCESSFULL);
            }
        }
    }

    return (SCH_FAILED);
}


/*******************************************************************************
 *
 *  Function Name : DescheduleSubTable
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to SchedulerControl by calling it
 *                  with the appropriate de-scheduling priority level for the
 *                  sub-table to be cancelled from acquisition request.
 *                  The result is to cancel retrieval of the sub-table pointed
 *                  to by the input argument.
 *
 *  Parameters    : *sub_table    pointer to table to be de-scheduled
 *  Changes       :
 *  Returns       : Status indicating whether deschedule was successful
 *
 ******************************************************************************/
static STATUS DescheduleSubTable(SUB_TABLE *sub_table)
{
    SCH_PRIORITY priority;
    SCH_EVENT last_event;

    priority = (*sub_table->class->GetPriority)(sub_table);
    switch (priority)
    {
        case SYSTEM_PRIORITY:
            last_event = SchedulerControl(DESCHEDULE_SYSTEM_PRIORITY, sub_table);
            break;
        case HIGH_PRIORITY:
            last_event = SchedulerControl(DESCHEDULE_HIGH_PRIORITY, sub_table);
            break;
        case NORMAL_PRIORITY:
            last_event = SchedulerControl(DESCHEDULE_NORMAL_PRIORITY, sub_table);
            break;
        default:
            last_event = DESCHEDULE_FAILED;
            break;
    }
    if (last_event != DESCHEDULE_FAILED)
    {
        return (SCH_SUCCESSFULL);
    }
    return (SCH_FAILED);
}

/*******************************************************************************
 *
 *  Function Name : AllocationGranted
 *  Description   : (Valid for schduler.c rev 1.8)
 *                    Provides an interface to the AllocationGranted function
 *                  (method) of the global system/high/normal _priority_stack
 *                  objects. Result is a call to the object method appropriate
 *                  to the priority level defined by the input priority
 *                  argument.
 *
 *  Parameters    : *sub_table    pointer to sub-table granted allocation by
 *                              filter control (DMV descrip)
 *                  priority    importance of the sub-table
 *                              (one of three levels)
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationGranted(SUB_TABLE *sub_table, SCH_PRIORITY priority)
{
    switch (priority)
    {
        case SYSTEM_PRIORITY:
            (*system_priority_stack.AllocationGranted)(&system_priority_stack, sub_table);
            break;
        case HIGH_PRIORITY:
            (*high_priority_stack.AllocationGranted)(&high_priority_stack, sub_table);
            break;
        case NORMAL_PRIORITY:
            (*normal_priority_stack.AllocationGranted)(&normal_priority_stack, sub_table);
            break;
        default:
            break;
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocationSuspended
 *  Description   : (Valid for schduler.c rev 1.8)
 *                    Provides an interface to the AllocationSuspended function
 *                  (method) of the global system/high/normal _priority_stack
 *                  objects. Result is a call to the object method appropriate
 *                  to the priority level defined by the input priority
 *                  argument.
 *
 *  Parameters    : *sub_table  pointer to sub-table suspended from allocation
 *                              by filter control (DMV descrip)
 *                  priority    importance of the sub-table
 *                              (one of three levels)
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationSuspended(SUB_TABLE *sub_table, SCH_PRIORITY priority)
{
    switch (priority)
    {
        case SYSTEM_PRIORITY:
            (*system_priority_stack.AllocationSuspended)(&system_priority_stack, sub_table);
            break;
        case HIGH_PRIORITY:
            (*high_priority_stack.AllocationSuspended)(&high_priority_stack, sub_table);
            break;
        case NORMAL_PRIORITY:
            (*normal_priority_stack.AllocationSuspended)(&normal_priority_stack, sub_table);
            break;
        default:
            break;
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocationComplete
 *  Description   : (Valid for schduler.c rev 1.8)
 *                   Provides an interface to the AllocationComplete function
 *                  (method) of  the global system/high/normal _priority_stack
 *                  objects. Result is a call to the object method appropriate
 *                  to the priority level defined by the input priority
 *                  argument. Additionally calls SchedulerControl with a
 *                  NULL sub-table pointer.
 *
 *  Parameters    : *sub_table    pointer to sub-table which has completed its
 *                                allocation
 *                     priority    importance of the sub-table
 *                               (one of three levels)
 *                    table        for association to parent table to call
 *                                SubTableComplete method of table object
 *                                (DMV descrip)
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationComplete(SUB_TABLE *sub_table, SCH_PRIORITY priority, TABLE *table)
{
    SchedulerControl(DEALLOCATE, sub_table);
    switch (priority)
    {
        case SYSTEM_PRIORITY:
            (*system_priority_stack.AllocationComplete)(&system_priority_stack, sub_table);
            break;
        case HIGH_PRIORITY:
            (*high_priority_stack.AllocationComplete)(&high_priority_stack, sub_table);
            break;
        case NORMAL_PRIORITY:
            (*normal_priority_stack.AllocationComplete)(&normal_priority_stack, sub_table);
            break;
        default:
            break;
    }
    (*table->class->SubTableComplete)(table, sub_table);
    if (scheduler.resource_available)
    {
        switch (priority)
        {
            case SYSTEM_PRIORITY:
                SchedulerControl(ALLOCATE_SYSTEM_PRIORITY, NULL);
                break;
            case HIGH_PRIORITY:
                SchedulerControl(ALLOCATE_HIGH_PRIORITY, NULL);
                break;
            case NORMAL_PRIORITY:
                SchedulerControl(ALLOCATE_NORMAL_PRIORITY, NULL);
                break;
            default:
                break;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : Deallocate
 *  Description   : (Valid for schduler.c rev 1.8)
 *                    Provides an interface to DeallocatingSubTable of ALLOCCTL.C;
 *                    passes current_sub_table member of scheduler object (global)
 *                    as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from to DeallocatingSubTable of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT Deallocate(void)
{
    return (DeallocatingSubTable(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : ScheduleNormalPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to SchedulingNormalPriority of
 *                    ALLOCCTL.C; passes current_sub_table member of scheduler
 *                    object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from SchedulingNormalPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT ScheduleNormalPriority(void)
{
    return (SchedulingNormalPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : ScheduleHighPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                    Provides an interface to ScheduleHighPriority of ALLOCCTL.C;
 *                    passes current_sub_table member of scheduler object (global)
 *                    as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from SchedulingHighPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT ScheduleHighPriority(void)
{
    return (SchedulingHighPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : ScheduleSystemPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to ScheduleSystemPriority of
 *                  ALLOCCTL.C; passes current_sub_table member of scheduler
 *                  object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from SchedulingSystemPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT ScheduleSystemPriority(void)
{
    return (SchedulingSystemPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : DescheduleNormalPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to DescheduleNormalPriority of
 *                     ALLOCCTL.C; passes current_sub_table member of scheduler
 *                    object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from DeschedulingNormalPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT DescheduleNormalPriority(void)
{
    return (DeschedulingNormalPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : DescheduleHighPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to DescheduleHighPriority of
 *                    ALLOCCTL.C; passes current_sub_table member of scheduler
 *                    object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from DeschedulingHighPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT DescheduleHighPriority(void)
{
    return (DeschedulingHighPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : DescheduleSystemPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to DescheduleSystemPriority of
 *                    ALLOCCTL.C; passes current_sub_table member of scheduler
 *                    object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from DeschedulingSystemPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT DescheduleSystemPriority(void)
{
    return (DeschedulingSystemPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : AllocateNormalPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Attempts to allocate a data filter for retrieval of a
 *                    normal priority sub-table. The sub-table to be retrieved
 *                    is the first one in the normal priority pending queue.
 *                    DMV : AllocateHighPriority comment relevant here.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Condition for next scheduler state transition; can also
 *                    indicates failure to locate a pending normal priority
 *                    sub-table.
 *
 ******************************************************************************/
static SCH_EVENT AllocateNormalPriority(void)
{
    SUB_TABLE *sub_table;

    sub_table = (*normal_priority_stack.AllocateSubTable)(&normal_priority_stack);
    if (sub_table != NULL)
    {
        return (AllocatingNormalPriority(sub_table));
    }
    else
    {
        return (ALLOCATION_FAILED);
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocateHighPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Attempts to allocate a data filter for retrieval of a
 *                    high priority sub-table. The sub-table to be retrieved
 *                    is the first one in the high priority pending queue.
 *                    DMV : Removes a sub-table from the high priority pending
 *                     queue and passes it to the AllocatingHighPriority
 *                    state(function) for requesting allocation  to a psi filter
 *                    by filter control.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Condition for next scheduler state transition; can also
 *                    indicate failure to locate a pending high priority
 *                    sub-table.
 *
 ******************************************************************************/
static SCH_EVENT AllocateHighPriority(void)
{
    SUB_TABLE *sub_table;

    sub_table = (*high_priority_stack.AllocateSubTable)(&high_priority_stack);
    if (sub_table != NULL)
    {
        return (AllocatingHighPriority(sub_table));
    }
    else
    {
        return (ALLOCATION_FAILED);
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocateSystemPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Attempts to allocate a data filter for retrieval of a
 *                    system priority sub-table. The sub-table to be retrieved
 *                    is the first one in the system priority pending queue.
 *                    DMV : AllocateHighPriority comment relevant here.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Condition for next scheduler state transition; can also
 *                    indicate failure to locate a pending system priority
 *                    sub-table.
 *
 ******************************************************************************/
static SCH_EVENT AllocateSystemPriority(void)
{
    SUB_TABLE *sub_table;

    sub_table = (*system_priority_stack.AllocateSubTable)(&system_priority_stack);
    if (sub_table != NULL)
    {
        return (AllocatingSystemPriority(sub_table));
    }
    else
    {
        return (ALLOCATION_FAILED);
    }
}


/*******************************************************************************
 *
 *  Function Name : DeallocateNormalPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to DeallocatingNormalPriority of
 *                    ALLOCCTL.C; passes current_sub_table member of scheduler
 *                    object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from DeallocatingNormalPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT DeallocateNormalPriority(void)
{
    return (DeallocatingNormalPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : DeallocateHighPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to DeallocatingHighPriority of
 *                    ALLOCCTL.C; passes current_sub_table member of scheduler
 *                    object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from DeallocatingHighPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT DeallocateHighPriority(void)
{
    return (DeallocatingHighPriority(scheduler.current_sub_table));
}


/*******************************************************************************
 *
 *  Function Name : DeallocateSystemPriority
 *  Description   : (Valid for schduler.c rev 1.8)
 *                  Provides an interface to DeallocatingSystemPriority of
 *                    ALLOCCTL.C; passes current_sub_table member of scheduler
 *                    object (global) as constant argument.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Return value from DeallocatingSystemPriority of ALLOCCTL.C
 *
 ******************************************************************************/
static SCH_EVENT DeallocateSystemPriority(void)
{
    return (DeallocatingSystemPriority(scheduler.current_sub_table));
}

/*******************************************************************************
 *
 *  Function Name : DescheduleAllSubTables
 *  Description   : To deschedule all sub tables in a particular Xconnection
 *  Parameters    : XCONNECTION
 *  Changes       :
 *  Returns       : Returns always success
 *
 ******************************************************************************/
static STATUS DescheduleAllSubTables(XCONNECTION xconnection)
{
    STATUS filter_status;

    filter_status = (*filter_control.method->DeallocateAllResource)(xconnection);

    (void)(*normal_priority_stack.DescheduleAllSubTables)(&normal_priority_stack, xconnection);
    (void)(*high_priority_stack.DescheduleAllSubTables)(&high_priority_stack, xconnection);
    (void)(*system_priority_stack.DescheduleAllSubTables)(&system_priority_stack, xconnection);
    
    if (filter_status == RESOURCE_AVAILABLE)
    {
        scheduler.resource_available = TRUE;   
        /* CR1294785 - It might be possible that filters may not be available to serve the
            request during demux sharing, because of which the request will go to pending state.
            So if demux is shared and one of the xconnection is destroyed,  
            then we need to check if any filters are available after this  deallocation and 
            there is any pending request in one of the pending queues, if so then 
            scheduler needs to be called to serve the pending request */
        AllocatePendingRequest ();
    }
    else
    {
        scheduler.resource_available = FALSE;
    }

    return (SCH_SUCCESSFULL);
}

/*******************************************************************************
 *
 *  Function Name : AllocatePendingRequest
 *  Description      : If there is a retrieval request in one of the
 *                          pending queues, then scheduler control is called to serve the pending request
 *
 *  Parameters    : None 
 *  Changes        : None
 *  Returns          : None
 *
 ******************************************************************************/
static void AllocatePendingRequest (void)
{
#ifdef ENABLE_DEMUX_SHARING
    if((*system_priority_stack.SubTablePending)(&system_priority_stack))
    {
        SchedulerControl(ALLOCATE_SYSTEM_PRIORITY, NULL);
    }
    else if((*high_priority_stack.SubTablePending)(&high_priority_stack))
    {
        SchedulerControl(ALLOCATE_HIGH_PRIORITY, NULL);
    }
    else if((*normal_priority_stack.SubTablePending)(&normal_priority_stack))
    {
        SchedulerControl(ALLOCATE_NORMAL_PRIORITY, NULL);
    }
#endif    
}

