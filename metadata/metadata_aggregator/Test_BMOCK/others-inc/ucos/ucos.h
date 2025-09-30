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
/* Prototypes added to remove warnings - v1.44 */
/*CQ=>ULive00795961-Support for SNAPSHOT profiling in ucos wrapper v1.47 */
/*CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices v1.50*/
/*CQ=>ULive01129035 - New header file and prototype changes to support the requirements of Companion devices - v1.51 */

#ifndef UCOS_INCLUDED
#define UCOS_INCLUDED

//#include "type.h"
#if defined UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
#include <poll.h>
#endif /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */
typedef unsigned short USHORT;
typedef unsigned char UBYTE;
typedef unsigned long ULONG;

//typedef enum
//{
//	FALSE,
//	TRUE
//}BOOLEAN;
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

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

typedef enum 
{
    OS_TASK_STATE        = 0x01,
    OS_SEMAPHORE         = 0x02,
    OS_QUEUE             = 0x04,
    OS_MBOX                  = 0x08,
    OS_CRITICAL_SECTION  = 0x10,
    OS_MSG_BUFFER_STATUS = 0x20,
    OS_TOP_CMD           = 0x40
}OS_ITEM;

typedef enum
{
    OS_DISPLAY_SERIAL = 0x01,
    OS_DISPLAY_FILE   = 0x02,
    OS_PROC_HANDLER   = 0x04
}OS_DISPLAY_TYPE;


typedef enum
{
    UCOS_WRAP_SEMAPHORE,
    UCOS_WRAP_QUEUE,
    UCOS_WRAP_MBOX
}UCOS_WRAP_EVENT_TYPE;

#endif  /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */ 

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
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    USHORT OSEventIndex;       /* Index to the specific event table */
    UCOS_WRAP_EVENT_TYPE OSEventType;  /* Type of event - semaphore, queue, mbox etc */
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */
} OS_EVENT;

/*
*********************************************************************************************************
*                                          OS MESSAGE STRUCTURE - added by NDS
*********************************************************************************************************
*/

typedef struct osmsg
{
    struct osmsg *next_msg;  /* Used for linking of messages */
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
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    BOOLEAN inUse;     /* Whether the message is used or not */
#endif  /* #ifdef UCOS_WRAP_SNAPSHOT */
} OSMsg ;


/*
*********************************************************************************************************
*                                       uCOS FUNCTION PROTOTYPES
*********************************************************************************************************
*/

#if defined UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
int poll_ex (struct pollfd *__fds, nfds_t __nfds, int __timeout,const char *func, ULONG line);
#undef poll
#define poll(__fds, __nfds, __timeout)  poll_ex(__fds,__nfds,__timeout,__FUNCTION__,__LINE__)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

void      OSSysInit(void); /* NDS */
void      OSInit(void);
void      OSStart(void);
void      OSStartHighRdy(void);
void      OSSched(void);
void      OSSchedLock(void);
void      OSSchedUnlock(void);
OS_STATUS OSTCBInit(UBYTE p, void *stk);

#ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
OS_STATUS OSAddTask_dbg ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size, char *task_name);

#define OSAddTask(task, priority, stack_start, stack_size) OSAddTask_dbg (task,priority,stack_start,stack_size,#task)
#else
OS_STATUS OSAddTask(void (*task)(void *pd), UBYTE priority, ULONG *stack_start, USHORT stack_size); /* NDS */
#endif /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */
UBYTE     OSGetTaskID(void); /* NDS */

OS_STATUS OSTaskDel(UBYTE p);
OS_STATUS OSTaskChangePrio(UBYTE oldp, UBYTE newp);
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
void      OSTimeDly_dbg(USHORT ticks, const char *func, ULONG line);


#define OSTimeDly(ticks)  OSTimeDly_dbg(ticks,__FUNCTION__,__LINE__)


#else
void      OSTimeDly(USHORT ticks);
#endif  /* #ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */
int       OS_GetClockTime(ULONG *ulSecs, ULONG *ulNSecs);
void      OSTimeSet(ULONG  ticks);
ULONG     OSTimeGet(void);

OS_EVENT *OSSemCreate(USHORT value);

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
OS_STATUS OSSemPost_dbg(OS_EVENT *pevent,const char *func,ULONG line);
void      OSSemPend_dbg(OS_EVENT *pevent, USHORT timeout, UBYTE *err,char *sem_name,const char *func,ULONG line);

#define OSSemPost(pevent) OSSemPost_dbg(pevent,__FUNCTION__,__LINE__)
#define OSSemPend(pevent, timeout,err)      OSSemPend_dbg(pevent, timeout, err,#pevent,__FUNCTION__,__LINE__)

#else
OS_STATUS OSSemPost(OS_EVENT *pevent);
void      OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
#endif  /* #ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

OSMsg    *OSGetMsgBuffer (USHORT length, UBYTE *err); /* NDS */
OSMsg    *OSGetDriverMsgBuffer (USHORT length, UBYTE *err); /* NDS */
void      OSFreeMsgBuffer (OSMsg *msg);               /* NDS */

void sig_handler(int);
OS_STATUS QEasyPostMailbox(void *, UBYTE ,OS_EVENT *, UBYTE , UBYTE , ULONG , OS_EVENT *, USHORT );
ULONG OSDebugTaskCountForPriority( USHORT );
ULONG OSDebugGetSemaphoreCount(void);
ULONG OSDebugGetMessageQueueCount(void);
ULONG OSDebugGetMailBoxCount(void);

OS_EVENT *OSMboxCreate(void *msg);

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
USHORT    OSMboxPost_dbg (OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id,const char *func,ULONG line); /* NDS */
void     *OSMboxPend_dbg (OS_EVENT *pevent, USHORT timeout, UBYTE *err,char *mbox_name,const char *func,ULONG line);

#define OSMboxPost(pevent,msg,source_id, dest_id,  message_id)    OSMboxPost_dbg (pevent, msg,  source_id,  dest_id, message_id,__FUNCTION__,__LINE__)
#define OSMboxPend(pevent, timeout, err)     OSMboxPend_dbg (pevent, timeout, err,#pevent,__FUNCTION__,__LINE__)


#else
USHORT    OSMboxPost(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id); /* NDS */
void     *OSMboxPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
#endif  /* #ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */


OS_STATUS OSMboxAllocate(OS_EVENT **ppevent); /* NDS */
OS_STATUS OSMboxFree(OS_EVENT *pevent);       /* NDS */
OS_STATUS OSMboxPostPayload(OS_EVENT *pevent, ULONG event, void *payload, USHORT payload_size); /* NDS */
OS_STATUS OSMboxPendPayload(OS_EVENT *pevent, ULONG *event, OS_PAYLOAD *payload, USHORT *payload_size, USHORT timeout); /* NDS */

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
OS_EVENT *OSQCreate_dbg(void **start, UBYTE size,char *queue_name, ULONG line);
void     *OSQPend_dbg(OS_EVENT *pevent, USHORT timeout, UBYTE *err,const char *func,ULONG line);
USHORT    OSQPost_dbg(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id,const char *func,ULONG line); /* NDS */
OS_STATUS OSQPostPayload_dbg(OS_EVENT *pevent, ULONG event, void *payload, USHORT payload_size,const char *func,ULONG line);      /* NDS */


#define OSQCreate(start,size) OSQCreate_dbg(start, size,#start,__LINE__)
#define OSQPend(pevent,timeout,err) OSQPend_dbg(pevent,timeout,err,__FUNCTION__,__LINE__)
#define OSQPost(pevent, msg, source_id, dest_id, message_id)    OSQPost_dbg( pevent, msg, source_id, dest_id, message_id,__FUNCTION__,__LINE__)
#define OSQPostPayload(pevent,event,payload,payload_size) OSQPostPayload_dbg(pevent, event,  payload,  payload_size,__FUNCTION__,__LINE__)


#else
OS_EVENT *OSQCreate(void **start, UBYTE size);
void     *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
USHORT    OSQPost(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id); /* NDS */
OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload, USHORT payload_size);      /* NDS */
#endif  /* #ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size);                         /* NDS */

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

OS_STATUS OSQPendPayload_dbg(OS_EVENT *pevent, ULONG *event, OS_PAYLOAD *payload, USHORT *payload_size, USHORT timeout,const char *func, ULONG line); /* NDS */
USHORT    OSQPostDly_dbg(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id, USHORT delay,const char *func, ULONG line);   /* NDS */
OS_STATUS OSQEasyPost_dbg (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev,const char *func, ULONG line); /* added 17.1.96 FRANKSA */
OS_STATUS OSQEasyPostDlyLoop_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts,const char *func, ULONG line); /* NDS */
OS_STATUS OSSyncResponse_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT mb_count,const char *func, ULONG line); /* NDS */
OS_STATUS OSQEasyPostSync_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz,const char *func, ULONG line); /* NDS */
OS_STATUS OSQEasyPostSyncTimeout_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout,const char *func, ULONG line); /* NDS */


#define OSQPendPayload(pevent,event,payload,payload_size,timeout)   OSQPendPayload_dbg(pevent,event,payload,payload_size, timeout,__FUNCTION__,__LINE__)
#define OSQPostDly(pevent,msg,source_id,dest_id,  message_id,  delay)    OSQPostDly_dbg(pevent,msg, source_id, dest_id,message_id, delay,__FUNCTION__,__LINE__)
#define OSQEasyPost(payload, payload_size, pevent,  source_id,  dest_id,  msg_ev) OSQEasyPost_dbg (payload, payload_size, pevent,  source_id,  dest_id,  msg_ev,__FUNCTION__,__LINE__)
#define OSQEasyPostDlyLoop(payload,  payload_size, pevent,  source_id,  dest_id,  msg_ev,  delay,  attempts) OSQEasyPostDlyLoop_dbg(payload,  payload_size,  pevent,  source_id,  dest_id, msg_ev,  delay,  attempts,__FUNCTION__,__LINE__)
#define OSSyncResponse(payload,  payload_size, pevent,  source_id,  dest_id,  msg_ev, mb_count) OSSyncResponse_dbg(payload,  payload_size, pevent,  source_id,  dest_id,  msg_ev,  mb_count,__FUNCTION__,__LINE__)
#define OSQEasyPostSync( payload,  payload_size, pevent,  source_id,  dest_id,  msg_ev, ret_ev, ret_pl, ret_pl_sz) OSQEasyPostSync_dbg(payload, payload_size, pevent,  source_id,  dest_id, msg_ev,  ret_ev, ret_pl,  ret_pl_sz,__FUNCTION__,__LINE__)
#define OSQEasyPostSyncTimeout(payload,  payload_size, pevent,  source_id,  dest_id,  msg_ev, ret_ev, ret_pl, ret_pl_sz,  timeout) OSQEasyPostSyncTimeout_dbg(payload, payload_size, pevent, source_id,  dest_id,  msg_ev, ret_ev, ret_pl,  ret_pl_sz,  timeout,__FUNCTION__,__LINE__)




#else
OS_STATUS OSQPendPayload(OS_EVENT *pevent, ULONG *event, OS_PAYLOAD *payload, USHORT *payload_size, USHORT timeout); /* NDS */
USHORT    OSQPostDly(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id, USHORT delay);   /* NDS */
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev); /* added 17.1.96 FRANKSA */
OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts); /* NDS */

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT mb_count); /* NDS */
OS_STATUS OSQEasyPostSync(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz); /* NDS */
OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout); /* NDS */
#endif  /* #ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

OS_STATUS OSFlagPost(UBYTE  task_prio, USHORT flag_mask); /* NDS */
OS_STATUS OSFlagPend(USHORT flag_mask, UBYTE flag_type, USHORT timeout, USHORT *actual_flag_mask); /* NDS */
void      OSFlagClear(USHORT flag_mask, USHORT *actual_flag_mask); /* NDS */

OS_STATUS OSDelaySet(UBYTE delay_type, USHORT delay_period, USHORT flag_mask, USHORT *delay_id); /* NDS */
OS_STATUS OSDelayClear(USHORT delay_id); /* NDS */

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
void OSEnterCritical_dbg(const char *func, ULONG line); /* NDS */
void OSExitCritical_dbg(const char *func, ULONG line); /* NDS */


#define OSEnterCritical() OSEnterCritical_dbg(__FUNCTION__,__LINE__)
#define OSExitCritical()    OSExitCritical_dbg(__FUNCTION__,__LINE__)
#else
void OSEnterCritical(void); /* NDS */
void OSExitCritical(void);  /* NDS */
#endif  /* #ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */
OS_STATUS OSQGetQueueEntryCount(OS_EVENT *pevent, UBYTE  *event_count); /*NDS*/


#ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
OS_EVENT *OSSemCreateEx(USHORT cnt);
void OSTimeDlyEx(USHORT ticks);
void OSSemPendEx(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
OS_STATUS OSSemPostEx(OS_EVENT *pevent);
OS_EVENT *OSMboxCreateEx(void *msg);
void *OSMboxPendEx(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
USHORT OSMboxPostEx(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev);
OS_EVENT    *OSQCreateEx(void **start, UBYTE size);
void *OSQPendEx(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
USHORT OSQPostEx(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev );
USHORT OSQPostDlyEx(OS_EVENT *pevent, void *msg, UBYTE source_id,
        UBYTE dest_id, ULONG msg_ev, USHORT delay );

OS_STATUS OSQEasyPostSyncTimeoutEx(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout);
 OS_STATUS OSQEasyPostEx(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev);
OS_STATUS OSQEasyPostDlyLoopEx(void *payload, UBYTE payload_size,
                             OS_EVENT *pevent,
                             UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                             USHORT delay, USHORT attempts);

OS_STATUS OSSyncResponseEx(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count);
OS_STATUS OSAddTaskEx ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size);

OS_STATUS OSQPostPayloadEx(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size);
OS_STATUS OSQPendPayloadEx(OS_EVENT *pevent, ULONG *event,
                         OS_PAYLOAD *payload, USHORT *payload_size,
                         USHORT timeout);
void OSEnterCriticalEx(void);
void OSExitCriticalEx(void);
void OSGetStatus (unsigned int item_state,unsigned int display_type);
#endif  /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

#endif /* #ifndef UCOS_INCLUDED */
