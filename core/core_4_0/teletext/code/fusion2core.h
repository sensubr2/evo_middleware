
#ifndef FUSION2CORE_H_
#define FUSION2CORE_H_

/*General  Include */
#include "type.h"
#include "ucos.h"

#ifdef CDI
#include <pthread.h>
#endif

/* Intermodule includes */
#include "apitype.h"
#include "apirtc.h"
#include "rtc.h"

#ifndef __ANDROID__
/* In Android, already typedef inside stdint.h */
typedef unsigned int  uint32_t;
typedef int  int32_t;
typedef signed char int8_t;
typedef signed short  int16_t;
typedef unsigned char uint8_t;
typedef unsigned short  uint16_t;
#endif

typedef unsigned char bool;

#ifndef ULONG_MAX
#define ULONG_MAX   (0xffffffffUL)
#endif

#ifndef false
#define false 0
#endif

#ifndef true
#define true 1
#endif

/* Intramodule includes */
#include "system_common.h"
/*  CQ976236-Removal of Compilation Warnings */
#include "systemutil_ctx.h"

extern void* TTXT_IF_Malloc(size_t size);
extern void* TTXT_IF_Realloc(void *ptr,size_t newsize);
extern void TTXT_IF_Free(void *ptr);
extern OS_STATUS TTXT_IF_OSSemPend(OS_EVENT **evt);
extern OS_STATUS TTXT_IF_OSSemPost(OS_EVENT **evt);
extern OS_EVENT *TTXT_IF_OSSemCreate(USHORT cnt);

#define TTXT_EV_OFFSET                                           ((ULONG)0xC0000000)
#define TTXT_EV_PAGE_NUMBER_TIME_OUT             (TTXT_EV_OFFSET + 0x01)
#define TTXT_EV_MAGAZINE_PLAYER_STOP             (TTXT_EV_OFFSET + 0x02)
#define TTXT_EV_STOP_PAGE_ENTRY                  (TTXT_EV_OFFSET + 0x03)

#define SYSTEMALARM_HANDLE_ILLEGAL         (0)
#define BLINKING_ALARM_ID                  (1)
#define SUBT_ALARM_ID                      (2)
#define SUBT_ERASE_ALARM_ID                (3)

#define SUBT_PAGE_DISPLAY_DELAY            (0)
#define SUBT_PAGE_TIMEOUT_DELAY            (10000) /*10s delay*/
#define SUBT_IGNORE_EMPTY_PAGES            (1)

#define NUMBER_OF_SECS_TTXT_PAGE_TIMEOUT (2)

/** @brief A structure used to describe a cappres event. */
typedef struct CAPPRES_EventTag
{
    int32_t         type;             /*!< @brief event type*/
    void*           data;            /*!< @brief user data */
} CAPPRES_Event;

/* CAPPRES_EventBufferHandle is unused, so it is ok to make it as unsigned int */
typedef OS_EVENT* CAPPRES_EventBufferHandle;

#define ClockValue Int64


typedef uint32_t SYSTEMALARM_ALARM_HANDLE;
typedef struct SYSTEMALARM_ALARM_INFO_tag
{
    ALARM_CALLBACK_FN AlarmCallback;
    uint32_t alarm_id;
    uint32_t alarm_duration;
} SYSTEMALARM_ALARM_INFO;

/* Initialisation should be based on Mutex structure members. */
#ifdef CDI
#define SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE      {0, 0 ,0, {0}}
#else
#define SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE      {0, 0 ,0}
#endif

#define SYSTEMUTIL_THR_MUTEX_INITIALIZER   SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE

/* CQ1260760 */
/* Structure should be in sync with CMCF SYSTENUTIL Mutex structure. */
typedef struct __SYSTEMUTIL_THR_Mutexinfo_t
{
    uint32_t   os_event;          /*!< \brief Pointer to Event control structure */
    uint8_t    task_id;           /*!< \brief Thread Id which locked the mutex */
    uint16_t   locked_count;      /*!< \brief To support recursive mutex */

#ifdef CDI
    pthread_mutex_t mutex;        /*!< \brief Reference to pthread mutex structure incase of CDI */
#endif
}SYSTEMUTIL_THR_Mutexinfo;

#define SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE SYSTEMUTIL_THR_Mutexinfo

typedef SYSTEMUTIL_THR_MUTEX_OPAQUE_TYPE SYSTEMUTIL_THR_Mutex_t;

/*  CQ976236-Removal of Compilation Warnings */
typedef uint32_t  __SYSTEMUTIL_THR_MutexAttr_t;
#define SYSTEMUTIL_THR_MUTEX_ATTR_OPAQUE_TYPE __SYSTEMUTIL_THR_MutexAttr_t

typedef SYSTEMUTIL_THR_MUTEX_ATTR_OPAQUE_TYPE SYSTEMUTIL_THR_MutexAttr_t;

#define SYSTEMUTIL_THR_Join(a,b) ((uint32_t)a,(uint32_t)b)

#define pthread_mutex_lock(a) TTXT_IF_OSSemPend(a)
#define pthread_mutex_unlock(a) TTXT_IF_OSSemPost(a)

/* not going to use, so no problem */
#define SYSINIT_API_RunLevelNotification int 
#define CAPPROC_CLIENT_COOKIE int 
#define CAPPROC_DELIVER_FLAGS int 
#define SYSTEMLOCATOR_Handle int 

/* need to be ported properly */
#define SYSTEMUTIL_THR_Thread_t int 

 /* fine & not going to use this anywhere*/
#define CAPPROC_DELIVER_REQUEST_HANDLE int

/* modified as unsigned, seems so */
#define DIAG_LOG_uiSegmentId_t unsigned int

/* ported in such a way that it returns the correct status*/
#define SYSTEMUTIL_THR_INITIALIZER 1
#define SYSTEMUTIL_THR_STATE_DETACHED 1

/* below are used in a callback fn CAPPRES_RunLevelRequest & this callback is never used it seems, so no problem */
#define SYSINIT_API_RunLevelNotificationInitialised 1
#define SYSINIT_API_RunLevelNotificationPrepared 1
#define SYSINIT_API_RunLevelNotificationActive 1
#define SYSINIT_API_RunLevelNotificationStandby 1
#define SYSINIT_API_RunLevelNotificationShutdown 1

/* not going to use these, so no problem */
#define CAPPRES_CONFIG_FILE_NAME 1
#define CAPPRES_MAGAZINE_PLAYER_THREAD 1

/* not going to use them, so no problem */
#define SYSTEMUTIL_THR_STATE_JOINABLE 1
#define CAPPRES_MEMPOOL_CAPPRES_INDEX 0
#define DIAG_CMN_TRACE_WARN  1  
#define DIAG_CMN_TRACE_ERROR   1
#define DIAG_CMN_TRACE_FATAL 1


extern SYSTEM_STATUS TTXT_IF_PostEvent ( OS_EVENT *ev_queue, CAPPRES_Event* anEvent);
extern SYSTEM_STATUS TTXT_IF_GetEvent( OS_EVENT *ev_queue, CAPPRES_Event* anEvent);
extern SYSTEM_STATUS TTXT_IF_HasEvents( OS_EVENT *ev_queue, bool* has_events);
/*  CQ976236-Removal of Compilation Warnings */
extern SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit( SYSTEMUTIL_THR_Mutex_t* pmutex, SYSTEMUTIL_THR_MutexAttr_t* attr, SYSTEMUTIL_CTX_Context ctx );
extern SYSTEM_STATUS SYSTEMUTIL_THR_MutexDestroy( SYSTEMUTIL_THR_Mutex_t* MutexInfo );
extern SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock( SYSTEMUTIL_THR_Mutex_t* MutexInfo );
extern SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock( SYSTEMUTIL_THR_Mutex_t* MutexInfo );

SYSTEM_STATUS TeletextMagazineAlarmSet(SYSTEMALARM_ALARM_INFO *alarm_info, SYSTEMALARM_ALARM_HANDLE *alarm_id);
SYSTEM_STATUS TeletextMagazineAlarmCancel(SYSTEMALARM_ALARM_HANDLE alarm_id);

/* let it not have any implementation but it shd return succesful status */
#define SYSTEMUTIL_THR_SetDetachState(a,b) !b
#define SYSTEMUTIL_THR_Create(a,b,c,d,e) (SYSINIT_STATUS)0

/* not going to use */
#define SYSINIT_API_NotifyRunLevelChanged(a,b) a

#define CAPPRES_EVENTBUFFER_WaitForEvent(a) (SYSINIT_STATUS)0
#define CAPPRES_EVENTBUFFER_GetEvent(a,b) TTXT_IF_GetEvent(a, b)
#define CAPPRES_EVENTBUFFER_HasEvents(a,b)  TTXT_IF_HasEvents(a, b)

#define CAPPRES_EVENTBUFFER_PostEvent(a,b) TTXT_IF_PostEvent(a, b)
#define SYSTEMALARM_Set(a,b) TeletextMagazineAlarmSet(a,b)
#define SYSTEMALARM_Cancel(a) TeletextMagazineAlarmCancel(a)

/* ported the below in such a way that they return success status */
#define DIAG_LOG_Init() (SYSTEM_STATUS)1
#define SYSTEMALARM_Init() (SYSTEM_STATUS)1
#define CAPPROC_DELIVER_Init() (SYSTEM_STATUS)1
#define CAPPRES_CONFIG_Init() (SYSTEM_STATUS)1
#define CAPPRES_CONFIG_Term() (SYSTEM_STATUS)1 
#define CAPPROC_DELIVER_Term() (SYSTEM_STATUS)1 
#define SYSTEMALARM_Term() (SYSTEM_STATUS)1 
#define DIAG_LOG_Term() (SYSTEM_STATUS)1 
#define SYSTEMUTIL_THR_InitThreadParamFromConfigFile(a,b,c) (SYSTEM_STATUS)0
#define DIAG_LOG_SetTraceSettings(a,b) (a)
#define DIAG_LOG_RegisterTraceSegment(a,b,c,d) (a)

#define SYSTEMUTIL_COMMON_errlog(a,b,c,d,e) 

#define DIAG_DECLARE_FUNCTION(a)
#define DIAG_LOG_FN_ENTRY(a) 
#define DIAG_LOG_FN_EXIT(a,b) 
#define DIAG_LOG_INFO(a,b) 
#define DIAG_LOG_WARN(a,b) 
#define DIAG_LOG_ERROR(a,b) 
#define DIAG_LOG_FATAL(a,b) 

/* below are fine time being */
#define MEMMAN_API_AllocStaticP(a,b) TTXT_IF_Malloc(b)
#define MEMMAN_API_ReallocStaticP(a,b,c) TTXT_IF_Realloc(b,c)
#define MEMMAN_API_FreeStaticP(a,b) TTXT_IF_Free(b)

#define MEMMAN_API_AllocStatic(a) TTXT_IF_Malloc(a)
#define MEMMAN_API_FreeStatic(a) TTXT_IF_Free(a)


/* below are not used */
#define CAPPROC_DELIVER_EnableCaptionDelivery(a,b,c,d) (SYSTEM_STATUS)0
#define CAPPROC_DELIVER_DisableCaptionDelivery(a) (SYSTEM_STATUS)0
#define CAPPRES_EVENTBUFFER_Create(a) (SYSTEM_STATUS)0
#define CAPPRES_EVENTBUFFER_Destroy(a) (SYSTEM_STATUS)0


#ifdef NEXT_BYTE
#undef NEXT_BYTE
#endif
#define  NEXT_BYTE(A) (*(A)++)

#ifndef CAPPRES_API
#define CAPPRES_API(x)  extern x
#endif

#ifndef CAPPRES_APIDEF
#define CAPPRES_APIDEF(x)  x
#endif

#endif /*FUSION2CORE_H_*/
