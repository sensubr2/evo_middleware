/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#include <semaphore.h>
#include <nds/xstd.h>
#include "diag_log.h"
#include "systemobject.h"
#include "systemitc_api.h"
#include "systemlang.h"
#include "captrans_private_common.h"
#include "mcm_common.h"
#include "captrans_itc.h"
#include "captrans_utils.h"


 /* Define the CAPTRANS ITC event handler table */
static CAPTRANS_EVENT_HANDLER CAPTRANS_ITC_handler[] =
{
    {CAPTRANS_ITC_EV_CONNECTION_REQUEST,    CAPTRANS_CONTROL_DoConnectionRequest,       "CAPTRANS_ITC_EV_CONNECTION_REQUEST"},
    {CAPTRANS_ITC_EV_CONNECTION_CLOSED,     CAPTRANS_CONTROL_DoConnectionClosed,        "CAPTRANS_ITC_EV_CONNECTION_CLOSED"},
    {CAPTRANS_ITC_EV_ALARM_EXPIRED,         CAPTRANS_CONTROL_DoStcAlarmCallback,        "CAPTRANS_ITC_EV_ALARM_EXPIRED"},
    {CAPTRANS_ITC_EV_TRANSCODE_TIMING,      CAPTRANS_CONTROL_DoTranscodeTimingCallback, "CAPTRANS_ITC_EV_TRANSCODE_TIMING"},
    {CAPTRANS_ITC_EV_DECODE_DATA,           CAPTRANS_CONTROL_DoDecodeDataForward,       "CAPTRANS_ITC_EV_DECODE_DATA"},
    {CAPTRANS_ITC_EV_CHECK_TTL,             CAPTRANS_CONTROL_DoCheckPendingTTL,         "CAPTRANS_ITC_EV_CHECK_TTL"},
    {CAPTRANS_ITC_EV_FLUSH_JOB_CUES,        CAPTRANS_CONTROL_DoFlushJobCuesCallback,     "CAPTRANS_ITC_EV_FLUSH_JOB_CUES"},

    {CAPTRANS_EV_TERMINATION,               NULL,                                       "CAPTRANS_EV_TERMINATION"} /* terminate list */
};

SYSTEMUTIL_THR_Thread_t CAPTRANS_ITC_ThreadId;

/* Main ITC queue */
SYSTEMITC_API_QUEUE captrans_itc_queue;
SYSTEMITC_API_QUEUE* CAPTRANS_ITC_QUEUE = &captrans_itc_queue;

static void * CAPTRANS_ITC_ThreadEntry(void * arg);



/*===========================================================================*/
/**  @brief Creates and starts the various threads that are used by the
  *  CAPTRANS server component. Currently, these are the CAPTRANS_ITC_Thread.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  *  @post The threads used by the CAPTRANS server component will have been
  *        started
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ITC_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ITC_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* Create event queues */
    l_status = SYSTEMITC_API_CreateEventQueue(CAPTRANS_ITC_QUEUE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create ITC event queue */
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create ITC event queue"));
    }
    l_status |= SYSTEMUTIL_THR_InitThreadParam(&CAPTRANS_ITC_ThreadId);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create signal status thread */
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create main ITC thread"));
    }
    l_status |= CAPTRANS_UTILS_ThreadCreate(&CAPTRANS_ITC_ThreadId, "CAPTRANS_ITC_THREADENTRY", CAPTRANS_ITC_ThreadEntry, NULL, SYSTEMUTIL_THR_STATE_JOINABLE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create signal status thread */
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create main ITC thread"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Destroys the various threads that are used by the CAPTRANS server
  *  component. Currently, these are the CAPTRANS_ITC_Thread. This is done by posting
  *  events to the threads' event queues which, when handled, allow the thread
  *  loops to expire. When the threads have expired, the semaphores that were
  *  used to indicate the end of the thread are destroyed, as are the event
  *  queues for the threads.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  *  @post The threads used by the CAPTRANS server component will have been
  *        shut down
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ITC_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint32_t temp = 1U;
    uint32_t * thread_return_p = &temp;
    void ** thread_return;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ITC_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    thread_return = (void **)&thread_return_p;
    l_status |= SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                CAPTRANS_ITC_EV_SHUTDOWN_THREAD,
                                NULL,
                                0U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to send Main ITC Queue IPC Call"));
    }

    l_status |= SYSTEMUTIL_THR_Join(&CAPTRANS_ITC_ThreadId, thread_return);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to join CAPTRANS_ITC_Thread"));
    }

    l_status |= SYSTEMITC_API_DeleteEventQueue(CAPTRANS_ITC_QUEUE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete event queue: CAPTRANS_ITC_QUEUE"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Handles incoming function calls arriving via ITC.
  *  These calls are on the CAPTRANS_INPUT interface.
  */
/*===========================================================================*/
static void * CAPTRANS_ITC_ThreadEntry(void * arg)
{
    uint8_t payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS ipc_status;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event;
    size_t payload_size;
#else
    uint32_t event;
    uint32_t payload_size;
#endif
    uint32_t do_shutdown = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ITC_ThreadEntry");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_ARG_COULD_BE_CONST(arg);

    DIAG_LOG_INFO(CAPTRANS_LogID, ("Started CAPTRANS Main ITC Thread"));

    while (do_shutdown == 0U)
    {
        /* wait for event */
        ipc_status = SYSTEMITC_API_PendEvent(CAPTRANS_ITC_QUEUE, SYSTEMITC_API_PEND_FOREVER);

        if (ipc_status == SYSTEMITC_OK)
        {
            /* read event */
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            ipc_status = SYSTEMITC_API_ReadEvent(CAPTRANS_ITC_QUEUE, &event, &payload[0], &payload_size);

            if (ipc_status == SYSTEMITC_OK)
            {
                CAPTRANS_EVENT_HANDLER *handler = CAPTRANS_ITC_handler;

                /* Find and call handler */
                while (handler->handler != NULL)
                {
                    if (handler->event == event)
                    {
                        /* CAPTRANS_ITC_EV_TRANSCODE_TIMING and CAPTRANS_ITC_EV_DECODE_DATA are too noisy */
                        if((CAPTRANS_ITC_EV_TRANSCODE_TIMING != event) && (CAPTRANS_ITC_EV_DECODE_DATA != event))
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("Got Main ITC event %s (0x%x)", handler->debug_string, event));
                        }
                        (handler->handler)((void*)payload);
                        break;
                    }
                    else
                    {
                        handler++;
                    }
                }

                if (handler->handler == NULL)
                {
                    if (event == CAPTRANS_ITC_EV_SHUTDOWN_THREAD)
                    {
                        do_shutdown = 1U;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Event not handled 0x%x", event));
                    }
                }
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("ITC_ReadEvent() ERROR 0x%x", ipc_status));
            }
        }
    }

    DIAG_LOG_INFO(CAPTRANS_LogID, ("Shutting down thread"));

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0);

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}
