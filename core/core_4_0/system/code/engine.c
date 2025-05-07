/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Phase One API
*  Task/Module Name    : system
*  File Name           : engine.c
*  Author              : Peter Rogers
*  Originated          :
*
*  Description         : Application Engine
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.5  $$Author:   umeshns  $$Date:   May 18 2006 00:41:00  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "appqueue.h"
#include "apitype.h"
#include "apiinit.h"
#include "apievent.h"
#include "apigui.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "coregui.h"
#include "scrnman.h"
#include "appevent.h"
#include "ca_core.h"
#include "coredbg.h"
#include "core_cfg.h"
#include "sys_eng.h"
#ifdef SW_WATCHDOG_SUPPORT
#include "sw_wdt.h"
#endif
/* Intramodule includes */
#include "engine.h"

#ifdef CDB_USED
#include "apicdb.h"
#endif
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif


static const EVENTHDL *handler_list;
static const EVENTHDL *default_handler_list;
#ifdef POWER_MGR_SUPPORT
static BOOLEAN f_skip_event = FALSE;
#endif
/* declare global data */
OS_EVENT *APP_EV_QUEUE;
OS_EVENT *APP_EV_QUEUE_H_PRIORITY;

OS_EVENT *f_AppQ_msg_sem = NULL;
static USHORT f_high_prio_msg_cnt = 0;

static FP_SEND_CORE_EVENT_TO_APPLICATION f_send_core_event_to_application = NULL;

#ifdef CORE_DROID_TEST
DROID_TESTCALLBACK f_droid_callback = NULL;

/* Droid event callback function */
void Droid_SetTestCallback(DROID_TESTCALLBACK callback)
{
    f_droid_callback = callback;
}
#endif /*CORE_DROID_TEST*/

#ifdef POWER_MGR_SUPPORT
static void RegisterTaskAppCbWithPowerMgr(void);
static STATUS TaskAppPowerMgrCB(POWER_STATES power_state);
#endif

/* CQ 775921 */
#ifdef PLAYER_TEST_SUITE
extern BOOLEAN VODTestApp(ULONG event, void *payload);
#endif /* PLAYER_TEST_SUITE */

/* CQ 1268598 */
OS_EVENT* GetDestinationAppQueue(void);

void TaskApp(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    STATUS status = NOT_OK;
    APP_PL_SYNC_RETURN payload;
#ifdef SW_WATCHDOG_SUPPORT
    UBYTE sui8SW_WDT_TaskBitPosition;
    ULONG event;
#endif  /* SW_WATCHDOG_SUPPORT */

    /*Remove warnings as parameter pdata is only required for uniform signature*/
    pdata = pdata;

#ifdef ENABLE_ANDROID_PROFILE
    /*Waiting For Completion of Evolution Graphics Initialization */
    OSSemPend(android_sync_sem, 0, &err);
#endif

    /* init these non task-based modules */
    InitGUI();
    InitScreenManager();

    f_send_core_event_to_application = SendCoreEventToApplication;

    /* synchronise all tasks */
    OSSemPend(run_core_sem, 0, &err);

    InitApplication();

    OSSemPend(task_sync_sem, 0, &err);
    /* ULive00854217 */
#ifdef SW_WATCHDOG_SUPPORT
    sui8SW_WDT_TaskBitPosition = SW_WDT_GetTaskBitIdPosition ();
#endif  /* SW_WATCHDOG_SUPPORT */
    OSSemPost(task_sync_sem);


#ifdef POWER_MGR_SUPPORT
    RegisterTaskAppCbWithPowerMgr();
#endif
    for (;;)
    {
        if (f_high_prio_msg_cnt != 0)
        {
            msg = OSQPend(APP_EV_QUEUE_H_PRIORITY, 1, &err);
            OSSemPend(f_AppQ_msg_sem, 0, &err);
            f_high_prio_msg_cnt--;
            OSSemPost(f_AppQ_msg_sem);
        }
        else
        {
            msg = OSQPend(APP_EV_QUEUE, 0, &err);
        }

        /* SteveT: This code has been changed to fix a problem with the Windows UCOS port       */
        /*         where OSQPend returns with NULL after a timeout.                             */
        /*         However, msg was checked to see if it was NULL later in the function anyway! */

        if (msg) /* don't try and use a NULL buffer */
        {

#ifdef POWER_MGR_SUPPORT
			/* SKIP events which are queued when entering into passive standby until EV_WAKE_UP_FROM_SUSPEND is received. */
	        if ((TRUE == f_skip_event ) && (msg->msg_ev == EV_WAKE_UP_FROM_SUSPEND))
	        {
	            f_skip_event = FALSE;
	        }

            if (FALSE == f_skip_event)
#endif /* POWER_MGR_SUPPORT */
			{
#ifdef CORE_DROID_TEST
                /* Posting the droid event to the application */
                if (f_droid_callback != NULL)
                {
                    f_droid_callback(msg->msg_ev, msg->msg_pl);
                }
#endif /*CORE_DROID_TEST*/

                /* ULive00854217 */
#ifdef SW_WATCHDOG_SUPPORT
            event = (msg == NULL) ? 0 : msg->msg_ev;
            SW_WDT_SetAlive(sui8SW_WDT_TaskBitPosition, event);
#endif  /* SW_WATCHDOG_SUPPORT */

    /* CQ 775921 */
#ifdef PLAYER_TEST_SUITE
                if(FALSE  == VODTestApp(msg->msg_ev, msg->msg_pl))
#endif /* PLAYER_TEST_SUITE */
                {
                    if( msg->msg_ev == EV_DUMMY_MSG)
                    {
                        /* Discard the Dummy event*/
                    }
                    else
                    {
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
                        status = f_send_core_event_to_application(msg->msg_ev, msg->msg_pl, msg->msg_len);
#else
                        status = f_send_core_event_to_application(msg->msg_ev, msg->msg_pl);
#endif
                    }
                    if (msg->mailbox)
                    {
                        payload.status = status;
                        OSSyncResponse(&payload, sizeof(payload), msg->mailbox, APP_TASK, 0, APP_EV_SYNC_RETURN, msg->mb_count);
                    }
                }

                OSFreeMsgBuffer(msg);

			}
        }
    }
}


/*
void StartApplication(void)
{
    SendApplicationEvent(EV_COMMENCE, NULL);
}
*/

STATUS InitHandlerList(const EVENTHDL *initial_handler)
{
    handler_list = initial_handler;
    return (OK);
}

/*! @} */

/****************************************************************************
 *
 *  Function Name : APISetEventCallback
 *
 ******************************************************************************/
/*!
 *  \brief         	This API will be used by Application to set the event call
 *                  back function.
 *
 *  \param[in]      fpEventCallbackFunction The function pointer of the
 *                  callback function.
 *
 *  \return         STATUS			ILLEGAL_PARAMETER / OK
 *
 ******************************************************************************/
STATUS APISetEventCallback(FP_SEND_CORE_EVENT_TO_APPLICATION fpEventCallbackFunction)
{
	STATUS status = ILLEGAL_PARAMETER;
	if(fpEventCallbackFunction != NULL)
	{
		f_send_core_event_to_application = fpEventCallbackFunction;
		status = OK;
	}
	return status;
}

/*! @} */

STATUS APISetHandlerList(const EVENTHDL *h)
{
    handler_list = h;
    return (OK);
}

STATUS APISetDefaultHandlerList(const EVENTHDL *h)
{
    default_handler_list = h;
    return (OK);
}

STATUS APISetMarkerEvent(ULONG marker)
{
    PL_MARKER payload;

    payload.marker = marker;

    return (OSQEasyPost(&payload, sizeof(payload),
            APP_EV_QUEUE, APP_TASK, APP_TASK, EV_MARKER));
}

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE app_events[APP_MAX_EVENT+1];
EVENT_PROFILING app_event_profile = {
                                        "APP",
                                        APP_MAX_EVENT,
                                        0,
                                        app_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
STATUS SendCoreEventToApplication(ULONG event, void *payload, USHORT payload_len)
#else
STATUS SendCoreEventToApplication(ULONG event, void *payload)
#endif
{
    const EVENTHDL *h;
    BOOLEAN found_handler;
    STATUS status;

    found_handler = FALSE;
    status = STATUS_NOT_HANDLED; /* default response if no event handler is found */
    if (handler_list)
    {
        h = handler_list;
        while (h->Handler)
        {
            if ((event & h->event_mask) == h->event)  /* found handler */
            {


                /* Used for event profiling */
                EVENT_TRACE_SET_IN_TIME(app_event_profile, event);


                found_handler = TRUE;
                status = (*h->Handler)(event, payload);
                /* Used for event profiling */
                EVENT_TRACE_SET_OUT_TIME(app_event_profile);
                if (status == STATUS_DEFER_DEFAULT)
                {
                    found_handler = FALSE;
                    break;
                }
                else if (status == STATUS_CONTINUE)
                {
                    h++;
                    /* continue in loop */
                }
                else
                {
                    break; /* from while loop */
                }


            }
            else
            {
                h++; /* try next handler */
            }
        }
    }

    if ((default_handler_list) && (!found_handler))
    {
        h = default_handler_list;
        while (h->Handler)
        {
            if ((event & h->event_mask) == h->event)  /* found handler */
            {

                /* Used for event profiling */
                EVENT_TRACE_SET_IN_TIME(app_event_profile, event);

                found_handler = TRUE;
                status = (*h->Handler)(event, payload);
                /* defer to default is ignored as already in default */

                /* Used for event profiling */
                EVENT_TRACE_SET_OUT_TIME(app_event_profile);

                if (status == STATUS_CONTINUE)
                {
                    h++;
                    /* continue in loop */
                }
                else
                {
                    break; /* from while loop */
                }
            }
            else
            {
                h++; /* try next handler */
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CORE_PostApplicationEvent
 *  Description   : This function will post an event to the application event queue
 *
 *  Parameters    : ULONG event
 *                : void *payload
 *                : int payload_length
 *
 *  Changes       :
 *
 *  Returns       : void *
 *
 ******************************************************************************/
int CORE_PostApplicationEvent(ULONG event, void *payload, int payload_length)
{
    if(payload)
    {
        return(OSQEasyPost(payload,
                           (UBYTE)payload_length,
                           APP_EV_QUEUE,
                           OSGetTaskID(),
                           APP_TASK,
                           event));
    }

    return(NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : CORE_PostApplicationEventEx
 *  Description   : This function will post an event to the application event queue
 *                  based on priority, if queue_priority is APPQUEUE_PRIORITY_HIGH
 *                  then event will be posted to APP_EV_QUEUE_H_PRIORITY queue
 *                  otherwise post event to Low Priority App Queue .
 *
 *  Parameters    : ULONG event
 *                : void *payload
 *                : int payload_length
 *                : UBYTE queue_priority
 *
 *  Changes       :
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/

int CORE_PostApplicationEventEx(ULONG event, void *payload, int payload_length, UBYTE queue_priority)
{
    STATUS status = NOT_OK;
    UBYTE err;

    if(payload)
    {
        if(f_AppQ_msg_sem == NULL)
        {
            f_AppQ_msg_sem = OSSemCreate(1);
        }

        if(APPQUEUE_PRIORITY_HIGH == queue_priority)
        {
            status = OSQEasyPost(payload,
                                (UBYTE)payload_length,
                                APP_EV_QUEUE_H_PRIORITY,
                                OSGetTaskID(),
                                APP_TASK,
                                event);

            if (status != OK)
            {
                status = NOT_OK;
                /* Msg Post to high priority App Queue Failed!!!! */
            }
            else
            {
                OSSemPend(f_AppQ_msg_sem, 0, &err);
                f_high_prio_msg_cnt++;
                OSSemPost(f_AppQ_msg_sem);

                status = OSQEasyPost(NULL,
                                    0,
                                    APP_EV_QUEUE,
                                    OSGetTaskID(),
                                    APP_TASK,
                                    EV_DUMMY_MSG);

                if (status != OK)
                {
                    status = NOT_OK;
                    /* Dummy event msg Post Failed!!! */
                }
            }
        }
        else
        {
            status = CORE_PostApplicationEvent(event, payload, payload_length);
        }
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : APISendSelfEvent
 *  Description   : This funtion will post an event to App task
 *
 *
 *  Arguments In    : event
 *                  : *payload          Pointer to payload
 *                  : payload_length    Length of payload.
 *
 *
 *  Modifies      :
 *  Returns       : STATUS
 *                  OK                  On successful
 *                  ILLEGAL_PARAMETER   if payload is null or payload
 *                                      length > OS_MAX_PAYLOAD_SIZE
 *                  NOT_OK              On failure
 *
 ******************************************************************************/
STATUS APISendSelfEvent (ULONG event, void *payload, int payload_length)
{
    STATUS status = NOT_OK;

    /* Validate input parameter */
    if ((payload == NULL) || (payload_length > OS_MAX_PAYLOAD_SIZE))
    {
        status = ILLEGAL_PARAMETER;
    }
    /* Try to post event to Application task */
    else
    {
        status = OSQEasyPost (payload,
                             (UBYTE)payload_length,
                              APP_EV_QUEUE,
                              OSGetTaskID(),
                              APP_TASK,
                              event);
        /*
         * OS_NO_ERR and OK are both defined as 0, but are not dependant
         * on each other, therefore just map OS_NO_ERR to OK and all other
         * OS_STATUS values to NOT_OK.
         */
        status = (status == OS_NO_ERR) ? OK : NOT_OK;
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIIsAppEventQueueEmpty
 *  Description   : This funtion will heck if the AppEventQueue is Empty or filled with Event
 *
 *
 *  Arguments In    : OUT: *pQueueStatus - gets the queue empty status
 *
 *
 *  Modifies      :
 *  Returns       : STATUS
 *                  OK                  On successful
 *                  NOT_OK           On failure
 *
 ******************************************************************************/
STATUS APIIsAppEventQueueEmpty(BOOLEAN *pQueueStatus)
{
    STATUS ret = NOT_OK;
    UBYTE event_count;

    ret = OSQGetQueueEntryCount(APP_EV_QUEUE, &event_count);
    if (OS_NO_ERR == ret)
    {
        if (event_count  != 0)
        {
            *pQueueStatus = FALSE;
        }
        else
        {
            *pQueueStatus = TRUE;
        }
        ret = OK;
    }

    return ret;
}

/****************************************************************************
 *
 *  Function Name : GetDestinationAppQueue
 *  Description   : This function will return the Destination queue to which the
 *                  event has to be posted to either APP queue or SDBM queue
 *
 *  Arguments In  : None
 *  Returns       :OS_EVENT* - pointer the destination event queue
 *
 ******************************************************************************/
OS_EVENT* GetDestinationAppQueue(void)
{
    OS_EVENT* app_queue = APP_EV_QUEUE;

#ifdef ENABLE_SERVICE_DB_MANAGER
    app_queue = SDBM_EV_QUEUE;
#endif /* ENABLE_SERVICE_DB_MANAGER8 */

    return app_queue;
}

#ifdef POWER_MGR_SUPPORT
/******************************************************************
 * Function Name : RegisterTaskAppCbWithPowerMgr

 * Description   : This function registers with Power manger for standby notification.

 * Parameters    : NONE

 * Returns       : NONE
*******************************************************************/

static void RegisterTaskAppCbWithPowerMgr(void)
{
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_APPTASK, TaskAppPowerMgrCB))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "RegisterTaskAppCbWithPowerMgr",
                        "PowerManager_CoreInternalRegisterCallback status NOT OK !!!!!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : TaskAppPowerMgrCB
 *  Description   : Callback registered with power manager for notifying system
 *                  standby.
 *
 *
 *  Parameters    : power_state
 *
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
static STATUS TaskAppPowerMgrCB(POWER_STATES power_state)
{
    if ((STANDBY_TO_SHUTDOWN == power_state) || (STANDBY_TO_SUSPEND == power_state))
    {
        /* If f_skip_event is TRUE then APPTask ignores all mesages in Queue */
        f_skip_event = TRUE;
    }

    return OK;
}
#endif
