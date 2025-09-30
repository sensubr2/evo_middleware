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
*  Task/Module Name    :  Civolution Utility API's
*  File Name           :  wm_civolution_if.c
*  Description         :  Utlity functionality for civolution API's           *
* .Author              :  pmahimai and muthb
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
#include "coredbg.h"

#include "apievent.h"
#include "api_dvci.h"
#include "davinciapi.h"

#include "n3t008.h"

#include "NGPTV_OverlayEmbedder.h"

#include "wm_api.h"
#include "wm_internal.h"
#include "wm_task.h"
#include "wm_log.h"
#include "wm_civolution_if.h"
#include "wm_utils.h"
#include "wm_mem.h"

#define RESET_BLIT_MODE(blit_param) blit_param->blitMode = WM_BLIT_PARAM_BLITMODE;

/*******************************************************************************
 * Extern declaration
 *******************************************************************************/
extern OS_EVENT *APP_EV_QUEUE;

/*gets the source blit params*/
extern DavinciBlitParam* GetBlitParamSrc(void);

/*gets the dest blit params*/
extern DavinciBlitParam* GetBlitParamDest(void);

#if defined(CIVOL_WATER_MARKING_DYNAMIC_USED)
extern UBYTE* CLIENT_GetCivolWatermarkingDynamicData(_in_ ULONG wm_index);
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */

/*******************************************************************************
 * Global declaration
 *******************************************************************************/

/*******************************************************************************
*  Static declaration
*******************************************************************************/
static uint32_t f_default_time_code = 0;

/* NGPTVOverlay_Inst,log_level,text and userdata */
static void LogCallback(NGPTVOverlay_Inst inst, NGPTVOverlay_LogLevel log_level,const char* pText, void* pUserData);
/*  Get the Error code for application display */
static ULONG WMCivolIF_ConvertNGPTVErrorCode(NGPTVOverlay_Err error_reason);

/*post failed watermark API and error code to application*/
static void WmCivolIF_PostEventToApp(ULONG wm_api, NGPTVOverlay_Err error_reason);

/* Gets watermark default time code */
static uint32_t GetWMDefaultTimeCode(void);

/* logger fuction to print the logs */
static void LogCallback(NGPTVOverlay_Inst inst, NGPTVOverlay_LogLevel log_level,const char* pText, void* pUserData)
{
    WM_DECLARE_FUNCTION("LogCallback");
    WM_LOG_FN_ENTRY();

    if (NGPTVOverlay_LOG_ERROR == log_level)
    {
        WM_LOG_ERROR(("LogCallback : NGPTVOverlay_LOG_ERROR = %s ",pText));
    }
    else
    {
        WM_LOG_INFO1(("LogCallback : NGPTVOverlay_LOG = %s ", pText));
    }

    WM_LOG_FN_EXIT(WM_STATUS_SUCCESS);
}
/*Convert NGPT error codes */
static ULONG WMCivolIF_ConvertNGPTVErrorCode(NGPTVOverlay_Err Error_reason)
{
    ULONG WM_ERROR = WM_CIVOL_ERR_NONE;

    WM_DECLARE_FUNCTION("WMCivolIF_ConvertNGPTVErrorCode");
    WM_LOG_FN_ENTRY();

    switch(Error_reason)
    {
        case NGPTVOverlay_Err_NULLPOINTER:
             WM_ERROR = WM_CIVOL_ERR_NULL_POINTER;
        break;

        case NGPTVOverlay_Err_INVALID_PARAMETER:
             WM_ERROR = WM_CIVOL_ERR_INVALID_PARAMETER;
        break;

        case NGPTVOverlay_Err_CALLED_TWICE:
             WM_ERROR = WM_CIVOL_ERR_CALLED_TWICE;
        break;

        case NGPTVOverlay_Err_STBID_NOT_SET:
             WM_ERROR = WM_CIVOL_ERR_STBID_NOT_SET;
        break;

        case NGPTVOverlay_Err_TIMECODE_NOT_SET:
             WM_ERROR = WM_CIVOL_ERR_TIMECODE_NOT_SET;
        break;

        case NGPTVOverlay_Err_SURFACEPARAM_NOT_SET:
             WM_ERROR = WM_CIVOL_ERR_SURFACEPARAM_NOT_SET;
        break;

        case NGPTVOverlay_Err_OPERATION_FAILED:
             WM_ERROR = WM_CIVOL_ERR_OPERATION_FAILED;
        break;

        default:
             WM_LOG_FATAL(("WMCivolIF_ConvertNGPTVErrorCode: Invalid NGPT Error reason[%d] received",Error_reason));
        break;
    }
    WM_LOG_INFO1(("WMCivolIF_ConvertNGPTVErrorCode, Error_reason = 0x%X WM_ERROR 0x%X\n", Error_reason, WM_ERROR));
    WM_LOG_FN_EXIT(WM_ERROR);
    return WM_ERROR;
}

/*post failed watermark API and error status to apllication*/
static void WmCivolIF_PostEventToApp(ULONG wm_api, NGPTVOverlay_Err error_reason)
{
    OS_STATUS os_status          = OS_FAILURE;
    WM_PL_CIVOL_ERROR payload    = {0,0};
    ULONG wm_error               = WM_CIVOL_ERR_NONE;
    uint32_t  error_report       = CLIENT_GetWatermarkErrorReportingSupport();

    WM_DECLARE_FUNCTION("WMCivolIF_ConvertNGPTVErrorCode");
    WM_LOG_FN_ENTRY();

    if(error_report == TRUE)
    {
        wm_error = WMCivolIF_ConvertNGPTVErrorCode(error_reason);

        payload.wm_api = wm_api;
        payload.wm_err = wm_error;

        os_status = OSQEasyPost(&payload,
                            sizeof(payload),
                            APP_EV_QUEUE,
                            OSGetTaskID(),
                            0x01, /*APP_TASK*/
                            EV_WM_EVENT_ERROR_STATUS);

        WM_LOG_EVENT(("WmCivolIF_PostEventToApp : OSQEasyPost Event EV_WM_EVENT_ERROR_STATUS   payload_length %d, payload %p, os_status %u",
           sizeof(payload), payload, os_status));

        if(OS_NO_ERR != os_status)
        {
            WM_LOG_FATAL(("WmCivolIF_PostEventToApp Failed : OSQEasyPost Event AP_EV_WATERMARK_ERROR_STATUS, payload_length %d, payload %p, os_status %u",
               sizeof(payload), payload, os_status));
        }

    }
    else
    {
        WM_LOG_EVENT(("WmCivolIF_PostEventToApp: Watermark Error Reporting is not Supported"));
    }

    WM_LOG_FN_EXIT(WM_STATUS_SUCCESS);
}


/* Get watermark default timecode value */
static uint32_t GetWMDefaultTimeCode(void)
{
    WM_DECLARE_FUNCTION("GetWMDefaultTimeCode");
    WM_LOG_FN_ENTRY();

    /* Check default time code set or not */
    if(0 == f_default_time_code)
    {
        /* Get time code */
        f_default_time_code = CLIENT_GetWMDefaultTimeCodeValue();
        if(0 == f_default_time_code)
        {
            /* set time code with default value if not defined */
            f_default_time_code = WM_DEFAULT_TIME_CODE;
        }
    }

    WM_LOG_FN_EXIT(f_default_time_code);
    return  f_default_time_code;
}

/*******************************************************************************
*  Function Name : WmCivolIF_Init
*  Description   : creates the memory required and creates the civolution plane
*                  creates the surfaces,log registration and updates stbid and stb time.
*  Parameters    : s_width, s_height, wm_civol_instance
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_Init(int32_t s_width, int32_t s_height, void** wm_civol_instance)
{
    WM_STATUS               ret_status  = WM_STATUS_FAILED;
    uint32_t                time_code   = GetWMDefaultTimeCode();

    NGPTVOverlay_Err        civ_status  = NGPTVOverlay_Err_NONE;
    NGPTVOverlay_Params     civ_params  = { 0 };
    NGPTVOverlay_Inst       pInst       = NULL;

    WM_DECLARE_FUNCTION("WmCivolIF_Init");
    WM_LOG_FN_ENTRY();

    if(NULL != wm_civol_instance)
    {
        *wm_civol_instance = NULL;
        civ_params.format = WM_OVERLAY_PARAM_FORMAT;
        civ_params.width  = (unsigned int)s_width;
        civ_params.height = (unsigned int) s_height;
        civ_params.stride = (unsigned int)s_width;

        do
        {
            /*creates civolution watermark embedder*/
            civ_status = NGPTVOverlay_Create(&pInst, (NGPTVOverlay_AllocatorFunction)WmMem_AllocateMem,
                                        (NGPTVOverlay_DeallocatorFunction)WmMem_DeallocateMem);
            if(NGPTVOverlay_Err_NONE != civ_status)
            {
                WM_LOG_FATAL(("WmCivolIF_Init : NGPTVOverlay_Create Failed, civ_status = %d ", civ_status));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_CREATE, civ_status);
                break;
            }

            if(NULL == pInst)// TODO check wether req
            {
                WM_LOG_FATAL(("WmCivolIF_Init : NGPTVOverlay_Create Failed, civ_status = %d ", civ_status));
                break;
            }

            /* Callback registration for the civolution library log */
            civ_status = NGPTVOverlay_LogRegistration(pInst, (NGPTVOverlay_LogFunction)LogCallback, NULL);
            if(NGPTVOverlay_Err_NONE != civ_status)
            {
                WM_LOG_FATAL(("WmCivolIF_Init : NGPTVOverlay_LogRegistration failed, civ_status = %d, Instance[%#x] Callback[%#x] ",
                                civ_status, pInst, LogCallback));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_LOG_REGISTRATION, civ_status);
                break;
            }

            /*Sets the surface parameters*/
            civ_status = NGPTVOverlay_SetSurfaceParams(pInst, &civ_params);
            if(NGPTVOverlay_Err_NONE != civ_status)
            {
                WM_LOG_FATAL(("WmCivolIF_Init : NGPTVOverlay_SetSurfaceParams Failed, civ_status = %d ", civ_status));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_SET_SURFACE_PARAMS, civ_status);
                break;
            }

            /*Sets the time from STB*/
            civ_status = NGPTVOverlay_UpdateTimeCode(pInst, time_code);
            if(NGPTVOverlay_Err_NONE != civ_status)
            {
                WM_LOG_FATAL(("WmCivolIF_Init : NGPTVOverlay_UpdateTimeCode  Failed, civ_status = %d ", civ_status));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_UPDATE_TIMECODE,civ_status);
                break;
            }

            /*Sets the stub to be visible on TV*/
#ifdef WM_STUB_ENABLE
            /* For internal testing */
            civ_status = NGPTVOverlay_SetStubEmbedding(pInst, WM_STUB_ENABLE);
            if(NGPTVOverlay_Err_NONE != civ_status)
            {
                WM_LOG_FATAL(("WmCivolIF_Init : NGPTVOverlay_SetStubEmbedding  Failed, civ_status = %d ", civ_status));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_SET_STUB_EMDEDDING, civ_status);
                break;
            }
            WM_LOG_INFO1(("WmCivolIF_Init : NGPTVOverlay_SetStubEmbedding WM_STUB_ENABLE=%d, civ_status = %d", WM_STUB_ENABLE, civ_status));
#endif
            *wm_civol_instance = pInst;

        } while(false);

        ret_status = ((civ_status == NGPTVOverlay_Err_NONE)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);
    }
    else
    {
        WM_LOG_FATAL(("WmCivolIF_Init : watermark_info is NULL status = 0x%X", ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*  Function Name : WmCivolIF_Destroy
*  Description   : Destroys the civolution watermark embedder
*  Parameters    : WM_CIVOL_STATE_INFO
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_Destroy(void** wm_civol_instance)
{
    WM_STATUS           ret_status = WM_STATUS_FAILED;
    NGPTVOverlay_Err    civ_status = NGPTVOverlay_Err_NONE;

    WM_DECLARE_FUNCTION("WmCivolIF_Destroy");
    WM_LOG_FN_ENTRY();

    if((NULL != wm_civol_instance) && (NULL != *wm_civol_instance))
    {
        do
        {
             civ_status = NGPTVOverlay_Destroy(wm_civol_instance);
             if(NGPTVOverlay_Err_NONE != civ_status)
             {
                WM_LOG_FATAL(("WmCivolIF_Destroy : NGPTVOverlay_Destroy Failed, civ_status = %d ", civ_status));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_DESTROY, civ_status);
                break;
             }
             else
             {
                 WM_LOG_INFO1(("WmCivolIF_Destroy : NGPTVOverlay_Destroy Success, civ_status = %d ", civ_status));
             }
             /* Reset time code */
             f_default_time_code = 0;
             ret_status = WM_STATUS_SUCCESS;
        } while(false);
    }
    else
    {
        WM_LOG_FATAL(("WmCivolIF_Destroy : wm_state_ptr or instance is NULL status = 0x%X", ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*  Function Name : WmCivolIF_EnableCivolution
*  Description   : enables the watermark depending on the parameter passed.
*  Parameters    : WATERMARK_INFO, bool
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_EnableCivolution(void* wm_civol_instance, bool enable)
{
    WM_STATUS           ret_status      = WM_STATUS_FAILED;
    NGPTVOverlay_Err    civ_status      = NGPTVOverlay_Err_NONE;

    WM_DECLARE_FUNCTION("WmCivolIF_EnableCivolution");
    WM_LOG_FN_ENTRY();

    if (NULL == wm_civol_instance)
    {
        ret_status      = WM_STATUS_INVALID_PARAMS;
        WM_LOG_FATAL(("WmCivolIF_EnableCivolution : watermark_info instance is NULL status = 0x%X ", ret_status));
    }
    else if (NGPTVOverlay_Err_NONE != (civ_status = NGPTVOverlay_SetActive(wm_civol_instance, enable)))
    {
        WM_LOG_FATAL(("WmCivolIF_EnableCivolution :NGPTVOverlay_SetActive  Failed, civ_status = %d ", civ_status));
        WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_SET_ACTIVE, civ_status);
    }
    else
    {
        ret_status      = WM_STATUS_SUCCESS;
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*  Function Name : WmCivolIF_SetTimecode
*  Description   : gets the POSIX time and updates the civolution time_code
*  Parameters    : WM_CIVOL_STATE_INFO
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_SetTimecode(void* wm_civol_instance, uint32_t posix_time)
{
    WM_STATUS           ret_status  = WM_STATUS_FAILED;
    NGPTVOverlay_Err    civ_status  = NGPTVOverlay_Err_NONE;

    WM_DECLARE_FUNCTION("WmCivolIF_SetTimecode");
    WM_LOG_FN_ENTRY();

    if(NGPTVOverlay_Err_NONE != (civ_status = NGPTVOverlay_UpdateTimeCode(wm_civol_instance, posix_time)))
    {
        WM_LOG_FATAL(("WmCivolIF_SetTimecode : NGPTVOverlay_UpdateTimeCode  Failed, civ_status = %d ", civ_status));
        WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_UPDATE_TIMECODE, civ_status);
    }
    else
    {
        ret_status = WM_STATUS_SUCCESS;
        WM_LOG_INFO1(("WmCivolIF_SetTimecode : NGPTVOverlay_UpdateTimeCode  Success, posix_time = 0x%X ", posix_time));
    }

     WM_LOG_FN_EXIT(ret_status);
     return ret_status;
}

/*******************************************************************************
*  Function Name : WmCivolIF_Copy
*  Description   : updates the civolution data to the surface
*  Parameters    : WM_CIVOL_STATE_INFO
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_Copy(void* wm_civol_instance)
{
    WM_STATUS           ret_status          = WM_STATUS_FAILED;
    STATUS              davinci_status      = ERR_DAVINCI_FAILED;
    NGPTVOverlay_Err    civ_status          = NGPTVOverlay_Err_NONE;
    uint8_t*            surf_buffer_ptr     = NULL;
    uint32_t*           pale_buffer_ptr     = NULL;
    DavinciBlitParam*   p_blit_src          = ((DavinciBlitParam*) GetBlitParamSrc());
    DavinciBlitParam*   p_blit_dest         = ((DavinciBlitParam*) GetBlitParamDest());

    WM_DECLARE_FUNCTION("WmCivolIF_Copy");
    WM_LOG_FN_ENTRY();

    if(NULL != wm_civol_instance)
    {
        do
        {
            /* retreive surface and palatte buffer pointer */
            surf_buffer_ptr = p_blit_src->memory_buffer.bitmap->buffer;
            pale_buffer_ptr = p_blit_src->memory_buffer.bitmap->palette;

            civ_status = NGPTVOverlay_UpdateSignal(wm_civol_instance);
            if(NGPTVOverlay_Err_NONE != civ_status)
            {
                WM_LOG_ERROR(("WmCivolIF_Copy : NGPTVOverlay_UpdateSignal  Failed, civ_status = %d ", civ_status));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_UPDATE_SIGNAL,civ_status);
                break;
            }

            civ_status = NGPTVOverlay_ProcessSurface(wm_civol_instance,(unsigned char *)surf_buffer_ptr, (unsigned int *)pale_buffer_ptr);
            if(NGPTVOverlay_Err_NONE != civ_status)
            {
                WM_LOG_ERROR(("WmCivolIF_Copy : NGPTVOverlay_ProcessSurface  Failed, civ_status = %d ", civ_status));
                WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_PROCESS_SURFACE,civ_status);
                break;
            }

            davinci_status = APIDavinci_CopyPixels(p_blit_src, p_blit_dest);
            if(ERR_DAVINCI_FAILED == davinci_status)
            {
                WM_LOG_ERROR(("WmCivolIF_Copy : APIDavinci_CopyPixels  Failed, civ_status = %d ", davinci_status));
                break;
            }

            RESET_BLIT_MODE(p_blit_dest);/*graphics part changes the mode to 0 so reseting it to 4*/

        }while (false);
    }
    else
    {
        WM_LOG_ERROR(("WmCivolIF_Copy : watermark_info instance is NULL status = 0x%X", ret_status));
    }

    ret_status = ((davinci_status == ERR_DAVINCI_OK)? WM_STATUS_SUCCESS : WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*  Function Name : WmCivolIF_UpdateUniqueIdentifier
*  Description   : update the civolution with the new unique identifier
*  Parameters    : wm_civol_instance - civolution instance, unique_id - new card id
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_UpdateUniqueIdentifier(void* wm_civol_instance, uint32_t unique_id)
{
    WM_STATUS               ret_status  = WM_STATUS_FAILED;
    NGPTVOverlay_Err        civ_status  = NGPTVOverlay_Err_NONE;
    NGPTVOverlay_StbId      stb_id      = { 0 };

    WM_DECLARE_FUNCTION("WmCivolIF_UpdateUniqueIdentifier");
    WM_LOG_FN_ENTRY();

    if((NULL != wm_civol_instance) && (0 != unique_id))
    {
        stb_id.msb12 = 0;
        stb_id.lsb32 = unique_id;

        /*Sets Unique indentifier form STB may be cardID or STBID*/
        civ_status = NGPTVOverlay_UpdateStbId(wm_civol_instance, &stb_id);
        if(NGPTVOverlay_Err_NONE != civ_status)
        {
            WM_LOG_FATAL(("WmCivolIF_UpdateUniqueIdentifier : NGPTVOverlay_UpdateStbId Failed civ_status = %d, unique_id=%u", civ_status, unique_id));
            WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_UPDATE_STBID, civ_status);
        }
        else
        {
            WM_LOG_INFO1(("WmCivolIF_UpdateUniqueIdentifier : NGPTVOverlay_UpdateStbId Success unique_id=%u", unique_id));
        }

        ret_status = ((civ_status == NGPTVOverlay_Err_NONE)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);
    }
    else
    {
        ret_status = WM_STATUS_INVALID_PARAMS;
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*  Function Name : WmCivolIF_SetDynamicUpdate
*  Description   : To set the Dynamic water marking update
*  Parameters    : wm_civol_instance - civolution instance, index of the dynamic update
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_SetDynamicUpdate(void* wm_civol_instance, uint8_t index)
{
    WM_STATUS           ret_status      = WM_STATUS_FAILED;
    NGPTVOverlay_Err    civ_status      = NGPTVOverlay_Err_NONE;

    WM_DECLARE_FUNCTION("WmCivolIF_SetDynamicUpdate");
    WM_LOG_FN_ENTRY();

    if(NULL != wm_civol_instance)
    {
        civ_status = NGPTVOverlay_SetSetting(wm_civol_instance, CLIENT_GetCivolWatermarkingDynamicData(index));
        if(NGPTVOverlay_Err_NONE != civ_status)
        {
            WM_LOG_FATAL(("WmCivolIF_SetDynamicUpdate : NGPTVOverlay_SetSetting Failed, civ_status = %d index=%d", civ_status,index));
            WmCivolIF_PostEventToApp(WM_CIVOL_API_ERR_SET_SETTINGS, civ_status);
        }
        else
        {
            ret_status = WM_STATUS_SUCCESS;
            WM_LOG_INFO1(("WmCivolIF_SetDynamicUpdate : NGPTVOverlay_SetSetting Success, index = %d ", index));
        }
    }
    else
    {
         ret_status = WM_STATUS_INVALID_PARAMS;
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}
