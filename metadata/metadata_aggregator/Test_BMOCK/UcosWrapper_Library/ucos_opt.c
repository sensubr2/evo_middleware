/*****************************************************************************
*  Copyright (c) 1992, Jean J. Labrosse, Plantation, FL, All Rights Reserved
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited
*  and may not be used except in accordance with the terms of the licence that you
*  have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited shall be an
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name         :   HR16
*  Task/Module Name     :   ucos2posix
*  File Name            :   ucos_opt.c
*  Author               :   Chris Bassett / Edd Beale
*                       :   (original by Jean J. Labrosse, Neil Ottaway)
*  Creation Date        :   6 July 2004
*
*  Description          :   uC/OS to POSIX wrapper code
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   ravis  $$Date:   Sep 01 2006 17:13:56  $
*
******************************************************************************/
/*
CQ=>ULive00641537 Changes to support -finstrument-functions - 1.41 
CQ=>ULive00756277 - [Footprint ] [Soak Test]  AV loss observed on Static Mosaic Service - v1.43
CQ=>ULive00757306 - Sky XH1-Pace 7111-Live Signal- STB crash with blue screen while running IEX stress Navigate UI Screen test. – v1.43
CQ=>ULive00756154 - STB crash while running Soak Stress test STB Live on SD scrambled service. – v1.43
CQ=>ULive00780927 - Optimization for OSGetTaskID() to use gettid instead of pthread_getspecific()- v1.44 and v1.45
CQ=>ULive00795611 - changes in ucos for priority mapping to address ST top 16 priorities v1.46
CQ=>ULive00795961-Support for SNAPSHOT profiling in ucos wrapper v1.47 , 1.48
CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices v1.50
CQ=>ULive01129035 - New header file and prototype changes to support the requirements of Companion devices - v1.51
CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices -v1.52
*/

/*****************************************************************************
 *  INCLUDES                                                                 *
 *****************************************************************************/
#include "sched.h"
#include "pthread.h"
#include <string.h>
#include <errno.h>
#include <time.h>
#include "semaphore.h"
#include <signal.h>

#include <stdlib.h>
#include <stdio.h>
#include <limits.h>
//#include <sched.h>
#ifndef UCOS_OPT_USE_PTHREAD_SPECIFIC
#include <sys/syscall.h>
#endif
//#include "type.h"
#include "ucos.h"
#ifdef UCOS_INTERFACE_EXTENSION
#include "ucos_ii.h"
#endif /* UCOS_INTERFACE_EXTENSION */
#include "ucospriv.h"

//#include "ucos_platform_cfg.h"
#ifdef ENABLE_STACKTRACE
#include "stacktrace.h"
#include "signal.h"
#endif
#include <sys/types.h>
//#include <poll.h>
#include "ucos_dbg.h"
//#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#ifdef SHIM_2_0_DEBUG
#include "shim_proc_hndlr.h"
#endif

const int OSPrioTbl[OS_MAX_TASKS] = {
    31, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, /* Task 000 - 015 */
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, /* Task 016 - 031 */
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, /* Task 032 - 047 */
    29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, /* Task 048 - 063 */
    29, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, /* Task 064 - 079 */
    28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, /* Task 080 - 095 */
    28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 27, 27, 27, 27, 27, 27, /* Task 096 - 111 */
    27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, /* Task 112 - 127 */
    27, 26, 26, 26, 25, 25, 25, 24, 23, 22, 22, 21, 21, 21, 21, 21, /* Task 128 - 143 */
    21, 21, 20, 20, 20, 20, 20, 20, 19, 19, 19, 19, 19, 19, 18, 18, /* Task 144 - 159 */
    18, 18, 18, 18, 17, 17, 16, 16, 16, 16, 16, 16, 16, 16, 15, 15, /* Task 160 - 175 */
    15, 15, 15, 15, 15, 15, 15, 14, 14, 13, 13, 13, 13, 13, 13, 13, /* Task 176 - 191 */
    13, 13, 13, 13, 13, 13, 12, 12, 12, 12, 11, 10, 10, 10, 10,  9, /* Task 192 - 207 */
     9,  9,  9,  8,  7,  7,  7,  7,  7,  6,  6,  6,  6,  6,  6, 6, /* Task 208 - 223 */
    6,  5,  5,  4,  4,  3,  3,  3, 3, 3, 3, 3, 3, 3, 3, 3, /* Task 224 - 239 */
    3, 3,  3,  3,  3,  3,  3,  2,  2,  2,  2,  2,  2,  2,  1,  0  /* Task 240 - 255 */
};
#define OK 0

/*****************************************************************************
 *  TYPEDEFS AND MACROS                                                      *
 *****************************************************************************/
#ifdef STBS
#define MAX_TABLE_PRIO      (32)
#else 
#define MAX_TABLE_PRIO      (99)
#endif
#define MIN_TABLE_PRIO      (1)

#define HIGHEST_LOW_PRIO    (16)

#define UCOS_WRAP_MIN(x,y) (((x)>(y))?(y):(x))


/*****************************/
/* ucos defines and typedefs */
/*****************************/

#define OS_MAX_SEM_VALUE        (65535)

#define OS_ENTER_CRITICAL()     (pthread_mutex_lock(&gMutex))
#define OS_EXIT_CRITICAL()        (pthread_mutex_unlock(&gMutex))

#define OS_Q_PROTECT_MUTEX_LOCK(x)        (pthread_mutex_lock(x))
#define OS_Q_PROTECT_MUTEX_UNLOCK(x)      (pthread_mutex_unlock(x))

/* Message Buffer Structure */
typedef ULONG SMALL_MSG_PAYLOAD [OS_SIZE_SMALL_MSG/4] ;
typedef ULONG LARGE_MSG_PAYLOAD [OS_SIZE_LARGE_MSG/4] ;

/* Number of system ticks per second assuming clock tick time is 10 MS. */
#define CLOCK_TICKS_PER_SEC     (100UL)

#ifndef UCOS_OPT_USE_PTHREAD_SPECIFIC
#define GETTID() syscall (__NR_gettid)
#endif /* UCOS_OPT_USE_PTHREAD_SPECIFIC */


/***********************************/
/* ucos2posix defines and typedefs */
/***********************************/

/* clock tick conversion values */
#define CLOCK_TICK_IN_MS        (1000UL / CLOCK_TICKS_PER_SEC)
#define CLOCK_TICK_IN_US        (1000000UL / CLOCK_TICKS_PER_SEC)
#define CLOCK_TICK_IN_NS        (1000000000UL / CLOCK_TICKS_PER_SEC)

/* We should always use CLOCK_REALTIME */
#define POSIX_CLOCK             (CLOCK_REALTIME)

/* The maximum nano-second value that can used in a timespec structure */
#define POSIX_NSEC_MAX          (1000000000)

/* Used to pass the UCOS task start function into a POSIX thread */
typedef struct
{
    void (*fn)(void *);

    UBYTE ucos_priority;
#ifdef UCOS_INTERFACE_EXTENSION
    void *arg;/* This variable is to pass user data to the created task*/
#endif/*UCOS_INTERFACE_EXTENSION*/
}TASKDATA;


/*****************************************************************************
 *  GLOBAL VARIABLES                                                         *
 *****************************************************************************/

/*****************************************************************************
 *  FILE GLOBAL VARIABLES                                                     *
 *****************************************************************************/
static pthread_mutex_t Global_Mutex= PTHREAD_MUTEX_INITIALIZER;
#ifdef UCOS_INTERFACE_EXTENSION
static USHORT gcurr_extn_task_count = 0;
#endif /*UCOS_INTERFACE_EXTENSION*/

/*************************/
/* ucos global variables */
/*************************/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
static task_table_t     tTaskTable[OS_MAX_TASKS];
static sem_table_t      tSemTable[OS_MAX_SEMAPHORES];
static mbox_table_t    tMboxTable[OS_MAX_SYNC_MAILBOXES];
static queue_table_t    tQTable[OS_MAX_QS];
static critical_section_table_t    tCriticalSection;
static unsigned int uiSmallMSGUsageCount=0;
static unsigned int uiLargeMSGUsageCount=0;
static char ucos_call_strings[][30] = {"SEMPEND", "SEMPOST","QUEUE_PEND","QUEUE_POST","MBOX_PEND","MBOX_POST","SLEEP","EASYPOSTSYNC",
                                                            "EASYPOST","SYNCRESPONSE","POSTPAYLOAD","PENDPAYLOAD","ENTERCRITICAL","EXITCRITICAL","POLL","NO CALL"};
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

/* Message Space Allocation */
static OS_EVENT          OSEventTbl[OS_MAX_EVENTS];                     /* Table of EVENT control blocks */
static OS_Q              OSQTbl[OS_MAX_QS];                             /* Table of QUEUE control blocks */
static OS_Mbox           OSMbox[OS_MAX_STATIC_MAILBOXES];               /* Table of MBOX control blocks */
static SMALL_MSG_PAYLOAD small_payload_table[OS_MAX_SMALL_MSG];         /* Small Message payload Space */
static LARGE_MSG_PAYLOAD large_payload_table[OS_MAX_LARGE_MSG];         /* Large Message Payload Space */
static SMALL_MSG_PAYLOAD small_driver_payload_table[OS_MAX_SMALL_MSG];  /* Small Driver Message payload Space */
static LARGE_MSG_PAYLOAD large_driver_payload_table[OS_MAX_LARGE_MSG];  /* Large Driver Message Payload Space */
static OSMsg             SmallMsgTable[OS_MAX_SMALL_MSG];               /* Small Message Table */
static OSMsg             LargeMsgTable[OS_MAX_LARGE_MSG];               /* Large Message Table */
static OSMsg             SmallDriverMsgTable[OS_MAX_SMALL_MSG];         /* Small Driver Message Table */
static OSMsg             LargeDriverMsgTable[OS_MAX_LARGE_MSG];         /* Large Driver Message Table */


static struct sync_mb
{
    OS_EVENT    *mb;
    BOOLEAN     used;
    USHORT      mb_count;
} sync_mb[OS_MAX_SYNC_MAILBOXES];  /* this will be set to zero at start by compiler */

static USHORT    ucos_mb_count = 0;

static OS_EVENT *OSEventFreeList;                       /* Pointer to list of free EVENT control blocks */
static OS_Q     *OSQFreeList;                           /* Pointer to list of free QUEUE control blocks */
static OS_Mbox  *OSMboxFreeList;                        /* Pointer to list of free MBOX control blocks */
static OSMsg    *FreeSmallMsg;                          /* Pointer to free small message buffers */
static OSMsg    *FreeLargeMsg;                          /* Pointer to free large message buffers */
static OSMsg    *FreeSmallDriverMsg;                    /* Pointer to free small driver message buffers */
static OSMsg    *FreeLargeDriverMsg;                    /* Pointer to free large driver message buffers */


/********************************/
/* ucos2posix wrapper variables */
/********************************/
static int       gNextFreeSem = 0;

static sem_t     gSem[OS_MAX_SEMAPHORES];
//static sem_t     gOSLockSem;
static pthread_mutex_t gMutex;

static int       OSInitialised = 0;

#ifdef UCOS_INTERFACE_EXTENSION
pthread_t gTaskIdLUT[OS_MAX_TASKS_EXTN];
/*This variable is used to store the ucos priority value of the duplicated tasks */
int       gExtnOSPrioTbl[OS_MAX_TASKS_EXTN - OS_MAX_TASKS];

#else
pthread_t gTaskIdLUT[OS_MAX_TASKS];
#endif/*UCOS_INTERFACE_EXTENSION*/

static time_t    gBootTime;

#ifdef UCOS_OPT_USE_PTHREAD_SPECIFIC 
/*key for  thread specific data, each thread has its own copy */
pthread_key_t ucosPriorityKey=0;
#endif 

#ifdef ENABLE_STACKTRACE
int signalReceived = 256;
#endif

/* The minimum and maximum POSIX priority values */
static int fPrioMin;
static int fPrioMax;

static int fSchedPolicy;

/*
 *******************************************************************************
 *                     Debug Variables
 *******************************************************************************
 */

static ULONG QCUcosTaskPrioCheck[OS_MAX_TASKS];

static ULONG QCSemCount = 0;
static ULONG QCQueueCount = 0;
static ULONG QCMboxCount = 0;


/*****************************************************************************
 *  LOCAL FUNCTION PROTOTYPES                                                *
 *****************************************************************************/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

static void display_crc_data(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist);
static void display_msgbuffer_status(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist);
ULONG ucos_get_current_time_in_seconds (void);

static void display_queue_list(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle, char *arglist);
static void display_pending_mbox(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist);
static void display_pending_semaphore(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist);
static void display_task_state(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist);
static char *ucos_get_event_name(OS_EVENT *pEvent );

/* Proc entry debug support is possible only if SHIM 2 is integrated */
#ifdef SHIM_2_0_DEBUG
static void task_list_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) ;
static void  sem_pend_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) ;
static void  queue_list_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) ;
static void  mbox_list_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) ;
static void critical_region_count_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) ;
static void displayMessageBufferStatus_proc_handler(char *buf,unsigned int buffer_size, char *arglist);

static PROC_REGISTRY  ucos_proc_entry[] = { 
                    {"tasklist", task_list_proc_read_handler,(7*1024)},
                    {"msgbuffers", displayMessageBufferStatus_proc_handler,(25*1024)},
                    {"critical_region_stat", critical_region_count_proc_read_handler,DEFAULT_PROC_BUFFER},
                    {"queuestat", queue_list_proc_read_handler,(15*1024)},
                    {"semstat", sem_pend_proc_read_handler,(25*1024)},
                    {"mbox_stat", mbox_list_proc_read_handler,(25*1024)}
};
#endif  /* #ifdef SHIM_2_0_DEBUG */

#endif /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */





/*****************************************************************************
 *  EXTERNAL FUNCTION PROTOTYPES                                             *
 *****************************************************************************/


/*****************************************************************************
 *  LOCAL FUNCTIONS                                                          *
 *****************************************************************************/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

static char *ucos_get_event_name(OS_EVENT *pEvent )
{
    char *event_name = NULL;

    if (pEvent == NULL)
    {
        event_name = "None";
        return event_name;
    }
    
    switch (pEvent->OSEventType)
    {
        case  UCOS_WRAP_SEMAPHORE:
            event_name = tSemTable[pEvent->OSEventIndex].sem_name;
            break;
        case  UCOS_WRAP_QUEUE:
            event_name = tQTable[pEvent->OSEventIndex].queue_name;
            break;
        case  UCOS_WRAP_MBOX:
            event_name = tMboxTable[pEvent->OSEventIndex].mbox_name;
            break;
        default:
            event_name = "None-inval";
            break;
    }
    return event_name;
}
#endif /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

#ifndef STBS
void sig_handler(int sig_no)
{
    UCOS_DBG_HIGH("SIGPIPE Signal trapped \r\n");
    return;
}
#endif  /* #ifndef STBS */

static void GetAbstimeFromTimeout(USHORT ticks, struct timespec *abstime)
{
//    clock_gettime(POSIX_CLOCK, abstime);

    abstime->tv_sec  += ticks / CLOCK_TICKS_PER_SEC;
    abstime->tv_nsec += (ticks % CLOCK_TICKS_PER_SEC) * CLOCK_TICK_IN_NS;
    if(abstime->tv_nsec >= POSIX_NSEC_MAX) /* abstime->tv_nsec can be exactly equal to POSIX_NSEC_MAX (i.e 1sec) */
    {
        abstime->tv_sec += 1;
        abstime->tv_nsec -= POSIX_NSEC_MAX;
    }
}

static int safe_sem_wait(sem_t *pSem)
{
    int result;
    int val;
    do
    {
        result = sem_getvalue((sem_t*)pSem, &val);
        result = sem_wait((sem_t*)pSem);
    } while((result != 0) && (errno == EINTR));
    result = sem_getvalue((sem_t*)pSem, &val);

    return result;
}

static int safe_sem_timedwait(sem_t *pSem, const struct timespec *pTs)
{
    int result;
    do
    {
        result = sem_timedwait(pSem, pTs);
        /* FIXME: This is a temporary fix for a bug in the uclibc version of sem_timedwait */
        if(result == ETIMEDOUT)
        {
            errno = ETIMEDOUT;
            result = -1;
        }
    } while((result != 0) && (errno == EINTR));

    return result;
}

#ifdef ENABLE_STACKTRACE
__attribute__ ( ( no_instrument_function ) ) void stackTraceHandler();
__attribute__ ( ( no_instrument_function ) ) void tracesignalhandler(int sig) ;

/******************************************************************************
 * Function:      tracesignalhandler()
 * Inputs:         signal number
 * Ouputs:        None
 * Returns:       None
 * Description:  If the system has crashed, it receives the signal number and call the trace_print_stacks() api to print the call stack.
                      to receive the signal number that should be registered in stackTraceHandler()
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) ) void tracesignalhandler(int sig) {

    printf("\n\n---------Signal Handler Info---------------\n");
    printf("Registered Signal(Number)      For Reference\n");
    printf("-------------------------------------------\n");
    printf("SIGHUP(1)    Hangup detected on controlling terminal or death of controlling process    \n");
    printf("SIGINT(2)    Interrupt from keyboard.\n");
    printf("SIGQUIT(3)   Quit from keyboard \n");
    printf("SIGILL(4)       Illegal Instruction \n");
    printf("SIGTRAP(5)   Trace/breakpoint trap  \n");
    printf("SIGABRT(6)    Abort signal from abort(3) \n");
    printf("SIGFPE(8)    Floating point exception \n");
    printf("SIGKILL(9)   Kill signal\n");
    printf("SIGBUS(10)    Bus error (bad memory access) \n");
    printf("SIGSEGV(11)  Invalid memory reference \n");
    printf("SIGSYS(12)    Bad argument to routine \n");    
    printf("----------------------------------\n\n\n");

    signalReceived = sig;
    switch(sig)
    {
        case SIGHUP:
            printf("\n\n tracesignalhandler Signal SIGHUP received [%d] \n",sig);
            break;
        case SIGINT:
            printf("\n\n tracesignalhandler Signal SIGINT received .[%d] \n",sig);
            break;
        case SIGQUIT:
            printf("\n\n tracesignalhandler Signal SIGQUIT received [%d] \n",sig);
            break;
        case SIGILL:
            printf("\n\n tracesignalhandler Signal SIGILL received [%d] \n",sig);
            break;            
        case SIGTRAP:
            printf("\n\n tracesignalhandler Signal SIGTRAP received [%d] \n",sig);
            break;
        case SIGABRT:
            printf("\n\n tracesignalhandler Signal SIGABRT received [%d] \n",sig);
            break;
        case SIGFPE:
            printf("\n\n tracesignalhandler Signal SIGFPE received [%d] \n",sig);
            break;
        case SIGKILL:
            printf("\n\n tracesignalhandler Signal SIGKILL received [%d] \n",sig);
            break;            
        case SIGSEGV:
            printf("\n\n tracesignalhandler Signal SIGSEGV received [%d] \n",sig);
            break;
        case SIGBUS:
            printf("\n\n tracesignalhandler Signal SIGBUS received [%d] \n",sig);
            break;
        case SIGSYS:
            printf("\n\n tracesignalhandler Signal SIGSYS received [%d] \n",sig);
            break;    
        default:
            printf("\n\n tracesignalhandler Signal %d received ... \n",sig);
            break;
    }

        printf("\n\n tracesignalhandler Printing stack trace ... \n");
  trace_print_stacks();
        signal(sig, SIG_DFL);    
}

/******************************************************************************
 * Function:      stackTraceHandler()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  It registers signal numbers that will notify to tracesignalhandler() when the system has received the signal.
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) ) void stackTraceHandler() 
{
    (void) signal(SIGHUP, tracesignalhandler); 
    (void) signal(SIGINT, tracesignalhandler); 
    (void) signal(SIGQUIT, tracesignalhandler); 
        (void) signal(SIGILL, tracesignalhandler); 
    (void) signal(SIGTRAP, tracesignalhandler);
    (void) signal(SIGABRT, tracesignalhandler);
    (void) signal(SIGFPE, tracesignalhandler);
    (void) signal(SIGKILL, tracesignalhandler);    
    (void) signal(SIGBUS, tracesignalhandler);
    (void) signal(SIGSEGV, tracesignalhandler);
    (void) signal(SIGSYS, tracesignalhandler);    
      return; 
}
#endif
/*******************************************************************************
 *  Description   : This function provides the pthread start function to be
 *                  called as a result of pthread_create. It then calls the ucos
 *                  start function passed in ptd.
 *
 *  Function Name : StartTask
 *
 *  Parameters    : ptd                 - The payload containing the ucos start
 *                                        function as a UCOS_TASK_FUNC *
 *  Changes       :
 *  Returns       : void *
 *********************************************************************************/
 
#ifndef UCOS_OPT_USE_PTHREAD_SPECIFIC
 
#ifdef RELEASE_BUILD_TO_CUSTOMER
#define MAX_TIDS 512
#else
#define MAX_TIDS 1024
#endif /* UCOS_OPT_USE_PTHREAD_SPECIFIC */

static int main_tid = 0;
static int tid_list[MAX_TIDS];
#endif /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */


static void *StartTask(void *ptd)
{
    TASKDATA td;
#ifndef UCOS_OPT_USE_PTHREAD_SPECIFIC
    int tid = GETTID();
    /*Enable below condition check only if needed, (for debugging purpose) */
#else
    int res=0;
#endif /* UCOS_OPT_USE_PTHREAD_SPECIFIC */

    memcpy(&td, ptd, sizeof(td));
    UCOS_ENTRY(" pthread = %ld, ucos_func = %p ucos_priority = %d", pthread_self(), (*td.fn),td.ucos_priority);

#ifndef UCOS_OPT_USE_PTHREAD_SPECIFIC 
#ifdef UCOS_DEBUG_TID    
    if(tid < 0)
    {
        UCOS_ERROR("GETTID() returned error - tid : 0x%x errno = %d  ",tid, errno);
        DBG_ASSERT_ERRNO(0); 
    }
#endif /* UCOS_DEBUG_TID */
    if((tid - main_tid) > MAX_TIDS)
    {
        UCOS_ERROR("tid - main_tid is greater than MAX_TIDS, main_tid : 0x%x  tid : 0x%x ",main_tid,tid);
        /*assert here*/
        DBG_ASSERT_ERRNO(0);
    }
    tid_list[tid - main_tid] = td.ucos_priority;
#else
    /*save address of varibale that holds ucos_priority in thread specific data */
    res= pthread_setspecific(ucosPriorityKey, &td.ucos_priority);
    if(res != 0)
    {
        UCOS_ERROR("pthread_setspecfic failed errno = %d  ",errno);
        DBG_ASSERT_ERRNO(res==0);
    }
#endif /* UCOS_OPT_USE_PTHREAD_SPECIFIC */
    /*just for debugging purpose*/ 
#ifdef UCOS_DEBUG_TID    
    if(OSGetTaskID() != td.ucos_priority)
    {
        UCOS_ERROR("OSGetTaskID() not matching with td.ucos_priority, OSGetTaskID() = %d  td.ucos_priority= %d ",OSGetTaskID(),td.ucos_priority);
    
        /*assert here*/
             DBG_ASSERT_ERRNO(0);
    }
#endif /* UCOS_DEBUG_TID */
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    ucos_wrap_add_pid_tid( td.ucos_priority,getpid(),tid);
#endif

    /* Free the payload malloc'd inside OSAddTask */
    FREE(ptd);


    /* Call the ucos task function */
    /* This call should not return unless the ucos task exits */
#ifdef UCOS_INTERFACE_EXTENSION
    (*td.fn)(td.arg);
#else
    (*td.fn)(NULL);
#endif /*UCOS_INTERFACE_EXTENSION*/
    UCOS_EXIT(" ");
    /* TODO: Determine what this should return */
    return NULL;
}

/*
*********************************************************************************************************
*                                         uCOS INITIALIZATION
*********************************************************************************************************
*/

void OSSysInit(void)
{
    /* STUB */
    UCOS_ENTRY(" ");

    UCOS_EXIT(" ");
}

void OSInit(void)
{
    USHORT i;
    struct  timespec ts;
    int     res;
#ifndef STBS
    struct sigaction sig_action;
#endif

    UCOS_ENTRY(" ");
	memset(&ts,0,sizeof(ts));
#ifndef UCOS_OPT_USE_PTHREAD_SPECIFIC   
    if(!main_tid)
    {
        main_tid = GETTID();
        if(main_tid < 0)
        {
            UCOS_ERROR("GETTID() returned error - main_tid : 0x%x errno = %d  ",main_tid, errno);
            DBG_ASSERT_ERRNO(0); /* Asserting, since system call doesnt support to get the thread id */
        }
    }
#endif /* UCOS_OPT_USE_PTHREAD_SPECIFIC */

    if (OSInitialised == 0)
    {

#if (defined UCOS_WRAP_DBG_RESOURCE_SNAPSHOT) && (defined SHIM_2_0_DEBUG)
        ucos_register_proc_handlers();
#endif

#ifndef STBS
        /* Add signal handler for SIGPIPE signal */
        memset(&sig_action, 0, sizeof(sig_action));
        sig_action.sa_handler = &sig_handler;
        sigaction(SIGPIPE, &sig_action,NULL);
#endif
        /* Initialise Mutex for OS_ENTER_CRITICAL macro */
        if (pthread_mutex_init(&gMutex,NULL) !=0)
        {
            UCOS_ERROR("OSInit() - pthread_mutex_init failed with errno = %d", errno);
        }
        /* Init. list of free EVENT control blocks  */
        for (i = 0; i < (OS_MAX_EVENTS - 1); i++)
        {
            OSEventTbl[i].OSEventPtr = &OSEventTbl[i + 1];
        }
        OSEventTbl[OS_MAX_EVENTS - 1].OSEventPtr = (OS_EVENT *)0;
        OSEventFreeList                          = &OSEventTbl[0];

        /* Init. list of free QUEUE control blocks  */
        for (i = 0; i < (OS_MAX_QS - 1); i++)
        {
            OSQTbl[i].OSQPtr = &OSQTbl[i + 1];
        }
        OSQTbl[OS_MAX_QS - 1].OSQPtr = (OS_Q *)0;
        OSQFreeList                  = &OSQTbl[0];

        /* Init. list of free MAILBOX control blocks  */
        for (i = 0; i < (OS_MAX_STATIC_MAILBOXES - 1); i++)
        {
            OSMbox[i].OSMboxPtr = &OSMbox[i + 1];
        }
        OSMbox[OS_MAX_STATIC_MAILBOXES - 1].OSMboxPtr = (OS_Mbox *)0;
        OSMboxFreeList = &OSMbox[0];

        /* Initialise the small message buffers free list */
        for (i = 0; i < (OS_MAX_SMALL_MSG - 1) ; i++)
        {
            SmallMsgTable[i].next_msg   = &SmallMsgTable[i + 1];
            SmallMsgTable[i].msg_pl     = (UBYTE *)&small_payload_table[i];
            SmallMsgTable[i].msg_pl2    = (UBYTE *)&small_payload_table[i];
            SmallMsgTable[i].buff_size  = SMALL;

            SmallDriverMsgTable[i].next_msg   = &SmallDriverMsgTable[i + 1];
            SmallDriverMsgTable[i].msg_pl     = (UBYTE *)&small_driver_payload_table[i];
            SmallDriverMsgTable[i].msg_pl2    = (UBYTE *)&small_driver_payload_table[i];
            SmallDriverMsgTable[i].buff_size  = DRIVER_SMALL;
        }
        SmallMsgTable[(OS_MAX_SMALL_MSG - 1 )].next_msg = NULL;
        SmallMsgTable[(OS_MAX_SMALL_MSG - 1 )].msg_pl   = (UBYTE *)&small_payload_table[OS_MAX_SMALL_MSG - 1];
        SmallMsgTable[(OS_MAX_SMALL_MSG - 1 )].msg_pl2  = (UBYTE *)&small_payload_table[OS_MAX_SMALL_MSG - 1];
        SmallMsgTable[(OS_MAX_SMALL_MSG - 1 )].buff_size = SMALL;
        FreeSmallMsg = &SmallMsgTable[0];

        SmallDriverMsgTable[(OS_MAX_SMALL_MSG - 1 )].next_msg = NULL;
        SmallDriverMsgTable[(OS_MAX_SMALL_MSG - 1 )].msg_pl   = (UBYTE *)&small_driver_payload_table[OS_MAX_SMALL_MSG - 1];
        SmallDriverMsgTable[(OS_MAX_SMALL_MSG - 1 )].msg_pl2  = (UBYTE *)&small_driver_payload_table[OS_MAX_SMALL_MSG - 1];
        SmallDriverMsgTable[(OS_MAX_SMALL_MSG - 1 )].buff_size = DRIVER_SMALL;
        FreeSmallDriverMsg = &SmallDriverMsgTable[0];

        /* Initialise the large message buffers free list */
        for (i = 0; i < (OS_MAX_LARGE_MSG - 1) ; i++)
        {
            LargeMsgTable[i].next_msg   = &LargeMsgTable[i + 1];
            LargeMsgTable[i].msg_pl     = (UBYTE *)&large_payload_table[i];
            LargeMsgTable[i].msg_pl2    = (UBYTE *)&large_payload_table[i];
            LargeMsgTable[i].buff_size  = BIG;

            LargeDriverMsgTable[i].next_msg   = &LargeDriverMsgTable[i + 1];
            LargeDriverMsgTable[i].msg_pl     = (UBYTE *)&large_driver_payload_table[i];
            LargeDriverMsgTable[i].msg_pl2    = (UBYTE *)&large_driver_payload_table[i];
            LargeDriverMsgTable[i].buff_size  = DRIVER_BIG;
        }
        LargeMsgTable[(OS_MAX_LARGE_MSG - 1 )].next_msg = NULL ;
        LargeMsgTable[(OS_MAX_LARGE_MSG - 1 )].msg_pl   = (UBYTE *)&large_payload_table[OS_MAX_LARGE_MSG - 1];
        LargeMsgTable[(OS_MAX_LARGE_MSG - 1 )].msg_pl2  = (UBYTE *)&large_payload_table[OS_MAX_LARGE_MSG - 1];
        LargeMsgTable[(OS_MAX_LARGE_MSG - 1 )].buff_size = BIG;
        FreeLargeMsg = &LargeMsgTable[0];

        LargeDriverMsgTable[(OS_MAX_LARGE_MSG - 1 )].next_msg = NULL ;
        LargeDriverMsgTable[(OS_MAX_LARGE_MSG - 1 )].msg_pl   = (UBYTE *)&large_driver_payload_table[OS_MAX_LARGE_MSG - 1];
        LargeDriverMsgTable[(OS_MAX_LARGE_MSG - 1 )].msg_pl2  = (UBYTE *)&large_driver_payload_table[OS_MAX_LARGE_MSG - 1];
        LargeDriverMsgTable[(OS_MAX_LARGE_MSG - 1 )].buff_size = DRIVER_BIG;
        FreeLargeDriverMsg = &LargeDriverMsgTable[0];

        /* Create Sync mail box resources */
        for(i = 0; i < OS_MAX_SYNC_MAILBOXES; i++)
        {
            sync_mb[i].mb = OSMboxCreate(NULL);
        }


#ifdef UCOS_OPT_USE_PTHREAD_SPECIFIC        
        /*create key for ucos_priority which is in thread specific data*/
        res = pthread_key_create(&ucosPriorityKey, NULL);
        if(res != 0)
        {
            UCOS_DBG_HIGH("pthread_key_create failed %d ",errno);
            DBG_ASSERT_ERRNO(res==0);
        }
#endif /*UCOS_OPT_USE_PTHREAD_SPECIFIC*/      

        /* Initialise task priorities */
        for (i = 0; i < OS_MAX_TASKS; i++)
        {
            gTaskIdLUT[i].x = -1;
        }

#ifdef UCOS_INTERFACE_EXTENSION
        /* Initialise task id sub-list */
        for (i = OS_MAX_TASKS; i < OS_MAX_TASKS_EXTN; i++)
        {
            gTaskIdLUT[i].x = -1;
        }

        for (i = 0; i < (OS_MAX_TASKS_EXTN - OS_MAX_TASKS); ++i)
        {
            gExtnOSPrioTbl[i] = -1;
        }
                
#endif /*UCOS_INTERFACE_EXTENSION*/

        /* The POSIX subset now defines that SCHED_RR should be used for all Fusion
           threads.
           sched_getscheduler() and sched_setscheduler are not in the POSIX subset
         */
        fSchedPolicy = SCHED_RR;

        fPrioMin = sched_get_priority_min(fSchedPolicy);
        fPrioMax = sched_get_priority_max(fSchedPolicy);
        UCOS_DBG_HIGH("For policy %d, the min prio is %d, max is %d", fSchedPolicy, fPrioMin, fPrioMax);
        {
            struct sched_param schedParam;
            int result;

#ifndef STBS
            UCOS_DBG_HIGH("The default scheduler is %d", sched_getscheduler(0));
            result = sched_getparam(0, &schedParam);
            DBG_ASSERT_ERRNO(result == 0);
#endif
            schedParam.sched_priority = fPrioMin;
            result = sched_setscheduler(0, fSchedPolicy, &schedParam);
            DBG_ASSERT_ERRNO(result == 0);
#ifndef STBS
            UCOS_DBG_HIGH("The new scheduler is %d", sched_getscheduler(0));
#endif
        }

//        res = clock_gettime(POSIX_CLOCK, &ts);
        if (res != -1)
        {
            gBootTime = ts.tv_sec;
        }

        OSInitialised = 1;
#ifdef ENABLE_STACKTRACE
        stackTraceHandler();
#endif
    }
    else
    {
        UCOS_DBG_HIGH("OSInit() called again - no action");
    }
    
    UCOS_EXIT(" ");

    return;
}


/*
*********************************************************************************************************
*                                          START MULTITASKING
*********************************************************************************************************
*/

void OSStart(void)
{
    switch (OSInitialised)
    {
    case 0:
        UCOS_ERROR("OSStart() has been called before OSInit()!");
        break;

    case 1:
        UCOS_DBG_HIGH("OSStart() called");
        OSInitialised = 2;
        break;

    case 2:
        UCOS_DBG_HIGH("OSStart() has been called again. No action taken");
        break;

    default:
        UCOS_ERROR("OSStart() has been called and the initialisation state is invalid");
    }

    /* OSStart should never return */
    /* In real ucos this would be a call to OSStartHighRdy, which itself never returns */
    for(;;)
    {
        sleep(5000);
    }
}


/*
*********************************************************************************************************
*                             DELAY TASK 'n' TICKS   (n from 1 to 65535)
*********************************************************************************************************
*/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

/* Capture the statistics before entering the sleep */
UBYTE ucos_wrap_time_delay_enter(const char *func,ULONG line)
{

    UBYTE ucos_priority = OSGetTaskID();

    tTaskTable[ucos_priority].pevent = NULL;
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_DELAY;     //if a task pends wilfully 1. Poll 2. Critical Section 3. Sleep
    if (tTaskTable[ucos_priority].isInternalCallMade == 0)
    {
        strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
        tTaskTable[ucos_priority].last_caller_line = line;
    }
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call =  UCOS_WRAP_SLEEP;

    return ucos_priority;
}

void ucos_wrap_time_delay_exit(UBYTE ucos_priority)
{
        tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;     //if a task pends wilfully 1. Poll 2. Critical Section 3. Sleep
        tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
        return ;
}


/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */
void OSTimeDly(USHORT ticks)
{

    UBYTE ucos_priority =  ucos_wrap_time_delay_enter("Unknown",0);

    OSTimeDlyEx(ticks);


    ucos_wrap_time_delay_exit(ucos_priority);

    return;

}


void  OSTimeDly_dbg(USHORT ticks, const char *func, ULONG line)
{

    UBYTE ucos_priority =  ucos_wrap_time_delay_enter(func,line);
    OSTimeDlyEx(ticks); 
    ucos_wrap_time_delay_exit(ucos_priority); 

}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
void OSTimeDlyEx(USHORT ticks)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
void OSTimeDly(USHORT ticks)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */
{
    UCOS_ENTRY(" ");
    if(ticks > 0)
    {
        /* usleep should not be passed a value greaater than 1 million useconds
           so we sleep for any whole seconds and then usleep for the rest */
      //  sleep((unsigned)(ticks / CLOCK_TICKS_PER_SEC));
        //usleep((useconds_t)(ticks % CLOCK_TICKS_PER_SEC) * (useconds_t)CLOCK_TICK_IN_US);
    }
    UCOS_EXIT(" ");
    return;
}

int OS_GetClockTime(ULONG *ulSecs, ULONG *ulNSecs)
{
    struct  timespec ts;
    int     iRetVal;
 
    //iRetVal = clock_gettime(POSIX_CLOCK, &ts);
    if (iRetVal != -1)
    {
         *ulSecs  = ts.tv_sec - gBootTime;
         *ulNSecs = ts.tv_nsec;
    }
    else
    {
       UCOS_ERROR("OS_GetClockTime() - clock_gettime() failed with errno = %d ", errno);
    }

    return iRetVal;
}


/*
*********************************************************************************************************
*                                        GET CURRENT SYSTEM TIME
*********************************************************************************************************
*/

ULONG OSTimeGet(void)
{
    struct  timespec ts;
    int     res;
    ULONG   ticks = 0;

    UCOS_ENTRY(" ");

//    res = clock_gettime(POSIX_CLOCK, &ts);
    if (res != -1)
    {
        ticks  = (ts.tv_sec - gBootTime) * CLOCK_TICKS_PER_SEC;
        ticks += ts.tv_nsec / CLOCK_TICK_IN_NS;
    }
    else
    {
        UCOS_ERROR("OSTimeGet() - clock_gettime() failed with errno = %i", errno);
    }

    
    UCOS_EXIT(" ");
    return (ticks);
}

/*
*********************************************************************************************************
*                                         INITIALIZE SEMAPHORE
*********************************************************************************************************
*/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

void ucos_wrap_semcreate (OS_EVENT *sem)
{

    static USHORT sem_index = 0;

    sem->OSEventIndex = sem_index;
    sem->OSEventType = UCOS_WRAP_SEMAPHORE;


    tSemTable[sem_index].pEvent = sem;

    tSemTable[sem_index].sem_name[0] = '\0';

    memset(tSemTable[sem_index].pending_task_list,0,sizeof(tSemTable[sem_index].pending_task_list));
    tSemTable[sem_index].pending_task_count = 0;
    tSemTable[sem_index].acquired_task = -1;
    tSemTable[sem_index].released_task = -1;

    sem_index++;
    return;
}
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

OS_EVENT *OSSemCreate(USHORT cnt)
{
    OS_EVENT *sem = OSSemCreateEx(cnt);

    ucos_wrap_semcreate(sem);

    return sem;

}

/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_EVENT *OSSemCreateEx(USHORT cnt)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_EVENT *OSSemCreate(USHORT cnt)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_EVENT *pEvent = NULL;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(gNextFreeSem < OS_MAX_SEMAPHORES);

    OS_ENTER_CRITICAL();

    if (gNextFreeSem < OS_MAX_SEMAPHORES)
    {
        pEvent = OSEventFreeList;

        if (sem_init(&gSem[gNextFreeSem], 0, cnt) != -1)
        {
            OSEventFreeList = OSEventFreeList->OSEventPtr;
            pEvent->OSEventPtr = &gSem[gNextFreeSem];
            gNextFreeSem++;
            QCSemCount++;
        }
        else
        {
            UCOS_ERROR("OSSemCreate() - sem_init() failed with errno = %i", errno);
        }
    }


    OS_EXIT_CRITICAL();

    UCOS_EXIT(" ");
    return pEvent;
}

/*
*********************************************************************************************************
*                                           PEND ON SEMAPHORE
*********************************************************************************************************
*/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

UBYTE ucos_wrap_sempend_enter(OS_EVENT *pevent,char *sem_name,const char *func,ULONG line)
{
    sem_table_t  *semp;
    USHORT sem_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    semp = &tSemTable[sem_index];

    if (semp->sem_name[0] == '\0')
    {
        snprintf(tSemTable[sem_index].sem_name,SEMAPHORE_NAME_LENGTH,"%s_%lu_%d",sem_name,line,sem_index);
    }

    if (semp->pending_task_count < MAX_NB_PENDING_TASKS_SEM) 
    {
        semp->pending_task_list[semp->pending_task_count] = ucos_priority;
    }

    semp->pending_task_count++;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_SEMPEND;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_SEM;
    tTaskTable[ucos_priority].pevent = pevent;
    tTaskTable[ucos_priority].last_caller_line = line;

    return ucos_priority;
   
}

void ucos_wrap_sempend_exit(OS_EVENT *pevent,UBYTE ucos_priority)
{
    int idx = 0;
    sem_table_t  *semp = &tSemTable[pevent->OSEventIndex];
    int limit = UCOS_WRAP_MIN(semp->pending_task_count,MAX_NB_PENDING_TASKS_SEM);
    
    for(idx =0;(idx < limit)&& (semp->pending_task_list[idx] != ucos_priority);idx++)
    {
        /* Intentionally left blank */
    }

    for(;idx<limit-1;idx++)
    {
        semp->pending_task_list[idx] = semp->pending_task_list[idx+1];
    }

    semp->acquired_task = ucos_priority;

    semp->pending_task_count--;
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();

    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{

    UBYTE priority = ucos_wrap_sempend_enter(pevent,"UnknownSem","Unknown",0);

    OSSemPendEx(pevent,timeout,err);

    ucos_wrap_sempend_exit(pevent,priority);

    return;
}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */


void OSSemPend_dbg(OS_EVENT *pevent, USHORT timeout, UBYTE *err,char *sem_name,const char *func,ULONG line)
{

    UBYTE priority = ucos_wrap_sempend_enter(pevent,sem_name,func,line);

    OSSemPendEx(pevent,timeout,err);

    ucos_wrap_sempend_exit(pevent,priority);

    return;
}


void OSSemPendEx(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    struct timespec abs_timeout;
    int             result=0;//donot change
    int             errorNumber;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    if (pevent == NULL)
    {
        UCOS_ERROR("GotBadSem() ");
    }
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);
    DBG_ASSERT(err != NULL);

    if (timeout != 0)
    {
        GetAbstimeFromTimeout(timeout, &abs_timeout);
        result = safe_sem_timedwait(pevent->OSEventPtr, &abs_timeout);
    }
    else
    {
        result = safe_sem_wait(pevent->OSEventPtr);
    }

    if (result == 0)
    {
        *err = OS_NO_ERR;
    }
    else
    {
        errorNumber = errno;
        if(errorNumber != ETIMEDOUT)
        {
            UCOS_ERROR("OSSemPend() - sem_wait/timedwait() failed with errno = %i", errorNumber);
        }
        *err = OS_TIMEOUT;
    }
    UCOS_EXIT(" Status : %x ",*err);

    return;
}


/*
*********************************************************************************************************
*                                         POST TO A SEMAPHORE
*********************************************************************************************************
*/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

void ucos_wrap_sempost(OS_EVENT *pevent,const char *func, ULONG line)
{
    sem_table_t  *semp;
    USHORT sem_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    semp = &tSemTable[sem_index];

    semp->released_task= ucos_priority;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_SEMPOST;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].pevent = pevent;
    tTaskTable[ucos_priority].last_caller_line = line;
    return;
}
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
   
    ucos_wrap_sempost(pevent,"Unknown",0);
    
    return OSSemPostEx(pevent);
}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */

OS_STATUS OSSemPost_dbg(OS_EVENT *pevent,const char *func,ULONG line)
{
    
    ucos_wrap_sempost(pevent,func,line);

    return OSSemPostEx(pevent);
}

OS_STATUS OSSemPostEx(OS_EVENT *pevent)
#else

/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSSemPost(OS_EVENT *pevent)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_STATUS retVal = OS_NO_ERR;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);

    if (sem_post(pevent->OSEventPtr) == -1)
    {
        UCOS_ERROR("OSSemPost() - sem_post() failed with errno = %i", errno);
        retVal = OS_SEM_OVF;
    }

#ifdef STBS
    /* Added this to get round the problem of Windows not task switching properly */
    usleep(1);
#endif /* STBS */

    UCOS_EXIT("Status : %d ",retVal);
    return retVal;
}

/*
*********************************************************************************************************
*                                      INITIALIZE MESSAGE MAILBOX
*********************************************************************************************************
*/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

void ucos_wrap_mboxcreate(OS_EVENT *mbox)
{

    static USHORT mbox_index = 0;

    mbox->OSEventIndex = mbox_index;
    mbox->OSEventType = UCOS_WRAP_MBOX;


    tMboxTable[mbox_index].pEvent = mbox;
    tMboxTable[mbox_index].mbox_name[0] = '\0';
    memset(tMboxTable[mbox_index].pending_task_list,0,sizeof(tMboxTable[mbox_index].pending_task_list));
    tMboxTable[mbox_index].pending_task_count = 0;
    tMboxTable[mbox_index].acquired_task = -1;
    tMboxTable[mbox_index].released_task = -1;

    mbox_index++;
}
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

OS_EVENT *OSMboxCreate(void *msg)
{
    OS_EVENT *mbox = OSMboxCreateEx(msg);

    ucos_wrap_mboxcreate(mbox);

    return mbox;
    
}

/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */


OS_EVENT *OSMboxCreateEx(void *msg)
#else

/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_EVENT *OSMboxCreate(void *msg)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_EVENT *pevent=NULL;
    OS_Mbox  *mb=NULL;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised == 0);

    OS_ENTER_CRITICAL();

    if ((OSEventFreeList != NULL) && (OSMboxFreeList != NULL))
    {
        pevent      = OSEventFreeList;                      /* Get next free event control block */
        mb          = OSMboxFreeList;                       /* Get next free Mbox control block  */

        mb->msg = msg;                              /* Initialise the mailbox */

        if (sem_init(&mb->mbSem, 0, 0) == -1)
        {
            UCOS_ERROR("OSMboxCreate() - sem_init() failed with errno = %i", errno);
            pevent = NULL;
        }
        else
        {
            OSEventFreeList = (OS_EVENT *)OSEventFreeList->OSEventPtr;
            OSMboxFreeList = OSMboxFreeList->OSMboxPtr;

            pevent->OSEventPtr = mb;
            QCMboxCount++;
        }
    }


    OS_EXIT_CRITICAL();

    UCOS_EXIT("Event : %p ",pevent);

    return (pevent);                             /* Return pointer to event control block              */
}

/*
*********************************************************************************************************
*                                      PEND ON MAILBOX FOR A MESSAGE
*********************************************************************************************************
*/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
UBYTE ucos_wrap_mboxpend_enter(OS_EVENT *pevent,char *mbox_name,const char *func,ULONG line)
{
    mbox_table_t  *mbox;
    USHORT mbox_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    mbox = &tMboxTable[mbox_index];

    if (mbox->mbox_name[0] == '\0')
    {
        snprintf(mbox->mbox_name,MBOX_NAME_LENGTH,"%s_%lu_%d",mbox_name,line,mbox_index);
    }

    if (mbox->pending_task_count < MAX_NB_PENDING_TASKS_MBOX) 
    {
        mbox->pending_task_list[mbox->pending_task_count] = ucos_priority;
    }

    mbox->pending_task_count++;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_MBOX_PEND;
    if (tTaskTable[ucos_priority].isInternalCallMade == 0)
    {
        strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
        tTaskTable[ucos_priority].last_caller_line = line;
    }
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_MBOX;
    tTaskTable[ucos_priority].pevent = pevent;
    

    return ucos_priority;
   
}


void ucos_wrap_mboxpend_exit(OS_EVENT *pevent,UBYTE ucos_priority)
{
    int idx = 0;
    mbox_table_t  *mbox =&tMboxTable[pevent->OSEventIndex];
    int limit = UCOS_WRAP_MIN(mbox->pending_task_count,MAX_NB_PENDING_TASKS_MBOX);
    
    for(idx =0;(idx < limit)&& (mbox->pending_task_list[idx] != ucos_priority);idx++)
    {
        /* Intentionally left blank */
    }

    for(;idx<limit-1;idx++)
    {
        mbox->pending_task_list[idx] = mbox->pending_task_list[idx+1];
    }

    mbox->acquired_task = ucos_priority;
    mbox->pending_task_count--;
    
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();

    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

void *OSMboxPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    void *msg;

    UBYTE priority = ucos_wrap_mboxpend_enter(pevent,"unknownMbox","Unknown",0);
    
    msg = OSMboxPendEx(pevent, timeout, err);
        
    ucos_wrap_mboxpend_exit(pevent,priority);
    return msg;
}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */

void *OSMboxPend_dbg(OS_EVENT *pevent, USHORT timeout, UBYTE *err,char *mbox_name,const char *func, ULONG line)
{
    void *msg;

    UBYTE priority = ucos_wrap_mboxpend_enter(pevent,mbox_name,func,line);
    
    msg = OSMboxPendEx(pevent, timeout, err);
        
    ucos_wrap_mboxpend_exit(pevent,priority);
    return msg;
}

void *OSMboxPendEx(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
#else


/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
void *OSMboxPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_Mbox         *mb         = NULL;
    void            *msg        = NULL;
    struct timespec abs_timeout;
    int             result      = 0;
    int             errorNumber;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);
    DBG_ASSERT(err != NULL);

    OS_ENTER_CRITICAL();
    mb = (OS_Mbox*)pevent->OSEventPtr;
    OS_EXIT_CRITICAL();

    if (timeout != 0)
    {
        GetAbstimeFromTimeout(timeout, &abs_timeout);
        result = safe_sem_timedwait(&mb->mbSem, &abs_timeout);
    }
    else
    {
        result = safe_sem_wait(&mb->mbSem);
    }

    if (result == 0)
    {
        OS_ENTER_CRITICAL();
        msg      = mb->msg;
        mb->msg  = (void *)0; /* Clear the mailbox */
        OS_EXIT_CRITICAL();

        *err = OS_NO_ERR;
    }
    else
    {
        errorNumber = errno;
        if(errorNumber != ETIMEDOUT)
        {
            UCOS_ERROR("OSMboxPend() - sem_wait/timedwait() failed with errno = %i", errorNumber);
        }
        *err = OS_TIMEOUT;
    }

    UCOS_EXIT("Status : %x ",*err);
    return (msg);
}

/*
*********************************************************************************************************
*                                       POST MESSAGE TO A MAILBOX
*********************************************************************************************************
*/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

void ucos_wrap_mboxpost(OS_EVENT *pevent,const char *func, ULONG line)
{
    mbox_table_t  *mbox;
    USHORT mbox_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    mbox = &tMboxTable[mbox_index];

    mbox->released_task= ucos_priority;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_MBOX_POST;
    if (tTaskTable[ucos_priority].isInternalCallMade == 0)
    {
        strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
        tTaskTable[ucos_priority].last_caller_line = line;
    }
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].pevent = pevent;

    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

USHORT OSMboxPost(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev)

{

    ucos_wrap_mboxpost(pevent,"Unknown",0);
    return OSMboxPostEx(pevent,msg,source_id,dest_id,msg_ev);

}



/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */

USHORT OSMboxPost_dbg(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev,const char *func,ULONG line)

{

    ucos_wrap_mboxpost(pevent,func,line);
    return OSMboxPostEx(pevent,msg,source_id,dest_id,msg_ev);

}
USHORT OSMboxPostEx(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
USHORT OSMboxPost(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev)
#endif /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{

    USHORT          retVal = OS_NO_ERR;
    OS_Mbox         *mb = NULL;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);
    DBG_ASSERT(msg != NULL);

    /* Add info to message buffer */
    ((OSMsg *)msg)->source_id   = source_id;
    ((OSMsg *)msg)->dest_id     = dest_id;
    ((OSMsg *)msg)->msg_ev      = msg_ev;

    OS_ENTER_CRITICAL();

    mb = (OS_Mbox*)pevent->OSEventPtr;

    /* Make sure mailbox doesn't already contain a msg */
    if (mb->msg != (void *)0)
    {
        retVal = OS_MBOX_FULL;
    }
    else
    {
        /* Place message in mailbox */
        mb->msg = msg;

        if (sem_post(&mb->mbSem) == -1)
        {
            UCOS_ERROR("OSMboxPost() - sem_post() failed with errno = %i", errno);
            retVal = OS_MBOX_FULL;
        }
    }

    OS_EXIT_CRITICAL();

    UCOS_EXIT("Status : %d ",retVal);
    return (retVal);
}

/*
*********************************************************************************************************
*                                       INITIALIZE MESSAGE QUEUE
*********************************************************************************************************
*/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT


void ucos_wrap_queuecreate(OS_EVENT *queue,char *queuename, ULONG line)
{

    static USHORT queue_index = 0;

    queue->OSEventIndex = queue_index;
    queue->OSEventType = UCOS_WRAP_QUEUE;


    tQTable[queue_index].pEvent = queue;
    snprintf(tQTable[queue_index].queue_name,QUEUE_NAME_LENGTH,"%s_%lu_%d",queuename,line,queue_index+1);
    memset(tQTable[queue_index].pending_task_list,0,sizeof(tQTable[queue_index].pending_task_list));
    tQTable[queue_index].pending_task_count = 0;
    tQTable[queue_index].posted_msgs = 0;
    tQTable[queue_index].maximum_msgs = ((OS_Q *)(queue->OSEventPtr))->OSQSize;

    queue_index++;

    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

OS_EVENT *OSQCreate(void **start, UBYTE size)
{
    OS_EVENT *queue = OSQCreateEx(start,size);
    
    ucos_wrap_queuecreate(queue,"UnknownQueue",0);
    
    return queue;
}
/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_EVENT *OSQCreate_dbg(void **start, UBYTE size,char *queue_name, ULONG line)
{
    OS_EVENT *queue = OSQCreateEx(start,size);
    
    ucos_wrap_queuecreate(queue,queue_name,line);
    
    return queue;
}

OS_EVENT    *OSQCreateEx(void **start, UBYTE size)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/

OS_EVENT *OSQCreate(void **start, UBYTE size)
#endif /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_EVENT        *pevent = NULL;
    OS_Q            *pq     = NULL;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(start != NULL);
    DBG_ASSERT(size  != 0);

    OS_ENTER_CRITICAL();

    if ((OSEventFreeList != NULL) && (OSQFreeList != NULL))
    {
        pevent      = OSEventFreeList;                      /* Get next free event control block */
        pq          = OSQFreeList;                          /* Get next free Q control block     */

        pq->OSQStart           = start;     /* Yes, initialize the queue                          */
        pq->OSQEnd             = &start[size];
        pq->OSQIn              = start;
        pq->OSQOut             = start;
        pq->OSQSize            = size;
        pq->OSQEntries         = 0;


        OSEventFreeList = (OS_EVENT *)OSEventFreeList->OSEventPtr;
        OSQFreeList     = OSQFreeList->OSQPtr;
        pevent->OSEventPtr = pq;

        if (pthread_mutex_init (&pq->protMtx, NULL) != 0)
        {
            UCOS_ERROR("OSQCreate() - pthread_mutex_init() failed with errno = %i", errno);
            pevent = NULL;
        }
        if (pthread_cond_init(&pq->condWt,NULL) != 0)
        {
            UCOS_ERROR("OSQCreate() - pthread_mutex_init() failed with errno = %i", errno);
            pevent = NULL;
        }
        QCQueueCount++;
    }
    OS_EXIT_CRITICAL();

    UCOS_EXIT("Event : %p ",pevent);
    return (pevent);
}


/*
*********************************************************************************************************
*                                     PEND ON A QUEUE FOR A MESSAGE
*********************************************************************************************************
*/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

UBYTE ucos_wrap_queuepend_enter(OS_EVENT *pevent,const char *func,ULONG line)
{
    queue_table_t  *queue;
    USHORT queue_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    queue = &tQTable[queue_index];

    if (queue->pending_task_count < MAX_NB_PENDING_TASKS_QUEUE) 
    {
        queue->pending_task_list[queue->pending_task_count] = ucos_priority;
    }

    queue->pending_task_count++;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_QUEUE_PEND;
    if (tTaskTable[ucos_priority].isInternalCallMade == 0)
    {
        strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
        tTaskTable[ucos_priority].last_caller_line = line;
    }
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_QUEUE;
    tTaskTable[ucos_priority].pevent = pevent;
    

    return ucos_priority;
   
}


void ucos_wrap_queuepend_exit(OS_EVENT *pevent,UBYTE ucos_priority)
{
    int idx = 0;
    queue_table_t  *queue = &tQTable[pevent->OSEventIndex];
    int limit = UCOS_WRAP_MIN(queue->pending_task_count,MAX_NB_PENDING_TASKS_QUEUE);

    
    for(idx =0;(idx < limit)&& (queue->pending_task_list[idx] != ucos_priority);idx++)
    {
        /* Intentionally left blank */
    }

    for(;idx<limit-1;idx++)
    {
        queue->pending_task_list[idx] = queue->pending_task_list[idx+1];
    }

    queue->pending_task_count --;
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();

    return;
}


/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */


void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    void *msg;

    UBYTE priority = ucos_wrap_queuepend_enter(pevent,"Unknown",0);
    
    msg = OSQPendEx(pevent, timeout,err);

    ucos_wrap_queuepend_exit(pevent,priority);

    return msg;
}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
void *OSQPend_dbg(OS_EVENT *pevent, USHORT timeout, UBYTE *err,const char *func,ULONG line)
{
    void *msg;

    UBYTE priority = ucos_wrap_queuepend_enter(pevent,func,line);
    
    msg = OSQPendEx(pevent, timeout,err);

    ucos_wrap_queuepend_exit(pevent,priority);

    return msg;
}

void *OSQPendEx(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    void            *msg     = NULL;
    OS_Q            *pq      = NULL;
    struct timespec abs_timeout;
    int err_val = 0;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);
    DBG_ASSERT(err != NULL);

    pq = pevent->OSEventPtr;            /* Point to queue control block */

    OS_Q_PROTECT_MUTEX_LOCK(&pq->protMtx);

    /* Lock Q specific sem to Extract message from Q */

    if(pq->OSQEntries==0)
    {
        if(timeout !=0)
        {
            GetAbstimeFromTimeout(timeout, &abs_timeout);
            err_val = pthread_cond_timedwait( &(pq->condWt), &(pq->protMtx), &abs_timeout);
            if (err_val != 0)
            {
                /* Common for ETIMEDOUT, EINVAL, EPERM */
                OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);
                UCOS_ERROR("OSQPend() - pthread_cond_timedwait  timed out, Error : %d",err_val);
                *err = OS_TIMEOUT;
                return msg;
            }
        }
        else
        {
            pthread_cond_wait( &(pq->condWt), &(pq->protMtx));
        }
    }

    msg = *pq->OSQOut++;
    pq->OSQEntries--;
    if (pq->OSQOut == pq->OSQEnd)
    {
        pq->OSQOut = pq->OSQStart;
    }

    OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);
    *err = OS_NO_ERR;

    UCOS_EXIT("status : %d ",*err);
    return msg;
}


/*
*********************************************************************************************************
*                                        POST MESSAGE TO A QUEUE
*********************************************************************************************************
*/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

void ucos_wrap_queuepost(OS_EVENT *pevent,const char *func, ULONG line)
{
    queue_table_t  *queue;
    USHORT queue_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    queue = &tQTable[queue_index];

    queue->posted_msgs++;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_QUEUE_POST;
    if (tTaskTable[ucos_priority].isInternalCallMade == 0)
    {
        strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
        tTaskTable[ucos_priority].last_caller_line = line;
    }
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].pevent = pevent;

    return;

}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

USHORT OSQPost(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev )
{

    ucos_wrap_queuepost(pevent,"Unknown",0);
    return OSQPostEx(pevent,msg,source_id,dest_id,msg_ev );
}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */

USHORT OSQPost_dbg(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev , const char *func,ULONG line)
{
    
    ucos_wrap_queuepost(pevent,func,line);
    return OSQPostEx(pevent,msg,source_id,dest_id,msg_ev );
}
USHORT OSQPostEx(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev )
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
USHORT OSQPost(OS_EVENT *pevent, void *msg, UBYTE source_id,
                    UBYTE dest_id, ULONG msg_ev )
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_Q        *pq     = NULL;
    USHORT      retVal  = OS_NO_ERR;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);
    DBG_ASSERT(msg != NULL);

    ((OSMsg *)msg)->source_id = source_id;       /* Add info to message buffer */
    ((OSMsg *)msg)->dest_id   = dest_id;
    ((OSMsg *)msg)->msg_ev    = msg_ev;

    pq = pevent->OSEventPtr;                     /* Point to queue control block                       */
    /* Lock Q specific sem to Add message to Q */
    OS_Q_PROTECT_MUTEX_LOCK(&pq->protMtx);

    if (pq->OSQEntries >= pq->OSQSize)           /* Make sure queue is not full                        */
    {
        UCOS_ERROR("OSQPost() - Queue is full OSQEntries = %d OSQSize = %d ",pq->OSQEntries,pq->OSQSize);
        retVal = OS_Q_FULL;
    }
    else
    {

        *pq->OSQIn++ = msg;                      /* Insert message into queue                          */
        pq->OSQEntries++;                        /* Update the number of entries in the queue          */
        if (pq->OSQIn == pq->OSQEnd)
        {
            /* Wrap IN pointer if we are at the end of the queue  */
            pq->OSQIn = pq->OSQStart;
        }
       pthread_cond_signal( &(pq->condWt));

    }
    OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);

    /* Free the message buffer if it can't be added to the queue (Legacy from Kernel 2.0) */
    /*if (retVal != OS_NO_ERR)
        OSFreeMsgBuffer(msg);*/

    UCOS_EXIT("Retval : %d ",retVal);
    
    return retVal;
}


/*
*********************************************************************************************************
*                   POST MESSAGE TO A QUEUE & DELAY IF FULL
*********************************************************************************************************
*/

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

UBYTE ucos_wrap_queuepost_delay_enter(OS_EVENT *pevent,const char *func, ULONG line)
{
    queue_table_t  *queue;
    USHORT queue_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    queue = &tQTable[queue_index];

    queue->posted_msgs++;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_QUEUE_POST;
    tTaskTable[ucos_priority].isInternalCallMade = 1;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;

    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].pevent = pevent;

    return ucos_priority;

}

void ucos_wrap_queuepost_delay_exit (OS_EVENT *pevent,UBYTE ucos_priority)
{
    tTaskTable[ucos_priority].pevent = pevent;
    tTaskTable[ucos_priority].isInternalCallMade = 0;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */



USHORT OSQPostDly(OS_EVENT *pevent, void *msg, UBYTE source_id,
        UBYTE dest_id, ULONG msg_ev, USHORT delay )

{
    USHORT retVal;
    UBYTE ucos_priority = ucos_wrap_queuepost_delay_enter(pevent,"Unknown",0);

    retVal = OSQPostDlyEx(pevent, msg, source_id, dest_id, msg_ev, delay);

    ucos_wrap_queuepost_delay_exit(pevent,ucos_priority);

    return retVal;

}
/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
USHORT OSQPostDly_dbg(OS_EVENT *pevent, void *msg, UBYTE source_id,
        UBYTE dest_id, ULONG msg_ev, USHORT delay,const char *func, ULONG line )

{
    USHORT retVal;
    UBYTE ucos_priority = ucos_wrap_queuepost_delay_enter(pevent,func,line);

    retVal = OSQPostDlyEx(pevent, msg, source_id, dest_id, msg_ev, delay);

    ucos_wrap_queuepost_delay_exit(pevent,ucos_priority);

    return retVal;

}

USHORT OSQPostDlyEx(OS_EVENT *pevent, void *msg, UBYTE source_id,
        UBYTE dest_id, ULONG msg_ev, USHORT delay )

#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
USHORT OSQPostDly(OS_EVENT *pevent, void *msg, UBYTE source_id,
        UBYTE dest_id, ULONG msg_ev, USHORT delay )
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_Q    *pq    = NULL;
    USHORT  retVal = OS_NO_ERR;

    UCOS_ENTRY(" ");

    ((OSMsg *)msg)->source_id = source_id;      /*Add info to message buffer */
    ((OSMsg *)msg)->dest_id = dest_id;
    ((OSMsg *)msg)->msg_ev = msg_ev;

    pq = pevent->OSEventPtr;            /* Point to queue control block */

    /* Lock Q specific sem to Add message to Q */
    OS_Q_PROTECT_MUTEX_LOCK(&pq->protMtx);

    if (pq->OSQEntries >= pq->OSQSize)  /* Make sure queue is not full */
    {
        OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);
        OSTimeDly(delay); /* pause for required timer ticks to see */
                          /* if queue empties */
        OS_Q_PROTECT_MUTEX_LOCK(&pq->protMtx);

        if (pq->OSQEntries >= pq->OSQSize) /* Make sure queue is not full */
        {
            retVal = OS_Q_FULL;
        }
    }

    if(retVal == OS_NO_ERR)
    {

        *pq->OSQIn++ = msg;                      /* Insert message into queue                          */
        pq->OSQEntries++;                        /* Update the number of entries in the queue          */
        if (pq->OSQIn == pq->OSQEnd)
        {
            /* Wrap IN pointer if we are at the end of the queue  */
            pq->OSQIn = pq->OSQStart;
        }

        pthread_cond_signal( &(pq->condWt));


    }
    OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);

    /* Free the message buffer if it can't be added to the queue (Legacy from Kernel 2.0) */
    if (retVal != OS_NO_ERR)
    {
        UCOS_ERROR("Failed to post to queue");
        OSFreeMsgBuffer(msg);
    }

    UCOS_EXIT("RetVal : %d ",retVal);
    
    return retVal;
}


/*************************************************************
*   Get a message buffer
**************************************************************/

OSMsg *OSGetMsgBuffer(USHORT length, UBYTE *err)
{
    OSMsg *temp_msg;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(err != NULL);

    if (length > OS_SIZE_LARGE_MSG )
    {
        *err = OS_LENGTH_INVALID;
        UCOS_ERROR("OSGetMsgBuffer Length =%d is not supported",length);
        return (NULL);
    }

    OS_ENTER_CRITICAL();

    if ((length > OS_SIZE_SMALL_MSG) || (FreeSmallMsg == NULL ))
    {
        if (FreeLargeMsg != NULL)
        {
            *err                = OS_NO_ERR;
            temp_msg            = FreeLargeMsg;
            temp_msg->msg_len   = length;
            temp_msg->mailbox   = NULL;
            FreeLargeMsg        = FreeLargeMsg->next_msg;
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
            temp_msg->inUse = TRUE; 
            uiLargeMSGUsageCount++;
            if (uiLargeMSGUsageCount >= (OS_MAX_LARGE_MSG - 50))
            {
                     UCOS_ERROR("OSGetMsgBuffer: WARNING. We are using more than 80 percent of the LargeMsg Buffers. Total available: %d, Currently used: %d",OS_MAX_LARGE_MSG,uiLargeMSGUsageCount);
            }
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
            }
            else
            {
                UCOS_ERROR("OSGetMsgBuffer: All message buffers are used. No Free Message Buffers available");
               temp_msg = NULL;
                *err = OS_NO_BUFFERS_AVAILABLE;
            }
        }
        else
        {
            *err                = OS_NO_ERR;
            temp_msg            = FreeSmallMsg;
            FreeSmallMsg        = FreeSmallMsg->next_msg;
            temp_msg->mailbox   = NULL;
            temp_msg->msg_len   = length;
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
            temp_msg->inUse = TRUE; 
            uiSmallMSGUsageCount++;
            if (uiSmallMSGUsageCount >= (OS_MAX_SMALL_MSG - 30))
            {
                UCOS_ERROR("OSGetMsgBuffer: WARNING. We are using more than 80 percent of the SmallMsg Buffers. Total available: %d, Currently used: %d",OS_MAX_SMALL_MSG,uiSmallMSGUsageCount);
            }
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
    }

    OS_EXIT_CRITICAL();

    UCOS_EXIT("Status : %d ",*err);

    return (temp_msg);
}

/*************************************************************
*   Get a driver message buffer
**************************************************************/
OSMsg *OSGetDriverMsgBuffer(USHORT length, UBYTE *err)
{
    OSMsg *temp_msg;

    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(err != NULL);

    if (length > OS_SIZE_LARGE_MSG )
    {
        *err = OS_LENGTH_INVALID;
        return (NULL);
    }

    OS_ENTER_CRITICAL();

    if ((length > OS_SIZE_SMALL_MSG) || (FreeSmallDriverMsg == NULL ))
    {
        if (FreeLargeDriverMsg != NULL)
        {
            *err                = OS_NO_ERR;
            temp_msg            = FreeLargeDriverMsg;
            temp_msg->msg_len   = length;
            temp_msg->mailbox   = NULL;
            FreeLargeDriverMsg  = FreeLargeDriverMsg->next_msg;
        }
        else
        {
            temp_msg = NULL;
            *err = OS_NO_BUFFERS_AVAILABLE;
        }
    }
    else
    {
        *err                = OS_NO_ERR;
        temp_msg            = FreeSmallDriverMsg;
        FreeSmallDriverMsg  = FreeSmallDriverMsg->next_msg;
        temp_msg->mailbox   = NULL;
        temp_msg->msg_len   = length;
    }

    OS_EXIT_CRITICAL();

    UCOS_EXIT("Status : %d ",*err);
    
    return (temp_msg);
}

/*************************************************************
*   Free a message buffer
**************************************************************/
void OSFreeMsgBuffer (OSMsg *msg)
{
    UCOS_ENTRY(" ");
    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(msg != NULL);

    if (msg != NULL) /* check to see if message is not null */
    {
        OS_ENTER_CRITICAL() ;
        switch(msg->buff_size)
        {
            case BIG:
                msg->next_msg   = FreeLargeMsg;
                msg->msg_pl     = msg->msg_pl2;
                FreeLargeMsg    = msg;
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
                msg->inUse = FALSE;
                uiLargeMSGUsageCount--;
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
                break;
            case SMALL:
                msg->next_msg   = FreeSmallMsg;
                msg->msg_pl     = msg->msg_pl2;
                FreeSmallMsg    = msg;
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
                msg->inUse = FALSE;
                uiSmallMSGUsageCount--;
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
                break;
            case DRIVER_BIG:
                msg->next_msg      = FreeLargeDriverMsg;
                msg->msg_pl        = msg->msg_pl2;
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
                msg->inUse = FALSE; 
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
                FreeLargeDriverMsg = msg;
                break;
            case DRIVER_SMALL:
                msg->next_msg      = FreeSmallDriverMsg;
                msg->msg_pl        = msg->msg_pl2;
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
                msg->inUse = FALSE;
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
                FreeSmallDriverMsg = msg;
                break;
            default:
                UCOS_ERROR("OSFreeMsgBuffer: Unrecognised msg->buff_size %d",
                    msg->buff_size);
                break;
        }

        OS_EXIT_CRITICAL() ;
    }
    UCOS_EXIT(" ");

    return;
}


/*************************************************************
*   Returns the current tasks priority which could be used for id purposes
**************************************************************/
/* Note this returns the priority not the task id as used by other functions */
UBYTE OSGetTaskID (void)
{
#ifdef UCOS_OPT_USE_PTHREAD_SPECIFIC
    pthread_t   tid;
    UBYTE       retVal = 0xFF;
    int i;

    
    BOOLEAN  found = FALSE;

    UBYTE *pucos_priority;

    UCOS_ENTRY(" ");

    tid = pthread_self();
    

    /*get the thread specific data for the Key ucosPriorityKey*/
    pucos_priority= (UBYTE *) pthread_getspecific(ucosPriorityKey);
        
    if(pucos_priority == NULL)
    {
        /*if pthread_getspecific  fails then search in the table to  find task id */
        UCOS_ERROR("pthread_getspecific failed errno = %d  seaching in the table ",errno); 
        for (i = 0; i < OS_MAX_TASKS; i++)
        {
			if (gTaskIdLUT[i].x == tid.x)
            {
                retVal = i;
                found  = TRUE;
                break;
            }
        }

#ifdef UCOS_INTERFACE_EXTENSION
        /* Parse the extended task id list, incase of duplicate task priority enhn */
        if (found == FALSE) 
        {   
            for (i = OS_MAX_TASKS; i < OS_MAX_TASKS_EXTN; i++)
            {
                if (gTaskIdLUT[i].x == tid.x)
                {                    
                    /* Fetch the UCos priority value from task id sub-list */
                    retVal = gExtnOSPrioTbl[i - OS_MAX_TASKS];
                    found  = TRUE;
                    break;
                }
            }
        }
#endif /*UCOS_INTERFACE_EXTENSION*/

        /*Venkat: Task id for CoreMain*/
        if (found == FALSE) 
        {
            UCOS_ERROR("Searching for thread_id = %ld failed  in the table gTaskIdLUT ",tid); 

            /* we will never come here...if we come Similar to the  previous implementation returning thread_id in case of failure
                but the return value may not fit in UBYTE..there is no other choice */
			retVal= tid.x;
        }
    }
    else
    {   
        retVal= (*pucos_priority);
    }       

    return retVal;
#else
    int delta_tid;
    
    delta_tid = GETTID() - main_tid;
    /*Enable below debug and/or condition check only if needed, (for debugging purpose) */
#ifdef UCOS_DEBUG_TID    
    UCOS_DBG_LOW(" delta_tid = %d", delta_tid);

    if((delta_tid >= MAX_TIDS) || (delta_tid < 0))
    {
        UCOS_ERROR("delta_tid is greater than MAX_TIDS, main_tid : 0x%x  delta_tid : 0x%x ",main_tid,delta_tid);
        DBG_ASSERT_ERRNO(0);
        
        return (delta_tid + main_tid);
    }
#endif  
    return tid_list[delta_tid];
#endif /* UCOS_OPT_USE_PTHREAD_SPECIFIC */
}

/* *********************************************************************** */

OS_STATUS QEasyPostMailbox(void *payload, UBYTE payload_size,
                           OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id,
                           ULONG msg_ev, OS_EVENT *mb, USHORT count)
{
    UBYTE           err;
    OSMsg           *msg;
    OS_STATUS       status = OS_COULD_NOT_POST;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);

    if (payload == NULL)
    {
        payload_size = 0;
    }

    msg = OSGetMsgBuffer(payload_size, &err);
    if (err == OS_NO_ERR)
    {
        msg->mailbox    = mb;
        msg->mb_count   = count;

        if (payload != NULL)
        {
            memcpy(msg->msg_pl, payload, payload_size);
        }

        if (OS_NO_ERR == OSQPost(pevent, msg, source_id, dest_id, msg_ev))
        {
            /* posted message successfully */
            status = OK;
        }
        else
        {
            OSFreeMsgBuffer(msg); /* couldn't post */
            status = OS_COULD_NOT_POST;
        }
    }

    UCOS_EXIT("Status : %d ",status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : OSQEasyPostSyncTimeout
 *  Description   : This function allows the sending task to synchronize with
 *                  the receiving task when posting a messge. By setting up a
 *                  Sync Mailbox the sending task will pend until the receiving
 *                  task calls OSSyncResponse. It is possible for the receiving
 *                  task to return data back to the sending task during the call
 *                  to OSSyncResponse.
 *
 *                  The payload should be put into a structure BEFORE calling
 *                  this routine and a pointer to the structure and its size
 *                  are then passed in as parameters to the function
 *
 *  Parameters    : *payload            - pointer to payload structure
 *                  payload_size        - sizeof payload structure
 *                  pevent              - the queue this event is to be sent to
 *                  source_id           - source of the event
 *                  dest_id             - destination of the event
 *                  msg_ev              - unique message id for event
 *                  ret_ev              - event returned from synchronized task
 *                  ret_pl              - pointer to area to receive payload data from returned event
 *                  ret_pl_sz           - size of space available to receive payload data
 *                  timeout             - timeout (in ticks, zero = never timeout)
 *  Changes       :
 *  Returns       : OK                  - if message posted ok
 ******************************************************************************/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT


UBYTE ucos_wrap_easypostsync_enter(OS_EVENT *pevent,const char *func,ULONG line)
{
    UBYTE ucos_priority = OSGetTaskID();
    
    tTaskTable[ucos_priority].pevent = pevent;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof (tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;
    tTaskTable[ucos_priority].isInternalCallMade = 1;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_EASYPOSTSYNC;

    return ucos_priority;
}

UBYTE ucos_wrap_easypostsync_update(OS_EVENT *pevent,const char *func,ULONG line)
{
    UBYTE ucos_priority = OSGetTaskID();

    tTaskTable[ucos_priority].pevent = pevent;
     
    if (tTaskTable[ucos_priority].isInternalCallMade == 0)
    {
        strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof (tTaskTable[ucos_priority].last_caller));
        tTaskTable[ucos_priority].last_caller_line = line;
        tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
        tTaskTable[ucos_priority].last_call = UCOS_WRAP_EASYPOSTSYNC;
    }

    return ucos_priority;

}

void ucos_wrap_easypostsync_exit(OS_EVENT *pevent,const char *func,ULONG line)
{
    UBYTE ucos_priority = OSGetTaskID();
    
    tTaskTable[ucos_priority].pevent = pevent;
    tTaskTable[ucos_priority].isInternalCallMade = 0;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();;
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_EASYPOSTSYNC;

    return;
}
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */


OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)

{

    OS_STATUS status;

    ucos_wrap_easypostsync_enter(pevent,"Unknown",0);

    status = OSQEasyPostSyncTimeoutEx(payload,payload_size, pevent,
                                 source_id,dest_id,msg_ev,ret_ev,ret_pl,ret_pl_sz,timeout);

    ucos_wrap_easypostsync_exit(pevent,"Unknown",0);

    return status;


}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_STATUS OSQEasyPostSyncTimeout_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout,const char *func, ULONG line)

{

    OS_STATUS status;

    ucos_wrap_easypostsync_enter(pevent,func,line);
    
    status = OSQEasyPostSyncTimeoutEx(payload,payload_size, pevent,
                                 source_id,dest_id,msg_ev,ret_ev,ret_pl,ret_pl_sz,timeout);

    ucos_wrap_easypostsync_exit(pevent,func,line);

    return status;


}
OS_STATUS OSQEasyPostSyncTimeoutEx(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)

#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_EVENT        *mailbox = NULL;
    UBYTE            err;
    USHORT         i;
    OS_STATUS   status;
    OSMsg           *msg = NULL;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(ret_ev != NULL);

    OS_ENTER_CRITICAL();
    for (i = 0; i < OS_MAX_SYNC_MAILBOXES; i++)
    {
        if(!(sync_mb[i].used)) /* not already in use */
        {
            mailbox             = sync_mb[i].mb;
            sync_mb[i].used     = TRUE;
            sync_mb[i].mb_count = ++ucos_mb_count;/* 'unique' tag for mailbox */
            break;
        }
    }
    OS_EXIT_CRITICAL();

    if(mailbox)
    {
        status = QEasyPostMailbox(payload, payload_size, pevent, source_id, dest_id,  msg_ev, mailbox, ucos_mb_count);
        if (status == OK)
        {
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
            ucos_wrap_easypostsync_update(pevent,"Unknown",0);
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
            msg = OSMboxPend(mailbox, timeout, &err);
            if(err == OS_NO_ERR)
            {
                if(ret_pl != NULL)
                {
                    memcpy(ret_pl, msg->msg_pl, ret_pl_sz);
                }
                *ret_ev = msg->msg_ev;
                OSFreeMsgBuffer(msg);
                status = OK;
            }
            else /* timeout */
            {
                status = OS_TIMEOUT;
            }
        }

        sync_mb[i].used = FALSE;
    }
    else
    {
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
        ucos_wrap_easypostsync_update(pevent,"Unknown",0);
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
        status = OS_NO_BUFFERS_AVAILABLE;
    }

    UCOS_EXIT("Status : %d ",status);
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : OSQEasyPostSync
 *  Description   : This function allows the sending task to synchronize with
 *                  the receiving task when posting a messge. By setting up a
 *                  Sync Mailbox the sending task will pend until the receiving
 *                  task calls OSSyncResponse. It is possible for the receiving
 *                  task to return data back to the sending task during the call
 *                  to OSSyncResponse.
 *
 *                  The payload should be put into a structure BEFORE calling
 *                  this routine and a pointer to the structure and its size
 *                  are then passed in as parameters to the function
 *
 *                  This function existed before OSQEasyPostSyncTimeout but with
 *                  a fixed timeout of OS_SYNC_POST_TIMEOUT. For backwards
 *                  compatibility this function remains but now calls
 *                  OSQEasyPostSyncTimeout with a timeout of OS_SYNC_POST_TIMEOUT.
 *
 *  Parameters    : *payload            - pointer to payload structure
 *                  payload_size        - sizeof payload structure
 *                  pevent              - the queue this event is to be sent to
 *                  source_id           - source of the event
 *                  dest_id             - destination of the event
 *                  msg_ev              - unique message id for event
 *                  ret_ev              - event returned from synchronized task
 *                  ret_pl              - pointer to area to receive payload data from returned event
 *                  ret_pl_sz           - size of space available to receive payload data
 *  Changes       :
 *  Returns       : OK                  - if message posted ok
 ******************************************************************************/
 #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

OS_STATUS OSQEasyPostSync_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz,const char *func,ULONG line)
{
    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(ret_ev != NULL);
    
    return (OSQEasyPostSyncTimeout_dbg(payload, payload_size, pevent,
        source_id, dest_id, msg_ev, ret_ev, ret_pl, ret_pl_sz, OS_SYNC_POST_TIMEOUT,func,line));
}
#endif /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_STATUS OSQEasyPostSync(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz)
{

    OS_STATUS status;
    
    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(ret_ev != NULL);

    status = OSQEasyPostSyncTimeout(payload, payload_size, pevent,
        source_id, dest_id, msg_ev, ret_ev, ret_pl, ret_pl_sz, OS_SYNC_POST_TIMEOUT);

    UCOS_EXIT("Status : %d ",status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OSQEasyPost
 *  Description   : This functions provides a quick way of posting messages.
 *                  All the error checking is done within the function and the
 *                  function returns OK if the message was successfully posted
 *                  If no payload is required payload should be set to NULL
 *                  and payload_size is then ignored.
 *
 *                  The payload should be put into a structure BEFORE calling this
 *                  routine and a pointer to the structure and its size are then
 *                  passed in as parameters to the function
 *
 *  Parameters    : *payload - pointer to payload structure
 *                  payload_size - sizeof structure
 *                  pevent - event to be sent
 *                  source_id - where the event came from
 *                  dest_id - where the event is going to
 *                  msg_ev - message id
 *  Changes       :
 *  Returns       : OK - message posted ok
 *
 ******************************************************************************/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

UBYTE ucos_wrap_easypost_enter(OS_EVENT *pevent,const char *func, ULONG line)
{

    UBYTE ucos_priority = OSGetTaskID();

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_EASYPOST;
    tTaskTable[ucos_priority].isInternalCallMade = 1;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;
    tTaskTable[ucos_priority].pevent = pevent;

    return ucos_priority;

}

void ucos_wrap_easypost_exit(OS_EVENT *pevent,UBYTE ucos_priority)
{

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_EASYPOST;
    tTaskTable[ucos_priority].isInternalCallMade = 0;
    tTaskTable[ucos_priority].pevent = pevent;
    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */



/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    OS_STATUS status;

    UBYTE ucos_priority = ucos_wrap_easypost_enter(pevent,"Unknown",0);

    status = OSQEasyPostEx (payload,  payload_size, pevent,
                                           source_id,  dest_id,  msg_ev);

    ucos_wrap_easypost_exit(pevent,ucos_priority);

    return status;
    
}/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */


OS_STATUS OSQEasyPost_dbg (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                UBYTE source_id, UBYTE dest_id, ULONG msg_ev,const char *func, ULONG line)
{
    OS_STATUS status;

    UBYTE ucos_priority = ucos_wrap_easypost_enter(pevent,func,line);

   status = OSQEasyPostEx (payload,  payload_size, pevent,
                                           source_id,  dest_id,   msg_ev);

    ucos_wrap_easypost_exit(pevent,ucos_priority);

    return status;
    
}

#define UCOS_FUNC_NAME(func) func##Ex

OS_STATUS UCOS_FUNC_NAME(OSQEasyPost)(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
#else

/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_STATUS status;
    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);

    status = QEasyPostMailbox(payload, payload_size, pevent, source_id,
                            dest_id,  msg_ev, NULL, 0);
    UCOS_EXIT("Status : %d ",status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OSQEasyPostDlyLoop
 *  Description   : This functions provides a quick way of posting messages a
 *                  specified number of times with a delay between posts
 *                  The function returns OK if the message was successfully
 *                  posted and OS_COULD_NOT_POST if all attempts failed
 *                  If no payload is required payload should be set to NULL
 *                  and payload_size set to 0.
 *
 *                  The payload should be put into a structure BEFORE calling
 *                  this routine and a pointer to the structure and its size
 *                  are then passed in as parameters to the function
 *
 *  Parameters    : *payload            - pointer to payload structure
 *                  payload_size        - sizeof payload structure
 *                  pevent              - the queue this event is to be sent to
 *                  source_id           - source of the event
 *                  dest_id             - destination of the event
 *                  msg_ev              - unique message id for event
 *                  delay               - delay (in ticks) between post attempts
 *                  attempts            - max post attempts (0 = until success)
 *  Changes       :
 *  Returns       : OK                  - message posted ok
 *                : OS_COULD_NOT_POST   - failed to post message
 ******************************************************************************/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */


OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size,
                             OS_EVENT *pevent,
                             UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                             USHORT delay, USHORT attempts)
{
    OS_STATUS status;
        
    UBYTE ucos_priority = ucos_wrap_easypost_enter(pevent,"Unknown",0);


    
    status = OSQEasyPostDlyLoopEx(payload,  payload_size,
                             pevent, source_id,  dest_id,  msg_ev,
                              delay,  attempts);

    ucos_wrap_easypost_exit(pevent,ucos_priority);
    
    return status;
}

/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_STATUS OSQEasyPostDlyLoop_dbg(void *payload, UBYTE payload_size,
                             OS_EVENT *pevent,
                             UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                             USHORT delay, USHORT attempts,const char *func, ULONG line)
{
    OS_STATUS status;
        
    UBYTE ucos_priority = ucos_wrap_easypost_enter(pevent,func,line);


    
    status = OSQEasyPostDlyLoopEx(payload,  payload_size,
                             pevent, source_id,  dest_id,  msg_ev,
                              delay,  attempts);

    ucos_wrap_easypost_exit(pevent,ucos_priority);
    
    return status;
}
OS_STATUS OSQEasyPostDlyLoopEx(void *payload, UBYTE payload_size,
                             OS_EVENT *pevent,
                             UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                             USHORT delay, USHORT attempts)
#else

/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size,
                             OS_EVENT *pevent,
                             UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                             USHORT delay, USHORT attempts)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_STATUS message_posted;
    BOOLEAN infinite = ((attempts == 0) ? TRUE : FALSE);

    UCOS_ENTRY(" ");

    if (delay < OS_DLY_LOOP_MIN_DELAY)
    {
        delay = OS_DLY_LOOP_MIN_DELAY;
    }

    do
    {
        message_posted = QEasyPostMailbox(payload, payload_size, pevent,
            source_id, dest_id, msg_ev,
            NULL, 0);
        if (message_posted != OK)
        {
            OSTimeDly(delay);
        }

    } while ((message_posted != OK) && ((infinite) || (--attempts != 0)));

    UCOS_EXIT("message_posted : %u ",message_posted);
    return (message_posted);
}


#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

UBYTE ucos_wrap_syncresponse_enter(OS_EVENT *pevent,const char *func, ULONG line)
{
    UBYTE ucos_priority = OSGetTaskID();

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_SYNCRESPONSE;
    tTaskTable[ucos_priority].isInternalCallMade = 1;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;
    tTaskTable[ucos_priority].pevent = pevent;

    return ucos_priority;

}

void ucos_wrap_syncresponse_exit(UBYTE ucos_priority)
{
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_EASYPOST;
    tTaskTable[ucos_priority].isInternalCallMade = 0;
    return;
}



/*******************************************************************************
 *
 *  Function Name : OSSyncResponse
 *  Description   : This function allows the a task to respond, with
 *                  optional payload data, to a task that has called
 *                  OSQEasyPostSync or OSQEasyPostSyncTimeout.
 *
 *                  The payload should be put into a structure BEFORE calling
 *                  this routine and a pointer to the structure and its size
 *                  are then passed in as parameters to the function
 *
 *  Parameters    : *payload            - pointer to payload structure
 *                  payload_size        - sizeof payload structure
 *                  pevent              - the queue this event is to be sent to
 *                  source_id           - source of the event
 *                  dest_id             - destination of the event
 *                  msg_ev              - unique message id for event
 *                  mb_count            - tag of sync mailbox generated when
 *                                        sending task made sync call.
 *  Changes       :
 *  Returns       : OK                  - if message posted ok
 ******************************************************************************/
 /* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count)

{
    OS_STATUS status;

    UBYTE priority = ucos_wrap_syncresponse_enter(pevent,"Unknown",0);

    status = OSSyncResponseEx(payload,  payload_size, pevent,
                                          source_id, dest_id,  msg_ev,
                                          mb_count);

    ucos_wrap_syncresponse_exit(priority);

    return status;

}
/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_STATUS OSSyncResponse_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count,const char *func, ULONG line)

{
    OS_STATUS status;

    UBYTE priority = ucos_wrap_syncresponse_enter(pevent,func,line);

    status = OSSyncResponseEx(payload,  payload_size, pevent,
                                          source_id, dest_id,  msg_ev,
                                          mb_count);

    ucos_wrap_syncresponse_exit(priority);

    return status;

}



OS_STATUS OSSyncResponseEx(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count)
#else



/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count)
#endif   /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    UBYTE           err;
    OSMsg           *msg;
    OS_STATUS       status = OS_NO_ERR;
    BOOLEAN         sender_still_waiting = FALSE;
    USHORT          i;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);

    OS_ENTER_CRITICAL();
    for(i = 0; i < OS_MAX_SYNC_MAILBOXES; i++)
    {
        if ((sync_mb[i].mb == pevent)
            && (sync_mb[i].used == TRUE)
            && (sync_mb[i].mb_count == mb_count))
        {
            sender_still_waiting = TRUE;
            break;
        }
    }
    OS_EXIT_CRITICAL();

    if (!sender_still_waiting)
    {
        status = OS_FAILURE;
    }
    else
    {
        if (payload == NULL)
        {
            payload_size = 0;
        }

        msg = OSGetMsgBuffer(payload_size, &err);
        if (err == OS_NO_ERR)
        {
            if (payload != NULL)
            {
                memcpy (msg->msg_pl, payload, payload_size);
            }

            if (OSMboxPost (pevent, msg, source_id, dest_id, msg_ev) != OS_NO_ERR)
            {
                OSFreeMsgBuffer (msg); /* couldn't post */
                status = OS_COULD_NOT_POST;
            }
        }
    }

    UCOS_EXIT("status : %u ",status);
    return (status);
}

/*******************************************************************************
 *  Description   : This function provides a simpler interface to the OSTaskCreate
 *                  function. The parameters are checked for validity, and then
 *                  OSTaskCreate called. Note that the supervisor stack space is
 *                  taken out of the single stack space presented by the caller.
 *
 *  Function Name : OSAddTask
 *
 *  Parameters    : *task               - pointer to function (code of task)
 *                  *priority           - priority of task
 *                  *stack_start        - pointer to start of array for stack
 *                  stack_size          - length of array in bytes
 *  Changes       :
 *  Returns       : OS_NO_ERR           - success
 *                  OS_PRIO_ERR         - Invalid task priority
 *                  OS_LENGTH_INVALID   - Not Enough Stack Space
 *                  OS_PRIO_EXIST       - Task of this priority already
 *********************************************************************************/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

void ucos_wrap_add_task_preliminary(char *tname,UBYTE ucos_priority,ULONG *stack_start,
                                                                                    USHORT stack_size)
{

    if (tname[0]=='*')
    {
        snprintf(tTaskTable[ucos_priority].task_name,TASK_NAME_LENGTH,"UnknownTask_%d",ucos_priority);
    }
    else
    {
        snprintf(tTaskTable[ucos_priority].task_name,TASK_NAME_LENGTH,"%s_%d",tname,ucos_priority);
    }
    tTaskTable[ucos_priority].ucos_priority = ucos_priority;
    tTaskTable[ucos_priority].pStackStart = stack_start;
    tTaskTable[ucos_priority].nStackSize = stack_size;
    tTaskTable[ucos_priority].pevent = NULL;
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;     //if a task pends wilfully 1. Poll 2. Critical Section 3. Sleep
    strncpy(tTaskTable[ucos_priority].last_caller,"No Call made",sizeof (tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = 0;
    tTaskTable[ucos_priority].isInternalCallMade = 0;
    tTaskTable[ucos_priority].last_accessed_time = 0;
    tTaskTable[ucos_priority].last_call =UCOS_WRAP_NO_CALL;
    return;
}

void ucos_wrap_add_pid_tid (UBYTE ucos_priority,pid_t process_id, ULONG  tid)
{
#if 0
    prctl(PR_SET_NAME, (unsigned long) tTaskTable[ucos_priority].task_name, 0, 0, 0);
#endif

    tTaskTable[ucos_priority].process_id = process_id;   
    tTaskTable[ucos_priority].tid = tid;

    return;
}

void ucos_wrap_add_posix_priority(UBYTE ucos_priority,int32_t posix_priority)
{
    tTaskTable[ucos_priority].posix_priority = posix_priority;
    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */

OS_STATUS OSAddTask ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size)
{

    ucos_wrap_add_task_preliminary(getTaskName(OSPrioTbl[priority]),priority,stack_start,stack_size);
    
    OS_STATUS retVal = OSAddTaskEx (task,priority,stack_start,stack_size);

    return retVal;
}

OS_STATUS OSAddTask_dbg ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size, char *task_name)
{

    ucos_wrap_add_task_preliminary(task_name,priority,stack_start,stack_size);
    
    OS_STATUS retVal = OSAddTaskEx (task,priority,stack_start,stack_size);

    return retVal;
}

OS_STATUS OSAddTaskEx ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSAddTask ( void (*task)(void *pd),
                      UBYTE priority,
                      ULONG *stack_start,
                      USHORT stack_size)
#endif    /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_STATUS retVal = OS_FAILURE;
    int result;
    pthread_t tid;
    pthread_attr_t attr;
    struct sched_param schedParam;
    int tablePrio = 0;
    TASKDATA *ptd;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(task != NULL);

    if (task != NULL)
    {
		if (gTaskIdLUT[priority].x == -1)
        {
            result = pthread_attr_init(&attr);
            DBG_ASSERT_ERRNO(result == 0);
#ifndef _ICC
            /* FIXME: ifdef'd whilst Sentrex does not implement pthread_attr_getschedparam */
            result = pthread_attr_getschedparam(&attr, &schedParam);
            DBG_ASSERT_ERRNO(result == 0);
#endif /* _ICC */

            /* NOTE: pthread_attr_setschedpolicy() is not in POSIX subset */
            pthread_attr_setschedpolicy(&attr, fSchedPolicy);

            tablePrio = 132;

#ifndef  UCOS_CONFIG_PRIORITY_MODEL_TABLE
            if(tablePrio <= HIGHEST_LOW_PRIO)
            {
                schedParam.sched_priority = fPrioMin + (tablePrio - MIN_TABLE_PRIO);
            }
            else
            {
                schedParam.sched_priority = fPrioMax - (MAX_TABLE_PRIO - tablePrio);
            }
#else
            if(((tablePrio >= (fPrioMin + 9)) &&  (tablePrio <= (fPrioMin + 15))) 
                || ((tablePrio >= (fPrioMax -7))))
            {
                UCOS_ERROR("OSAddTask() - Posix Priority error (priority = %d), MW Priority overlapping with driver priority", tablePrio);
            }
            schedParam.sched_priority = tablePrio;
#endif
            result = pthread_attr_setschedparam(&attr, &schedParam);
            DBG_ASSERT_ERRNO(result == 0);

#ifndef STBS
            if(stack_size < PTHREAD_STACK_MIN)
            {
                stack_size = PTHREAD_STACK_MIN;
            }
            result = pthread_attr_setstacksize(&attr, stack_size);
            DBG_ASSERT_ERRNO(result == 0);
#endif /* !STBS */

            ptd = (TASKDATA *)MALLOC(sizeof(TASKDATA));
            ptd->fn = task;
            ptd->ucos_priority=priority;  

            result = pthread_attr_setinheritsched(&attr,PTHREAD_EXPLICIT_SCHED);
            DBG_ASSERT_ERRNO(result == 0);
            
#ifndef STBS
            result = pthread_attr_setguardsize( &attr,0 );//size_t guardsize);
            DBG_ASSERT_ERRNO(result == 0);
#endif

            /* Enter critical as new task may call OSGetTaskID() immediately, and we can only
               set taskID after the thread has been created */
            OS_ENTER_CRITICAL();

            if (pthread_create(&tid, &attr, StartTask, ptd) == 0)
            {
                /* Store the pthread tid in the LUT so we can retrieve ucos task ID */
                gTaskIdLUT[priority] = tid;

                OS_EXIT_CRITICAL();

                UCOS_DBG_HIGH("  New thread created with ucos prio = %i, POSIX prio = %i",
                    priority, schedParam.sched_priority);
                retVal = OS_NO_ERR;
            }
            else
            {
                OS_EXIT_CRITICAL();
                UCOS_ERROR("pthread_create() failed with errno = %i", errno);
            }
            pthread_attr_destroy(&attr);
        }
        else
        {
            UCOS_ERROR("OSAddTask() - Priority error (priority = %i)", priority);
            retVal = OS_PRIO_ERR;
        }
    }

    QCUcosTaskPrioCheck[priority]++;

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    ucos_wrap_add_posix_priority(priority,tablePrio); /* Here tableprio is the posix priority */
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */

    UCOS_EXIT("status : %u ",retVal);

    return retVal;
}

/*******************************************************************************
 *  Description   : This function provides a facility to post a message to a queue.
 *                  It differs from the standard OSQPost in that the message is
 *                  copied into a buffer first. This relieves the caller of the
 *                  need to wait until the reipient has dealt with the message
 *                  before continuing. The message is specified by the payload and
 *                  event parameters.
 *
 *  Function Name : OSQPostPayload
 *
 *  Parameters    : *OS_EVENT           - pointer to os queue
 *                  event               -
 *                  *payload            - pointer to payload data
 *                  payload_size        - size
 *  Changes       :
 *  Returns       :
 *********************************************************************************/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

void ucos_wrap_postpayload(OS_EVENT *pevent,const char *func, ULONG line)
{
    queue_table_t  *queue;
    USHORT queue_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    queue = &tQTable[queue_index];

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_POSTPAYLOAD;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;
    tTaskTable[ucos_priority].pevent = pevent;

    return;

}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */


OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size)

{
    OS_STATUS status = OSQPostPayloadEx( pevent,  event, payload,payload_size);

    ucos_wrap_postpayload(pevent,"Unknown",0);

    return status;

}
/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_STATUS OSQPostPayload_dbg(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size,const char *func,ULONG line)

{
    OS_STATUS status = OSQPostPayloadEx( pevent,  event, payload,payload_size);

    ucos_wrap_postpayload(pevent,func,line);

    return status;

}


OS_STATUS OSQPostPayloadEx(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size)

#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OS_Q        *pq     = NULL;
    OSMsg       *msg    = NULL;
    OS_STATUS   retVal  = OS_NO_ERR;
    UBYTE       err;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);

    if (payload == NULL)
    {
        payload_size = 0;
    }

    msg = OSGetMsgBuffer(payload_size, &err);
    if (err == OS_NO_ERR)
    {
        memcpy (msg->msg_pl, payload, payload_size);
        msg->msg_len = payload_size;
        msg->msg_ev = event;

        pq = pevent->OSEventPtr;                     /* Point to queue control block                       */

        OS_Q_PROTECT_MUTEX_LOCK(&pq->protMtx);
        if (pq->OSQEntries >= pq->OSQSize)           /* Make sure queue is not full                        */
        {
            retVal = OS_Q_FULL;
        }
        else
        {
            /* Lock Q specific sem to Add message to Q */

            *pq->OSQIn++ = msg;                      /* Insert message into queue                          */
            pq->OSQEntries++;                        /* Update the number of entries in the queue          */
            if (pq->OSQIn == pq->OSQEnd)
            {
                /* Wrap IN pointer if we are at the end of the queue  */
                pq->OSQIn = pq->OSQStart;
            }
        pthread_cond_signal( &(pq->condWt));

#if 0
            if (sem_post(&pq->eventSem) == -1)
            {
                UCOS_ERROR("OSQPostPayload() - sem_post() failed with errno = %i", errno);
                retVal = OS_Q_FULL;
            }
#endif
        }
        OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);
    }

    if (retVal != OS_NO_ERR)
    {
        UCOS_ERROR("Failed to post payload to queue");
        OSFreeMsgBuffer(msg);                /* couldn't post */
    }

    UCOS_EXIT("status : %u ",retVal);
    return (retVal);
}

/*******************************************************************************
 *  Description   : This function provides a facility to put the caller into a wait
 *                  state pending receipt of a queued message.
 *                  It differs from the standard OSQPend in that the message received
 *                  is copied from the queued pointer into the callers buffer, and the sent
 *                  message buffer is free'ed. See OSQPostPayload
 *
 *  Function Name : OSQPendPayload
 *
 *  Parameters    : *OS_EVENT           - pointer to os queue
 *                  event               -
 *                  *payload            - pointer to payload data
 *                  payload_size        - size
 *                  timeout             - timeout in clicks
 *  Changes       :
 *  Returns       :
 *********************************************************************************/
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

UBYTE ucos_wrap_queuepend_payload_enter(OS_EVENT *pevent,const char *func,ULONG line)
{
    queue_table_t  *queue;
    USHORT queue_index = pevent->OSEventIndex;

    UBYTE ucos_priority = OSGetTaskID();

    queue = &tQTable[queue_index];

    if (queue->pending_task_count < MAX_NB_PENDING_TASKS_QUEUE) 
    {
        queue->pending_task_list[queue->pending_task_count] = ucos_priority;
    }

    queue->pending_task_count++;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_PENDPAYLOAD;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;

    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_PAYLOAD_QUEUE;
    tTaskTable[ucos_priority].pevent = pevent;
    

    return ucos_priority;
   
}


void ucos_wrap_queuepend_payload_exit(OS_EVENT *pevent,UBYTE ucos_priority)
{
    int idx = 0;
    queue_table_t  *queue = &tQTable[pevent->OSEventIndex];
    int limit = UCOS_WRAP_MIN(queue->pending_task_count,MAX_NB_PENDING_TASKS_QUEUE);
    
    for(idx =0;(idx < limit)&& (queue->pending_task_list[idx] != ucos_priority);idx++)
    {
        /* Intentionally left blank */
    }

    for(;idx<limit-1;idx++)
    {
        queue->pending_task_list[idx] = queue->pending_task_list[idx+1];
    }

    queue->pending_task_count--;
    
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();

    return;
}
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */

OS_STATUS OSQPendPayload(OS_EVENT *pevent, ULONG *event,
                         OS_PAYLOAD *payload, USHORT *payload_size,
                         USHORT timeout)

{
    OS_STATUS status;

    UBYTE priority = ucos_wrap_queuepend_payload_enter(pevent,"Unknown",0);
    
    status = OSQPendPayloadEx(pevent, event,payload, payload_size,timeout);

    ucos_wrap_queuepend_payload_exit(pevent, priority);

    return status;

}


/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
OS_STATUS OSQPendPayload_dbg(OS_EVENT *pevent, ULONG *event,
                         OS_PAYLOAD *payload, USHORT *payload_size,
                         USHORT timeout,const char *func, ULONG line)

{
    OS_STATUS status;

    UBYTE priority = ucos_wrap_queuepend_payload_enter(pevent,func,line);
    
    status = OSQPendPayloadEx(pevent, event,payload, payload_size,timeout);

    ucos_wrap_queuepend_payload_exit(pevent, priority);

    return status;

}

OS_STATUS OSQPendPayloadEx(OS_EVENT *pevent, ULONG *event,
                         OS_PAYLOAD *payload, USHORT *payload_size,
                         USHORT timeout)

#else

/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
OS_STATUS OSQPendPayload(OS_EVENT *pevent, ULONG *event,
                         OS_PAYLOAD *payload, USHORT *payload_size,
                         USHORT timeout)
#endif   /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
    OSMsg           *msg    = NULL;
    OS_Q            *pq     = NULL;
    OS_STATUS       err     = OS_NO_ERR;
    struct timespec abs_timeout;
    int err_val = 0;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(event != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);
    DBG_ASSERT(payload != NULL);
    DBG_ASSERT(payload_size != NULL);

    pq = pevent->OSEventPtr;
   OS_Q_PROTECT_MUTEX_LOCK(&pq->protMtx);

    if(pq->OSQEntries==0)
    {
        if(timeout !=0)
        {
            GetAbstimeFromTimeout(timeout, &abs_timeout);
            err_val = pthread_cond_timedwait( &(pq->condWt), &(pq->protMtx), &abs_timeout);
            if (err_val != 0)
            {
                /* Common for these errors - ETIMEDOUT, EINVAL, EPERM */
                OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);
                UCOS_ERROR("pthread_cond_timedwait timed out Error : %d",err_val);
                err = OS_TIMEOUT;
                return err; 
            }
        }
        else
        {
            pthread_cond_wait( &(pq->condWt), &(pq->protMtx));
        }

    }
    msg = *pq->OSQOut++;
    pq->OSQEntries--;
    if (pq->OSQOut == pq->OSQEnd)
    {
        pq->OSQOut = pq->OSQStart;
    }

    OS_Q_PROTECT_MUTEX_UNLOCK(&pq->protMtx);
    err = OS_NO_ERR;
    *event = msg->msg_ev;
    memcpy (payload, msg->msg_pl, msg->msg_len);
    *payload_size = msg->msg_len;
    OSFreeMsgBuffer (msg);

    UCOS_EXIT("status : %u ",err);
    return (err);
}


/*******************************************************************************
 *  Description   : This function provides a facility to post a message to a mailbox.
 *                  It differs from the standard OSMboxPost in that the message is
 *                  copied into a buffer first. This relieves the caller of the
 *                  need to wait until the recipient has dealt with the message
 *                  before continuing. The message is specified by the payload and
 *                  event parameters.
 *
 *  Function Name : OSMboxPostPayload
 *
 *  Parameters    : *pevent             - pointer to mailbox event
 *                  event               -
 *                  *payload            - pointer to payload data
 *                  payload_size        - size
 *  Changes       :
 *  Returns       :
 *********************************************************************************/
OS_STATUS OSMboxPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                            USHORT payload_size)
{
    OS_STATUS   retVal;
    UBYTE       err;
    OSMsg       *msg;
    OS_Mbox     *mb;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);

    if (payload == NULL)
    {
        payload_size = 0;
    }

    msg = OSGetMsgBuffer(payload_size, &err);
    if (err == OS_NO_ERR)
    {
        memcpy (msg->msg_pl, payload, payload_size);
        msg->msg_len = payload_size;
        msg->msg_ev = event;

        OS_ENTER_CRITICAL();

        mb = (OS_Mbox*)pevent->OSEventPtr;

        /* Make sure mailbox doesn't already contain a msg */
        if (mb->msg != (void *)0)
        {
            OSFreeMsgBuffer (msg);                /* couldn't post */
            retVal = OS_MBOX_FULL;
        }
        else
        {
            /* Place message in mailbox */
            mb->msg = msg;

            if (sem_post(&mb->mbSem) == -1)
            {
                UCOS_ERROR("OSMboxPost() - sem_post() failed with errno = %i", errno);
                retVal = OS_MBOX_FULL;
            }
        }
        OS_EXIT_CRITICAL();
    }

    UCOS_EXIT("status : %u ",retVal);
    return (retVal);
}

/*******************************************************************************
 *  Description   : This function provides a facility to put the caller into a wait
 *                  state pending receipt of a mailbox message.
 *                  It differs from the standard OSMboxPend in that the message received
 *                  is copied from the mailbox pointer into the callers buffer, and the sent
 *                  message buffer is free'ed. See OSMboxPostPayload
 *
 *  Function Name : OSMboxPendPayload
 *
 *  Parameters    : *pevent             - pointer to os queue
 *                  event               -
 *                  *payload            - pointer to payload data
 *                  payload_size        - size
 *                  timeout             - timeout in clicks
 *  Changes       :
 *  Returns       :
 *********************************************************************************/
OS_STATUS OSMboxPendPayload(OS_EVENT *pevent, ULONG *event,
                            OS_PAYLOAD *payload, USHORT *payload_size,
                            USHORT timeout)
{
    OS_STATUS       retVal;
    OSMsg           *msg;
    OS_Mbox         *mb;
    struct timespec abs_timeout;
    int             result      = 0;
    int             errorNumber;

    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(pevent != NULL);
    DBG_ASSERT(pevent->OSEventPtr != NULL);
    DBG_ASSERT(payload != NULL);
    DBG_ASSERT(payload_size != NULL);

    OS_ENTER_CRITICAL();
    mb = (OS_Mbox*)pevent->OSEventPtr;
    OS_EXIT_CRITICAL();

    if (timeout != 0)
    {
        GetAbstimeFromTimeout(timeout, &abs_timeout);
        result = safe_sem_timedwait(&mb->mbSem, &abs_timeout);
    }
    else
    {
        result = safe_sem_wait(&mb->mbSem);
    }

    if (result == 0)
    {
        OS_ENTER_CRITICAL();
        msg             = mb->msg;
        mb->msg  = (void *)0; /* Clear the mailbox                             */
        OS_EXIT_CRITICAL();

        retVal = OS_NO_ERR;
    }
    else
    {
        errorNumber = errno;
        if(errorNumber != ETIMEDOUT)
        {
            UCOS_ERROR("OSMboxPend() - sem_wait/timedwait() failed with errno = %i", errorNumber);
        }
        retVal = OS_TIMEOUT;
    }

    /* We have got something back ?? */
    if (retVal == OS_NO_ERR)
    {
        *event = msg->msg_ev;
        memcpy (payload, msg->msg_pl, msg->msg_len);
        *payload_size = msg->msg_len;
        OSFreeMsgBuffer (msg);
    }

    UCOS_EXIT("status : %u ",retVal);
    return (retVal);
}

/*
*********************************************************************************************************
*                                              MACRO Functions
*********************************************************************************************************
*/

#define CRTICAL_THRU_BUMPUP
#ifdef CRTICAL_THRU_BUMPUP
static int ThreadPrio;
static pthread_t threadID;
#endif /* CRTICAL_THRU_BUMPUP */

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT


UBYTE ucos_wrap_entercritical_entry(const char *func,ULONG line)
{
    UBYTE ucos_priority = OSGetTaskID();

    if (tCriticalSection.pending_task_count < MAX_NB_PENDING_TASKS_CRITICAL_SECTION) 
    {
        tCriticalSection.pending_task_list[tCriticalSection.pending_task_count] = ucos_priority;
    }

    tCriticalSection.pending_task_count++;

    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_ENTERCRITICAL;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;

    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_CRITICALSECTION;
    tTaskTable[ucos_priority].pevent = NULL;

    return ucos_priority;
   
}

void ucos_wrap_entercritical_exit (UBYTE ucos_priority)
{
    int idx = 0;
    int limit = UCOS_WRAP_MIN(tCriticalSection.pending_task_count,MAX_NB_PENDING_TASKS_CRITICAL_SECTION);
    
    for(idx =0;(idx < limit)&& (tCriticalSection.pending_task_list[idx] != ucos_priority);idx++)
    {
        /* Intentionally left blank */
    }

    for(;idx<limit-1;idx++)
    {
        tCriticalSection.pending_task_list[idx] = tCriticalSection.pending_task_list[idx+1];
    }

    tCriticalSection.acquired_task = ucos_priority;
    tCriticalSection.pending_task_count--;
    
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    return;

}
/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */


void OSEnterCritical(void)
{
    UBYTE ucos_priority = ucos_wrap_entercritical_entry ("Unknown",0);
    
    OSEnterCriticalEx();

    ucos_wrap_entercritical_exit (ucos_priority);

    return;
}

/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
void OSEnterCritical_dbg(const char *func, ULONG line)
{
    UBYTE ucos_priority = ucos_wrap_entercritical_entry (func,line);
    
    OSEnterCriticalEx();

    ucos_wrap_entercritical_exit (ucos_priority);

    return;
}

void OSEnterCriticalEx(void)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
void OSEnterCritical(void)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{
#ifndef CRTICAL_THRU_BUMPUP
    pthread_mutex_lock(&Global_Mutex);
#else /* CRTICAL_THRU_BUMPUP */

#ifdef STBS
    int policy = SCHED_RR;
#endif

    struct sched_param paramHigh;

#ifndef UCOS_OPT_USE_PTHREAD_SPECIFIC
    int delta_tid;
    int ucos_priority;
#else
    BOOLEAN found = FALSE;
    UBYTE *pucos_priority=NULL;
    int i;
#endif

    DBG_ASSERT(OSInitialised >= 1);


    pthread_mutex_lock(&Global_Mutex);
    threadID = pthread_self();
    
#ifdef STBS
       pthread_getschedparam(threadID, &policy, &paramHigh);
       ThreadPrio = paramHigh.sched_priority;
#else
#ifdef UCOS_OPT_USE_PTHREAD_SPECIFIC

    /*get the ucos_priority through thread specific data*/
    pucos_priority= (UBYTE *) pthread_getspecific(ucosPriorityKey);
        
    if(pucos_priority == NULL)
    {
         UCOS_ERROR("pthread_getspecific failed errno = %d  seaching in the table ",errno);    
         /*if pthread_getspecific  fails then search in the table to  find task id */
        for (i = 0; i < OS_MAX_TASKS; i++)
        {
            if (gTaskIdLUT[i] == threadID)
            {
                    found  = TRUE;
                    break;
            }
        }
        
#ifdef UCOS_INTERFACE_EXTENSION
        if (found == FALSE) 
        {
            for (i = OS_MAX_TASKS; i < OS_MAX_TASKS_EXTN; i++)
            {
                if (gTaskIdLUT[i] == threadID)
                {
                    found  = TRUE;
                    /* Fetch the UCos priority value */
                    i = gExtnOSPrioTbl[i - OS_MAX_TASKS];
                    break;
                }
            }
        }
#endif /*UCOS_INTERFACE_EXTENSION*/

        /*Venkat: Task id for CoreMain*/
        if (found == FALSE) 
        {
               UCOS_ERROR("Unable to find  threadID= %ld in the table gTaskIdLUT ",threadID);
               //  DBG_ASSERT(found!=FALSE);
        }
        else
        {
            ThreadPrio =OSPrioTbl[i];
        }
            
    }
    else
    {   
        /*ucos_priority is the index to get the posix priority from OSPrioTbl*/
        ThreadPrio=OSPrioTbl[*pucos_priority];
    }
#else 
    {
        
        delta_tid = GETTID() - main_tid;
        /*Enable below debug and/or condition check only if needed, (for debugging purpose) */
#ifdef UCOS_DEBUG_TID    
        UCOS_DBG_LOW("  delta_tid = %d", delta_tid);
    
        if((delta_tid >= MAX_TIDS) || (delta_tid < 0))
        {
            UCOS_ERROR("delta_tid is greater than MAX_TIDS, main_tid : 0x%x  delta_tid : 0x%x ",main_tid,delta_tid);
            DBG_ASSERT_ERRNO(0);
            
        }
#endif  
        ucos_priority = tid_list[delta_tid];
        ThreadPrio = OSPrioTbl[ucos_priority];  
   
    }
#endif /* UCOS_OPT_USE_PTHREAD_SPECIFIC */
#endif



    paramHigh.sched_priority = fPrioMax; /*The highest priority*/
    UCOS_DBG_LOW(" ThreadPrio = %d , Highest priority = %d ", ThreadPrio,paramHigh.sched_priority);
	
#ifdef STBS
	sched_setscheduler(threadID.x, SCHED_RR);
#else
    pthread_setschedparam(threadID, SCHED_RR, &paramHigh);
#endif
    UCOS_EXIT(" ");
    return;
#endif  /* CRTICAL_THRU_BUMPUP */
}

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT



void ucos_wrap_exitcritical(const char *func,ULONG line)
{
    UBYTE ucos_priority = OSGetTaskID();
    tCriticalSection.acquired_task = -1;
    tCriticalSection.released_task = ucos_priority;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_ENTERCRITICAL;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    tTaskTable[ucos_priority].last_caller_line = line;
    return;
}

/* When the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is enabled, all calls made from precompiled libraries invoke this function */



void OSExitCritical(void)
{

    ucos_wrap_exitcritical("Unknown",0);
    
    OSExitCriticalEx();

    return;

}
/* All source code compiled with the FD UCOS_WRAP_DBG_RESOURCE_SNAPSHOT will use this function */
void OSExitCritical_dbg(const char *func, ULONG line)
{

    ucos_wrap_exitcritical(func,line);
    
    OSExitCriticalEx();

    return;

}

void OSExitCriticalEx(void)
#else
/* This function will be used if UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is disabled*/
void OSExitCritical(void)
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */
{

    
#ifndef CRTICAL_THRU_BUMPUP
	UCOS_ENTRY(" ");
    pthread_mutex_unlock(&Global_Mutex);
#else /* CRTICAL_THRU_BUMPUP */

    struct sched_param paramHigh;
	
	UCOS_ENTRY(" ");
	
    DBG_ASSERT(OSInitialised >= 1);
    paramHigh.sched_priority = ThreadPrio;
    UCOS_DBG_LOW(" ThreadPrio = %d",  paramHigh.sched_priority);

#ifdef STBS
	sched_setscheduler(threadID.x, SCHED_RR);
#else
    pthread_setschedparam(threadID, SCHED_RR, &paramHigh);
#endif

    pthread_mutex_unlock(&Global_Mutex);

#endif  /* CRTICAL_THRU_BUMPUP */


    UCOS_EXIT(" ");
    return;
}

/* *********************************************************************** */

/*
 *******************************************************************************
 *                     Debug Support Functions
 *******************************************************************************
 */

ULONG OSDebugTaskCountForPriority( USHORT priority )
{
    if ( priority < OS_MAX_TASKS )
    {
        return QCUcosTaskPrioCheck[priority];
    }
    else
    {
        return 0xffff;
    }
}

ULONG OSDebugGetSemaphoreCount(void)
{
    return QCSemCount;
}

ULONG OSDebugGetMessageQueueCount(void)
{
    return QCQueueCount;
}

ULONG OSDebugGetMailBoxCount(void)
{
    return QCMboxCount;
}

OS_STATUS OSQGetQueueEntryCount(OS_EVENT *pevent, UBYTE  *event_count)
{
     OS_STATUS       retVal = OS_FAILURE;
     OS_Q *pq;
     if (pevent != NULL)
     {
         pq = pevent->OSEventPtr;
         if (pq != NULL)
         {
              *event_count = pq->OSQEntries;
              retVal = OS_NO_ERR;
         }

     }

 return retVal;
}



#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

/* This API is used to get the statistics collected by the snapshot tool */

void OSGetStatus (unsigned int item_state,unsigned int display_type)
{
    const char *out_file_name = UCOS_WRAP_PROFILER_OUTPUT_FILE;
    int file_handle = -1;
    char buff[512];
    unsigned int buffer_size = 1024;

    if (display_type & OS_DISPLAY_FILE)
    {
        file_handle = open( out_file_name, O_WRONLY |O_CREAT );
        DBG_ASSERT(file_handle > 0);
    
        if( fchmod( file_handle, S_IRWXO ) != 0 )
        {
            perror("\n fchmod ");
        }
        lseek( file_handle, 0, SEEK_END );
    }
    if (item_state & OS_TASK_STATE)
    {
        display_task_state(buff,buffer_size,display_type,file_handle,NULL);
    }
    if (item_state & OS_SEMAPHORE)
    {
        display_pending_semaphore(buff,buffer_size,display_type,file_handle,NULL);
    }
    if (item_state & OS_QUEUE)
    {
        display_queue_list(buff,buffer_size,display_type,file_handle,NULL);
    }
    if (item_state & OS_MBOX)
    {
        display_pending_mbox(buff,buffer_size,display_type,file_handle,NULL);
    }
    if (item_state & OS_CRITICAL_SECTION)
    {
        display_crc_data(buff,buffer_size,display_type,file_handle,NULL);
    }
    if (item_state & OS_MSG_BUFFER_STATUS)
    {
        display_msgbuffer_status(buff,buffer_size,display_type,file_handle,"large");
        display_msgbuffer_status(buff,buffer_size,display_type,file_handle,"small");
    }
    if (item_state & OS_TOP_CMD)
    {
        ShowProcesses (buff,buffer_size,display_type,file_handle);
    }

    if (display_type & OS_DISPLAY_FILE)
    {
        close(file_handle);
    }

    return;
}

#ifdef SHIM_2_0_DEBUG

void ucos_register_proc_handlers(void)
{
    int idx = 0;
    PROC_REGISTRY *p = ucos_proc_entry ;

    for (idx = 0;idx<sizeof(ucos_proc_entry)/sizeof (PROC_REGISTRY); idx++)
    {
        /* Register with the proc interface an handler to display the list of tasks created in the system */  
        if (proc_register_hndlr(p) != 0)
        {
            UCOS_ERROR("Proc handler registering failed");
        }
        p++;
    }
    return;
}


static void task_list_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) 
{
    display_task_state(buf,buffer_size,OS_PROC_HANDLER,-1,arglist);
    return;
}

static void  sem_pend_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) 
{
    display_pending_semaphore(buf,buffer_size,OS_PROC_HANDLER,-1,arglist);
    return;
}

static void  queue_list_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) 
{
    display_queue_list(buf,buffer_size,OS_PROC_HANDLER,-1,arglist);
    return;
}

static void  mbox_list_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) 
{
    display_pending_mbox(buf,buffer_size,OS_PROC_HANDLER,-1,arglist);
    return;
}

static void critical_region_count_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist) 
{
    display_crc_data(buf,buffer_size,OS_PROC_HANDLER,-1,arglist);
    return;
}

static void displayMessageBufferStatus_proc_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    display_msgbuffer_status(buf,buffer_size,OS_PROC_HANDLER,-1,arglist);

    return;
}

#endif

static void display_task_state(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist)
{
    const int num_tsk   = sizeof(tTaskTable)/sizeof(tTaskTable[0]);
    unsigned int idx  = 0;
    unsigned int buf_len = 0;



    buf_len += sprintf(buf, "\n-----TASK STATUS : %lu -----\n",ucos_get_current_time_in_seconds());
    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
    
    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(buf+buf_len,"\t This will return the list of tasks created in the system with the following information. \n");
               buf_len += sprintf(buf+buf_len,"\t ---------------------------------------------------------------------------------------- \n");
               buf_len += sprintf(buf+buf_len,"\t pid - process id. \n");
               buf_len += sprintf(buf+buf_len,"\t Name - Name of the task. For tasks created from verifier library and media streamer actual task names will not be printed. \n");
               buf_len += sprintf(buf+buf_len,"\t ucos_priority - ucos priority of the task. This will be mapped to posix priority. \n");
               buf_len += sprintf(buf+buf_len,"\t posix_priority - posix priority with which the task is currently running. \n");
        }
        else
        {
               buf_len += sprintf(buf+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);                            
               buf_len += sprintf(buf+buf_len,"\t Valid arguments: help\n");                              
        }
    }
    else
    {

        buf_len += sprintf(buf+buf_len, "\n SNo%15sName%18sUP%4sPP%6sStatus%9sLAT%5sLast Ucos Call%6sLast Accessed Event\n"," "," "," "," "," "," "," ");
        DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
        
        for( idx = 0; idx < num_tsk; idx++ )
        {
            if( tTaskTable[idx].task_name[0] != '\0' )
            {
                buf_len += sprintf(buf+buf_len, "%3d%30s%4s%3d%3s%3d%3s", 
                    idx, tTaskTable[idx].task_name," ",tTaskTable[idx].ucos_priority," ",(unsigned int)tTaskTable[idx].posix_priority," ");
                switch( tTaskTable[idx].pending_reason)
                {
                    case UCOS_WRAP_TASK_PEND_POLL:
                        buf_len += sprintf(buf+buf_len,"%12s","POLL");
                        break;
                    case UCOS_WRAP_TASK_PEND_CRITICALSECTION:
                        buf_len += sprintf(buf+buf_len, "%12s","CRIT SECT");
                        break;
                    case UCOS_WRAP_TASK_PEND_DELAY :
                        buf_len += sprintf(buf+buf_len, "%12s","SLEEP");
                        break;
                    case UCOS_WRAP_TASK_PEND_NONE:
                        buf_len += sprintf(buf+buf_len, "%12s","OTHER");
                        break;
                    case UCOS_WRAP_TASK_PEND_SEM :
                        buf_len += sprintf(buf+buf_len, "%12s","SEMAPHORE");
                        break;
                    case UCOS_WRAP_TASK_PEND_QUEUE:
                        buf_len += sprintf(buf+buf_len, "%12s","QUEUE");
                        break;
                    case UCOS_WRAP_TASK_PEND_MBOX:
                        buf_len += sprintf(buf+buf_len, "%12s","MBOX");
                        break;
                    case UCOS_WRAP_TASK_PEND_PAYLOAD_QUEUE:
                        buf_len += sprintf(buf+buf_len, "%12s","PayloadQueue");
                        break;
                    default:
                        buf_len += sprintf(buf+buf_len, "%12s","UNKNOWN");
                        break;
                }

                buf_len += sprintf(buf+buf_len, "%6s%8lu%4s%13s%7s%s\n",
                                " ",tTaskTable[idx].last_accessed_time," ",ucos_call_strings[tTaskTable[idx].last_call]," ",ucos_get_event_name(tTaskTable[idx].pevent));

                DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
            }
        }

        buf_len += sprintf(buf+buf_len, "\n------------------- Task status remaining --------------------------\n");
        buf_len += sprintf(buf+buf_len, "\n SNo%15sName%20sPID%11sTID%10sLast Caller\n"," "," "," "," ");
        DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);

        for( idx = 0; idx < num_tsk; idx++ )
        {
            if( tTaskTable[idx].task_name[0] != '\0' )
            {
                buf_len += sprintf(buf+buf_len, "%3d%5s%30s%4s%8x%6s%8lx%6s%s_%lu\n",idx," ",tTaskTable[idx].task_name," ",tTaskTable[idx].process_id," ",
                    tTaskTable[idx].tid," ",tTaskTable[idx].last_caller,tTaskTable[idx].last_caller_line);
                DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
            }
        }
    }
    /* Assert if we have overwritten the buffer than the available length */    
    DBG_ASSERT(buf_len <= buffer_size);
}

static void display_pending_semaphore(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist)
{
    unsigned int idx  = 0;
    unsigned int buf_len = 0;
    const int num_sem   = sizeof(tSemTable)/sizeof(tSemTable[0]);
    unsigned int jdx = 0;
    sem_table_t *pLoc = NULL;
    unsigned int max_limit = 0;

    buf_len += sprintf(buf + buf_len, "\n-----SEMAPHORES : %lu -----\n",ucos_get_current_time_in_seconds());
    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
    
    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
            buf_len += sprintf(buf+buf_len,"\t This will display the status of the semaphores . \n");               
            buf_len += sprintf(buf+buf_len,"\t ---------------------------------------------------------------------------------------- \n");               
            buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/no arguments]. Displays the status of semaphores and the task pending on them\n");
        }
        else
        {
            buf_len += sprintf(buf+buf_len,"\t Invalid arguments passed. (%s)\n",arglist);                            
            buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/no arguments]. Displays the status of semaphores and the task pending on them\n");
        }
    }
    else
    {
        buf_len += sprintf(buf + buf_len, " S.No%20sName%34sStatus%12sAcquired Task%17sReleased task%15s Pending tasks"," "," "," "," "," ");  
        DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
        
        for( idx = 0; idx < num_sem; idx++)
        {
            pLoc = &(tSemTable[idx]);

            if( pLoc->sem_name[0] != '\0' )
            {
                buf_len += sprintf(buf + buf_len, "\n%3d%50s%2s%10s_%d%30s%4s%30s%4s", 
                    idx, 
                    pLoc->sem_name, " ",
                    (pLoc->pending_task_count == 0) ? "NON-BLOCK":"BLOCK",pLoc->pending_task_count,
                    (pLoc->acquired_task == -1) ? "NONE": tTaskTable[pLoc->acquired_task].task_name," ",
                    (pLoc->released_task == -1) ? "NONE": tTaskTable[pLoc->released_task].task_name," ");

                max_limit = UCOS_WRAP_MIN(pLoc->pending_task_count, MAX_NB_PENDING_TASKS_SEM);
                
                for( jdx = 0;  jdx <max_limit; jdx ++)
                {
                    if ((buf_len + 200) < buffer_size)
                    {
                        buf_len += sprintf(buf + buf_len, "%s,",tTaskTable[pLoc->pending_task_list[jdx]].task_name);
                    }
                }
                DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);

            }
        }
    }
    DBG_ASSERT(buf_len <= buffer_size);
}



static void display_pending_mbox(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist)
{
    unsigned int idx  = 0;
    unsigned int buf_len = 0;
    const int num_sem   = sizeof(tMboxTable)/sizeof(tMboxTable[0]);
    unsigned int jdx = 0;
    mbox_table_t *pLoc = NULL;

    unsigned int max_limit = 0;

    buf_len += sprintf(buf + buf_len, "\n-----MBOX : %lu -----\n",ucos_get_current_time_in_seconds());
    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
    
    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
            buf_len += sprintf(buf+buf_len,"\t This will display the status of the Mbox . \n");               
            buf_len += sprintf(buf+buf_len,"\t ---------------------------------------------------------------------------------------- \n");               
            buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/no arguments]. Displays the status of Mbox and the task pending on them\n");
        }
        else
        {
            buf_len += sprintf(buf+buf_len,"\t Invalid arguments passed. (%s)\n",arglist);                            
            buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/no arguments]. Displays the status of mbox and the task pending on them\n");
        }
    }
    else
    {
        buf_len += sprintf(buf + buf_len, " S.No%15sName%17sStatus%12sAcquired Task%17sReleased task%15s Pending tasks"," "," "," "," "," ");  
        DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
        
        for( idx = 0; idx < num_sem; idx++)
        {
            pLoc = &(tMboxTable[idx]);

            if( pLoc->mbox_name[0] != '\0' )
            {
                buf_len += sprintf(buf + buf_len, "\n%3d%30s%4s%10s_%d%3s%30s%4s%30s%10s", 
                    idx, pLoc->mbox_name," ", ((pLoc->pending_task_count == 0) ? "NON-BLOCK":"BLOCK"),pLoc->pending_task_count," ",
                   ( (pLoc->acquired_task == -1) ? "NONE": tTaskTable[pLoc->acquired_task].task_name)," ",
                    ((pLoc->released_task == -1) ? "NONE": tTaskTable[pLoc->released_task].task_name)," ");

                max_limit = UCOS_WRAP_MIN(pLoc->pending_task_count, MAX_NB_PENDING_TASKS_MBOX);
                for( jdx = 0;  jdx <max_limit; jdx ++)
                {
                    if ((buf_len + 200) < buffer_size)
                    {
                        buf_len += sprintf(buf + buf_len, "%s,",tTaskTable[pLoc->pending_task_list[jdx]].task_name);
                    }
                }
                DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);

            }
        }
    }
    DBG_ASSERT(buf_len <= buffer_size);
}


static void display_queue_list(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle, char *arglist)
{
    const int num_q     = sizeof(tQTable)/sizeof(tQTable[0]);
    unsigned int idx  = 0;
    unsigned int buf_len = 0;
    unsigned int jdx = 0;
    queue_table_t *pLoc = NULL;
    unsigned int bArgMatched = FALSE;
    unsigned int max_limit = 0;
    
    buf_len += sprintf(buf + buf_len, "\n-----QUEUES :%lu -----\n",ucos_get_current_time_in_seconds());
    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(buf+buf_len,"\t If arguments are not passed, this will return the list of queues created in the system.\n");
               buf_len += sprintf(buf+buf_len,"\t Following arguments are valid. [help/queue_name].\n");
               buf_len += sprintf(buf+buf_len,"\t [queue_name] - Displays the count of messages in the queue.\n");
        }
        else    
        {
            buf_len += sprintf(buf + buf_len, " S.No%12sName%16sSize%4sCount%4sPosted msgs%8sPending Tasks"," "," "," "," "," ");

            for (idx = 0; idx < num_q; idx++)
            {
                pLoc = &(tQTable[idx]);
                
                if( strcmp(pLoc->queue_name,arglist) == 0)
                {
                    buf_len += sprintf(buf + buf_len, "\n%4d%26s_%d%2s%4u%4s%4u%4s%8u,%4s", 
                        idx, pLoc->queue_name,pLoc->pending_task_count," ", pLoc->maximum_msgs, " ",((OS_Q*)(pLoc->pEvent->OSEventPtr))->OSQEntries," ", pLoc->posted_msgs," ");

                    max_limit = UCOS_WRAP_MIN(pLoc->pending_task_count, MAX_NB_PENDING_TASKS_QUEUE);
                    for( jdx = 0; jdx< max_limit; jdx ++)
                    {
                        if ((buf_len + 200) < buffer_size)
                        {   
                            buf_len += sprintf(buf + buf_len, "%s , ",tTaskTable[pLoc->pending_task_list[jdx]].task_name);
                        }
                    }
                    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
                    bArgMatched = TRUE;
                    break;
                }
            }
            if (bArgMatched == FALSE)
            {
               buf_len += sprintf(buf+buf_len,"\t Invalid argument passed. Following arguments are valid. [help/queue_name].\n");
               buf_len += sprintf(buf+buf_len,"\t [queue_name] - Displays the count of messages in the queue.\n");
            }
        }
    }
    else
    {
        buf_len += sprintf(buf + buf_len, " S.No%12sName%16sSize%4sCount%4sPosted msgs%8sPending Tasks"," "," "," "," "," ");
        for( idx = 0; idx < num_q; idx++)
        {
            pLoc = &(tQTable[idx]);

            if( pLoc->queue_name[0] != '\0' )
            {
                buf_len += sprintf(buf + buf_len, "\n%4d%26s_%d%2s%4u%4s%4u%4s%8u,%4s", 
                    idx, pLoc->queue_name,pLoc->pending_task_count," ", pLoc->maximum_msgs, " ",((OS_Q*)(pLoc->pEvent->OSEventPtr))->OSQEntries," ", pLoc->posted_msgs," ");

                max_limit = UCOS_WRAP_MIN(pLoc->pending_task_count, MAX_NB_PENDING_TASKS_QUEUE);
                for( jdx = 0; jdx < max_limit; jdx ++)
                {
                    if ((buf_len + 200) < buffer_size)
                    {
                        buf_len += sprintf(buf + buf_len, "%s , ",tTaskTable[pLoc->pending_task_list[jdx]].task_name);
                    }
                }
                DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);

            }
        }
    }
    DBG_ASSERT(buf_len <= buffer_size);
    return;
}


static void display_crc_data(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist)
{
    unsigned int buf_len = 0;
    unsigned int jdx = 0;
    critical_section_table_t *pLoc = &tCriticalSection;
    unsigned int max_limit=0;
    
    buf_len = sprintf(buf + buf_len, "\n-----CRITICAL SECTION : %lu -----\n",ucos_get_current_time_in_seconds());
    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
            buf_len += sprintf(buf+buf_len,"\t This will return the number of times OSEnterCritical was called. \n");               
            buf_len += sprintf(buf+buf_len,"\t ---------------------------------------------------------------------------------------- \n");               
            buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/no arguments]. To display the task list pending to critical region reset the counter, one need not pass any argument\n");
        }
        else
        {
           buf_len += sprintf(buf+buf_len,"\t Invalid arguments passed. (%s)\n",arglist);                             
           buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/no arguments]. To display the task list pending to critical region reset the counter, one need not pass any argument\n");
        }
    }
    else
    {
        buf_len += sprintf(buf + buf_len, "Acquired Task : %s\n",(pLoc->acquired_task == -1 ) ?"None" :tTaskTable[pLoc->acquired_task].task_name );
        buf_len += sprintf(buf + buf_len, "Last Released Task : %s\n",(pLoc->released_task == -1 ) ?"None" :tTaskTable[pLoc->released_task].task_name );
        
        if( pLoc->pending_task_count > 0 )
        {
            buf_len += sprintf(buf + buf_len, "Pending tasks :");
        }
        max_limit = UCOS_WRAP_MIN(pLoc->pending_task_count, MAX_NB_PENDING_TASKS_CRITICAL_SECTION);
        for( jdx = 0; jdx <max_limit; jdx ++)
        {
            if ((buf_len + 200 ) < buf_len)
            {
                buf_len += sprintf(buf + buf_len, "%s , ",tTaskTable[pLoc->pending_task_list[jdx]].task_name);
            }
        }
        buf_len += sprintf(buf + buf_len, "\n");
    }
    if (buf_len > 0)
    {
        DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
    }

}


static void display_msgbuffer_status(char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle,char *arglist)
{
    unsigned int idx  = 0;
    unsigned int buf_len = 0;


    if (arglist)
    {
        sprintf(buf + buf_len, "\n-----Msg Buffers : %s %lu -----\n",(arglist == NULL)?"":arglist,ucos_get_current_time_in_seconds());
        DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(buf+buf_len,"\t If arguments are not passed, this will return the statistics of small and large message buffers.\n");
               buf_len += sprintf(buf+buf_len,"\t Following arguments are valid. [help/small/large].\n");
               buf_len += sprintf(buf+buf_len,"\t [small] - Displays the count and the status of used small message buffers.\n");
               buf_len += sprintf(buf+buf_len,"\t [large] - Displays the count and the status of used large message buffers.\n");              
        }
        else if (!strcmp(arglist,"small"))
        {
            buf_len += sprintf(buf+buf_len,"SmallMSGBuffers:\t Address        Source-id       Dest-id        Message-ID        unique-id         msg_len\n");
            DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
            for (idx = 0; idx < (OS_MAX_SMALL_MSG - 1) ; idx++)
            {
                if ((SmallMsgTable[idx].inUse) && ((buf_len + 200) < buffer_size))
                {
                    buf_len += sprintf(buf+buf_len,"\t              %10p           0x%x             0x%x             0x%lx           0x%x           %3d \n",&SmallMsgTable[idx],
                        SmallMsgTable[idx].source_id,SmallMsgTable[idx].dest_id,SmallMsgTable[idx].msg_ev,SmallMsgTable[idx].mb_count,SmallMsgTable[idx].msg_len);
                    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
                }
            }
            buf_len += sprintf(buf+buf_len,"Total number of Small Messages = %d. Free messages = %d, Used messages = %d \n",OS_MAX_SMALL_MSG,(OS_MAX_SMALL_MSG-uiSmallMSGUsageCount),uiSmallMSGUsageCount);
            DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
            
        }
        else if (!strcmp(arglist,"large"))
        {
            buf_len += sprintf(buf+buf_len,"LargeMSGBuffers: \t Address        Source-id       Dest-id        Message-ID        unique-id         msg_len\n");
            DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
            for (idx = 0; idx < (OS_MAX_LARGE_MSG - 1) ; idx++)
            {
                if ((LargeMsgTable[idx].inUse) && ((buf_len + 200) < buffer_size))
                {
                    buf_len += sprintf(buf+buf_len,"\t              %10p           0x%x             0x%x             0x%lx           0x%x           %3d \n",&LargeMsgTable[idx],
                        LargeMsgTable[idx].source_id,LargeMsgTable[idx].dest_id,LargeMsgTable[idx].msg_ev,LargeMsgTable[idx].mb_count,SmallMsgTable[idx].msg_len);
                    DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
                }
            }
            buf_len += sprintf(buf+buf_len,"Total number of Large Messages = %d. Free messages = %d, Used messages = %d \n",OS_MAX_LARGE_MSG,(OS_MAX_LARGE_MSG-uiLargeMSGUsageCount),uiLargeMSGUsageCount);           
            DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
        }
        else    
        {
               buf_len += sprintf(buf+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);                            
               buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/small/large]. \n");                              
        }
    }
    else
    {
        buf_len += sprintf(buf+buf_len,"Total number of Small Messages = %d. Free messages = %d, Used messages = %d \n",OS_MAX_SMALL_MSG,(OS_MAX_SMALL_MSG-uiSmallMSGUsageCount),uiSmallMSGUsageCount);
        buf_len += sprintf(buf+buf_len,"Total number of Large Messages = %d. Free messages = %d, Used messages = %d \n",OS_MAX_LARGE_MSG,(OS_MAX_LARGE_MSG-uiLargeMSGUsageCount),uiLargeMSGUsageCount);
        DISPLAY_BUFFER (buf,buf_len,display_type,file_handle);
    }

    /* Assert if we have overwritten the buffer than the available length */    
    DBG_ASSERT(buf_len <= buffer_size);   
    return;
}

#ifdef poll
#undef poll
#endif
extern int poll (struct pollfd *__fds, nfds_t __nfds, int __timeout) __THROW;

int poll_ex (struct pollfd *__fds, nfds_t __nfds, int __timeout,const char *func, ULONG line)
{
    UBYTE ucos_priority = OSGetTaskID();
    int ret = -1;
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_POLL;
    tTaskTable[ucos_priority].last_caller_line= line;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    tTaskTable[ucos_priority].last_call = UCOS_WRAP_POLL;
    tTaskTable[ucos_priority].pevent = NULL;
    strncpy(tTaskTable[ucos_priority].last_caller,func,sizeof(tTaskTable[ucos_priority].last_caller));
    ret = poll( __fds, __nfds, __timeout);
    tTaskTable[ucos_priority].pending_reason = UCOS_WRAP_TASK_PEND_NONE;
    tTaskTable[ucos_priority].last_accessed_time = ucos_get_current_time_in_seconds();
    return ret;
}




ULONG ucos_get_current_time_in_seconds (void)
{
    struct  timespec ts;
    int     res;
    res = clock_gettime(POSIX_CLOCK, &ts);
    if (res != -1)
    {
        return (ts.tv_sec - gBootTime);
    }
    else
    {
        return 0;
    }
    
}

#endif /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */


#if !defined SHIM_2_0_DEBUG && defined UCOS_WRAP_DEBUG_SUPPORT  /* for SHIM1 support */
static char ucos_loglevels[][10] = {"ENTRY","EXIT","DBG-H","DBG-L","WARN","ERROR","FATAL"};


void ucos_debug(UCOS_LOG_LEVEL level, char *function, int line, char *msg,...)
{
    va_list argptr;
    char buf_line[256];
    unsigned int buf_len = 0;
    
    buf_len += sprintf(buf_line,"UCOS %s : %s : %d",ucos_loglevels[level],function,line);
    
    buf_line[buf_len++]=' ';
    va_start(argptr,msg);
    vsprintf(buf_line+buf_len,msg,argptr);
    va_end(argptr);
    strcat(buf_line,"\r\n"); 
    
    printf (buf_line);

    return;
    
    
}
#endif  /* #ifndef SHIM_2_0_DEBUG */

#ifdef UCOS_INTERFACE_EXTENSION
/*****************************************************************************/
/*** POSIX Thread Interfaces *************************************************/
/*****************************************************************************/


/******************************************************************************
 * @brief    
 *              This function should be used only by companion devices other components should not use
 *              This function operates similar to OSAddTask() but with the
 *              support of allowing to create tasks/threads with duplicate priority value.
 *
 * Logic to create tasks with Duplicate Prority:
 *
 *  Before UCOS Extension Changes:
 *  - In UCOS, gTaskIdLUT[] array holds the complete list of tasks - MAX Tasks:256.
 *  - gTaskIdLUT[] array is indexed based on the task priority i.e. priority 0 - 255.
 *  - During the task creation OSAddTask(), a strict mapping is created b/w task id and 
 *    its priority value.
 *      i.e.  gTaskIdLUT[priority] = new_task_id;
 *
 *  After UCOS Extension Changes:
 *  - UCOS still holds max task count : 256. But gTaskIdLUT[] array size is extended.
 *    i.e.
 *      gTaskIdLUT[] 000-255  : Default main task list [original behavior maintaineds]
 *                              Array index corresponds to task priority values.
 *
 *      gTaskIdLUT[] 256-320  : Extended sub list [tasks with duplicated priority]
 *                              Array index does not correspond to task priority.
 *
 *                              Because, extended array sublist holds IDs of Tasks 
 *                              which have duplicated priority.
 *                              
 *                              So, for the extended sub task list, we should maintain 
 *                              an mapping array to store their priority values.
 *                              i.e. using gExtnOSPrioTbl[]
 *
 * @param[in]   (*task)(void *pd): Thread function to be assigned/called on task creation.
 *              priority : UCOS priority value   
 *              ULONG *stack_start : this is not used as of now so user need not fill this. (may use thie)
 *              stack_size : Stack size of new thread
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation
 *              OS_PRIO_ERR: Failed to create thread due to priority error
 ******************************************************************************/ 
OS_STATUS OSTaskCreate ( void (*task)(void *pd),
                        pthread_t *ThreadId, 
                        UBYTE priority,
                        void *arg,
                        ULONG *stack_start,
                        USHORT stack_size)
{
    OS_STATUS retVal = OS_FAILURE;
    int result;
    pthread_t tid;
    pthread_attr_t attr;
    struct sched_param schedParam;
    int tablePrio = 0;
    TASKDATA *ptd;
    static USHORT priority_index = OS_MAX_TASKS;
    
    UCOS_ENTRY(" ");

    DBG_ASSERT(OSInitialised >= 1);
    DBG_ASSERT(task != NULL);

    if (task != NULL)
    {
        if (priority_index < OS_MAX_TASKS_EXTN)
        {
            result = pthread_attr_init(&attr);
            DBG_ASSERT_ERRNO(result == 0);
#ifndef _ICC
            /* FIXME: ifdef'd whilst Sentrex does not implement pthread_attr_getschedparam */
            result = pthread_attr_getschedparam(&attr, &schedParam);
            DBG_ASSERT_ERRNO(result == 0);
#endif /* _ICC */

            /* NOTE: pthread_attr_setschedpolicy() is not in POSIX subset */
            pthread_attr_setschedpolicy(&attr, fSchedPolicy);

            tablePrio = OSPrioTbl[priority];

#ifndef  UCOS_CONFIG_PRIORITY_MODEL_TABLE
            if(tablePrio <= HIGHEST_LOW_PRIO)
            {
                schedParam.sched_priority = fPrioMin + (tablePrio - MIN_TABLE_PRIO);
            }
            else
            {
                schedParam.sched_priority = fPrioMax - (MAX_TABLE_PRIO - tablePrio);
            }
#else
            if(((tablePrio >= (fPrioMin + 9)) &&  (tablePrio <= (fPrioMin + 15))) 
                || ((tablePrio >= (fPrioMax -7))))
            {
                UCOS_ERROR("OSAddTask() - Posix Priority error (priority = %d)", tablePrio);
            }
            schedParam.sched_priority = tablePrio;
#endif
            result = pthread_attr_setschedparam(&attr, &schedParam);
            DBG_ASSERT_ERRNO(result == 0);

#ifndef STBS
            if(stack_size < PTHREAD_STACK_MIN)
            {
                stack_size = PTHREAD_STACK_MIN;
            }
            result = pthread_attr_setstacksize(&attr, stack_size);
            DBG_ASSERT_ERRNO(result == 0);
#endif /* !STBS */

            ptd = (TASKDATA *)MALLOC(sizeof(TASKDATA));
            ptd->fn = task;
            ptd->ucos_priority=priority;  
            ptd->arg = arg;

            result = pthread_attr_setinheritsched(&attr,PTHREAD_EXPLICIT_SCHED);
            DBG_ASSERT_ERRNO(result == 0);
            
#ifndef STBS
            result = pthread_attr_setguardsize( &attr,0 );//size_t guardsize);
            DBG_ASSERT_ERRNO(result == 0);
#endif

            /* Enter critical as new task may call OSGetTaskID() immediately, and we can only
               set taskID after the thread has been created */
            OS_ENTER_CRITICAL();

           if (gTaskIdLUT[priority].x != -1)
            {
               if ( (priority_index >= (OS_MAX_TASKS_EXTN-1)) && (gcurr_extn_task_count  >= (OS_MAX_TASKS_EXTN-OS_MAX_TASKS) ) )
               {
                    OS_EXIT_CRITICAL();
                    pthread_attr_destroy(&attr);                    
                    UCOS_ERROR("pthread_create() failed user trying to create more duplicate task than reserved %d",(OS_MAX_TASKS_EXTN-OS_MAX_TASKS));
                    return OS_PRIO_ERR;
               }
           }
           
            if (pthread_create(&tid, &attr, StartTask, ptd) == 0)
            {
                if (gTaskIdLUT[priority].x == -1)
                {   /* Creating task for the first time. Hence, Store Thread ID in main list */        
                    gTaskIdLUT[priority] = tid;
                    
                }
                else
                {
                    int count;

                    /*Keep on using the extended tasks available linearly as long as the the OS Extended task is not yet fully reached, 
                     But once the extended tasks is fully used thans need to search for already exited tasks*/
                    if ( priority_index < OS_MAX_TASKS_EXTN )
                    {
                  /* Creating task with duplicate priority. Hence, store Thread ID in sub-list */                
                    gExtnOSPrioTbl[priority_index - OS_MAX_TASKS] = priority;
                        
                    /* Store the pthread tid in the LUT so we can retrieve ucos task ID */
                    gTaskIdLUT[priority_index++] = tid;
                    }
                    else
                    { /*If priority index has crossed the boundary but there are holes in the gTaskIdLUT & gExtnOSPrioTbl that can be reused*/
                       for ( count = 0; count < ( OS_MAX_TASKS_EXTN - OS_MAX_TASKS ); ++count) 
                        {
                            /*Finding free slot*/
                            if ( -1 ==  gExtnOSPrioTbl[count]  )
                            {
                                gExtnOSPrioTbl[count] = priority;
                                gTaskIdLUT[OS_MAX_TASKS + count] = tid;
				    break;				
                            }
                        }
                    }
                    
                    /*This variable is incremented to keep track of the created extened task,similarly it will be deleted at the task deletion */    
                    ++gcurr_extn_task_count;
                   
                }  
				*ThreadId = tid;                
                    
                OS_EXIT_CRITICAL();

                UCOS_DBG_HIGH("  New thread created with ucos prio = %i, POSIX prio = %i",
                    priority, schedParam.sched_priority);
                retVal = OS_NO_ERR;
            }
            else
            {
                OS_EXIT_CRITICAL();
                UCOS_ERROR("pthread_create() failed with errno = %i", errno);
            }
            pthread_attr_destroy(&attr);
        }
        else
        {
            UCOS_ERROR("OSAddTask() - Priority error (priority = %i)", priority);
            retVal = OS_PRIO_ERR;
        }
    }

    QCUcosTaskPrioCheck[priority]++;

#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    ucos_wrap_add_posix_priority(priority,tablePrio); /* Here tableprio is the posix priority */
#endif  /* #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT  */

    UCOS_EXIT("status : %u ",retVal);

    return retVal;
}


/******************************************************************************
 * @brief       This function shall return the thread ID of the calling thread 
 *
 * @param[in]   None
 *
 * @return      Thread ID of the calling task/thread.
 ******************************************************************************/                         
pthread_t OSThreadSelf(void)
{
    pthread_t tid;

    UCOS_ENTRY(" ");
        
    tid =  pthread_self();

    UCOS_EXIT("tid : %d", tid);    

    return tid;
}


/******************************************************************************
 * @brief       This function  shall suspend execution of the calling thread 
 *              until the target thread terminates, unless the target thread has
 *              already terminated.
 *
 * @param[in]   pthread_t   : child thread id
 *              void ** value_ptr:  Pointer to store the value passed to 
 *              pthread_exit() by the terminating thread.
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation
 ******************************************************************************/                     
OS_STATUS OSThreadJoin(pthread_t thread, void **value_ptr)
{   
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;
   

   UCOS_ENTRY(" ");
   
   result = pthread_join(thread, value_ptr); 
       
   if(0 != result)
   {/* Failed to initialize Mutex Variable */
       UCOS_ERROR("Failed to perform PThread Join [result:%d errno:%d - %s]", 
        result, errno, strerror(errno));
   }
   else
    {
        retVal = OS_NO_ERR;
   }

    UCOS_EXIT("status : %d", retVal);

   return retVal;
}


/******************************************************************************
 * @brief       This function  shall exit the calling thread and passes the retval via the send pointer
 * which will be made to available to the waiting thread on the pthread_join
 * also the ucos wrapper data structures should be cleaned.
 *
 * @param[in]   pthread_t thread_id: child thread id(the task id of the exiting task should be passed)
 *                     void*  value_ptr          : the address which is passed in the pthread_join to monitor this threads exit 
 *                                                   If no pthread join is there then just pass a global variable address/no value,caller stacks 
 *                                                   address should not be used.
 *
 * @return   Will not return if the operation in the caller context is success   
 *              OS_FAILURE: Failed to perform the given operation
 ******************************************************************************/                     
OS_STATUS OSThreadExit( pthread_t thread_id,void*  value_ptr)
{
    int count;
    OS_STATUS status = OS_NO_ERR;
    
    
   UCOS_ENTRY(" ");
   /*Task exit clean up the params*/ 

   for ( count = 0; count < OS_MAX_TASKS_EXTN;++count ) 
  {
    if ( thread_id.x == gTaskIdLUT[count].x )
    {
        /* all kind of threads*/    
        gTaskIdLUT[count].x = -1;

        /* For extened threads clear the variables, 
        * the freed threads will be reused when creating the new extended threads*/        
        if( count >= OS_MAX_TASKS )
        {   
            gTaskIdLUT[count].x = -1;
            gExtnOSPrioTbl[ count - OS_MAX_TASKS ] = -1;
            --gcurr_extn_task_count;
        }
	 break;	
    }
  }
   
    if ( OS_NO_ERR == status  )
    {
        pthread_exit(value_ptr);        
    }
    else
    {
        UCOS_ERROR("Failed to get the thread id in the internal datastucture ");
        status = OS_FAILURE;
    }   

   UCOS_EXIT(" status :%d",status);
   
   return status;
}



/*****************************************************************************/
/*** POSIX PTHREAD MUTEX *****************************************************/
/*****************************************************************************/

/******************************************************************************
 * @brief       This function shall initialize the mutex referenced by mutex 
 *              with attributes specified by attr.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object 
 *              pthread_mutexattr_t *: Pointer to the Mutex attribute parameters
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/                       
OS_STATUS OSMutexInit(pthread_mutex_t * pmutex, const pthread_mutexattr_t *pmutex_attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;
   
   UCOS_ENTRY("");

   if(NULL != pmutex)
   {    
       result = pthread_mutex_init(pmutex, pmutex_attr); 

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           UCOS_ERROR("Failed to initialize Mutex[result:%d errno:%d - %s]", 
            result, errno, strerror(errno));
       }
       else
       {
            retVal = OS_NO_ERR;
       }
   }
   
   UCOS_EXIT("status : %d", retVal);
  
   return retVal;
}


/******************************************************************************
 * @brief       This function shall destroy the mutex object referenced by mutex; 
 *              the mutex object becomes, in effect, uninitialized.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object 
 *              
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/                          
OS_STATUS OSMutexDestroy(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;
   
   UCOS_ENTRY("");

   if(NULL != pmutex)
   {    
       result = pthread_mutex_destroy(pmutex); 

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           UCOS_ERROR("Failed to destroy Mutex[result:%d errno:%d - %s]", 
            result, errno, strerror(errno));
       }
       else
       {
           retVal = OS_NO_ERR;       
       }
   }
   
   UCOS_EXIT("status : %d", retVal);
  
   return retVal;
}


/******************************************************************************
 * @brief       The  mutex  object referenced by mutex shall be locked by this function.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object 
 *              
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSMutexLock(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;
   
   UCOS_ENTRY("");

   if(NULL != pmutex)
   {    
       result = pthread_mutex_lock(pmutex); 

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           UCOS_ERROR("Failed to Lock on Mutex[result:%d errno:%d - %s]", 
            result, errno, strerror(errno));     
       }
       else
       {
            retVal = OS_NO_ERR;
       }
   }
   
   UCOS_EXIT("status : %d", retVal);
  
   return retVal;
}

/******************************************************************************
 * @brief       This function shall release the mutex object referenced by mutex.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object 
 *              
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/                
OS_STATUS OSMutexUnlock(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
    int result = -1;   
   
   UCOS_ENTRY("");

   if(NULL != pmutex)
   {    
       result = pthread_mutex_unlock(pmutex); 

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           UCOS_ERROR("Failed to Unlock on Mutex[result:%d errno:%d - %s]", 
            result, errno, strerror(errno));     
       }
       else
       {
            retVal = OS_NO_ERR;
       }
   }       
   UCOS_EXIT("status : %d", retVal);
  
   return retVal;
}


/******************************************************************************
 * @brief       This function shall be equivalent to pthread_mutex_lock(), 
 *              except that if the mutex object referenced by mutex is currently 
 *              locked (by any thread, including current thread), the call shall 
 *              return immediately.
 *
 * @param[in]   pthread_mutex_t  * : Pointer to mutex object 
 *              
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/                
OS_STATUS OSMutexTryLock(pthread_mutex_t * pmutex)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;
   
   UCOS_ENTRY("");

   if(NULL != pmutex)
   {    
       result = pthread_mutex_trylock(pmutex); 

       if(0 != result)
       {/* Failed to initialize Mutex Variable */
           UCOS_ERROR("Failed to TryLock on Mutex[result:%d errno:%d - %s]", 
            result, errno, strerror(errno));     
       }
       else
        {
            retVal = OS_NO_ERR;
       }
   }       
          
   UCOS_EXIT("status : %d", retVal);
  
   return retVal;
}


/*****************************************************************************/
/*** PTHREAD CONDITIONAL VARIABLES *******************************************/
/*****************************************************************************/

/******************************************************************************
 * @brief       This function shall initialize the condition variable referenced
 *              by cond with attributes referenced by attr
 *
 * @param[in]   pthread_cond_t * : Pointer to conditional variable 
 *              
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/ 
OS_STATUS OSCondInit(pthread_cond_t * cond, const pthread_condattr_t * attr)
{
   OS_STATUS retVal = OS_FAILURE;
   int result = -1;
   
   UCOS_ENTRY("OSPosixCondInit");
   
   if(NULL != cond)
   {   
      result = pthread_cond_init(cond, attr);
      
      if(0 != result)
      {/* Failed to initialize Conditional Variable */
          UCOS_ERROR("Failed to initialize Conditional Variable [result:%d errno:%d - %s]", 
           result, errno, strerror(errno));            
      }
      else
      {
         retVal = OS_NO_ERR;
      }
   }
      
   UCOS_EXIT("status : %d", retVal);
   
   return retVal;
}


/******************************************************************************
 * @brief       This function shall unblock at least one of the threads that are 
 *              blocked on the  specified  condition variable cond.
 *
 * @param[in]   pthread_cond_t * : Pointer to conditional variable 
 *              
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/                                             
OS_STATUS OSCondSignal(pthread_cond_t *cond)
{
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;
  
  UCOS_ENTRY("OSPosixCondSignal");

  if(NULL != cond)
  {   
      result = pthread_cond_signal(cond);
      
      if(0 != result)
      {
         UCOS_ERROR("Failed to Signal the Thread using Conditional Variable [result:%d errno:%d - %s]", 
            result, errno, strerror(errno));
      }
      else
     {
        retVal = OS_NO_ERR;
      }
  }
  
  UCOS_EXIT("status : %d", retVal);
  
  return retVal;
}


/******************************************************************************
 * @brief       This function shall unblock all threads currently blocked on 
 *              the specified condition variable cond.
 *
 * @param[in]   pthread_cond_t * : Pointer to conditional variable 
 *              
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/                        
OS_STATUS OSCondBroadcast(pthread_cond_t *cond)
{   
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;
  
  
  UCOS_ENTRY("OSPosixCondBroadcast");
  
  if(NULL != cond)
  {   
    result = pthread_cond_broadcast(cond);
    
    if(0 != result)
    {
        UCOS_ERROR("Failed to broadcast the Threads using Conditional Variable [result:%d errno:%d - %s]", 
            result, errno, strerror(errno));            
    }
    else
    {
        retVal = OS_NO_ERR;
    }
  }
  
  UCOS_EXIT("status : %d", retVal);
  
  return retVal;
}


/******************************************************************************
 * @brief       This function shall block on a condition variable. This should 
 *              be called with mutex locked by the calling thread. Else, results
 *              in undefined behavior.
 *
 * @param[in]   pthread_cond_t * : Pointer to conditional variable 
 *              pthread_mutex_t *: Pointer to mutex object
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSCondWait(pthread_cond_t * cond, pthread_mutex_t * mutex)
{
    OS_STATUS retVal = OS_FAILURE;
    int result = -1;
    

    UCOS_ENTRY("OSPosixCondWait");

    if((NULL != cond) && (NULL != mutex))
    {   
      result = pthread_cond_wait(cond, mutex);
      
      if(0 != result)
      {
          UCOS_ERROR("Failed to perform conditional-wait using Conditional Variable [result:%d errno:%d - %s]", 
              result, errno, strerror(errno));            
      }
      else
      {
        retVal = OS_NO_ERR;
      }
    }
     
    UCOS_EXIT("status : %d", retVal);

    return retVal;
}


/******************************************************************************
 * @brief       This function blocks on the specified condition variable, which 
 *              atomically releases the specified mutex and causes the calling 
 *              thread to block on the condition variable.
 *              The blocked thread may be awakened by a call to pthread_cond_signal()
 *              or pthread_cond_broadcast(), or if the time specified by 
 *              abstime is reached.
 *
 * @param[in]   pthread_cond_t * : Pointer to conditional variable 
 *              pthread_mutex_t *: Pointer to mutex object
 *              const struct timespec *: Pointer to the timespec structure
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSCondTimedWait(pthread_cond_t * cond, pthread_mutex_t * mutex, const struct timespec *abstime)
{
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;

  
  UCOS_ENTRY("OSPosixCondTimedWait");

  if((NULL != cond) && (NULL != mutex) && (NULL != abstime))
  {   
      result = pthread_cond_timedwait(cond, mutex, abstime);
      
      if(0 == retVal)
      {/* Operation Success */

          retVal = OS_NO_ERR;
      }         
      else 
      {/* Operation Failed */
         if(ETIMEDOUT == result)
         {/* Timed out */   
            UCOS_ERROR("Configured Timer is expired/timedout with Conditional Variables [result:%d - errno:%d - %s]", 
                  result, errno, strerror(errno));   
            retVal = OS_TIMEOUT;
         }
         else
         {
            UCOS_ERROR("Failed to perform Timed conditional-wait using Conditional Variable [result:%d errno:%d - %s]", 
                  result, errno, strerror(errno));            

            retVal = OS_FAILURE;
         }
      }
  }
     
  UCOS_EXIT("status : %d", retVal);

  return retVal;
}


/******************************************************************************
 * @brief       This function shall destroy the given condition variable 
 *              specified by cond; the object becomes, in effect, uninitialized. 
 *
 * @param[in]   pthread_cond_t * : Pointer to conditional variable 
 *
 * @return      OS_NO_ERR: Operation completed successfully
 *              OS_FAILURE: Failed to perform the given operation or function 
 *                          argument is NULL.
 ******************************************************************************/
OS_STATUS OSCondDestroy(pthread_cond_t *cond)
{
  OS_STATUS retVal = OS_FAILURE;
  int result = -1;  
  
  UCOS_ENTRY("OSPosixCondDestroy");
  
  if(NULL != cond)
  {   
      result = pthread_cond_destroy(cond);
      
      if(0 != result)
      {
          UCOS_ERROR("Failed to Destroy the Conditional Variable [result:%d errno:%d - %s]", 
              result, errno, strerror(errno));
      }
      else
      {
        retVal = OS_NO_ERR;
      }
  }
  
  UCOS_EXIT("status : %d", retVal);
  
  return retVal;
}

#endif /* UCOS_INTERFACE_EXTENSION */

