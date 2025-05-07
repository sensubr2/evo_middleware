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
*  Task/Module Name    :  DB Manager: Priority Stack
*  File Name           :  pristack.h
*  Author              :  Chris Power
*  Originated          :  27/6/01 
*
*  Description         :  Queue definitions and methods to access the queues.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:18:30  $
*
******************************************************************************/

#ifndef PRISTACK_INCLUDED
#define PRISTACK_INCLUDED

/* priority stack status return */

#define PS_SUB_TABLE_UNSCHEDULED    0
#define PS_SUB_TABLE_SCHEDULED      1
#define PS_SUB_TABLE_DESCHEDULED    2
#define PS_SUB_TABLES_UNSCHEDULED   3
#define PS_SUB_TABLES_DESCHEDULED   4

/* sub_table association */

typedef struct sub_table_assoc
{
    struct sub_table_assoc *next;
    SUB_TABLE *sub_table;
} SUB_TABLE_ASSOC;

/* sub-table association state */

typedef struct association_state
{
    SUB_TABLE_ASSOC *first_association;
    SUB_TABLE_ASSOC *last_association;
} ASSOCIATION_STATE;

/* priority stack class */

typedef struct priority_stack
{
    /* methods/events */
    STATUS (*DescheduleAllSubTables)(struct priority_stack *self, XCONNECTION xconnection);
    STATUS (*ScheduleSubTable)(struct priority_stack *self, SUB_TABLE *sub_table);
    STATUS (*DescheduleSubTable)(struct priority_stack *self, SUB_TABLE *sub_table);

    BOOLEAN (*SubTablePending)(struct priority_stack *self);
    BOOLEAN (*SubTableAllocated)(struct priority_stack *self, SUB_TABLE *sub_table);  /* may be NULL */

    void (*HigherPriorityDeallocated)(struct priority_stack *self);  /* suspended -> pending */

    SUB_TABLE * (*AllocateSubTable)(struct priority_stack *self);

    void (*AllocationGranted)(struct priority_stack *self, SUB_TABLE *sub_table);
    void (*AllocationSuspended)(struct priority_stack *self, SUB_TABLE *sub_table);
    void (*AllocationComplete)(struct priority_stack *self, SUB_TABLE *sub_table);

    void (*ThisPriorityDeallocated) (struct priority_stack *self);
    
    /* sub-table allocation state queues */    
    ASSOCIATION_STATE pending;
    ASSOCIATION_STATE allocating;
    ASSOCIATION_STATE suspended;
    ASSOCIATION_STATE allocated;
} PRIORITY_STACK;

/* priority stack objects */

extern PRIORITY_STACK system_priority_stack;
extern PRIORITY_STACK high_priority_stack;
extern PRIORITY_STACK normal_priority_stack;

#endif

