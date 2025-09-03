/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HR16
*  Task/Module Name    :  ucos2posix Conversion Layer
*  File Name           :  ucos_dbg.h
*  Author              :  Edd Beale
*  Originated          :  15/08/2005
*
*  Description         :  Header file for ucos2posix debug macros, based on
*                         hdidebug.h
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:17:12  $
*
******************************************************************************/
/* CQ=>ULive00795961-Support for SNAPSHOT profiling in ucos wrapper v1.47, 1.48 */
/* CQ=>ULive00999097 - Unresolved symbols in ucos_wrap.lib 1.49*/
/* CQ=>ULive01296506 - Stack profiling and bootup profiling support in ucos v1.54_CI_006*/

#ifndef UCOSDBG_H_INCLUDED
#define UCOSDBG_H_INCLUDED

#include <stdio.h> /* printf */
#include <stdbool.h>

/* For some hardware platforms, a wait is needed to stop kernel level messages interrupting */
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>


#if defined (SHIM_2_0_DEBUG)
#include "shim_debug.h"

#else
typedef enum
{
    UCOS_ENTRY_LOG = 0x00,
    UCOS_EXIT_LOG  = 0x01,
    UCOS_DEBUG_HIGH_LOG = 0x02,
    UCOS_DEBUG_LOW_LOG = 0x03,
    UCOS_WARNING_LOG = 0x04,
    UCOS_ERROR_LOG =0x05,
    UCOS_FATAL_LOG = 0x06
}UCOS_LOG_LEVEL;
#endif /* defined (SHIM_2_0_DEBUG) */

#ifdef STBS
#define UCOS_ENTRY
#define UCOS_EXIT
#define UCOS_DBG_HIGH
#define UCOS_DBG_LOW
#define UCOS_WARNING
#define UCOS_ERROR
#define DBG_ASSERT
#define DBG_ASSERT_ERRNO

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
#undef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
#endif

#ifndef MALLOC
	#define MALLOC malloc
#endif /* MALLOC  */
#ifndef FREE
	#define FREE free
#endif  /* FREE  */



#else /* STBS */

#if !defined UCOS_WRAP_DEBUG_SUPPORT

#define UCOS_ENTRY(buf,...) 
#define UCOS_EXIT(buf,...)
#define UCOS_DBG_HIGH(buf,...) 
#define UCOS_DBG_LOW(buf,...) 
#define UCOS_WARNING(buf,...) 
#define UCOS_ERROR(buf,...) 
#define DBG_ASSERT(x)
#define DBG_ASSERT_ERRNO(x)

#else  /* #ifndef UCOS_WRAP_DEBUG_SUPPORT */

#if defined (SHIM_2_0_DEBUG)

#define UCOS_ENTRY(buf...)  UCOS_WRAP_DBG(0xFF,SHIM_LOG_INTERFACE_ENTRY,buf)
#define UCOS_EXIT(buf,...)    UCOS_WRAP_DBG(0xFF,SHIM_LOG_INTERFACE_EXIT,buf)
#define UCOS_DBG_HIGH(buf...)      UCOS_WRAP_DBG(0xFF,SHIM_LOG_DEBUG_HIGH,buf)
#define UCOS_DBG_LOW(buf...)      UCOS_WRAP_DBG(0xFF,SHIM_LOG_DEBUG_LOW,buf)
#define UCOS_ERROR(buf...) UCOS_WRAP_DBG(0xFF,SHIM_LOG_ERROR,buf)
#define UCOS_WARNING(buf...) UCOS_WRAP_DBG(0xFF,SHIM_LOG_WARNING,buf)

#else

#define UCOS_ENTRY(buf...)  ucos_debug(UCOS_ENTRY_LOG,__FUNCTION__,__LINE__,buf)
#define UCOS_EXIT(buf,...)    ucos_debug(UCOS_EXIT_LOG,__FUNCTION__,__LINE__,buf)
#define UCOS_DBG_HIGH(buf...)      ucos_debug(UCOS_DEBUG_HIGH_LOG,__FUNCTION__,__LINE__,buf)
#define UCOS_DBG_LOW(buf...)      ucos_debug(UCOS_DEBUG_LOW_LOG,__FUNCTION__,__LINE__,buf)
#define UCOS_WARNING(buf...)      ucos_debug(UCOS_WARNING_LOG,__FUNCTION__,__LINE__,buf)
#define UCOS_ERROR(buf...) ucos_debug(UCOS_ERROR_LOG,__FUNCTION__,__LINE__,buf)
#endif  /*#if defined (SHIM_2_0_DEBUG) */

#define WAIT() usleep(50*1000)

#define DBG_ASSERT(x)   if((x) == 0) \
                        { \
                            printf("ASSERTED on line %u of %s\n", \
                                __LINE__, __FILE__); WAIT(); \
                            for(;;) sleep(1000); \
                        }
#define DBG_ASSERT_ERRNO(x) if((x) == 0) \
                            { \
                                printf("ASSERTED on line %u of %s, errno %u\n", \
                                    __LINE__, __FILE__, errno); WAIT(); \
                                for(;;) sleep(1000); \
                            }

#endif    /* #ifndef UCOS_WRAP_DEBUG_SUPPORT */


#if defined UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

#define DISPLAY_BUFFER(buf, buf_size,display_type,file_handle) \
    do \
    {   \
        if (display_type & OS_DISPLAY_FILE) \
        { \
            write(file_handle, buf, buf_size); \
        }\
        if (display_type & OS_DISPLAY_SERIAL) \
        {\
            write(1, buf, buf_size); \
        }   \
        if (display_type & (OS_DISPLAY_SERIAL | OS_DISPLAY_FILE)) \
        { \
            buf_size = 0; \
        } \
    }while (0)

typedef enum 
{
    TASK_PEND_NONE = 0x00,
    TASK_PEND_POLL = 0x01,
    TASK_PEND_SLEEP = 0x03,
    TASK_PEND_SEMAPHORE = 0x04,
    TASK_PEND_QUEUE =0x05,
    TASK_PEND_CRITICAL_SECTION= 0x06
}TASK_PENDING_REASON;


typedef enum 
{
    TASK_NO_UCOS_ACCESS = 0x00,
    TASK_POLL_ACCESS = 0x01,
    TASK_SLEEP_ACCESS = 0x03,
    TASK_SEMAPHORE_PEND_ACCESS = 0x04,
    TASK_SEMAPHORE_POST_ACCESS = 0x05,
    TASK_QUEUE_PEND_ACCESS =0x06,
    TASK_QUEUE_POST_ACCESS =0x07,
    TASK_ENTER_CRITICAL_SECTION_ACCESS= 0x08,
    TASK_EXIT_CRITICAL_SECTION_ACCESS= 0x09
}TASK_ACCESSED_CALL;

#endif  /* #if defined UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

#ifdef DBG_IOCTL_ON
#include <fcntl.h>
#include <unistd.h>
#include <stropts.h>
#include <poll.h>
int DEBUG_open(const char *path, int oflag,...);
int DEBUG_close(int fildes);
int DEBUG_ioctl(int fildes, int request, ...);
int DEBUG_poll(struct pollfd pollfds[], nfds_t num_fd, int to);
#define OPEN DEBUG_open
#define CLOSE DEBUG_close
#define POLL DEBUG_poll
#define IOCTL DEBUG_ioctl
#else
#define OPEN open
#define CLOSE close
#define POLL poll
#define IOCTL ioctl
#endif  /* #ifdef DBG_IOCTL_ON */

#ifdef DBG_MALLOC_ON
void *DEBUG_malloc(size_t size);
void DEBUG_free(void *p);
void *DEBUG_calloc(size_t nobj, size_t size);
void *DEBUG_realloc(size_t nobj, size_t size);
#define MALLOC DEBUG_malloc
#define FREE DEBUG_free
#define CALLOC DEBUG_calloc
#define REALLOC DEBUG_realloc
#else
#define MALLOC malloc
#define FREE free
#define CALLOC calloc
#define REALLOC realloc
#endif  /* #ifdef DBG_MALLOC_ON */

#if defined(UCOS_WRAP_DBG_RESOURCE_SNAPSHOT) || defined(BOOTUP_PROFILING_ENABLED) || defined(ENABLE_STACK_PROFILING)

#undef  OSAddTask

OS_STATUS OSAddTask ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size);

char *getTaskName(unsigned char posix_priority);


#define UCOS_WRAP_PROFILER_OUTPUT_FILE "ucos_statistics.log"
typedef enum 
{
    UCOS_WRAP_TASK_PEND_NONE,
    UCOS_WRAP_TASK_PEND_SEM,
    UCOS_WRAP_TASK_PEND_QUEUE,
    UCOS_WRAP_TASK_PEND_MBOX,
    UCOS_WRAP_TASK_PEND_CRITICALSECTION,
    UCOS_WRAP_TASK_PEND_DELAY,
    UCOS_WRAP_TASK_PEND_POLL,
    UCOS_WRAP_TASK_PEND_PAYLOAD_QUEUE
}UCOS_WRAP_TASK_PEND_REASON;



typedef enum
{
    UCOS_WRAP_SEMPEND,
    UCOS_WRAP_SEMPOST,
    UCOS_WRAP_QUEUE_PEND,
    UCOS_WRAP_QUEUE_POST,
    UCOS_WRAP_MBOX_PEND,
    UCOS_WRAP_MBOX_POST,
    UCOS_WRAP_SLEEP,
    UCOS_WRAP_EASYPOSTSYNC,
    UCOS_WRAP_EASYPOST,
    UCOS_WRAP_SYNCRESPONSE,
    UCOS_WRAP_POSTPAYLOAD,
    UCOS_WRAP_PENDPAYLOAD,
    UCOS_WRAP_ENTERCRITICAL,
    UCOS_WRAP_EXITCRITICAL,
    UCOS_WRAP_POLL,
    UCOS_WRAP_NO_CALL
}UCOS_WRAP_LAST_CALL;


#define TASK_NAME_LENGTH           (50u)
typedef struct __task_table
{
    char    task_name[TASK_NAME_LENGTH];
    UBYTE   ucos_priority;
    UBYTE   posix_priority;
    ULONG *pStackStart;
    ULONG  nStackSize;
    pid_t     process_id;   
    ULONG    tid;
    OS_EVENT   *pevent;
    UCOS_WRAP_TASK_PEND_REASON  pending_reason;     //if a task pends wilfully 1. Poll 2. Critical Section 3. Sleep
    char     last_caller[50];
    ULONG last_caller_line;
    bool      isInternalCallMade;
    ULONG    last_accessed_time;
    UCOS_WRAP_LAST_CALL last_call;
}task_table_t;
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT


#define MAX_NB_PENDING_TASKS_SEM   (7u)
#define SEMAPHORE_NAME_LENGTH         (50)
typedef struct __sem_table
{
    OS_EVENT    *pEvent;
    char        sem_name[SEMAPHORE_NAME_LENGTH];
    UBYTE     pending_task_list[MAX_NB_PENDING_TASKS_SEM];
    int           pending_task_count;
    int           acquired_task;
    int           released_task;
}sem_table_t;

#define MAX_NB_PENDING_TASKS_QUEUE   (7u)
#define QUEUE_NAME_LENGTH                        (50)
typedef struct __queue_table__
{
    OS_EVENT    *pEvent;
    char       queue_name[QUEUE_NAME_LENGTH];
    UBYTE    pending_task_list[MAX_NB_PENDING_TASKS_QUEUE];
    int          pending_task_count;
    int          maximum_msgs;
    int          posted_msgs;
}queue_table_t;

#define MAX_NB_PENDING_TASKS_MBOX        (7u)
#define MBOX_NAME_LENGTH                            (50)
typedef struct __mbox_table
{
    OS_EVENT    *pEvent;
    char        mbox_name[MBOX_NAME_LENGTH];
    UBYTE     pending_task_list[MAX_NB_PENDING_TASKS_MBOX];
    int           pending_task_count;
    int           acquired_task;
    int           released_task;
}mbox_table_t;


#define MAX_NB_PENDING_TASKS_CRITICAL_SECTION    (7u)
typedef struct __critical_section_table
{
    UBYTE     pending_task_list[MAX_NB_PENDING_TASKS_CRITICAL_SECTION];
    int           pending_task_count;
    int           acquired_task;
    int           released_task;
}critical_section_table_t;
#endif // #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
#endif


#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

#undef OSSemCreate
#undef  OSTimeDly
#undef  OSSemPend
#undef  OSSemPost
#undef  OSMboxCreate
#undef  OSMboxPend
#undef  OSMboxPost
#undef  OSQCreate
#undef  OSQPend
#undef  OSQPost
#undef  OSQPostDly

#undef  OSQEasyPostSyncTimeout
#undef  OSQEasyPost
#undef  OSQEasyPostDlyLoop
#undef  OSQEasyPostSync
#undef  OSSyncResponse

#undef  OSQPostPayload
#undef  OSQPendPayload
#undef  OSEnterCritical
#undef  OSExitCritical

UBYTE ucos_wrap_time_delay_enter(const char *func,ULONG line);
void ucos_wrap_time_delay_exit(UBYTE ucos_priority);
int OS_GetClockTime(ULONG *ulSecs, ULONG *ulNSecs);
void ucos_wrap_semcreate (OS_EVENT *sem);
UBYTE ucos_wrap_sempend_enter(OS_EVENT *pevent,char *sem_name,const char *func,ULONG line);
void ucos_wrap_sempend_exit(OS_EVENT *pevent,UBYTE ucos_priority);
void ucos_wrap_sempost(OS_EVENT *pevent,const char *func, ULONG line);
void ucos_wrap_mboxcreate(OS_EVENT *mbox);
UBYTE ucos_wrap_mboxpend_enter(OS_EVENT *pevent,char *mbox_name,const char *func,ULONG line);
void ucos_wrap_mboxpend_exit(OS_EVENT *pevent,UBYTE ucos_priority);
void ucos_wrap_mboxpost(OS_EVENT *pevent,const char *func, ULONG line);
void ucos_wrap_queuecreate(OS_EVENT *queue,char *queuename, ULONG line);
UBYTE ucos_wrap_queuepend_enter(OS_EVENT *pevent,const char *func,ULONG line);
void ucos_wrap_queuepend_exit(OS_EVENT *pevent,UBYTE ucos_priority);
void ucos_wrap_queuepost(OS_EVENT *pevent,const char *func, ULONG line);
void ucos_wrap_queuepost_delay_exit (OS_EVENT *pevent,UBYTE ucos_priority);
UBYTE ucos_wrap_queuepost_delay_enter(OS_EVENT *pevent,const char *func, ULONG line);
UBYTE ucos_wrap_easypostsync_enter(OS_EVENT *pevent,const char *func,ULONG line);
UBYTE ucos_wrap_easypostsync_update(OS_EVENT *pevent,const char *func,ULONG line);
 void ucos_wrap_easypostsync_exit(OS_EVENT *pevent,const char *func,ULONG line);
UBYTE ucos_wrap_easypost_enter(OS_EVENT *pevent,const char *func, ULONG line);
void ucos_wrap_easypost_exit(OS_EVENT *pevent,UBYTE ucos_priority);
UBYTE ucos_wrap_syncresponse_enter(OS_EVENT *pevent,const char *func, ULONG line);
void ucos_wrap_syncresponse_exit(UBYTE ucos_priority);
void ucos_wrap_add_task_preliminary(char *tname,UBYTE ucos_priority,ULONG *stack_start,USHORT stack_size);
void ucos_wrap_add_posix_priority(UBYTE ucos_priority,int32_t posix_priority);
void ucos_wrap_add_pid_tid (UBYTE ucos_priority,pid_t process_id, ULONG  tid);


void ucos_wrap_postpayload(OS_EVENT *pevent,const char *func, ULONG line);
UBYTE ucos_wrap_queuepend_payload_enter(OS_EVENT *pevent,const char *func,ULONG line);
void ucos_wrap_queuepend_payload_exit(OS_EVENT *pevent,UBYTE ucos_priority);
UBYTE ucos_wrap_entercritical_entry(const char *func,ULONG line);
void ucos_wrap_entercritical_exit (UBYTE ucos_priority);
void ucos_wrap_exitcritical(const char *func,ULONG line);
#ifdef SHIM_2_0_DEBUG
void ucos_register_proc_handlers(void);
#endif

OS_EVENT *OSSemCreate(USHORT cnt);
void OSTimeDly(USHORT ticks);
void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
OS_STATUS OSSemPost(OS_EVENT *pevent);
OS_EVENT *OSMboxCreate(void *msg);
void *OSMboxPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
USHORT OSMboxPost(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev);
OS_EVENT    *OSQCreate(void **start, UBYTE size);
void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
USHORT OSQPost(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev );
USHORT OSQPostDly(OS_EVENT *pevent, void *msg, UBYTE source_id,
        UBYTE dest_id, ULONG msg_ev, USHORT delay );

OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout);
 OS_STATUS OSQEasyPost(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev);
OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size,
                             OS_EVENT *pevent,
                             UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                             USHORT delay, USHORT attempts);

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count);

OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size);
OS_STATUS OSQPendPayload(OS_EVENT *pevent, ULONG *event,
                         OS_PAYLOAD *payload, USHORT *payload_size,
                         USHORT timeout);
void OSEnterCritical(void);
void OSExitCritical(void);


OS_STATUS OSQEasyPostSync(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz);
void ShowProcesses (char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle);


#if defined (SHIM_2_0_DEBUG)
#else
void ucos_debug(UCOS_LOG_LEVEL level, char *function, int line, char *msg,...);
#endif /* #if defined (SHIM_2_0_DEBUG) */

#endif  /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

#endif /* #ifdef STBS */

#endif /* UCOSDBG_H_INCLUDED */
