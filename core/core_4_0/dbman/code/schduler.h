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
*  File Name           :  schduler.h
*  Author              :  J L Cunningham
*  Originated          :  21/12/95 
*
*  Description         :  Definition of scheduler.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   blands  $$Date:   Sep 08 2004 12:22:54  $
*
******************************************************************************/

#ifndef SCHDULER_INCLUDED
#define SCHDULER_INCLUDED

/* scheduler priority definition */

typedef UBYTE SCH_PRIORITY;

#define SYSTEM_PRIORITY     2
#define HIGH_PRIORITY       1
#define NORMAL_PRIORITY     0

/* scheduler status definitions */

#define SCH_SUCCESSFULL 0
#define SCH_FAILED      1

/* scheduler events */

typedef enum sch_event
{
    SCH_EV_NONE,
    SCHEDULE_SYSTEM_PRIORITY,
    SCHEDULE_HIGH_PRIORITY,
    SCHEDULE_NORMAL_PRIORITY,
    SCHEDULE_COMPLETE,
    SCHEDULE_FAILED,
    DESCHEDULE_SYSTEM_PRIORITY,
    DESCHEDULE_HIGH_PRIORITY,
    DESCHEDULE_NORMAL_PRIORITY,
    DESCHEDULE_COMPLETE,
    DESCHEDULE_FAILED,
    ALLOCATE_SYSTEM_PRIORITY,
    ALLOCATE_HIGH_PRIORITY,
    ALLOCATE_NORMAL_PRIORITY,
    ALLOCATION_COMPLETE,
    ALLOCATION_FAILED,
    DEALLOCATE_SYSTEM_PRIORITY,
    DEALLOCATE_HIGH_PRIORITY,
    DEALLOCATE_NORMAL_PRIORITY,
    DEALLOCATION_COMPLETE,
    DEALLOCATION_FAILED,
    DEALLOCATE                      /* allocation complete */
} SCH_EVENT;

/* allocation control event handler */

typedef struct StateHandler 
{
    SCH_EVENT condition;
    SCH_EVENT (* Transition) (void);
    struct StateHandler *next_state;
} STATE_TRANSITION;

/* scheduler class */

typedef struct scheduler_class
{
    STATUS (*ScheduleSubTable)(SUB_TABLE *sub_table, SCH_PRIORITY priority);
    STATUS (*DescheduleSubTable)(SUB_TABLE *sub_table);
    
    void (*AllocationGranted)(SUB_TABLE *sub_table, SCH_PRIORITY priority);
    void (*AllocationSuspended)(SUB_TABLE *sub_table, SCH_PRIORITY priority);
    void (*AllocationComplete)(SUB_TABLE *sub_table, SCH_PRIORITY priority, TABLE *table);
	STATUS (*DescheduleAllSubTables)(XCONNECTION xconnection);
} SCHEDULER_CLASS;

typedef struct scheduler
{
    /* methods/events */
    const struct scheduler_class *const class;
    /* scheduler state */
    BOOLEAN resource_available;
    STATE_TRANSITION *current_state;
    SUB_TABLE *current_sub_table;
} SCHEDULER;

extern SCHEDULER scheduler;

#endif

