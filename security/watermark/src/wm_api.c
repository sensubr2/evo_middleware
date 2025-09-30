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
*  Task/Module Name    :  Watermark API's
*  File Name           :  wm_api.c
*  Description         :  API's for accessing the module                      *
*..Author              :  pmahimai and muthb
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
#include "apixdbg.h"
#include "coredbg.h"

#include "wm_api.h"
#include "wm_task.h"
#include "wm_log.h"

#ifdef RWM_WATER_MARKING_USED
#include "wm_rwm.h"
#include "wm_rwm_if.h"
#endif /* RWM_WATER_MARKING_USED */

/*******************************************************************************
 * defines
 *******************************************************************************/

/*******************************************************************************
 * Global variable declaration
 *******************************************************************************/
static  bool            f_wm_initialized    = false;

/*******************************************************************************
 * Extern declaration
 *******************************************************************************/

/*******************************************************************************
 * static variable declaration
 *******************************************************************************/

/*******************************************************************************
 *  Function Name : WaterMark_Init
 *  Description   : Set the initialization status to control other API calls.
 *  Parameters    : None
 *  Returns       : WM_STATUS
 ******************************************************************************/
WM_STATUS WaterMark_Init(void)
{
    WM_STATUS status = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WaterMark_Init");
    WM_LOG_FN_ENTRY();

    if(false == f_wm_initialized)
    {
        do
        {

            /* In future, if any initialization has to be done. DO it here */

            f_wm_initialized = true; /*initalization done*/
            status = WM_STATUS_SUCCESS;
        }while(false);
    }

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_Terminate
*  Description   : disables the watermark and deletes the event queue
*                  (as of now WaterMark_Terminate not used,
*                    so when it is being used need to care of all edge scenarios)
*  Parameters    : none
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_Terminate(void)
{
    WM_STATUS status = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WaterMark_Terminate");
    WM_LOG_FN_ENTRY();

    if(f_wm_initialized == true)
    {
        do
        {
            /*disable watermark before other steps*/
            status = WaterMark_PostEventToWmThread(WM_EVENT_DISABLE_WATERMARK, NULL, 0);
            if (WM_STATUS_SUCCESS != status)
            {
                WM_LOG_FATAL(("WaterMark_Terminate : disable watermark failed status = 0x%X", status));
                break;
            }
            else
            {
                WM_LOG_INFO1(("WaterMark_Terminate : disable watermark Success status = 0x%X", status));
            }

            status = WaterMark_PostEventToWmThread(WM_EVENT_TERMINATE_THREAD, NULL, 0);
            if (WM_STATUS_SUCCESS != status)
            {
                WM_LOG_FATAL(("WaterMark_Terminate : Thread term failed status = 0x%X", status));
                break;
            }
            else
            {
                WM_LOG_INFO1(("WaterMark_Terminate : Thread term Success status = 0x%X", status));
            }

            f_wm_initialized = false;
        } while(false);
    }

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : WaterMark_API_Trigger_Wm
 *  Description   : trigger watermark module to init or reconfigure the plane
 *  Parameters    : param TRUE- WM_EVENT_INIT_WM_PLANE and FALSE WM_EVENT_DESTROY_WM_PLANE
 *  Returns       : WM_STATUS
 ******************************************************************************/
WM_STATUS WaterMark_API_Trigger_Wm(uint32_t param)
{
    WM_STATUS status = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WaterMark_API_Trigger_Wm");
    WM_LOG_FN_ENTRY();

    if ( true == f_wm_initialized )
    {
        /* Whenever we launch OTT APPS.
         * MW has to close all the CDI device and while exiting need to open all CDI device.
         * so while launching ott apps we need to destroy watermark plane and canvas
         * so While exiting ott apps we need to init watermark plane and canvas.
         */
        if (TRUE == param)
        {
            status = WaterMark_PostEventToWmThread(WM_EVENT_INIT_WM_PLANE, NULL, 0);
            if(WM_STATUS_SUCCESS != status)
            {
                WM_LOG_FATAL(("WaterMark_API_Trigger_Wm : Post INIT WATERMARK PLANE event got failed status = 0x%X", status));
            }
            else
            {
                WM_LOG_INFO1(("WaterMark_API_Trigger_Wm : Post INIT WATERMARK PLANE succeeded status = 0x%X", status));
            }
        }
        else  if (FALSE == param)
        {
            status = WaterMark_PostEventToWmThread(WM_EVENT_DESTROY_WM_PLANE, NULL, 0);
            if (WM_STATUS_SUCCESS != status)
            {
                WM_LOG_FATAL(("WaterMark_API_Trigger_Wm : Post DESTROY WATERMARK PLANE got failed status = 0x%X", status));
            }
            else
            {
                WM_LOG_INFO1(("WaterMark_API_Trigger_Wm : Post DESTROY WATERMARK PLANE succeeded status = 0x%X", status));
            }
        }
        else
        {
            WM_LOG_INFO1(("WaterMark_API_Trigger_Wm : Invalid input param: %d ", param));
        }
    }
    else
    {
        WM_LOG_FATAL(("WaterMark_API_Trigger_Wm : Module not initialised status = 0x%X", status));
    }

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_API_Enable_Wm
*  Description   : enables the watermark and also sets the alarm to update watermark
*                  and to update timecode
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Enable_Wm(uint32_t param)
{
    WM_STATUS status = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WaterMark_API_Enable_Wm");
    WM_LOG_FN_ENTRY();

    param = param; /*remove warnings */

    if ( true == f_wm_initialized )
    {
        status = WaterMark_PostEventToWmThread(WM_EVENT_ENABLE_WATERMARK, NULL, 0);
        if(WM_STATUS_SUCCESS != status)
        {
            WM_LOG_FATAL(("WaterMark_API_Enable_Wm : WaterMark_PostEventToWmThread failed status = 0x%X", status));
        }
        else
        {
            WM_LOG_INFO1(("WaterMark_API_Enable_Wm : WaterMark_PostEventToWmThread Success status = 0x%X", status));
        }
    }
    else
    {
        WM_LOG_FATAL(("WaterMark_API_Enable_Wm : Module not initialised status = 0x%X", status));
    }

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_API_Disable_Wm
*  Description   : disables the watermark and also cancels the alarm
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Disable_Wm(uint32_t param)
{
    WM_STATUS status = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WaterMark_API_Disable_Wm");
    WM_LOG_FN_ENTRY();

    param = param;  /*remove warnings */

    if ( true == f_wm_initialized )
    {
        status = WaterMark_PostEventToWmThread(WM_EVENT_DISABLE_WATERMARK, NULL, 0);

        if(WM_STATUS_SUCCESS != status)
        {
            WM_LOG_FATAL(("WaterMark_API_Disable_Wm : WaterMark_PostEventToWmThread failed status = 0x%X", status));
        }
        else
        {
            WM_LOG_INFO1(("WaterMark_API_Disable_Wm : WaterMark_PostEventToWmThread Success status = 0x%X", status));
        }
    }
    else
    {
        WM_LOG_FATAL(("WaterMark_API_Disable_Wm : Module not initialised status = 0x%X", status));
    }

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_API_Notify_Time_Available
*  Description   : when new TOT and TOD received this api gets notified
*                  and it will update the STB time to watermarking
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Notify_Time_Available(uint32_t param)
{
    WM_STATUS  status = WM_STATUS_FAILED;
    param = param;  /*remove warnings */

    WM_DECLARE_FUNCTION("WaterMark_API_Notify_Time_Available");
    WM_LOG_FN_ENTRY();

/* This api will be called for every TOT and TDT update, Time update is needed only for Civolution
*   So no need of load the watermark thread by frequent event posting
*/
#ifdef CIVOL_WATER_MARKING_USED
    if(WM_MODE_CIVOL == WmCommonGetWatermarkingtype())
    {
        /* For every second, update time code is called, which is not required to be updated to NGPTV module.
          So, added check to avoid before posting to minimize the queue and task load
        */
        if(false == WmCivol_IsTimeCodeUpdated())
        {
            status = WaterMark_PostEventToWmThread(WM_EVENT_BOOTUP_TIME_UPDATE, NULL, 0);
            if(WM_STATUS_SUCCESS == status)
            {
                WM_LOG_INFO1(("WaterMark_API_Notify_Time_Available, successfully notified = 0x%X", status));
            }
            else
            {
                WM_LOG_FATAL(("WaterMark_API_Notify_Time_Available : Failed status = 0x%X", status));
            }
        }
        else
        {
             status = WM_STATUS_SUCCESS;
             WM_LOG_INFO1(("WaterMark_API_Notify_Time_Available already updated = 0x%X", status));
        }
    }
    else
    {
        status = WM_STATUS_NOT_SUPPORTED;
        WM_LOG_FATAL(("WaterMark_API_Notify_Time_Available: Watermark is not Civolution  status = 0x%X", status));
    }
#else
    status = WM_STATUS_SUCCESS;
#endif /* CIVOL_WATER_MARKING_USED */

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_API_GetPresentationID
*  Description   : check/returns unique presentation id w.r.t xconnection.
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_GetPresentationID(uint8_t* buff, uint32_t buff_length, uint32_t *bytes_copied)
{
    WM_STATUS status = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WaterMark_API_GetPresentationID");
    WM_LOG_FN_ENTRY();

#ifdef RWM_WATER_MARKING_USED
    if ((NULL != buff) && (0 != buff_length) && (NULL != bytes_copied))
    {
        status = WmRwm_IF_GetPresentationID(buff, buff_length, bytes_copied);

        if(WM_STATUS_SUCCESS != status)
        {
            WM_LOG_FATAL(("WaterMark_API_GetPresentationID Failed buff_length=%u, status = 0x%X", buff_length, status));
        }
        else
        {
            WM_LOG_INFO1(("WaterMark_API_GetPresentationID success buff_length=%u, status = 0x%X", buff_length, status));
        }
    }
    else
    {
        status = WM_STATUS_INVALID_PARAMS;
    }
#else
    status = WM_STATUS_SUCCESS;
#endif /* RWM_WATER_MARKING_USED */

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_API_SetUniqueIdentifier
*  Description   : to update the smart card ID on bootup/on the fly.
*  Parameters    : unique_id - smart card ID
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_SetUniqueIdentifier(uint32_t    unique_id)
{
    WM_STATUS status = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WaterMark_API_SetUniqueIdentifier");
    WM_LOG_FN_ENTRY();

    if (0 != unique_id)
    {
        status = WaterMark_PostEventToWmThread(WM_EVENT_NEW_UNIQUE_IDENTIFIER, &unique_id, sizeof(unique_id));
        if(WM_STATUS_SUCCESS == status)
        {
            WM_LOG_INFO1(("WaterMark_API_SetUniqueIdentifier, PostEventToWmThread successfully notified = 0x%X", status));
        }
        else
        {
            WM_LOG_ERROR(("WaterMark_API_SetUniqueIdentifier, PostEventToWmThread notification Failed  = 0x%X", status));
        }
    }
    else
    {
        status = WM_STATUS_INVALID_PARAMS;
    }

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_API_CivolDynamicUpdate
*  Description   : enables the dynamic watermark on the basis of index from UCCS
*  Parameters    : index
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_CivolDynamicUpdate(uint8_t wm_index)
{
#if defined(CIVOL_WATER_MARKING_DYNAMIC_USED)
    WM_STATUS status = WM_STATUS_FAILED;
    static ULONG prev_watermark_id = 0xFFFFFFFF;
    STATUS ret_status = NOT_OK;
    WM_PL_CIVOL_DYNAMIC_INDEX_UPDATE payload = {0};

    WM_DECLARE_FUNCTION("WaterMark_API_CivolDynamicUpdate");
    WM_LOG_FN_ENTRY();

    if(WM_MODE_CIVOL == WmCommonGetWatermarkingtype())
    {
        /* WM index has been reduced by 1 as WM array data starts with index 0 */
        wm_index = wm_index-1;

        payload.index_id = wm_index;

        if ( wm_index != prev_watermark_id)
        {
            if ( true == f_wm_initialized )
            {
                status = WaterMark_PostEventToWmThread(WM_EVENT_DYNAMIC_UPDATE, (void*)&payload, sizeof(WM_PL_CIVOL_DYNAMIC_INDEX_UPDATE));
                if(WM_STATUS_SUCCESS != status)
                {
                    WM_LOG_FATAL(("WaterMark_API_CivolDynamicUpdate : WaterMark_PostEventToWmThread failed status = 0x%X", status));
                }
                else
                {
                    WM_LOG_INFO1(("WaterMark_API_CivolDynamicUpdate : WaterMark_PostEventToWmThread Success wm_index=%d prev_watermark_id=%d status = 0x%X", wm_index,prev_watermark_id,status));
                    prev_watermark_id = wm_index;
                }
            }
            else
            {
                WM_LOG_FATAL(("WaterMark_API_CivolDynamicUpdate : Module not initialised status = 0x%X", status));
            }
        }
        else
        {
            status = WM_STATUS_SUCCESS;
        }
    }
    else
    {
        status = WM_STATUS_FAILED;
        WM_LOG_FATAL(("WaterMark_API_CivolDynamicUpdate: Watermark is not Civolution  status = 0x%X", status));
    }

    ret_status = ((status == WM_STATUS_SUCCESS)? OK : NOT_OK);
    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
#else /* CIVOL_WATER_MARKING_DYNAMIC_USED */
    WM_LOG_FATAL(("WaterMark_API_CivolDynamicUpdate : Feature CIVOL_WATER_MARKING_DYNAMIC_USED is not supported"));
    return WM_STATUS_NOT_SUPPORTED;
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */
}

/*******************************************************************************
*  Function Name : WaterMark_API_UpdateComponentStatus
*  Description   : To render rwm image based on video component status.
                    For RWM, we need to render the image only when video is running.
                    In other cases, we need to disable rendering.
                    This is not supported for civolution watermarking.
*  Parameters    : PL_COMPONENT_STATUS *payload
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_UpdateComponentStatus(void *payload)
{
    WM_STATUS           status          = WM_STATUS_FAILED;
    PL_COMPONENT_STATUS *pl_component   = (PL_COMPONENT_STATUS*)payload;

    WM_DECLARE_FUNCTION("WaterMark_API_UpdateComponentStatus");
    WM_LOG_FN_ENTRY();

#ifdef RWM_WATER_MARKING_USED
    if(WM_MODE_RWM == WmCommonGetWatermarkingtype())
    {
        if (( NULL != pl_component) && ( true == f_wm_initialized ))
        {
            if ( CT_VIDEO == pl_component->component )
            {
                if ( CS_RUNNING == pl_component->status )
                {
                    WM_LOG_INFO1(("WaterMark_API_UpdateComponentStatus : CT_VIDEO status CS_RUNNING"));

                    status = WaterMark_PostEventToWmThread(WM_EVENT_ENABLE_WATERMARK, NULL, 0);

                    if( WM_STATUS_SUCCESS != status )
                    {
                        WM_LOG_FATAL(("WaterMark_API_UpdateComponentStatus : WaterMark_PostEventToWmThread(ENABLE) failed status = 0x%X\n", status));
                    }
                }
                else if (( CS_NOT_RUNNING == pl_component->status ) || ( CS_AWAITING_CW_VALID == pl_component->status ))
                {
                    WM_LOG_INFO1(("WaterMark_API_UpdateComponentStatus : CT_VIDEO status NOT_RUNNING[%u]", pl_component->status));

                    status = WaterMark_PostEventToWmThread(WM_EVENT_DISABLE_WATERMARK, NULL, 0);

                    if( WM_STATUS_SUCCESS != status )
                    {
                        WM_LOG_FATAL(("WaterMark_API_UpdateComponentStatus : WaterMark_PostEventToWmThread(DISABLE) failed status = 0x%X\n", status));
                    }
                }
            }

            WM_LOG_INFO2(("WaterMark_API_UpdateComponentStatus : xconn = 0x%X component = 0x%X comp_status = 0x%X status = 0x%X",
                            pl_component->xconnection,pl_component->component,pl_component->status,status));
        }
        else
        {
            WM_LOG_FATAL(("WaterMark_API_UpdateComponentStatus : Invalid Param pl_component = 0x%X or Mod[%u]\n",pl_component, f_wm_initialized));
            status = WM_STATUS_INVALID_PARAMS;
        }
    }
    else
    {
        status = WM_STATUS_NOT_SUPPORTED;
        WM_LOG_FATAL(("WaterMark_API_UpdateComponentStatus: Watermark is not RWM	status = 0x%X", status));
    }
#else /* RWM_WATER_MARKING_USED */
    WM_LOG_FATAL(("WaterMark_API_UpdateComponentStatus is not supported\n"));
    status = WM_STATUS_NOT_SUPPORTED;
#endif /* RWM_WATER_MARKING_USED */

    WM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
*  Function Name : WaterMark_API_Set_Watermarking_Model
*  Description   : Set Watermarking model received HE trigger
*  Parameters    : watermarking model
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Set_Watermarking_Model(WM_MODEL new_wm_model)
{
    WM_STATUS status = WM_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
    WM_PL_SWITCH_WM_MODEL payload = {0};

    WM_DECLARE_FUNCTION("WaterMark_API_Set_Watermarking_Model");
    WM_LOG_FN_ENTRY();

    payload.wm_model = new_wm_model;

    if ( true == f_wm_initialized )
    {
        status = WaterMark_PostEventToWmThread(WM_EVENT_SWITCH_WM_MODEL, (void*)&payload, sizeof(WM_PL_SWITCH_WM_MODEL));
        if(WM_STATUS_SUCCESS != status)
        {
            WM_LOG_FATAL(("WaterMark_API_Set_Watermarking_Model : WaterMark_PostEventToWmThread failed status = 0x%X", status));
        }
    }
    else
    {
        WM_LOG_FATAL(("WaterMark_API_Set_Watermarking_Model : Module not initialised status = 0x%X", status));
    }
#else /* (CIVOL_WATER_MARKING_USED) && (RWM_WATER_MARKING_USED) */
    WM_LOG_FATAL(("WaterMark_API_Set_Watermarking_Model : Civolution and RWM Coexistence features is not supported"));
    status = WM_STATUS_NOT_SUPPORTED;
#endif /* (CIVOL_WATER_MARKING_USED) && (RWM_WATER_MARKING_USED) */

    ret_status = ((status == WM_STATUS_SUCCESS)? OK : NOT_OK);
    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

