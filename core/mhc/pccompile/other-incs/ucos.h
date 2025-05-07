/*****************************************************************************
*  Copyright (c) 1992, Jean J. Labrosse, Plantation, FL, All Rights Reserved
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : 
*  Task/Module Name : Kernel 3 (OS)
*  File Name        : ucos.h
*  Author           : Jean J. Labrosse, Neil Ottaway
*  Creation Date    : 13/11/2002
*
*  Description      :                        uCOS
*                   : Microcomputer Real-Time Multitasking Operating System
*                   :                 SYSTEM DECLARATIONS
*                   : Additional modifications (c) NDS Ltd
*                   :
*                   : This file contains all the uC/OS elements that are
*                   : to be made available to non-Kernel components.
*                      
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   vinayv  $$Date:   Sep 25 2006 20:25:24  $
*
******************************************************************************/

#ifndef UCOS_INCLUDED
#define UCOS_INCLUDED

#include "type.h"

/*
*********************************************************************************************************
*                                          uC/OS ERROR CODES
*********************************************************************************************************
*/

typedef USHORT OS_STATUS;

#define OS_NO_ERR               (0)         
#define OS_TIMEOUT              (10)
#define OS_NO_TIMEOUT           (0)
#define OS_MBOX_FULL            (20)
#define OS_Q_FULL               (30)
#define OS_PRIO_EXIST           (40)
#define OS_PRIO_ERR             (41)
#define OS_SEM_ERR              (50)
#define OS_SEM_OVF              (51)
#define OS_TASK_DEL_ERR         (60)
#define OS_TASK_DEL_IDLE        (61)
#define OS_NO_MORE_TCB          (70)
#define OS_NO_BUFFERS_AVAILABLE (80)
#define OS_LENGTH_INVALID       (81)

#define OS_COULD_NOT_POST       (82)

#define OS_MBOX_NOT_ALLOCATED   (128)

#define OS_FLAG_TYPE_INVALID    (129)

#define OS_DELAY_TYPE_INVALID   (131)
#define OS_DELAY_TIMER_NOT_ALLOCATED (132)

#define OS_POSTED               (0x00)
#define OS_FAILURE              (0xffff)

/**********************************************/
/* defines for event flag handling and timers */
/**********************************************/

#define OS_FLAG_ANY 0
#define OS_FLAG_ALL 1

#define OS_DELAY_RELATIVE 0
#define OS_DELAY_PERIODIC 1

//#define OS_MAX_PAYLOAD_SIZE     (0x40)
#define OS_MAX_PAYLOAD_SIZE     (256)    /* Tempory hack for Israel - CQ77278 */

/* Generic buffer used for OS message passing - NDS */
typedef struct os_payload {
        UBYTE buffer[OS_MAX_PAYLOAD_SIZE];
} OS_PAYLOAD;


/*
*********************************************************************************************************
*                                          EVENT CONTROL BLOCK
*********************************************************************************************************
*/

typedef struct os_event {
    USHORT OSEventGrp;         /* Group, tasks waiting for event to occur */
    USHORT OSEventTbl[16];     /* List of tasks waiting for event to occur */
    ULONG  OSEventCnt;         /* Count used when event is a semaphore */
    void  *OSEventPtr;         /* Pointer to message or queue structure */
} OS_EVENT;

/*
*********************************************************************************************************
*                                          OS MESSAGE STRUCTURE - added by NDS
*********************************************************************************************************
*/

typedef packed struct osmsg
{
    packed struct osmsg *next_msg;  /* Used for linking of messages */
    enum    msg_size {SMALL, BIG, DRIVER_SMALL, DRIVER_BIG} buff_size; /* used to identify buffer size */
    UBYTE   source_id;  /* Sending task or ISR id */
    UBYTE   dest_id;    /* Destination task id */
    ULONG   msg_ev;     /* Identifies individual message */
    OS_EVENT *mailbox;  /* used to allow synchronous messages */
    USHORT mb_count;    /* the 'unique' id that should be in the mailbox */
    USHORT  msg_len;    /* Size of payload */
    void    *msg_pl;    /* Payload pointer */
    void    *msg_pl2;   /* Payload pointer used to recover from */
                /* Payload pointer corruption */
} OSMsg ;


/*
*********************************************************************************************************
*                                       uCOS FUNCTION PROTOTYPES
*********************************************************************************************************
*/

void      OSSysInit(void); /* NDS */
void      OSInit(void);
void      OSStart(void);
void      OSStartHighRdy(void);
void      OSSched(void);
void      OSSchedLock(void);
void      OSSchedUnlock(void);
OS_STATUS OSTCBInit(UBYTE p, void *stk);

OS_STATUS OSAddTask(void (*task)(void *pd), UBYTE priority, ULONG *stack_start, USHORT stack_size); /* NDS */
UBYTE     OSGetTaskID(void); /* NDS */

OS_STATUS OSTaskDel(UBYTE p);
OS_STATUS OSTaskChangePrio(UBYTE oldp, UBYTE newp);

void      OSTimeDly(USHORT ticks);
int       OS_GetClockTime(ULONG *ulSecs, ULONG *ulNSecs);
void      OSTimeSet(ULONG  ticks);
ULONG     OSTimeGet(void);

OS_EVENT *OSSemCreate(USHORT value);
OS_STATUS OSSemPost(OS_EVENT *pevent);
void      OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);

OSMsg    *OSGetMsgBuffer (USHORT length, UBYTE *err); /* NDS */
OSMsg    *OSGetDriverMsgBuffer (USHORT length, UBYTE *err); /* NDS */
void      OSFreeMsgBuffer (OSMsg *msg);               /* NDS */

OS_EVENT *OSMboxCreate(void *msg);
USHORT    OSMboxPost(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id); /* NDS */
void     *OSMboxPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);

OS_STATUS OSMboxAllocate(OS_EVENT **ppevent); /* NDS */
OS_STATUS OSMboxFree(OS_EVENT *pevent);       /* NDS */
OS_STATUS OSMboxPostPayload(OS_EVENT *pevent, ULONG event, void *payload, USHORT payload_size); /* NDS */
OS_STATUS OSMboxPendPayload(OS_EVENT *pevent, ULONG *event, OS_PAYLOAD *payload, USHORT *payload_size, USHORT timeout); /* NDS */

OS_EVENT *OSQCreate(void **start, UBYTE size);
void     *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);

USHORT    OSQPost(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id); /* NDS */
OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload, USHORT payload_size);      /* NDS */
OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size);                         /* NDS */
OS_STATUS OSQPendPayload(OS_EVENT *pevent, ULONG *event, OS_PAYLOAD *payload, USHORT *payload_size, USHORT timeout); /* NDS */
USHORT    OSQPostDly(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id, USHORT delay);   /* NDS */
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev); /* added 17.1.96 FRANKSA */
OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts); /* NDS */

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT mb_count); /* NDS */
OS_STATUS OSQEasyPostSync(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz); /* NDS */
OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout); /* NDS */

OS_STATUS OSFlagPost(UBYTE  task_prio, USHORT flag_mask); /* NDS */
OS_STATUS OSFlagPend(USHORT flag_mask, UBYTE flag_type, USHORT timeout, USHORT *actual_flag_mask); /* NDS */
void      OSFlagClear(USHORT flag_mask, USHORT *actual_flag_mask); /* NDS */

OS_STATUS OSDelaySet(UBYTE delay_type, USHORT delay_period, USHORT flag_mask, USHORT *delay_id); /* NDS */
OS_STATUS OSDelayClear(USHORT delay_id); /* NDS */

void OSEnterCritical(void); /* NDS */
void OSExitCritical(void);  /* NDS */

OS_STATUS OSQGetQueueEntryCount(OS_EVENT *pevent, UBYTE  *event_count); /*NDS*/

#endif /* #ifndef UCOS_INCLUDED */
