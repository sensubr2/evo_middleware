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
/*CQ=>ULive01296506 - Stack profiling and bootup profiling support in ucos v1.54_CI_006,v1.55_CI_007,v1.56_CI_008,v1.58_009*/
/*CQ=>ULive01296506 - Stack profiling and bootup profiling support in ucos v1.59_0011*/
/*CQ=>ULive01296506 - Stack profiling and bootup profiling support in ucos v1.60_CI_0012*/
/*CQ=>ULive01464476 - Support to set CPU affinity - New API is required (OSThreadSetAffinity) - CI_014 */
/*
CQ=>ULive01500725 - Multiple tasks created with same priority, whose priority is used as index in stack profiling and bootup profiling. CI_016
*/
/*
CQ=>ULive01729402 - Provide new API in UCOS to set Delay in Milliseconds - CI_0023
CQ=>ULive01750996 - Changes to fix issues in Stack and Bootup profiling  - CI_0030
CQ=>ULive01751319- Ucos wrapper API support for destroy the semaphore object CI_0031
CQ=>ULive01464476 - Support to set CPU affinity - New API is required (OSThreadSetAffinity) - CI_038 (updated prototype)
CQ=>ULive01745275 - Ucos wrapper support for Setting/Getting the current date and time to/from kernel based on TDT table CI_0039
CQ=>ULive01924395 - OSQ interfaces for priority queues( create, post, pend) in ucos wrapper CI_0043
*/

#ifndef UCOS_INCLUDED
#define UCOS_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#if defined UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
#include <poll.h>
#endif /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */
#ifdef BOOTUP_PROFILING_ENABLED
#include "stdarg.h"
#include "stdio.h"
#endif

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

#ifdef ENABLE_GUARD_PROFILING
#define PROFILING_GUARD_SIZE (4*1024)
#endif

#ifndef STBS
#define GETTID() syscall (__NR_gettid)
#endif /* STBS */

#if defined(BOOTUP_PROFILING_ENABLED) || defined(ENABLE_STACK_PROFILING)

#define MAX_TASK_NAME_LEN 64
#define MAX_THREAD_ID	  32767 /* Reduce this value to optimize memory. This is needed to support dynamic creation of threads */

typedef struct _task_pend_status
{
    ULONG osAddtask_entry_time;/* This member keeps track of the current time in ms of osaddtask() */
    ULONG task_created_time;/* Current Time in ms the call for pthread_create*/
    ULONG task_pend_time;/*.Current Time in ms when the task enters a pending state*/
    ULONG task_post_time;/*Time in ms the semaphore post time*/
    ULONG task_getsem_time;/*Time when the task gets/acquires a semaphore*/
    ULONG *myStackTop;/* top address of the stack*/
    ULONG myStackSize;/* size of the stack*/
	USHORT priority;/* UCOS priority of the task */
    BOOLEAN valid;/*This bit will be set when the task gets created*/
    BOOLEAN Pendvalid;/*This bit will be set when a task waits for any of driversync/tasksync/run_core_sem semaphores*/
    BOOLEAN Postvalid;/*This bit will be set when a task posts the semaphores*/
    ULONG taskcreation;/*current time to track the task creation time.*/
}task_pend_status;

#ifdef BOOTUP_PROFILING_ENABLED
int ucos_profiling_printf(char *fmt,...);

#endif

#ifdef ENABLE_STACK_PROFILING

#define PROFILING_STACK_PATTERN   (0xAB)
#define PROFILING_SIGNATURE       (0xDEADBEEF)
#define PROFILING_SIGNATURE_BYTE1 (0xDE)
#define PROFILING_SIGNATURE_BYTE2 (0xAD)
#define PROFILING_SIGNATURE_BYTE3 (0xBE)
#define PROFILING_SIGNATURE_BYTE4 (0xEF)
#define PROFILING_SIGNATURE_SIZE  (4)
#endif

#endif

/**********************************************/
/* defines for event flag handling and timers */
/**********************************************/

#define OS_FLAG_ANY 0
#define OS_FLAG_ALL 1

#define OS_DELAY_RELATIVE 0
#define OS_DELAY_PERIODIC 1
#define UCOS_AUTO_AFFINITY 0

//#define OS_MAX_PAYLOAD_SIZE     (0x40)
#define OS_MAX_PAYLOAD_SIZE     (64 * sizeof(ULONG))    /* Tempory hack for Israel - CQ77278 */
#ifdef BOOTUP_PROFILING_ENABLED
   #define UCOS_FILE_LINE __FILE__,__LINE__
   #define BOOTUP_DBG(X) ucos_Profiling_DebugLog X

//*************************************

#define PROFILING_TIME_DECLARATION_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,hdi_taskname)\
                                                    ULONG hdi_prev_time, hdi_curr_time,hdi_diff_time;\
                                                    UBYTE* hdi_taskname;

#define PROFILING_GET_START_TIME_HDI(hdi_prev_time)       \
                                                    hdi_prev_time = OSTimeGetInMilliSecs();

#define PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,hdi_taskname)        \
                                                                                      hdi_curr_time = OSTimeGetInMilliSecs();\
                                                                                      hdi_diff_time = hdi_curr_time - hdi_prev_time;\
                                                                                     UpdateHdiInitTimeDifference(hdi_diff_time,hdi_taskname);

#else
    #define UCOS_FILE_LINE 
    #define BOOTUP_DBG(X) /*No operation*/

#endif   //BOOTUP_PROFILING_ENABLED ends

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


/* OS-Queue priority levels */
typedef enum
{
    OSQ_PRIORITY_HIGH,
    OSQ_PRIORITY_MEDIUM,
    OSQ_PRIORITY_LOW,
    OSQ_MAX_PRIORITY_LEVELS
}OSQ_PRIORITY_LEVELS;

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
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    BOOLEAN inUse;     /* Whether the message is used or not */
#endif  /* #ifdef UCOS_WRAP_SNAPSHOT */
} OSMsg ;


/*
*********************************************************************************************************
*                                       uCOS FUNCTION PROTOTYPES
*********************************************************************************************************
*/
#ifdef BOOTUP_PROFILING_ENABLED
    extern OS_EVENT* task_sync_sem;
    extern OS_EVENT* driver_sync_sem;
    extern OS_EVENT* run_core_sem;
    extern OS_EVENT* g_nvram_sem;
    extern char* initFuncTable_str[];
    extern char* funcName;
    int ucos_profiling_printf(char *fmt,...);
    static char *ucos_profiling_GetFileName(int Index);
    void ucos_Profiling_DebugLog(const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);
    void update_task_post_time(int taskid,OS_EVENT* pevent);
    void update_addtask_entry_time(int taskid);
    void update_created_time(int taskid);
    void update_getsem_time(int taskid,OS_EVENT* pevent);
    void update_getsem_time(int taskid,OS_EVENT* pevent);
    void Debug_PrintTaskInitTime(void);
    void close_file(void);
#endif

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
ULONG     OSTimeGetInMilliSecs(void);


#if defined(UCOS_WRAP_DBG_RESOURCE_SNAPSHOT) || defined(BOOTUP_PROFILING_ENABLED) || defined(ENABLE_STACK_PROFILING)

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

#ifdef ENABLE_LP64_SUPPORT
int OSgettimeofday(struct timeval *tv, struct timezone *tz);
#endif

#else
void      OSTimeDly(USHORT ticks);
#endif  /* #ifdef  UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

void      OSTimeDlyInMilliSeconds(ULONG msecs);
int       OS_GetClockTime(ULONG *ulSecs, ULONG *ulNSecs);
int OSTimeSet(ULONG secondsToSet);
ULONG     OSTimeGet(void);

OS_EVENT *OSSemCreate(USHORT value);
OS_STATUS OSSemDestroy( OS_EVENT *pEvent);
OS_EVENT *OSPriorityQCreate( USHORT Qsize );
USHORT OSPriorityQPost(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, OSQ_PRIORITY_LEVELS priority);
void *OSPriorityQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err, OSQ_PRIORITY_LEVELS *priority);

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


#if defined(UCOS_WRAP_DBG_RESOURCE_SNAPSHOT) || defined(BOOTUP_PROFILING_ENABLED) || defined(ENABLE_STACK_PROFILING)

OS_STATUS OSAddTaskEx ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size);
#endif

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

OS_STATUS OSQPostPayloadEx(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size);
OS_STATUS OSQPendPayloadEx(OS_EVENT *pevent, ULONG *event,
                         OS_PAYLOAD *payload, USHORT *payload_size,
                         USHORT timeout);
void OSEnterCriticalEx(void);
void OSExitCriticalEx(void);
void OSGetStatus (unsigned int item_state,unsigned int display_type);
#endif  /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */


#ifdef SHIM_CPU_TASK_AFFINITY_MODEL
void OSThreadSetAffinity(int cpus_to_use);
USHORT OSGetNumCPUs(void);
#endif

#ifdef ENABLE_LP64_SUPPORT
#if !defined(STBS) && !defined(ENABLE_VSTB_PROFILE)
int OSgettimeofday(struct timeval *tv, struct timezone *tz);
#endif  /* STBS */
#endif /* ENABLE_LP64_SUPPORT */

int OSGetTTID(void);

/* OS Functionality related to SetTimeZone*/
/*#define OS_ENABLE_TIME_TAKEN_SYSTEMCALL*/
OS_STATUS OSSetTimeZone(const char *softLinkPath, const char *timeZone);

#ifdef UCOS_WRAP_DBG_PTHREAD_INFO
UBYTE* OSGetEXEName(UBYTE *name, int size, int pid);
void PrintThreadCPUTimeTrace (void);
void PrintProcessCPUTimeTrace (void);
#endif

#ifdef ENABLE_STACK_PROFILING
__attribute__ ( ( no_instrument_function ) ) BOOLEAN MonitorStackOverflow(void);
__attribute__ ( ( no_instrument_function ) ) void PrintStackProfiling(void);
#ifdef COLLECT_STACK_TRACE
__attribute__ ( ( no_instrument_function ) ) int OSGetTaskIDForStackFrame (void);
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif /* #ifndef UCOS_INCLUDED */
