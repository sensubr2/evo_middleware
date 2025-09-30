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
*  Task/Module Name    :  Watermark core interface functionality
*  File Name           :  wm_civolution.c
*  Description         :  Internal function of watermark                      *
*  Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "stdint.h"
#include "stdbool.h"

#include "type.h"

#include "xtvtypes.h"
#include "apitype.h"
#include "apigui.h"
#include "apixdbg.h"
#include "api_dvci.h"
#include "coredbg.h"
#include "apirtc.h"

#include "davinciapi.h"
#include "davinciapi_type.h"

#include "n3t008.h"

#include "wm_api.h"
#include "wm_internal.h"
#include "wm_log.h"
#include "wm_task.h"
#include "wm_civolution_if.h"
#include "wm_utils.h"
#include "wm_civolution.h"
#include "wm_common.h"
#include "wm_mem.h"

/*******************************************************************************
* defines
*******************************************************************************/
#define WM_CIVOL_SURFACE_UPDATE_PERIOD_IN_MS             (80) /*80 ms*/
#define WM_CIVOL_TIMECODE_UPDATE_PERIOD_IN_MS            (1800000) /*30 minutes*/

#ifdef CIVOL_WATER_MARKING_USED
/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*******************************************************************************
 * Global declaration
 *******************************************************************************/
static WM_CIVOL_STATE_INFO  f_wm_civol_state_info       = {0};

static DavinciBitmap        f_davinci_bitmap            = {0};
static uint8_t              f_palette[WM_PALETTE_SIZE]  = {0};

static DavinciBlitParam     f_wm_blit_src               = {0};
static DavinciBlitParam     f_wm_blit_dest              = {0};

static bool                 f_is_dynamic_update_setting_pending = false;

/*******************************************************************************
*  Static function declaration
*******************************************************************************/
static WM_CIVOL_STATE_INFO* GetCivolutionWMStateInfo(void);
static WM_STATUS EstablishCivolWaterMarking(void* param);
static WM_STATUS SetCivolWaterMarkAlarm(WM_CIVOL_TIMER_TYPE enTimerUpdateType, uint32_t timerValue);
static void CalCivolNextSurfaceUpdateTime(uint32_t* pUpdateTime, uint8_t* pUpdate_signal);
void HandleCivolWmElapsedTimer(uint32_t handle, uint32_t user_data_handle);

static WM_STATUS CreateCivolWaterMarkCanvas(WATERMARK_STATE_INFO* p_wm_info);

/* populate the DavinciBlitParam source and destination */
static void SetSrcDestBlitParams(int32_t scrn_width, int32_t scrn_height, DavinciCanvas* p_dest_canvas, void* s_buffer_ptr,
                               DavinciBlitParam* blit_src, DavinciBlitParam* blit_dest);

/*gets the source blit params*/
DavinciBlitParam* GetBlitParamSrc(void);

/*gets the dest blit params*/
DavinciBlitParam* GetBlitParamDest(void);

/*******************************************************************************
*  Static definition
*******************************************************************************/
static WM_CIVOL_STATE_INFO* GetCivolutionWMStateInfo(void)
{
    return (&f_wm_civol_state_info);
}

/*gets the source blit params*/
DavinciBlitParam* GetBlitParamSrc(void)
{
    return (&f_wm_blit_src);
}

/*gets the dest blit params*/
DavinciBlitParam* GetBlitParamDest(void)
{
    return (&f_wm_blit_dest);
}

void HandleCivolWmElapsedTimer(uint32_t handle, uint32_t user_data_handle)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    WM_CIVOL_TIMER_TYPE     enTimerUpdateType   = (WM_CIVOL_TIMER_TYPE)user_data_handle;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = GetCivolutionWMStateInfo();

    WM_DECLARE_FUNCTION("HandleCivolWmElapsedTimer");
    WM_LOG_FN_ENTRY();

    if (true == wm_civol_state_ptr->is_client_initialized)
    {
        wm_civol_state_ptr->timer_handles[enTimerUpdateType] = API_TIMER_ID_INVALID;

        if ( WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE == enTimerUpdateType )
        {
            ret_status = WaterMark_PostEventToWmThread(WM_EVENT_SURFACE_UPDATE, NULL, 0);
        }
        else if ( WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE == enTimerUpdateType )
        {
            ret_status = WaterMark_PostEventToWmThread(WM_EVENT_TIME_CODE_UPDATE, NULL, 0);
        }
        else
        {
            WM_LOG_ERROR(("HandleCivolWmElapsedTimer Task=%03d Timer = %u ",CORE_GET_TASK_ID, enTimerUpdateType));
        }
        WM_LOG_INFO2(("HandleCivolWmElapsedTimer Task=%03d Timer = %u, ret_status=0x%X",CORE_GET_TASK_ID, enTimerUpdateType, ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
}

static WM_STATUS SetCivolWaterMarkAlarm(WM_CIVOL_TIMER_TYPE enTimerUpdateType, uint32_t timerValue)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    STATUS                  timer_status        = NOT_OK;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = GetCivolutionWMStateInfo();
    ULONG                   timer_id            = 0;

    WM_DECLARE_FUNCTION("SetCivolWaterMarkAlarm");
    WM_LOG_FN_ENTRY();

    WM_LOG_INFO2(("SetCivolWaterMarkAlarm Task=%03lu type = %u timerValue = %x ",CORE_GET_TASK_ID, enTimerUpdateType, timerValue));

    timer_status = APISetTimerCallback((ULONG)timerValue,
                                       (TAG)(enTimerUpdateType),
                                       (API_TIMER_CALLBACK)HandleCivolWmElapsedTimer,
                                       &timer_id);

    wm_civol_state_ptr->timer_handles[enTimerUpdateType] = (uint32_t)timer_id;

    if (OK != timer_status)
    {
        WM_LOG_FATAL(("SetWaterMarkAlarm : APISetTimerCallback Failed timer_status =0x%X timer = %u", timer_status, enTimerUpdateType));
    }
    else
    {
        ret_status = WM_STATUS_SUCCESS;
        WM_LOG_INFO2(("SetWaterMarkAlarm : APISetTimerCallback status =0x%X timer = %u timerValue = %u",ret_status, enTimerUpdateType, timerValue));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static void CalCivolNextSurfaceUpdateTime(uint32_t* pUpdateTime, uint8_t* pUpdate_signal)
{
    static uint32_t         last_time           = 0;
    uint32_t                current_time        = 0;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = NULL;

    WM_DECLARE_FUNCTION("CalCivolNextSurfaceUpdateTime");
    WM_LOG_FN_ENTRY();

    if((NULL != pUpdateTime) && (NULL != pUpdate_signal))
    {
        wm_civol_state_ptr = GetCivolutionWMStateInfo();
        if(last_time == 0)
        {
            last_time = WmUtils_GetCurrentTime();   /*gets the start time */
        }

        current_time = WmUtils_GetCurrentTime();

        /* Check for time wrap on the 64 seconds base, set current_time in the higher range if needed to get the correct comparision.*/
        if (current_time < last_time)
        {
          current_time += WM_SURFACE_UPDATE_TIMEWRAP;
        }

        /* Check if a watermark duration has been spent */
        while(current_time >= (last_time + (WM_CIVOL_SURFACE_UPDATE_PERIOD_IN_MS * WM_CONVERT_MS_TO_MICS)))
        {
            *pUpdate_signal = true;
            last_time = last_time + (WM_CIVOL_SURFACE_UPDATE_PERIOD_IN_MS * WM_CONVERT_MS_TO_MICS);
        }

        /* Clip last_time to 64 seconds */
        last_time = last_time % WM_SURFACE_UPDATE_TIMEWRAP;

        *pUpdateTime = last_time / WM_CONVERT_SEC_TO_MICS;
    }

    WM_LOG_FN_EXIT(WM_STATUS_SUCCESS);

}

/*******************************************************************************
*  Function Name : WmCivol_EnableCivolWaterMarking
*  Description   : Enable the civolution watermarking image generation, internal API
*  Parameters    : wm_new_state - new state change after Enabling watermark
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_EnableCivolWaterMarking(WATERMARK_STATE   wm_new_state)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = GetCivolutionWMStateInfo();
    WATERMARK_STATE_INFO*   p_wm_state_info     = GetWmStateInfo();
    uint8_t                 ignore_enable = false;

    WM_DECLARE_FUNCTION("WmCivol_EnableCivolWaterMarking");
    WM_LOG_FN_ENTRY();

    if(WM_STATE_IS_SET(p_wm_state_info->wm_state, wm_new_state))
    {
        WM_LOG_INFO1(("WmCivol_EnableCivolWaterMarking : Already in the requested state[0x%X] newMask[0x%X]", p_wm_state_info->wm_state, wm_new_state ));
        ret_status = WM_STATUS_SUCCESS;
    }
    else
    {
        WM_STATE_SET(p_wm_state_info->wm_state, wm_new_state);

          WM_LOG_INFO1(("WmCivol_EnableCivolWaterMarking : State changed state[0x%X] newMask[0x%X]",
              p_wm_state_info->wm_state, wm_new_state ));

          /* To make WM visible, state should be enabled from both internal and user */
        if(WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_SELF) &&
                WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_USER) &&
                (0 != wm_civol_state_ptr->unique_id))
        {
            ret_status = WmCivolIF_EnableCivolution(wm_civol_state_ptr->wm_civol_instance, true);
            if(WM_STATUS_SUCCESS == ret_status)
            {
                ret_status = SetCivolWaterMarkAlarm(WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE, WM_CIVOL_SURFACE_UPDATE_PERIOD_IN_MS);
                if(WM_STATUS_SUCCESS != ret_status)
                {
                    WM_LOG_FATAL(("WmCivol_EnableCivolWaterMarking : SetCivolWaterMarkAlarm SURFACE_UPDATE failed status =0x%X", ret_status));
                }

                ret_status = SetCivolWaterMarkAlarm (WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE, WM_CIVOL_TIMECODE_UPDATE_PERIOD_IN_MS);
                if(WM_STATUS_SUCCESS != ret_status)
                {
                    WM_LOG_FATAL(("WmCivol_EnableCivolWaterMarking : SetCivolWaterMarkAlarm TIME_CODE_UPDATE failed status =0x%X", ret_status));
                }
                WM_LOG_INFO1(("WmCivol_EnableCivolWaterMarking : Enable done state[0x%X] newMask[0x%X] unique_id[%u] ret_status[0x%X]",
                    p_wm_state_info->wm_state, wm_new_state, wm_civol_state_ptr->unique_id, ret_status));
            }
            else
            {
                /* Since the operation has failed, reset the state to old status */
                WM_STATE_RESET(p_wm_state_info->wm_state, wm_new_state);
                WM_LOG_FATAL(("WmCivol_EnableCivolWaterMarking: Failed state[0x%X] newMask[0x%X] status =0x%X", p_wm_state_info->wm_state, wm_new_state, ret_status));
            }
        }
        else
        {
            ret_status = WM_STATUS_SUCCESS;
            if(0 == wm_civol_state_ptr->unique_id)
            {
                WM_STATE_SET(p_wm_state_info->wm_state, WM_STATE_AWAITING_UNIQUE_ID);
            }
            WM_LOG_INFO1(("WmCivol_EnableCivolWaterMarking : WM is not enabled, bcause of USR or INTL or UniqueID, state[0x%X] newMask[0x%X] ret_status[0x%X]",
                            p_wm_state_info->wm_state, wm_new_state, ret_status));
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*  Function Name : WmCivol_DisableCivolWaterMarking
*  Description   : Disable the civolution watermarking image generation, internal API
*  Parameters    : wm_new_state - new state change after disabling watermark
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_DisableCivolWaterMarking(WATERMARK_STATE   wm_new_state)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    STATUS                  timer_status        = NOT_OK;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = GetCivolutionWMStateInfo();
    WATERMARK_STATE_INFO*   p_wm_info           = GetWmStateInfo();
    STATUS                  davinci_status      = ERR_DAVINCI_FAILED;

    WM_DECLARE_FUNCTION("WmCivol_DisableCivolWaterMarking");
    WM_LOG_FN_ENTRY();

    if(WM_STATE_IS_SET(p_wm_info->wm_state, WM_STATE_ENABLED_BY_SELF) ||
            WM_STATE_IS_SET(p_wm_info->wm_state, WM_STATE_ENABLED_BY_USER))
    {
        if ( (wm_civol_state_ptr->timer_handles[WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE] != API_TIMER_ID_INVALID) &&
            (OK != ( timer_status = APIClearTimerCallback(wm_civol_state_ptr->timer_handles[WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE]))) )
        {
            WM_LOG_FATAL(("WmCivol_DisableCivolWaterMarking : WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE Cancel Alarm failed timer_status =0x%X",timer_status));
        }
        else if ((wm_civol_state_ptr->timer_handles[WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE] != API_TIMER_ID_INVALID) &&
            (OK != ( timer_status = APIClearTimerCallback(wm_civol_state_ptr->timer_handles[WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE]))))
        {
            WM_LOG_FATAL(("WmCivol_DisableCivolWaterMarking : WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE Cancel Alarm failed timer_status =0x%X",timer_status));
        }
        else
        {
            WM_LOG_INFO1(("WmCivol_DisableCivolWaterMarking : CancelAlarm succeded state[0x%X] newMask[0x%X]", p_wm_info->wm_state, wm_new_state));
            if (WM_STATUS_SUCCESS != (ret_status = WmCivolIF_EnableCivolution(wm_civol_state_ptr->wm_civol_instance, false)))
            {
               WM_LOG_FATAL(("WmCivol_DisableCivolWaterMarking : Civolution_If_EnableCivolution disable failed status =0x%X", ret_status));
            }
            else
            {
                /* WM is disabled successfully, so reset the corresponding state */
                WM_STATE_RESET(p_wm_info->wm_state, wm_new_state);

                WM_LOG_INFO1(("WmCivol_DisableCivolWaterMarking : State changed state[0x%X] newMask[0x%X]",
                    p_wm_info->wm_state, wm_new_state ));

                /* when disable watermarking is called, the last decoded watermark image is still in the screen.
                    so clear the last decoded wm image from the canvas
                */
                davinci_status = APIDavinci_ClearRect(p_wm_info->dest_canvas, 0, 0, p_wm_info->scrn_width, p_wm_info->scrn_height);
                if(ERR_DAVINCI_OK != davinci_status)
                {
                    WM_LOG_ERROR(("WmCivol_DisableCivolWaterMarking : APIDavinci_ClearRect Failed status = 0x%X",
                        davinci_status));
                    ret_status = WM_STATUS_FAILED;
                }
                else
                {
                    WM_LOG_INFO1(("WmCivol_DisableCivolWaterMarking : APIDavinci_ClearRect Success planeId=0x%X, state[0x%X] newMask[0x%X]",
                                p_wm_info->h_plane_id, p_wm_info->wm_state, wm_new_state));
                }
            }
        }
    }
    else
    {
        ret_status = WM_STATUS_SUCCESS;
        WM_LOG_FATAL(("WmCivol_DisableCivolWaterMarking : Wm already in disabled state[0x%X] newMask[0x%X] ret_status =0x%X",
                            p_wm_info->wm_state, wm_new_state, ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS EstablishCivolWaterMarking(void* param)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    STATUS                  davinci_status      = ERR_DAVINCI_FAILED;
    DavinciGraphicsMemory   contig_mem_to_ngptv = {0};
    void*                   civol_inst_id       = NULL;
    void*                   sur_buffer_ptr      = NULL;
    WATERMARK_STATE_INFO*   p_wm_info           = NULL;

    WM_DECLARE_FUNCTION("EstablishCivolWaterMarking");
    WM_LOG_FN_ENTRY();

    param = param;

    p_wm_info = GetWmStateInfo();

    contig_mem_to_ngptv.size = p_wm_info->scrn_width * p_wm_info->scrn_height;

    /* get start address of the  watermark partition from contig mem */
    davinci_status = APIDavinci_GetGraphicsMemory(DAVINCI_GRAPHICS_MEMORY_CLIENT_WATERMARK, &contig_mem_to_ngptv);
    if (ERR_DAVINCI_OK != davinci_status)
    {
        WM_LOG_FATAL(("EstablishCivolWaterMarking : APIDavinci_GetGraphicsMemory - Failed status =0x%X", davinci_status));
    }
    else
    {
        WM_LOG_INFO1(("EstablishCivolWaterMarking : APIDavinci_GetGraphicsMemory Success : 0x%X, size[%u]", contig_mem_to_ngptv.pMemory, contig_mem_to_ngptv.size));
        sur_buffer_ptr = contig_mem_to_ngptv.pMemory;
        ret_status = WM_STATUS_SUCCESS;
    }

    /* to populate p_wm_info->dest_canvas */
    ret_status = CreateCivolWaterMarkCanvas(p_wm_info);
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("EstablishCivolWaterMarking : CreateCivolWaterMarkCanvas - Failed status =0x%X", ret_status));
    }

    /* fills the source and dest blit param with default values*/
    SetSrcDestBlitParams(p_wm_info->scrn_width, p_wm_info->scrn_height, p_wm_info->dest_canvas,
                            sur_buffer_ptr, &f_wm_blit_src, &f_wm_blit_dest);

    ret_status = WmCivolIF_Init(p_wm_info->scrn_width, p_wm_info->scrn_height, &civol_inst_id);
    if(WM_STATUS_SUCCESS == ret_status)
    {
        f_wm_civol_state_info.is_client_initialized = true;
        f_wm_civol_state_info.wm_civol_instance = civol_inst_id;

        if(0 != f_wm_civol_state_info.unique_id)
        {
            ret_status = WmCivolIF_UpdateUniqueIdentifier(civol_inst_id, f_wm_civol_state_info.unique_id);
            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_FATAL(("EstablishCivolWaterMarking : WmCivolIF_UpdateUniqueIdentifier Failed status =0x%X",ret_status));
            }
            else
            {
                WM_LOG_INFO1(("EstablishCivolWaterMarking : WmCivolIF_UpdateUniqueIdentifier Success status =0x%X",ret_status));
            }
        }
    }

    f_wm_civol_state_info.timer_handles[WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE] = API_TIMER_ID_INVALID;
    f_wm_civol_state_info.timer_handles[WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE] = API_TIMER_ID_INVALID;

    if ( f_is_dynamic_update_setting_pending )
    {
        ret_status = WmCivolIF_SetDynamicUpdate(civol_inst_id, 0);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("EstablishCivolWaterMarking : WmCivolIF_SetDynamicUpdate Failed status =0x%X",ret_status));
        }
        else
        {
            WM_LOG_INFO1(("EstablishCivolWaterMarking : WmCivolIF_SetDynamicUpdate Success status =0x%X",ret_status));
        }
        f_is_dynamic_update_setting_pending = false;
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS CreateCivolWaterMarkCanvas(WATERMARK_STATE_INFO* p_wm_info)
{
    WM_STATUS   ret_status      = WM_STATUS_FAILED;
    STATUS      davinci_status  = ERR_DAVINCI_FAILED;

    WM_DECLARE_FUNCTION("CreateCivolWaterMarkCanvas");
    WM_LOG_FN_ENTRY();

    /* creates the canvas */
    davinci_status = APIDavinci_CreateCanvas(WM_ONSCREEN_PLANE_NAME, 0, 0,
                        p_wm_info->scrn_width, p_wm_info->scrn_height, &p_wm_info->dest_canvas);
    if (ERR_DAVINCI_OK != davinci_status)
    {
        WM_LOG_FATAL(("CreateCivolWaterMarkCanvas : APIDavinci_CreateCanvas Failed status =0x%X",davinci_status));
    }

    /* sets plane visibility */
    davinci_status = APIDavinci_SetVisibility(p_wm_info->h_plane_id, true);
    if (ERR_DAVINCI_OK != davinci_status)
    {
        WM_LOG_FATAL(("CreateCivolWaterMarkCanvas : APIDavinci_SetVisibility Failed status =0x%X",davinci_status));
    }

    ret_status = ((davinci_status == ERR_DAVINCI_OK)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

/* populate the DavinciBlitParam source and destination */
static void SetSrcDestBlitParams(int32_t scrn_width, int32_t scrn_height, DavinciCanvas* p_dest_canvas, void* s_buffer_ptr, 
                               DavinciBlitParam* blit_src, DavinciBlitParam* blit_dest)
{
    WM_DECLARE_FUNCTION("SetSrcDestBlitParams");
    WM_LOG_FN_ENTRY();

    blit_src->x = 0;
    blit_src->y = 0;
    blit_src->width = scrn_width;
    blit_src->height = scrn_height;
    blit_src->blitMode = WM_BLIT_PARAM_BLITMODE;
    blit_src->blitParam = WM_BLIT_PARAM_BLITPARAM;
    blit_src->buffer_type = WM_BLIT_PARAM_SRC_BFR;

    blit_src->memory_buffer.bitmap = &f_davinci_bitmap;
    blit_src->memory_buffer.bitmap->palette = &f_palette;
    blit_src->memory_buffer.bitmap->height = scrn_height;
    blit_src->memory_buffer.bitmap->width = scrn_width;
    blit_src->memory_buffer.bitmap->bytes_per_pixel = WM_BLIT_PARAM_MEM_BYTESPERPIXEL;
    blit_src->memory_buffer.bitmap->pixelFormat = WM_BLIT_PARAM_MEM_PIXELFORMAT;
    blit_src->memory_buffer.bitmap->buffer = s_buffer_ptr;

    blit_dest->x = 0;
    blit_dest->y = 0;
    blit_dest->width = scrn_width;
    blit_dest->height = scrn_height;
    blit_dest->buffer_type = WM_BLIT_PARAM_DEST_BFR;
    blit_dest->memory_buffer.canvas = p_dest_canvas;
    blit_dest->blitMode = WM_BLIT_PARAM_BLITMODE;
    blit_dest->blitParam = WM_BLIT_PARAM_BLITPARAM;

    WM_LOG_FN_EXIT(WM_STATUS_SUCCESS);
}

/* updates time code */
WM_STATUS WmCivol_ProcessTimeCodeUpdate(uint32_t event, void* payload)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = GetCivolutionWMStateInfo();
    uint32_t                posix_time          = 0;
    WATERMARK_STATE_INFO*   p_wm_state_info     = GetWmStateInfo();

    WM_DECLARE_FUNCTION("WmCivol_ProcessTimeCodeUpdate");
    WM_LOG_FN_ENTRY();

    event = event;
    payload = payload;

    do
    {
        ret_status = WmUtils_GetCurrentPOSIXTime(&posix_time);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_ERROR(("WmCivol_ProcessTimeCodeUpdate : WmUtils_GetCurrentPOSIXTime failed status = 0x%X", ret_status));
            break;
        }

        ret_status = WmCivolIF_SetTimecode(wm_civol_state_ptr->wm_civol_instance, posix_time);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_ERROR(("WmCivol_ProcessTimeCodeUpdate : WmCivolIF_SetTimecode failed status = 0x%X", ret_status));
            break;
        }

        /* Disable WM is processed while alarm notification (either time/surface update) is in queue, after processing the
            update notification, new alarm is set without considering the user status of the WM module.
            Impact : alarm would be running continuously even when WM is disabled by the user.
        */
        if (WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_SELF) &&
                WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_USER))
        {
            ret_status = SetCivolWaterMarkAlarm (WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE, WM_CIVOL_TIMECODE_UPDATE_PERIOD_IN_MS);
            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_ERROR(("WmCivol_ProcessTimeCodeUpdate : SetCivolWaterMarkAlarm failed status = 0x%X", ret_status));
                break;
            }
        }
        else
        {
            ret_status = WM_STATUS_SUCCESS;
            WM_LOG_INFO1(("WmCivol_ProcessTimeCodeUpdate : SetCivolWaterMarkAlarm not set state[0x%X]", p_wm_state_info->wm_state));
        }
    }while(false);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* updates surface plane */
WM_STATUS WmCivol_ProcessSurfaceUpdate(uint32_t event, void* payload)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = NULL;
    uint32_t                last_time           = 0;
    uint8_t                 update_signal       = false;
    WATERMARK_STATE_INFO*   p_wm_state_info     = GetWmStateInfo();

    WM_DECLARE_FUNCTION("WmCivol_ProcessSurfaceUpdate");
    WM_LOG_FN_ENTRY();

    event = event;
    payload = payload;

    wm_civol_state_ptr = GetCivolutionWMStateInfo();

    CalCivolNextSurfaceUpdateTime (&last_time, &update_signal);

    /* Disable WM is processed while alarm notification (either time/surface update) is in queue, after processing the
        update notification, new alarm is set without considering the user status of the WM module.
        Impact : alarm would be running continuously even when WM is disabled by the user.
    */
    if (WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_SELF) &&
            WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_USER))
    {
        if (true == update_signal)
        {
            ret_status = WmCivolIF_Copy(wm_civol_state_ptr->wm_civol_instance);
        }

        ret_status = SetCivolWaterMarkAlarm(WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE, last_time);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_ERROR(("WmCivol_ProcessSurfaceUpdate : SetCivolWaterMarkAlarm failed update_signal[%u] status = 0x%X", update_signal, ret_status));
        }
        else
        {
            WM_LOG_INFO2(("WmCivol_ProcessSurfaceUpdate : SetCivolWaterMarkAlarm Success set time[%u] update_signal[%u]", last_time, update_signal));
        }
    }
    else
    {
        ret_status = WM_STATUS_SUCCESS;
        WM_LOG_INFO1(("WmCivol_ProcessSurfaceUpdate : SetCivolWaterMarkAlarm not set state[0x%X]", p_wm_state_info->wm_state));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmCivol_PlaneInitCompleted(void)
{
    WM_STATUS           ret_status      = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WmCivol_PlaneInitCompleted");
    WM_LOG_FN_ENTRY();

    do
    {
        ret_status = WmMem_CreatePartition ();
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCivol_PlaneInitCompleted : WmMem_CreatePartition failed status =0x%X",ret_status));
            break;
        }

        /*3rd party watermark init */
        ret_status = EstablishCivolWaterMarking(NULL);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCivol_PlaneInitCompleted : EstablishCivolWaterMarking failed status =0x%X", ret_status));
            break;
        }

        /* config done sucessfully so internally we are enabling the operation */
        ret_status = WmCivol_EnableCivolWaterMarking(WM_STATE_ENABLED_BY_SELF);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCivol_PlaneInitCompleted : WmCivol_EnableCivolWaterMarking failed status =0x%X", ret_status));
            break;
        }

        ret_status = WmCivol_EnableCivolWaterMarking(WM_STATE_ENABLED_BY_USER);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCivol_PlaneInitCompleted : WmCivol_EnableCivolWaterMarking failed status =0x%X", ret_status));
            break;
        }
    } while(false);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* updates time code during boot-up */
WM_STATUS WmCivol_ProcessUpdateBootupTime(uint32_t event, void* payload)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = NULL;
    uint32_t                posix_time          = 0;

    WM_DECLARE_FUNCTION("WmCivol_ProcessUpdateBootupTime");
    WM_LOG_FN_ENTRY();

    event = event;
    payload = payload;

    wm_civol_state_ptr = GetCivolutionWMStateInfo();

    if(false == wm_civol_state_ptr->is_bootuptime_updated)
    {
        ret_status = WmUtils_GetCurrentPOSIXTime(&posix_time);
        if(WM_STATUS_SUCCESS == ret_status)
        {
            ret_status = WmCivolIF_SetTimecode(wm_civol_state_ptr->wm_civol_instance, posix_time);
            if(WM_STATUS_SUCCESS == ret_status)
            {
                wm_civol_state_ptr->is_bootuptime_updated = true;
            }
            else
            {
                WM_LOG_ERROR(("WmCivol_ProcessUpdateBootupTime : WmCivolIF_SetTimecode failed status =0x%X", ret_status));
            }
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmCivol_TermWaterMarking(void)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = GetCivolutionWMStateInfo();

    WM_DECLARE_FUNCTION("WmCivol_TermWaterMarking");
    WM_LOG_FN_ENTRY();

    if(NULL != wm_civol_state_ptr)
    {
        ret_status = WmCivolIF_Destroy(&wm_civol_state_ptr->wm_civol_instance);

        if(WM_STATUS_SUCCESS == ret_status)
        {
            wm_civol_state_ptr->is_client_initialized = false;
            wm_civol_state_ptr->is_bootuptime_updated = false;
            WM_LOG_INFO1(("WmCivol_TermWaterMarking : WmCivolIF_Destroy Success, ret_status = %d ", ret_status));
        }
        else
        {
            WM_LOG_ERROR(("WmCivol_TermWaterMarking : WmCivolIF_Destroy Failed, ret_status = %d ", ret_status));
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmCivol_ProcessUniqueIdentifier(uint32_t event, void* payload)
{
    WM_STATUS               ret_status      = WM_STATUS_SUCCESS;
    uint32_t                *pl_unique_id   = (uint32_t*)payload;
    WATERMARK_STATE_INFO*   p_wm_state      = GetWmStateInfo();
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = NULL;

    WM_DECLARE_FUNCTION("WmCivol_ProcessUniqueIdentifier");
    WM_LOG_FN_ENTRY();

    wm_civol_state_ptr = GetCivolutionWMStateInfo();

    if(*pl_unique_id != wm_civol_state_ptr->unique_id)
    {
        wm_civol_state_ptr->unique_id = *pl_unique_id;

        if(true == p_wm_state->is_plane_initialized)
        {
            /* Before updating the new unique identifer to the NGPTV module, WM should be brought to disable state.
                and after updating the new unique identifier to NGPTV module, WM should be enabled again to make it reflect.
            */
            ret_status = WmCivol_DisableCivolWaterMarking(WM_STATE_ENABLED_BY_SELF);

            if(WM_STATUS_SUCCESS == ret_status)
            {
                WM_LOG_INFO1(("WmCivol_ProcessUniqueIdentifier : WmCivol_DisableCivolWaterMarking Success unique_id=%u", *pl_unique_id));

                ret_status = WmCivolIF_UpdateUniqueIdentifier(wm_civol_state_ptr->wm_civol_instance, *pl_unique_id);

                if(WM_STATUS_SUCCESS == ret_status)
                {
                    WM_LOG_INFO1(("WmCivol_ProcessUniqueIdentifier : WmCivolIF_UpdateUniqueIdentifier Success unique_id=%u", *pl_unique_id));
                    /* Since the unique ID is set, resetting the state */
                    WM_STATE_RESET(p_wm_state->wm_state, WM_STATE_AWAITING_UNIQUE_ID);

                    ret_status = WmCivol_EnableCivolWaterMarking(WM_STATE_ENABLED_BY_SELF);
                    if(WM_STATUS_SUCCESS == ret_status)
                    {
                        WM_LOG_INFO1(("WmCivol_ProcessUniqueIdentifier : WmCivol_EnableCivolWaterMarking Success unique_id=%u", *pl_unique_id));
                    }
                    else
                    {
                        WM_LOG_FATAL(("WmCivol_ProcessUniqueIdentifier : WmCivol_EnableCivolWaterMarking Failed ret_status = 0x%X, unique_id=%u", ret_status, *pl_unique_id));
                    }
                }
                else
                {
                    WM_LOG_FATAL(("WmCivol_ProcessUniqueIdentifier : WmCivolIF_UpdateUniqueIdentifier Failed ret_status = 0x%X, unique_id=%u", ret_status, *pl_unique_id));
                }

            }
            else
            {
                WM_LOG_FATAL(("WmCivol_ProcessUniqueIdentifier : WmCivol_DisableCivolWaterMarking Failed ret_status = 0x%X, unique_id=%u", ret_status, *pl_unique_id));
            }
        }
        else
        {
            WM_LOG_INFO1(("WmCivol_ProcessUniqueIdentifier : plane not initialized yet unique_id=%u", *pl_unique_id));
        }
    }
    else
    {
        WM_LOG_INFO1(("WmCivol_ProcessUniqueIdentifier : same Card ID posted unique_id=%u", *pl_unique_id));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* uint8_t - true if timecode is updated to NGPTV once. */
uint8_t WmCivol_IsTimeCodeUpdated(void)
{
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = GetCivolutionWMStateInfo();
    return wm_civol_state_ptr->is_bootuptime_updated;
}

/*******************************************************************************
*  Function Name : WmCivol_ProcessDynamicUpdate
*  Description   : To proces the Dynamic water marking update based on the index
*  Parameters    : index of the dynamic update
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_ProcessDynamicUpdate(uint32_t event, uint8_t index)
{
    WM_STATUS               ret_status      = WM_STATUS_FAILED;
    WM_CIVOL_STATE_INFO*    wm_civol_state_ptr  = NULL;

    WM_DECLARE_FUNCTION("WmCivol_ProcessDynamicUpdate");
    WM_LOG_FN_ENTRY();

    event = event; /* To avoid warnings */

    wm_civol_state_ptr = GetCivolutionWMStateInfo();

    if(NULL != wm_civol_state_ptr && TRUE == wm_civol_state_ptr->is_client_initialized)
    {
        ret_status = WmCivolIF_SetDynamicUpdate(wm_civol_state_ptr->wm_civol_instance, index);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCivol_ProcessDynamicUpdate : WmCivolIF_SetDynamicUpdate Failed, ret_status = %d index=%d", ret_status,index));
        }
        else
        {
            WM_LOG_INFO1(("WmCivol_ProcessDynamicUpdate : WmCivolIF_SetDynamicUpdate Success, index = %d ", index));
        }
    }
    else
    {
        f_is_dynamic_update_setting_pending = true;
        WM_LOG_FATAL(("WmCivol_ProcessDynamicUpdate : wm_civol_state_ptr is NULL or  is_client_initialized not True"));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

 WM_STATUS WmCivol_Restart(void)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WmCivol_ProcessDynamicUpdate");
    WM_LOG_FN_ENTRY();
    do
    {

        ret_status = WmCivol_ProcessSurfaceUpdate(0, NULL);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCivol_Restart_CivolWatermarking : WmCivol_ProcessSurfaceUpdate failed status =0x%X", ret_status));
            break;
        }

        ret_status = WmCivol_EnableCivolWaterMarking(WM_STATE_ENABLED_BY_SELF);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCivol_Restart_CivolWatermarking : WmCivol_EnableCivolWaterMarking failed status =0x%X", ret_status));
            break;
        }
    } while (false);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

#else /*CIVOL_WATER_MARKING_USED*/
/* Added stubs to solve linking error in -0o targets (IVP 64 bit platforms)*/
WM_STATUS WmCivol_TermWaterMarking(void)
{
    return WM_STATUS_SUCCESS;
}

WM_STATUS WmCivol_PlaneInitCompleted(void)
{
    return WM_STATUS_SUCCESS;
}

WM_STATUS WmCivol_EnableCivolWaterMarking(WATERMARK_STATE   wm_new_state)
{
    return WM_STATUS_SUCCESS;
}

WM_STATUS WmCivol_DisableCivolWaterMarking(WATERMARK_STATE   wm_new_state)
{
    return WM_STATUS_SUCCESS;
}

#endif /*CIVOL_WATER_MARKING_USED*/

