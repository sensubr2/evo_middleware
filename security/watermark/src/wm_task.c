/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark core functionality
*  File Name           :  wm_task.c
*  Description         :  Internal function of watermark                      *
*  Author              :  pmahimai and muthb
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "stdint.h"
#include "stdbool.h"

#include "type.h"
#include "ucos.h"

#include "xtvtypes.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apigui.h"
#include "apixdbg.h"
#include "api_dvci.h"
#include "apievent.h"
#include "coretask.h"

#include "wm_api.h"
#include "wm_internal.h"
#include "wm_log.h"
#include "wm_task.h"
#include "wm_common.h"

#if defined(CIVOL_WATER_MARKING_USED)
#include "wm_civolution.h"
#endif /* CIVOL_WATER_MARKING_USED */

#if defined(RWM_WATER_MARKING_USED)
#include "wm_rwm.h"
#endif /* RWM_WATER_MARKING_USED */

/*******************************************************************************
* defines
*******************************************************************************/
#define WM_PAYLOAD_SIZE                         (255)           /*Payload size for event */

/*******************************************************************************
* typedefs
*******************************************************************************/
typedef WM_STATUS (*WATERMARK_MSG_HANDLER) (uint32_t event,void* payload,uint32_t payload_length, WM_PL_SYNC_RETURN* ret_pl);

/*******************************************************************************
 * Global declaration
 *******************************************************************************/
OS_EVENT *WM_EV_QUEUE = NULL;

/*******************************************************************************
 * Extern declaration
 *******************************************************************************/
extern OS_EVENT *task_sync_sem;

/*******************************************************************************
*  Static declaration
*******************************************************************************/

/*******************************************************************************
*  Static function declaration
*******************************************************************************/
static WM_STATUS WaterMark_EventHandler (uint32_t event,void* payload,uint32_t payload_length, WM_PL_SYNC_RETURN* ret_pl);

/*******************************************************************************
*  Static definition
*******************************************************************************/
static WATERMARK_MSG_HANDLER fp_post_msg_to_wm_handler = WaterMark_EventHandler;

/******************************************************************************
*  Function Name : WaterMark_PostEventToWmThread
*  Description   : posts events to the handlers
*  Parameters    : None
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_PostEventToWmThread(uint32_t event, const void* payload, uint32_t payload_length)
{
    WM_STATUS ret_status = WM_STATUS_FAILED;
    OS_STATUS os_status = OS_FAILURE;

    WM_DECLARE_FUNCTION(("WaterMark_PostEventToWmThread"));
    WM_LOG_FN_ENTRY();

    WM_LOG_PARAMS(("WaterMark_PostEventToWmThread : event 0x%X, payload_length %d, payload 0x%p",event, payload_length, payload));

    os_status = OSQEasyPost(payload,
               payload_length,
               WM_EV_QUEUE,
               OSGetTaskID(),
               WATERMARK_TASK,
               event);

    WM_LOG_EVENT(("WaterMark_PostEventToWmThread : OSQEasyPost Event 0x%X, payload_length %d, payload 0x%X, os_status %u",
        event, payload_length, payload, os_status));

    if(OS_NO_ERR != os_status)
    {
        WM_LOG_FATAL(("WaterMark_PostEventToWmThread Failed : OSQEasyPost Event 0x%X, payload_length %d, payload 0x%X, os_status %u",
        event, payload_length, payload, os_status));
    }

    ret_status = ((os_status == OS_NO_ERR)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*  Function Name : WaterMark_SyncPostEventToWmThread
*  Description   : Sync posts events to the handlers
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_SyncPostEventToWmThread (uint32_t event,void* payload,uint32_t payload_len, void* ret_pl, uint32_t ret_pl_len)
{
    WM_STATUS   ret_status  = WM_STATUS_FAILED;
    OS_STATUS   os_status   = OS_FAILURE;
    uint32_t    ret_ev      = 0;

    WM_DECLARE_FUNCTION(("WaterMark_SyncPostEventToWmThread"));
    WM_LOG_FN_ENTRY();

    WM_LOG_PARAMS(("WaterMark_SyncPostEventToWmThread : event 0x%X, payload_length %d, payload 0x%p, ret_pl 0x%X, ret_pl_len %u",
        event, payload_len, payload, ret_pl, ret_pl_len));

    os_status = OSQEasyPostSync(payload,
                                payload_len,
                                WM_EV_QUEUE,
                                OSGetTaskID(),
                                WATERMARK_TASK,
                                event,
                                &ret_ev,
                                ret_pl,
                                ret_pl_len );

    WM_LOG_EVENT(("WaterMark_SyncPostEventToWmThread : OSQEasyPost 0x%X, payload_len %u, payload 0x%X, ret_pl 0x%X, ret_pl_len %u, os_status %u",
        event, payload_len, payload, ret_pl, ret_pl_len, os_status));

    if(OS_NO_ERR == os_status)
    {
        WM_LOG_INFO2(("WaterMark_SyncPostEventToWmThread Success : OSQEasyPost 0x%X, payload_len %u, payload 0x%X, ret_pl 0x%X, ret_pl_len %u, os_status %u",
        event, payload_len, payload, ret_pl, ret_pl_len, os_status));
    }
    else
    {
        /* Error in posting the event */
        WM_LOG_FATAL(("WaterMark_SyncPostEventToWmThread Failed : OSQEasyPost 0x%X, payload_len %u, payload 0x%X, ret_pl 0x%X, ret_pl_len %u, os_status %u",
        event, payload_len, payload, ret_pl, ret_pl_len, os_status));
    }

    ret_status = ((os_status == OS_NO_ERR)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/* thread will be running until it gets some msg from msg queue depending on message it will do particular tasks.*/
void WaterMarkTask(void* pdata)
{
    WM_STATUS               ret_status      = WM_STATUS_FAILED;
    uint8_t                 is_thread_alive = true;
    OSMsg                   *msg            = NULL;
    void                    *payload        = NULL;
    WM_PL_SYNC_RETURN       ret_pl          = { 0 };
    uint32_t                event           = 0;
    uint8_t                 err;

    WM_DECLARE_FUNCTION("WaterMarkTask");
    WM_LOG_FN_ENTRY();

    pdata = pdata; //To avoid warning

    /* Wait for the task synchronisation semaphore */
    (void)OSSemPend (task_sync_sem, OS_NO_TIMEOUT, &err);

    /* Water mark Initialisation goes here. */
    ret_status = WaterMark_Init ();

    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("WaterMarkTask : WaterMark_Init Failed status = 0x%X ",ret_status));
    }

    /* Now return the semaphore back to the system */
    (void)OSSemPost(task_sync_sem);

    while(is_thread_alive)
    {
        msg = (OSMsg *)OSQPend(WM_EV_QUEUE, OS_NO_TIMEOUT, &err);

        if(NULL != msg)
        {
            WM_LOG_EVENT(("WaterMarkTask : NewEventFromQ [%lu]msg_pl[0x%X]msg_len[%u]source_id[0x%X]dest_id[0x%X]\n",
                msg->msg_ev,
                msg->msg_pl,
                msg->msg_len,
                msg->source_id,
                msg->dest_id ));

            event = msg->msg_ev;
            payload = msg->msg_pl;

            if(WM_EVENT_TERMINATE_THREAD == event)
            {
                is_thread_alive = false;
                continue;
            }

            ret_status = fp_post_msg_to_wm_handler(event, payload, msg->msg_len, &ret_pl);

            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_ERROR(("WaterMarkTask : WM Msg Handler error status = 0x%X, event %lu, payload 0x%X, msg_len %u",
                    ret_status, event, payload, msg->msg_len));
            }

            if(msg->mailbox)
            {
                OSSyncResponse(&ret_pl, sizeof(ret_pl), msg->mailbox, WATERMARK_TASK, 0, event, msg->mb_count);
            }

            OSFreeMsgBuffer(msg);
        }
        else
        {
            WM_LOG_FATAL(("WaterMarkTask : OSQPend Error = 0x%X",err));
        }
    }

    WM_LOG_FN_EXIT(ret_status);
}


static WM_STATUS WaterMark_EventHandler (uint32_t event,void* payload,uint32_t payload_length, WM_PL_SYNC_RETURN* ret_pl)
{
    WM_STATUS ret_status = WM_STATUS_FAILED;
    WM_PL_CIVOL_DYNAMIC_INDEX_UPDATE *wm_payload = NULL;
    WM_DECLARE_FUNCTION("WaterMark_EventHandler ");
    WM_LOG_FN_ENTRY();
    switch(event)
    {
#if (defined(CIVOL_WATER_MARKING_USED) || defined(RWM_WATER_MARKING_USED))
        case WM_EVENT_INIT_WM_PLANE:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_INIT_WM_PLANE [%lu]", OSTimeGet()));
            ret_status = WmCommon_ProcessPlaneInit(event, payload);
        }
           break;
        case WM_EVENT_RESOLUTION_CHANGE:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_RESOLUTION_CHANGE [%lu]", OSTimeGet()));
            ret_status = WmCommon_ProcessResolutionChange(event, payload);
        }
            break;
        case WM_EVENT_DESTROY_WM_PLANE:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_DESTROY_WM_PLANE [%lu]", OSTimeGet()));
            ret_status = WmCommon_ProcessPlaneDestroy(event, payload);
        }
            break;
        case WM_EVENT_PLANE_INIT_COMPLETED:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_PLANE_INIT_COMPLETED [%lu]", OSTimeGet()));
            ret_status = WmCommon_ProcessInitCompleted(event,payload);
        }
            break;
        case WM_EVENT_ENABLE_WATERMARK:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler  : WM_EVENT_ENABLE_WATERMARK [%lu]", OSTimeGet()));
            ret_status = WmCommon_ProcessEnableWatermarking(event,payload);
        }
            break;
        case WM_EVENT_DISABLE_WATERMARK:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_DISABLE_WATERMARK [%lu]", OSTimeGet()));
            ret_status = WmCommon_ProcessDisableWatermarking(event,payload);
        }
            break;
#endif /*(CIVOL_WATER_MARKING_USED) || defined(RWM_WATER_MARKING_USED)*/
#if defined(CIVOL_WATER_MARKING_USED)
        case WM_EVENT_BOOTUP_TIME_UPDATE:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_BOOTUP_TIME_UPDATE [%lu]", OSTimeGet()));
            ret_status = WmCivol_ProcessUpdateBootupTime(event, payload);
        }
            break;
        case WM_EVENT_TIME_CODE_UPDATE:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_TIME_CODE_UPDATE [%lu]", OSTimeGet()));
            ret_status = WmCivol_ProcessTimeCodeUpdate(event, payload);
        }
            break;
        case WM_EVENT_SURFACE_UPDATE:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_SURFACE_UPDATE [%lu]", OSTimeGet()));
            ret_status = WmCivol_ProcessSurfaceUpdate(event, payload);
        }
            break;
        case WM_EVENT_NEW_UNIQUE_IDENTIFIER:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_NEW_UNIQUE_IDENTIFIER [%lu]", OSTimeGet()));
            ret_status = WmCivol_ProcessUniqueIdentifier(event, payload);
        }
            break;
        case WM_EVENT_DYNAMIC_UPDATE:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_DYNAMIC_UPDATE [%lu]", OSTimeGet()));
            wm_payload = (WM_PL_CIVOL_DYNAMIC_INDEX_UPDATE *)payload;
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_DYNAMIC_UPDATE [%lu] wm_index %d", OSTimeGet(), wm_payload->index_id));
            ret_status = WmCivol_ProcessDynamicUpdate(event, wm_payload->index_id);
        }
            break;
#endif /*CIVOL_WATER_MARKING_USED*/

#if defined(RWM_WATER_MARKING_USED)
        case WM_EVENT_GET_PRESENTATION_ID:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_GET_PRESENTATION_ID [%lu]", OSTimeGet()));
            ret_status = WmRwm_ProcessPresentationID(event, payload, ret_pl);
        }
            break;
        case WM_EVENT_NEW_IMAGE_ARRIVED:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_NEW_IMAGE_ARRIVED [%lu]", OSTimeGet()));
            ret_status = WmRwm_ProcessNewImageArrived(event, payload);
        }
            break;
#endif /*RWM_WATER_MARKING_USED*/

#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
        case WM_EVENT_SWITCH_WM_MODEL:
        {
            WM_LOG_INFO1(("WaterMark_EventHandler : WM_EVENT_SWITCH_WM_MODEL [%lu]", OSTimeGet()));
            ret_status = WmCommon_ProcessWmModelChange(event, payload);
        }
            break;
#endif /*(CIVOL_WATER_MARKING_USED) && (RWM_WATER_MARKING_USED)*/
        default:
        {
             WM_LOG_ERROR(("WaterMark_EventHandler : UNKNOWN Event : %d, [%lu]", event , OSTimeGet()));
            ret_status = WM_STATUS_UNKNOWN_EVENT;
        }
            break;
    }
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_ERROR(("WaterMark_EventHandler : EXIT Event:%u handling error:0x%X, payload 0x%X, payload_length %u, [%lu]",
            event, ret_status, payload, payload_length, OSTimeGet()));
    }
    else
    {
        WM_LOG_INFO3(("WaterMark_EventHandler : EXIT event:%u, Process Completed [%lu]\n", event, OSTimeGet()));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

