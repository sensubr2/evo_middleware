/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL-EVO
*  Task/Module Name    : IRIS-IMPL Utils
*  File Name           : iris-impl-util-thread.c
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL Thread
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "iris-impl-util-thread.h"
#include "iris-impl-util-log.h"
#include "iris-impl-common.h"
#include "iris-impl-util-time-utils.h"
#include "iris-mpl-data-serv-api.h"
#include "iris-mpl-infra-storage-impl.h"
#include "iris-mpl-ext-fs-impl.h"

#include <sys/syscall.h>
#include <unistd.h>
#include <sys/time.h>          /* For 'struct timezone' and 'struct timeval' in ucos.h */

/* External dependencies */
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_internal.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "ucos.h"               /* For OSSem */
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_IMPL_logging_id

#define IRIS_IMPL_UTIL_THREAD        "IRIS_IMPL"
#define GETTID()                syscall (__NR_gettid)

#define MAX_THREAD_NAME_LENGTH  (24U)
#define MAX_TIMERS              (4)

#define CREATE_UNIQUE_TIMER_HANDLE(arr_idx, counter) \
                (TIMER_HANDLE)(((0xFFFF & arr_idx) << 16) | (counter & 0xFFFF))

typedef struct _TIMER_REQUEST {
    TIMER_HANDLE        timer_handle;   /* TIMER_HANDLE_INVALID means entry free */
    uint32_t            abs_timeout_ms;
    TIMER_NOTIFY_FUNC   notify_func;
    void                *p_user_data;
} TIMER_REQUEST;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

static SYSTEMUTIL_THR_Thread_t  f_iris_impl_thread = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE      f_iris_impl_thr_queue;
static int f_iris_impl_thr_id;
static TIMER_REQUEST f_timer_requests[MAX_TIMERS];

static OS_EVENT* f_p_timer_sync_sem;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void *iris_impl_util_Main_Thread(void *p_arg);
static int32_t iris_impl_util_CheckTimersAndGetPollTimeout(void);

#if defined(BUILD_TYPE_DEBUG)
static char* iris_impl_util_EventToString(E_IRIS_IMPL_EVENT_CLASS event);
#endif

static void iris_impl_util_TimerEventHandler(IRIS_IMPL_TIMER_INFO timer_info);
static void iris_impl_util_SetTimeout(IRIS_IMPL_TIMER_INFO *p_timer_info);
static void iris_impl_util_ClearTimeout(IRIS_IMPL_TIMER_INFO *p_timer_info);
/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CreateMainThread
 *****************************************************************************/
 /*!
 *  \brief         creates IRISWrapper Main Thread
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Term succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Term fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CreateMainThread(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;
    char thread_name[MAX_THREAD_NAME_LENGTH] = IRIS_IMPL_UTIL_THREAD;
    SYSTEMUTIL_CTX_Context  irisWrap_context = {0};

    status = SYSTEMITC_API_Init();
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_Init();
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*create event queue*/
    status = SYSTEMITC_API_CreateEventQueue(&f_iris_impl_thr_queue);
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_SetDetachState(&f_iris_impl_thread,SYSTEMUTIL_THR_STATE_JOINABLE);
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_iris_impl_thread,
                                                          IRIS_IMPL_CONFIG_FILENAME,
                                                          IRIS_IMPL_UTIL_THREAD);
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    IRIS_LOG_INFO(("Thread Name:%s Prio:%u Stacksize:%u", IRIS_IMPL_UTIL_THREAD, f_iris_impl_thread.prio, f_iris_impl_thread.stacksize));

    status = SYSTEMUTIL_THR_Create (&f_iris_impl_thread,
                                    thread_name,
                                    iris_impl_util_Main_Thread,
                                    NULL,
                                    irisWrap_context);

    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /* Create Semaphore */
    f_p_timer_sync_sem = OSSemCreate(0);

    status = IRIS_IMPL_STATUS_OK;

EXIT_POINT:

    if(status != IRIS_IMPL_STATUS_OK)
    {
        status = IRIS_IMPL_STATUS_INTERNAL_ERROR;
    }
    else
    {
        IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_INIT, NULL,0);
    }

    return status;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_DestroyMainThread
 *****************************************************************************/
 /*!
 *  \brief         Destroy IRISWrapper Main Thread
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Term succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Term fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_DestroyMainThread(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    IRIS_IMPL_STATUS call_stat = IRIS_IMPL_STATUS_FAILED;
    void *thread_return = NULL;

    IRIS_LOG_FN_ENTRY(("Iriswrap_DestroyMainThread"));

    IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_TERM, NULL,0);

    /* Destroy Semaphore */
    (void) OSSemDestroy(f_p_timer_sync_sem);

    if (!SYSTEM_STATUS_IS_OK((call_stat = SYSTEMUTIL_THR_Join(&f_iris_impl_thread,
                                                                  &thread_return))))
    {
        IRIS_LOG_ERROR(("JoinThread failed with 0x%08X", call_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK((call_stat = SYSTEMITC_API_DeleteEventQueue(&f_iris_impl_thr_queue))))
    {
        IRIS_LOG_ERROR(("DestroyEventQueue failed with 0x%08X", call_stat));
    }
    else
    {
        ret_stat = SYSTEMITC_API_Term();
        IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(ret_stat));

        ret_stat = SYSTEMUTIL_THR_Term();
        IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(ret_stat));

        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    IRIS_LOG_FN_EXIT(ret_stat);

EXIT_POINT:
    return ret_stat;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_SetTimeout
 *****************************************************************************/
 /*!
 *  \brief         Set the timer timeout
 *
 * \param[in]      ntfy_func - Timeout Handler function.
 * \param[in]      p_user_data - userdata to be passed while response
 * \param[in]      timeout_ms - timer time out in secs
 * \param[out]     p_timer_handle - Timer handle to be updated once it is created
 *
 *  \return        IRIS_IMPL_STATUS_OK - if timer is created
 *                 IRIS_IMPL_STATUS_FAILED - if fails to create timer
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_SetTimeout(_in_ TIMER_NOTIFY_FUNC ntfy_func,
                                     _in_ void *p_user_data,
                                     _in_ uint32_t timeout_ms,
                                     _out_ TIMER_HANDLE *p_timer_handle)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    IRIS_IMPL_STATUS ret_status = IRIS_IMPL_STATUS_OK;
    IRIS_IMPL_EVENT_PAYLOAD payload;
    UBYTE os_err = 0;

    payload.event_type = E_IRIS_IMPL_EVENT_CLASS_TIMER;
    payload.u.timer_info.timer_event = E_IRIS_IMPL_TIMER_EVENT_SETTIMER;
    payload.u.timer_info.timeout_ms  = timeout_ms;
    payload.u.timer_info.p_user_data = p_user_data;
    payload.u.timer_info.ntfy_func   = ntfy_func;
    payload.u.timer_info.u.p_timer_handle = p_timer_handle;
    payload.u.timer_info.p_status = &status;

    ret_status = IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_TIMER, 
                                  (void*)&payload,
                                  sizeof(IRIS_IMPL_EVENT_PAYLOAD));
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(ret_status));

    /* Block the caller until timer is created */
    OSSemPend(f_p_timer_sync_sem, OS_NO_TIMEOUT, &os_err);

    ret_status = status;

EXIT_POINT:
    return ret_status;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_ClearTimeout
 *****************************************************************************/
 /*!
 *  \brief        clear the timer timeout
 *
 * \param[in]     p_timer_handle - Timer Handle
 *
 *  \return        IRIS_IMPL_STATUS_OK - if timer is created
 *                 IRIS_IMPL_STATUS_FAILED - if fails to create timer
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_ClearTimeout(_in_ TIMER_HANDLE timer_handle)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    IRIS_IMPL_STATUS ret_status = IRIS_IMPL_STATUS_OK;
    IRIS_IMPL_EVENT_PAYLOAD payload;
    UBYTE os_err = 0;

    payload.event_type = E_IRIS_IMPL_EVENT_CLASS_TIMER;
    payload.u.timer_info.timer_event = E_IRIS_IMPL_TIMER_EVENT_CLEARTIMER;
    payload.u.timer_info.u.timer_handle = timer_handle;
    payload.u.timer_info.p_status = &status;

    ret_status = IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_TIMER, 
                                  (void*)&payload,
                                  sizeof(IRIS_IMPL_EVENT_PAYLOAD));
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(ret_status));

    /* Block the caller until timer is cleared */
    OSSemPend(f_p_timer_sync_sem, OS_NO_TIMEOUT, &os_err);

    ret_status = status;

EXIT_POINT:
    return ret_status;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_GetMainThreadId
 *****************************************************************************/
 /*!
 *  \brief        Returns the IRISWrapper main thread ID
 *
 *
 *  \return        Returns f_iris_impl_thr_id.
 *
 *****************************************************************************/
int IRIS_IMPL_UTIL_GetMainThreadId(void)
{
    return f_iris_impl_thr_id;
}


/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_PostEvent
 *****************************************************************************/
 /*!
 *  \brief         post events to main Thread
 *
 * \param[in]      event - event class
 * \param[in]      p_payload - event payload
 * \param[in]      payload_size -> payload size
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Term succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Term fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_PostEvent(_in_ uintptr_t event,
                                   _in_ const void *p_payload,
                                   _in_ size_t payload_size)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;


    IRIS_LOG_PARAMS(("event [%u] p_payload [%p] payload_size [%lu]",
                        event, p_payload, payload_size));

    status = SYSTEMITC_API_PostEvent(&f_iris_impl_thr_queue, event, p_payload, payload_size);

    if (!(SYSTEM_STATUS_IS_OK(status)))
    {
        IRIS_LOG_FATAL(("IrisWrapper PostEvent failed"));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        IRIS_LOG_INFO(("IrisWrapper PostEvent is successful"));
        status = IRIS_IMPL_STATUS_OK;
    }

    return status;
}
/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : iris_impl_util_Main_Thread
 *****************************************************************************/
 /*!
 *  \brief         IRISWRAPPER main Thread
 *
 * \param[in]      arg - args
 *
 *
 *****************************************************************************/
static void *iris_impl_util_Main_Thread(void *arg)
{
    SYSTEM_STATUS   status = SYSTEMITC_NOT_OK;
    bool irisWrap_thread_exit = false;
    uintptr_t   itc_event;
    size_t      payload_size;
    IRIS_IMPL_EVENT_PAYLOAD payload = {0};
    E_IRIS_IMPL_EVENT_CLASS irisWrap_event;
    int32_t      poll_timeout = SYSTEMITC_API_PEND_FOREVER;
    uint32_t            idx = 0u;
    void* eventInfo;

    arg = arg; /* Intentional assignment */

    f_iris_impl_thr_id = GETTID();

    /* Initialize TIMERS before Thread loop starts */
    for (idx = 0u; idx < ARRAY_SIZE(f_timer_requests); idx++)
    {
        f_timer_requests[idx].timer_handle = TIMER_HANDLE_INVALID;
    }

    while(false == irisWrap_thread_exit)
    {
        status = SYSTEMITC_API_PendEvent(&f_iris_impl_thr_queue, poll_timeout);

        if(SYSTEM_STATUS_IS_OK(status))
        {
            payload_size = sizeof(IRIS_IMPL_EVENT_PAYLOAD);

            memset(&payload, 0, payload_size);

            status = SYSTEMITC_API_ReadEvent(&f_iris_impl_thr_queue, &itc_event,
                                             (void *)&payload, &payload_size);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                irisWrap_event = itc_event;

                IRIS_LOG_INFO(("Event Received: %s", iris_impl_util_EventToString(irisWrap_event)));

                switch(irisWrap_event)
                {
                    case E_IRIS_IMPL_EVENT_CLASS_INIT:
                        if(payload.event_handler != NULL)
                        {
                            eventInfo = (void*) &payload.u.init_term;
                            payload.event_handler(eventInfo);
                        }
                        break;
                    case E_IRIS_IMPL_EVENT_CLASS_TERM:
                        irisWrap_thread_exit = true;
                        break;
                    case E_IRIS_IMPL_EVENT_CLASS_ACTIVE:
                        break;
                    case E_IRIS_IMPL_EVENT_CLASS_NEW_NIT_UPDATE:
                        IRIS_MPL_DATA_DISC_NITEventHandlings();
                        break;

                    case E_IRIS_IMPL_EVENT_CLASS_DISK_READY:
                        IRIS_MPL_STORAGE_NotifyDiskReady();
                        break;
                    case E_IRIS_IMPL_EVENT_CLASS_DISK_SUSPEND:
                        IRIS_MPL_STORAGE_NotifyDiskSuspend();
                        break;
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
                    case E_IRIS_IMPL_EVENT_CLASS_VALIDATE_TENANT_AND_NOTIFY:
                        IRIS_MPL_DATA_ValidateTenantAndNotify();
                        break;
#endif
                    case E_IRIS_IMPL_EVENT_CLASS_TIMER:

                        iris_impl_util_TimerEventHandler(payload.u.timer_info);

                        break;
                    default:
                        IRIS_LOG_WARN(("Event not handled %d", irisWrap_event));
                        break;
                }
            }
        }

        poll_timeout = iris_impl_util_CheckTimersAndGetPollTimeout();
    }

    return NULL;
}


/******************************************************************************
 *  Function Name : iris_impl_util_CheckTimersAndGetPollTimeout
 *****************************************************************************/
 /*!
 *  \brief         PollTime out Handler
 *
 *
 *  \return        Returns timeout value.
 *
 *****************************************************************************/
static int32_t iris_impl_util_CheckTimersAndGetPollTimeout(void)
{
    int32_t poll_timeout = SYSTEMITC_API_PEND_FOREVER;
    uint32_t idx = 0u;
    uint32_t current_time_ms = 0u;

    current_time_ms = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
    /* notify any expired timers */
    for (idx = 0u; idx < ARRAY_SIZE(f_timer_requests); idx++)
    {
        if (f_timer_requests[idx].timer_handle != TIMER_HANDLE_INVALID)
        {
            int32_t time_left = (int32_t)(f_timer_requests[idx].abs_timeout_ms - current_time_ms);

            if (time_left <= 0)
            {
                /* clear the entry before notify to allow set from handler */
                TIMER_REQUEST l_timer = f_timer_requests[idx];
                f_timer_requests[idx].timer_handle = TIMER_HANDLE_INVALID;
                l_timer.notify_func(l_timer.timer_handle, l_timer.p_user_data);
            }
        }
    }

    /* find the nearest timeout to wait for */
    for (idx = 0; idx < ARRAY_SIZE(f_timer_requests); idx++)
    {
        if (f_timer_requests[idx].timer_handle != TIMER_HANDLE_INVALID)
        {
            int32_t time_left = (int32_t)(f_timer_requests[idx].abs_timeout_ms -
                                                    current_time_ms);
            if ((poll_timeout == SYSTEMITC_API_PEND_FOREVER) ||
                (time_left < poll_timeout))
            {
                poll_timeout = time_left;
            }
        }
    }

    return poll_timeout;
}

#if defined(BUILD_TYPE_DEBUG)
/******************************************************************************
 *  Function Name : iris_impl_util_EventToString
 *****************************************************************************/
 /*!
 *  \brief         IRISWRAPPER event handler
 *
 * \param[in]      E_IRIS_WRAP_EVENT - evnt type
 *
 * \return        Returns event name.
 *****************************************************************************/
static char* iris_impl_util_EventToString(E_IRIS_IMPL_EVENT_CLASS event)
{
    switch (event)
    {
        case E_IRIS_IMPL_EVENT_CLASS_INIT:
            return "INIT EVENT";
        break;

        case E_IRIS_IMPL_EVENT_CLASS_TERM:
            return "TERM EVENT";
        break;

        case E_IRIS_IMPL_EVENT_CLASS_ACTIVE:
            return "ACTIVE_EVENT";
        break;

        case E_IRIS_IMPL_EVENT_CLASS_NEW_NIT_UPDATE:
           return "NEW_NIT_UPDATE EVENT";
        break;

        case E_IRIS_IMPL_EVENT_CLASS_DISK_READY:
           return "DISK_READY";
        break;

        case E_IRIS_IMPL_EVENT_CLASS_VALIDATE_TENANT_AND_NOTIFY:
           return "VALIDATE_TENANT";
        break;

        case E_IRIS_IMPL_EVENT_CLASS_TIMER:
            return "TIMER EVENT";
        break;

        default:
            return "UNKNOWN";
    }
}
#endif

/******************************************************************************
 *  Function Name : iris_impl_util_TimerEventHandler
 *****************************************************************************/
 /*!
 *  \brief         IRISWRAPPER Timer event handler
 *
 * \param[in]      IRIS_IMPL_TIMER_INFO - timer info
 *
 * \return        void
 *****************************************************************************/
static void iris_impl_util_TimerEventHandler(IRIS_IMPL_TIMER_INFO timer_info)
{
    IRIS_LOG_FN_ENTRY(("iris_impl_util_TimerEventHandler"));

    switch(timer_info.timer_event)
    {
        case E_IRIS_IMPL_TIMER_EVENT_SETTIMER:
            iris_impl_util_SetTimeout(&timer_info);
            break;

        case E_IRIS_IMPL_TIMER_EVENT_CLEARTIMER:
            iris_impl_util_ClearTimeout(&timer_info);
            break;

        default:
            IRIS_LOG_ERROR(("Unexpected event %u", timer_info.timer_event));
            break;
    }
}

/******************************************************************************
 *  Function Name : iris_impl_util_SetTimeout
 *****************************************************************************/
 /*!
 *  \brief         Create timer handle and response
 *
 * \param[in]      IRIS_IMPL_TIMER_INFO - timer info
 *
 * \return        void
 *****************************************************************************/
static void iris_impl_util_SetTimeout(IRIS_IMPL_TIMER_INFO *p_timer_info)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    static uint32_t static_counter = 0u;
    uint32_t         systime_ms;
    TIMER_HANDLE timer_handle;

    uint32_t idx = 0u;

    *p_timer_info->u.p_timer_handle = TIMER_HANDLE_INVALID;

    /* handle request to register */
    for (idx = 0u; idx < ARRAY_SIZE(f_timer_requests); idx++)
    {
        /* check if current entry is not in use */
        if (f_timer_requests[idx].timer_handle == TIMER_HANDLE_INVALID)
        {
            timer_handle = CREATE_UNIQUE_TIMER_HANDLE(idx, static_counter);

            static_counter++;

            f_timer_requests[idx].timer_handle = timer_handle;

            systime_ms = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();

            f_timer_requests[idx].abs_timeout_ms = systime_ms + p_timer_info->timeout_ms;
            f_timer_requests[idx].notify_func = p_timer_info->ntfy_func;
            f_timer_requests[idx].p_user_data = p_timer_info->p_user_data;
            *p_timer_info->u.p_timer_handle = timer_handle;
            ret_stat = IRIS_IMPL_STATUS_OK;

            break;
        }
    }

    *p_timer_info->p_status = ret_stat;
    IRIS_CHECK_STATUS_E(ret_stat, "iris_impl_util_SetTimeout() FAILED");

   /* Release the semaphore */
    (void) OSSemPost(f_p_timer_sync_sem);
}

/******************************************************************************
 *  Function Name : iris_impl_util_ClearTimeout
 *****************************************************************************/
 /*!
 *  \brief         Clear timer by given handle and response
 *
 * \param[in]      IRIS_IMPL_TIMER_INFO - timer info
 *
 * \return        void
 *****************************************************************************/
static void iris_impl_util_ClearTimeout(IRIS_IMPL_TIMER_INFO *p_timer_info)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    uint32_t idx = 0u;

    /* look for the client that want to unregister */
    for (idx = 0u; idx < ARRAY_SIZE(f_timer_requests); idx++)
    {
        if (f_timer_requests[idx].timer_handle == p_timer_info->u.timer_handle)
        {
            f_timer_requests[idx].timer_handle = TIMER_HANDLE_INVALID;
            ret_stat = IRIS_IMPL_STATUS_OK;
            break;
        }
    }

    *p_timer_info->p_status = ret_stat;
    IRIS_CHECK_STATUS_E(ret_stat, "iris_impl_util_ClearTimeout() FAILED! Handle %x", p_timer_info->u.timer_handle);

    /* Release the semaphore */
    (void) OSSemPost(f_p_timer_sync_sem);
}

