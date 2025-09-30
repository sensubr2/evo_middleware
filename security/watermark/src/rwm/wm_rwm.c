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
*  File Name           :  wm_rwm.c
*  Description         :  Internal function of watermark                      *
*  Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "stdint.h"
#include "stdbool.h"

#include <sys/time.h>
#include <time.h>
#include "type.h"

#include "xtvtypes.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apigui.h"
#include "apixdbg.h"
#include "api_dvci.h"
#include "apirtc.h"
#include "apievent.h"
#include "coredbg.h"

#include "davinciapi.h"
#include "davinciapi_type.h"

#include "wm_api.h"
#include "wm_internal.h"
#include "wm_common.h"
#include "wm_log.h"
#include "wm_task.h"
#include "wm_rwm.h"
#include "wm_rwm_if.h"
#include "rwm_extension.h"

/*******************************************************************************
* defines
*******************************************************************************/
#define RWM_COMP_IMG_MAX_SIZE (1*1024*1024)

#define RESET_BLIT_MODE(blit_param) blit_param->blitMode = WM_BLIT_PARAM_BLITMODE;

/*******************************************************************************
* Global variable declaration
*******************************************************************************/
// This buffer is to copy the PNG format image from RWM
static uint8_t compressed_img_buffer[RWM_COMP_IMG_MAX_SIZE] = {0};

/*******************************************************************************
 * Extern declaration
 *******************************************************************************/

/*******************************************************************************
 * static variable declaration
 *******************************************************************************/
static uint32_t             f_stb_screen_id         = 0;

/* As per the current design document, there is only one screen supported with RWM.
 * But there is feasibility to minor change to support the PIP in future.
 * With presentation/screen ID we could be able to differencitate the multiple screens.
 */
static WM_RWM_IMAGE_PROP    prev_img_data           = {0};

/* When RAW ARGB32 PIXMAP format image is received from RWM library, then we need to do
 *   graphics copyPixel. Following are variables needed for bliting the image into destination canvas.
 */
static DavinciBitmap        f_davinci_bitmap            = {0};
static DavinciBlitParam     f_wm_blit_src               = {0};
static DavinciBlitParam     f_wm_blit_dest              = {0};

/*******************************************************************************
*  Static function declaration
*******************************************************************************/
static WM_STATUS ValidatePresentationId(uint32_t pres_id);

static uint8_t CheckSameAsPreviousImage(uint32_t image_id);

static uint32_t GenerateScreenId(WM_RWM_SCREEN_TYPE screen_type, uint16_t conn_type_mask);

static void UpdateImagePropertyData(WM_RWM_IMAGE_PROP* prop_data);

static WM_STATUS EstablishRapidWaterMarking(void* param);

static void SetSrcDestBlitParams(int32_t scrn_width, int32_t scrn_height, DavinciCanvas* p_dest_canvas, void* s_buffer_ptr,
                               DavinciBlitParam* blit_src, DavinciBlitParam* blit_dest);

static DavinciBlitParam* GetBlitParamSrc(void);

static DavinciBlitParam* GetBlitParamDest(void);

static WM_STATUS GetImageBasedOnFormat(uint32_t pres_id_param, WM_RWM_IMAGE_PROP* p_prop_data_param,
                                                uint8_t** p_img_buf_param, uint32_t* p_img_size_param);

static WM_STATUS RenderImageBasedOnFormat(uint32_t pres_id_param, WM_RWM_IMAGE_PROP* p_prop_data_param,
                                                    uint8_t* p_img_buf_param, uint32_t img_size_param);

/*******************************************************************************
*  Function Definitions
*******************************************************************************/

static WM_STATUS ValidatePresentationId(uint32_t pres_id)
{
    WM_STATUS ret_status = WM_STATUS_FAILED;

    if(pres_id == f_stb_screen_id)
    {
        ret_status = WM_STATUS_SUCCESS;
    }

    return (ret_status);
}

static uint8_t CheckSameAsPreviousImage(uint32_t image_id)
{
    uint8_t ret_value = false;

    if(image_id == prev_img_data.image_index)
    {
        ret_value = true;
    }

    return ret_value;
}

static void UpdateImagePropertyData(WM_RWM_IMAGE_PROP* prop_data)
{
    if(NULL!= prop_data)
    {
        memcpy(&prev_img_data, prop_data, sizeof(prev_img_data));
    }
}

static uint32_t GenerateScreenId(WM_RWM_SCREEN_TYPE screen_type, uint16_t conn_type_mask)
{
    uint32_t screen_id = 0;

    WM_DECLARE_FUNCTION("GenerateScreenId");
    WM_LOG_FN_ENTRY();

    WM_LOG_INFO1(("Entry GenerateScreenId screen_type = 0x%X conn_type_mask= 0x%X",screen_type,conn_type_mask));

    switch(screen_type)
    {
        case RWM_SCREEN_TYPE_STB:
            /*Byte3 RWM_COMP_ID, Byte2 WM_RWM_SCREEN_TYPE, Byte 1/0  conn_type_mask */
            screen_id = (WM_COMP_ID << 24) | (screen_type << 16) | conn_type_mask;
            WM_LOG_INFO1(("GenerateScreenId RWM_SCREEN_TYPE_STB RWM_COMP_ID = 0x%X, screenID = 0x%X", WM_COMP_ID, screen_id));
        break;

        case RWM_SCREEN_TYPE_TRANSCODE:
        default:
            screen_id = 0;
        break;
    }

    WM_LOG_INFO1(("Exit GenerateScreenId screenID = 0x%X", screen_id));

    WM_LOG_FN_EXIT(screen_id);
    return screen_id;
}

WM_STATUS WmRwm_PlaneInitCompleted(void)
{
    WM_STATUS ret_status = WM_STATUS_FAILED;

    do
    {
        ret_status = WmRwm_IF_HandleInitCompleted();
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmRwm_PlaneInitCompleted : WmRwm_IF_HandleInitCompleted failed status =0x%X", ret_status));
            break;
        }

        ret_status = EstablishRapidWaterMarking( NULL );
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmRwm_PlaneInitCompleted : EstablishRapidWaterMarking failed status =0x%X", ret_status));
            break;
        }

        /* config done sucessfully so internally we are enabling the operation */
        ret_status = WmRwm_EnableRapidWaterMarking(WM_STATE_ENABLED_BY_SELF);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmRwm_PlaneInitCompleted : WmRwm_EnableRapidWaterMarking failed status =0x%X", ret_status));
            break;
        }

        ret_status = WmRwm_EnableRapidWaterMarking(WM_STATE_ENABLED_BY_USER);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmRwm_PlaneInitCompleted : WmRwm_EnableRapidWaterMarking failed status =0x%X", ret_status));
            break;
        }
    } while (false);

    return ret_status;
}

WM_STATUS WmRwm_ProcessNewImageArrived(uint32_t event, void* payload)
{
    WM_STATUS                   ret_status      = WM_STATUS_FAILED;
    uint32_t                    img_comp_size   = 0;
    uint8_t*                    img_ptr         = NULL;
    bool                        is_same_image   = false;
    RWM_PL_NEW_IMAGE_ARRIVED*   pl              = NULL;
    WM_RWM_IMAGE_PROP           prop_data       = {0};
    WATERMARK_STATE_INFO*       wm_gen_info     = NULL;

    STATUS                      davinci_status  = ERR_DAVINCI_FAILED;
    void*                       h_plane_id      = NULL;

    WM_DECLARE_FUNCTION("WmRwm_ProcessNewImageArrived");
    WM_LOG_FN_ENTRY();

    event = event;
    pl = (RWM_PL_NEW_IMAGE_ARRIVED*) payload;

    WM_LOG_INFO1(("WmRwm_ProcessNewImageArrived : pres_id=0x%X", pl->pres_id));

    do
    {
        ret_status = ValidatePresentationId(pl->pres_id);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : ValidatePresentationId Pres_id=0x%X, f_stb_screen_id=0x%X Failed status = 0x%X",
                pl->pres_id, f_stb_screen_id, ret_status));
            break;
        }

        ret_status = WmRwm_IF_GetImagePropertiesInfo(pl->pres_id, &prop_data);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : WmRwm_IF_GetImagePropertiesInfo Pres_id=0x%X Failed status = 0x%X",
                pl->pres_id, ret_status));
            break;
        }

        is_same_image = CheckSameAsPreviousImage(prop_data.image_index);

        wm_gen_info = GetWmStateInfo();
        h_plane_id = wm_gen_info->h_plane_id;
        if (true == is_same_image)
        {
            davinci_status = APIDavinci_SetGlobalAlpha(h_plane_id, prop_data.alpha);
            if(ERR_DAVINCI_OK != davinci_status)
            {
                WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : APIDavinci_SetGlobalAlpha alpha=%u Failed status = 0x%X",
                    prop_data.alpha, davinci_status));
                ret_status = WM_STATUS_FAILED;
                break;
            }
            WM_LOG_INFO1(("WmRwm_ProcessNewImageArrived : only alpha update SetGlobalAlpha(%u) @ Time[%lu]", prop_data.alpha, OSTimeGet()));
        }
        else
        {
            /* Complete new image has been received verifier, so render this new image on-screen */
            ret_status = GetImageBasedOnFormat(pl->pres_id, &prop_data, &img_ptr, &img_comp_size);
            if(ret_status != WM_STATUS_SUCCESS)
            {
                WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : GetImageBasedOnFormat failed pres_id=0x%X, status = 0x%X",
                    pl->pres_id, ret_status));
                break;
            }

            WM_LOG_INFO1(("WmRwm_ProcessNewImageArrived : GetImageBasedOnFormat Success plane_ID = 0x%X", h_plane_id));

            /* sets plane visibility */
            ret_status = WmRwm_DisableRapidWaterMarking(WM_STATE_ENABLED_BY_SELF);
            if(ret_status != WM_STATUS_SUCCESS)
            {
                WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : WmRwm_DisableRapidWaterMarking failed pres_id=0x%X, format:%u, status = 0x%X",
                    pl->pres_id, prop_data.format, ret_status));
                break;
            }
            WM_LOG_INFO1(("WmRwm_ProcessNewImageArrived : WmRwm_DisableRapidWaterMarking(false) Success plane_ID = 0x%X", h_plane_id));

            /* The properties buffer received as part of RMWX_GetImage call is not processed
               since IL-RWM team confirmed that the properties buffer received from
               RMWX_GetImageProperties call is same as RMWX_GetImage
             */
            davinci_status = APIDavinci_SetGlobalAlpha(h_plane_id, prop_data.alpha);
            if(ERR_DAVINCI_OK != davinci_status)
            {
                WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : APIDavinci_SetGlobalAlpha alpha=%u Failed status = 0x%X",
                    prop_data.alpha, davinci_status));
                ret_status = WM_STATUS_FAILED;
                break;
            }

            WM_LOG_INFO1(("WmRwm_ProcessNewImageArrived : APIDavinci_SetGlobalAlpha[%u] Success plane_ID = 0x%X", prop_data.alpha, h_plane_id));

            ret_status = RenderImageBasedOnFormat(pl->pres_id, &prop_data, img_ptr, img_comp_size);
            if(ret_status != WM_STATUS_SUCCESS)
            {
                WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : RenderImageBasedOnFormat failed pres_id=0x%X, format:%u, status = 0x%X",
                    pl->pres_id, prop_data.format, ret_status));
                break;
            }
            WM_LOG_INFO1(("WmRwm_ProcessNewImageArrived : RenderImageBasedOnFormat Success plane_ID = 0x%X", h_plane_id));

            ret_status = WmRwm_EnableRapidWaterMarking(WM_STATE_ENABLED_BY_SELF);
            if(ret_status != WM_STATUS_SUCCESS)
            {
                WM_LOG_ERROR(("WmRwm_ProcessNewImageArrived : WmRwm_EnableRapidWaterMarking failed pres_id=0x%X, format:%u, status = 0x%X",
                    pl->pres_id, prop_data.format, ret_status));
                break;
            }

            WM_LOG_INFO1(("WmRwm_ProcessNewImageArrived : WmRwm_EnableRapidWaterMarking(true) Success plane_ID = 0x%X", h_plane_id));
            ret_status = WM_STATUS_SUCCESS;
        }

        UpdateImagePropertyData(&prop_data);
    }while (0);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*********************************************************************************************
   Presentation ID is used to differenciate the multiple screens in future.
   Example: STB output, Transcoding, etc.
   This ID is generated by masking informations like xconnection type, screen type.
   so if in future, we need to identify the screens and xconnection, would be easy task.
   Currently scope is to support STB screen and uncertain about the other screens.
*********************************************************************************************/
WM_STATUS WmRwm_ProcessPresentationID(uint32_t event, void* payload, WM_PL_SYNC_RETURN* ret_pl)
{
    WM_STATUS       ret_status      = WM_STATUS_FAILED;
    STATUS          x_status        = ERROR;
    uint16_t        conn_type_mask  = 0;
    XCONNTYPE       conn_type       = XCONNTYPE_INVALID;
    XCONNECTION     xconnection;

    WM_DECLARE_FUNCTION("WmRwm_ProcessPresentationID");
    WM_LOG_FN_ENTRY();

    WM_LOG_INFO1(("WmRwm_ProcessPresentationID start"));

    event = event;
    xconnection = ((WM_PL_GET_PRESENTATION_ID*)payload)->xconnection;

    WM_LOG_INFO1(("WmRwm_ProcessPresentationID xconnection = %d conn_type =%d", xconnection, conn_type));

    x_status = APIGetXConnectionType(xconnection, &conn_type);
    WM_LOG_INFO1(("ProcessPresentationID status = %d conn_type =%u", x_status, conn_type));

    switch(conn_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_VOD_PLAYBACK:
        case XCONNTYPE_PLAYBACK:
        {
            WM_LOG_INFO1(("WmRwm_ProcessPresentationID f_stb_screen_id = 0x%X, XCONNTYPE_LIVE_VIEWING = %u, XCONNTYPE_VOD_PLAYBACK =%u, XCONNTYPE_PLAYBACK=%u\n"\
                            ,f_stb_screen_id, XCONNTYPE_LIVE_VIEWING, XCONNTYPE_VOD_PLAYBACK, XCONNTYPE_PLAYBACK));

            if(f_stb_screen_id == 0)
            {
                conn_type_mask = XCONNTYPE_LIVE_VIEWING | XCONNTYPE_VOD_PLAYBACK | XCONNTYPE_PLAYBACK;
                WM_LOG_INFO1(("WmRwm_ProcessPresentationID conn_type_mask = 0x%X ", conn_type_mask));

                f_stb_screen_id = GenerateScreenId(RWM_SCREEN_TYPE_STB, conn_type_mask);
                WM_LOG_INFO1(("WmRwm_ProcessPresentationID f_stb_screen_id = 0x%X", f_stb_screen_id));

                ret_status = WM_STATUS_SUCCESS;
            }
            else
            {
                WM_LOG_INFO1(("WmRwm_ProcessPresentationID already created f_stb_screen_id = 0x%X", f_stb_screen_id));
                ret_status = WM_STATUS_SUCCESS;
            }
        }
        break;

        case XCONNTYPE_SCHEDULED_RECORD:
        case XCONNTYPE_LIVE_PAUSE_RECORD:
        case XCONNTYPE_NULL_CONSUMER:
        {
            WM_LOG_INFO1(("WmRwm_ProcessPresentationID WM_STATUS_NOT_SUPPORTED xconnection = %u conn_type = %u", xconnection, conn_type));
            ret_status = WM_STATUS_NOT_SUPPORTED;
        }
        break;

        default:
        {
            ret_status = WM_STATUS_FAILED;
            WM_LOG_INFO1(("WmRwm_ProcessPresentationID WM_STATUS_FAILED xconnection = %u conn_type = %u", xconnection, conn_type));
        }
        break;

    }

    WM_LOG_INFO1(("WmRwm_ProcessPresentationID end f_stb_screen_id = 0x%X", f_stb_screen_id));

    ret_pl->priv_data = (void*)f_stb_screen_id;
    ret_pl ->status = ret_status;

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmRwm_PostNewImageArrived(uint32_t pres_id)
{
    RWM_PL_NEW_IMAGE_ARRIVED    payload     = {0};
    WM_STATUS                   ret_status  = WM_STATUS_FAILED;

    payload.pres_id = pres_id;
    ret_status = WaterMark_PostEventToWmThread(WM_EVENT_NEW_IMAGE_ARRIVED, (void*)&payload, sizeof(RWM_PL_NEW_IMAGE_ARRIVED));

    return ret_status;
}

WM_STATUS WmRwm_PostPresentationIdRequest(uint32_t xconnection, uint32_t* pres_id)
{
    WM_PL_GET_PRESENTATION_ID   payload     = {0};
    WM_PL_SYNC_RETURN           ret_payload = {0};
    WM_STATUS                   ret_status  = WM_STATUS_FAILED;

    payload.xconnection = xconnection;

    ret_status = WaterMark_SyncPostEventToWmThread(WM_EVENT_GET_PRESENTATION_ID,
                                                &payload,
                                                sizeof(WM_PL_GET_PRESENTATION_ID),
                                                &ret_payload,
                                                sizeof(ret_payload));

    if (WM_STATUS_SUCCESS == ret_status)
    {
        *pres_id = (uint32_t)ret_payload.priv_data;
        ret_status = ret_payload.status;
    }

    return ret_status;
}

WM_STATUS WmRwm_EnableRapidWaterMarking(WATERMARK_STATE   wm_new_state)
{
    WATERMARK_STATE_INFO*       p_wm_state_info     = GetWmStateInfo();
    WM_STATUS                   ret_status          = WM_STATUS_FAILED;
    STATUS                      davinci_status      = ERR_DAVINCI_FAILED;
    uint8_t                     ignore_enable       = false;

    WM_DECLARE_FUNCTION("WmRwm_EnableRapidWaterMarking");
    WM_LOG_FN_ENTRY();

    if(WM_STATE_IS_SET(p_wm_state_info->wm_state, wm_new_state))
    {
        WM_LOG_INFO1(("WmRwm_EnableRapidWaterMarking : Already in the requested state[0x%X] newMask[0x%X]", p_wm_state_info->wm_state, wm_new_state ));
        ret_status = WM_STATUS_SUCCESS;
    }
    else
    {
        WM_STATE_SET(p_wm_state_info->wm_state, wm_new_state);

          WM_LOG_INFO1(("WmRwm_EnableRapidWaterMarking : State changed state[0x%X] newMask[0x%X]",
              p_wm_state_info->wm_state, wm_new_state ));

          /* To make WM visible, state should be enabled from both internal and user */
        if(WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_SELF) &&
                WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_USER) &&
                (0 != p_wm_state_info->h_plane_id))
        {
            /* sets plane visibility */
            davinci_status = APIDavinci_SetVisibility(p_wm_state_info->h_plane_id, true);

            if(ERR_DAVINCI_OK != davinci_status)
            {
                /* Since this call to enabled WM has failed, resetting the state to old status */
                WM_STATE_RESET(p_wm_state_info->wm_state, wm_new_state);

                WM_LOG_ERROR(("WmRwm_EnableRapidWaterMarking : APIDavinci_SetVisibility(true) Failed plane[0x%X] state[0x%X] newMask[0x%X] status = 0x%X",
                    p_wm_state_info->h_plane_id, p_wm_state_info->wm_state, wm_new_state, davinci_status));
            }
            else
            {
                ret_status = WM_STATUS_SUCCESS;
                WM_LOG_INFO1(("WmRwm_EnableRapidWaterMarking : APIDavinci_SetVisibility(true) Success plane[0x%X] state[0x%X] newMask[0x%X]",
                    p_wm_state_info->h_plane_id, p_wm_state_info->wm_state, wm_new_state));
            }
        }
        else
        {
            ret_status = WM_STATUS_SUCCESS;
            WM_LOG_INFO1(("WmRwm_EnableRapidWaterMarking : WM is disabled either by user or internal, so IGNORED enable call, state[0x%X] newMask[0x%X] ret_status[0x%X]",
            p_wm_state_info->wm_state, wm_new_state, ret_status));
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmRwm_DisableRapidWaterMarking(WATERMARK_STATE   wm_new_state)
{
    WATERMARK_STATE_INFO*       p_wm_state_info     = GetWmStateInfo();
    WM_STATUS                   ret_status          = WM_STATUS_FAILED;
    STATUS                      davinci_status      = ERR_DAVINCI_FAILED;

    WM_DECLARE_FUNCTION("WmRwm_DisableRapidWaterMarking");
    WM_LOG_FN_ENTRY();

    if(WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_SELF) ||
            WM_STATE_IS_SET(p_wm_state_info->wm_state, WM_STATE_ENABLED_BY_USER))
    {
        /* sets plane visibility */
        davinci_status = APIDavinci_SetVisibility(p_wm_state_info->h_plane_id, false);

        if(ERR_DAVINCI_OK != davinci_status)
        {
            WM_LOG_ERROR(("WmRwm_DisableRapidWaterMarking : APIDavinci_SetVisibility(false) planeId=0x%X, state[0x%X] newMask[0x%X] Failed status = 0x%X",
                p_wm_state_info->h_plane_id, p_wm_state_info->wm_state, wm_new_state, davinci_status));
        }
        else
        {
            ret_status = WmRwm_TermWaterMarking();

            /* WM is disabled successfully, so reset the corresponding state */
            WM_STATE_RESET(p_wm_state_info->wm_state, wm_new_state);

            WM_LOG_INFO1(("WmRwm_DisableRapidWaterMarking : APIDavinci_SetVisibility(false) Success planeId=0x%X, state[0x%X] newMask[0x%X]",
                p_wm_state_info->h_plane_id, p_wm_state_info->wm_state, wm_new_state));
        }
    }
    else
    {
        ret_status = WM_STATUS_SUCCESS;
        WM_LOG_FATAL(("WmRwm_DisableRapidWaterMarking : Wm already in disabled state[0x%X] newMask[0x%X] ret_status =0x%X", p_wm_state_info->wm_state, wm_new_state, ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmRwm_TermWaterMarking(void)
{
    WM_RWM_IMAGE_PROP       prop_data           = {0};
    WM_STATUS               ret_status          = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WmRwm_TermWaterMarking");
    WM_LOG_FN_ENTRY();

    /* Need to get and call WmRwm_IF Term API from here to avoid getting notification from RWM libraries */
    /* As of now, there is no support from RWM lib to term, so leaving for future scope */

    /* reset the prev prop data after terming. */
    UpdateImagePropertyData(&prop_data);

    ret_status = WM_STATUS_SUCCESS;

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS EstablishRapidWaterMarking(void* param)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;
    STATUS                  davinci_status      = ERR_DAVINCI_FAILED;
    DavinciGraphicsMemory   contig_mem_to_blit  = { 0 };
    void*                   sur_buffer_ptr      = NULL;
    WATERMARK_STATE_INFO*   p_wm_info           = NULL;

    WM_DECLARE_FUNCTION("EstablishRapidWaterMarking");
    WM_LOG_FN_ENTRY();

    param = param;

    p_wm_info = GetWmStateInfo();

    contig_mem_to_blit.size = p_wm_info->scrn_width * p_wm_info->scrn_height*WM_BLIT_PARAM_MEM_BYTESPERPIXEL_BLIT_MODE;

    /* get start address of the  watermark partition from contig mem */
    davinci_status = APIDavinci_GetGraphicsMemory(DAVINCI_GRAPHICS_MEMORY_CLIENT_WATERMARK, &contig_mem_to_blit);
    if ((ERR_DAVINCI_OK != davinci_status) || (NULL == contig_mem_to_blit.pMemory))
    {
        WM_LOG_FATAL(("EstablishRapidWaterMarking : Error !!! APIDavinci_GetGraphicsMemory - Failed status =0x%X", davinci_status));
        ret_status = WM_STATUS_NO_MEMORY;
    }
    else
    {
        WM_LOG_INFO1(("EstablishRapidWaterMarking : APIDavinci_GetGraphicsMemory Success : 0x%X, size[%u]", contig_mem_to_blit.pMemory, contig_mem_to_blit.size));
        sur_buffer_ptr = contig_mem_to_blit.pMemory;
        ret_status = WM_STATUS_SUCCESS;
    }

    if (WM_STATUS_SUCCESS == ret_status)
    {
        /* creates the canvas */
        davinci_status = APIDavinci_CreateCanvas(WM_ONSCREEN_PLANE_NAME, 0, 0,
                            p_wm_info->scrn_width, p_wm_info->scrn_height, &p_wm_info->dest_canvas);
        if (ERR_DAVINCI_OK != davinci_status)
        {
            WM_LOG_FATAL(("EstablishRapidWaterMarking : APIDavinci_CreateCanvas Failed status =0x%X",davinci_status));
            ret_status = WM_STATUS_CANVAS_CREATE_FAILED;
        }
    }

    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("EstablishRapidWaterMarking : Create Canvas - Failed status =0x%X", ret_status));
    }

    /* fills the source and dest blit param with default values*/
    SetSrcDestBlitParams(p_wm_info->scrn_width, p_wm_info->scrn_height, p_wm_info->dest_canvas,
                                sur_buffer_ptr, &f_wm_blit_src, &f_wm_blit_dest);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* populate the DavinciBlitParam of source and destination */
static void SetSrcDestBlitParams(int32_t scrn_width, int32_t scrn_height, DavinciCanvas* p_dest_canvas, void* s_buffer_ptr,
                               DavinciBlitParam* blit_src, DavinciBlitParam* blit_dest)
{
    WM_DECLARE_FUNCTION("SetSrcDestBlitParams");
    WM_LOG_FN_ENTRY();

    /* Blit source configs */
    blit_src->x = 0;
    blit_src->y = 0;
    blit_src->width = scrn_width;
    blit_src->height = scrn_height;
    blit_src->blitMode = WM_BLIT_PARAM_BLITMODE;
    blit_src->blitParam = WM_BLIT_PARAM_BLITPARAM;
    blit_src->buffer_type = WM_BLIT_PARAM_SRC_BFR;

    blit_src->memory_buffer.bitmap = &f_davinci_bitmap;
    blit_src->memory_buffer.bitmap->palette = NULL;
    blit_src->memory_buffer.bitmap->height = scrn_height;
    blit_src->memory_buffer.bitmap->width = scrn_width;
    blit_src->memory_buffer.bitmap->bytes_per_pixel = WM_BLIT_PARAM_MEM_BYTESPERPIXEL_BLIT_MODE;
    blit_src->memory_buffer.bitmap->pixelFormat = WM_BLIT_PARAM_MEM_BYTESPERPIXEL_BLIT_MODE;
    blit_src->memory_buffer.bitmap->buffer = s_buffer_ptr;

    /* Blit destination configs */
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

static DavinciBlitParam* GetBlitParamSrc(void)
{
    return (&f_wm_blit_src);
}

static DavinciBlitParam* GetBlitParamDest(void)
{
    return (&f_wm_blit_dest);
}

static WM_STATUS GetImageBasedOnFormat(uint32_t pres_id_param, WM_RWM_IMAGE_PROP* p_prop_data_param,
                                                uint8_t** p_img_buf_param, uint32_t* p_img_size_param)
{
    WM_STATUS           ret_status          = WM_STATUS_INVALID_PARAMS;
    DavinciBlitParam*   p_blit_src          = NULL;
    uint8_t*            p_image_ptr         = NULL;
    uint32_t            image_buffer_size   = 0;

    WM_DECLARE_FUNCTION("GetImageBasedOnFormat");
    WM_LOG_FN_ENTRY();

    if((NULL != p_prop_data_param) && (NULL != p_img_buf_param) && (NULL != p_img_size_param))
    {
        switch(p_prop_data_param->format)
        {
            case RWMX_FORMAT_PNG:
            {
                p_image_ptr = (uint8_t*)&compressed_img_buffer;
                image_buffer_size = RWM_COMP_IMG_MAX_SIZE;
                WM_LOG_INFO1(("GetImageBasedOnFormat : RWMX_FORMAT_PNG p_image_ptr:0x%X, image_buffer_size:%u", p_image_ptr, image_buffer_size));
            }
                break;

            case RWMX_FORMAT_PIXMAP:
            {
                p_blit_src = ((DavinciBlitParam*) GetBlitParamSrc());
                p_image_ptr = (uint8_t*)p_blit_src->memory_buffer.bitmap->buffer;
                image_buffer_size = WATERMARK_GRAPHICS_CONTIG_MEMORY_SIZE;
                WM_LOG_INFO1(("GetImageBasedOnFormat : RWMX_FORMAT_PIXMAP p_image_ptr:0x%X, image_buffer_size:%u", p_image_ptr, image_buffer_size));
            }
                break;

            default:
                WM_LOG_FATAL(("GetImageBasedOnFormat : Error !!! UNKNOWN WM image format from RWM interface : %u, ret_status : 0x%X", p_prop_data_param->format, ret_status));
                break;
        }

        if((NULL != p_image_ptr) && (0 != image_buffer_size))
        {
            ret_status = WmRwm_IF_GetImageInfo(pres_id_param, p_image_ptr, &image_buffer_size);

            if(WM_STATUS_SUCCESS == ret_status)
            {
                *p_img_buf_param = p_image_ptr;
                *p_img_size_param = image_buffer_size;
                WM_LOG_INFO1(("GetImageBasedOnFormat : WmRwm_IF_GetImageInfo Success image format[%u], op_buff_size[%u], ret_status[0x%X]",
                    p_prop_data_param->format, image_buffer_size, ret_status));
            }
            else
            {
                WM_LOG_FATAL(("GetImageBasedOnFormat : WmRwm_IF_GetImageInfo Failed image format[%u], op_buff_size[%u], ret_status[0x%X]",
                    p_prop_data_param->format, image_buffer_size, ret_status));
            }
        }
        else
        {
            WM_LOG_FATAL(("GetImageBasedOnFormat : Error !!! Invalid image ptr[0x%X] or size[%u], format[%u]",
                p_image_ptr, image_buffer_size, p_prop_data_param->format));
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS RenderImageBasedOnFormat(uint32_t pres_id_param, WM_RWM_IMAGE_PROP* p_prop_data_param,
                                                    uint8_t* p_img_buf_param, uint32_t img_size_param)
{
    WM_STATUS           ret_status      = WM_STATUS_INVALID_PARAMS;
    STATUS              davinci_status  = ERR_DAVINCI_FAILED;
    LONG                CanvasWidth     = 0;
    LONG                CanvasHeight    = 0;
    WATERMARK_STATE_INFO*   p_wm_info   = NULL;

    WM_DECLARE_FUNCTION("RenderImageBasedOnFormat");
    WM_LOG_FN_ENTRY();

    if((NULL != p_prop_data_param) && (NULL != p_img_buf_param) && (0 != img_size_param))
    {
        switch(p_prop_data_param->format)
        {
            case RWMX_FORMAT_PNG:
            {
                do
                {
                    p_wm_info = GetWmStateInfo();
                    if(NULL != p_wm_info->dest_canvas)
                    {
                        davinci_status = APIDavinci_GetRealCanvasDimensions(p_wm_info->dest_canvas, &CanvasWidth, &CanvasHeight);
                        if(ERR_DAVINCI_OK != davinci_status)
                        {
                            WM_LOG_ERROR(("RenderImageBasedOnFormat : APIDavinci_GetRealCanvasDimensions Failed status = 0x%X",
                                davinci_status));
                            break;
                        }

                        WM_LOG_INFO1(("RenderImageBasedOnFormat : APIDavinci_GetRealCanvasDimensions : [%u x %u]\n", CanvasWidth, CanvasHeight));

                        davinci_status = APIDavinci_ClearRect(p_wm_info->dest_canvas, 0, 0, CanvasWidth, CanvasHeight);
                        if(ERR_DAVINCI_OK != davinci_status)
                        {
                            WM_LOG_ERROR(("RenderImageBasedOnFormat : APIDavinci_ClearRect Failed status = 0x%X",
                                davinci_status));
                            break;
                        }

                        davinci_status = APIDavinci_DestroyCanvas(&p_wm_info->dest_canvas);
                        if(ERR_DAVINCI_OK != davinci_status)
                        {
                            WM_LOG_ERROR(("RenderImageBasedOnFormat : APIDavinci_DestroyCanvas Failed status = 0x%X",
                                davinci_status));
                            break;
                        }

                        p_wm_info->dest_canvas = NULL;
                    }

                    davinci_status = APIDavinci_CreateCanvasFromImageData(WM_ONSCREEN_PLANE_NAME, p_img_buf_param, img_size_param, &p_wm_info->dest_canvas);
                    if(ERR_DAVINCI_OK != davinci_status)
                    {
                        WM_LOG_ERROR(("RenderImageBasedOnFormat : APIDavinci_CreateCanvasFromImageData img_comp_size=%u Failed status = 0x%X",
                            img_size_param, davinci_status));
                        break;
                    }
                    WM_LOG_INFO1(("RenderImageBasedOnFormat : RWMX_FORMAT_PNG APIDavinci_CreateCanvasFromImageData img_comp_size=%u Success", img_size_param));
                }while(false);
            }
                break;

            case RWMX_FORMAT_PIXMAP:
            {
                DavinciBlitParam*   p_blit_src          = ((DavinciBlitParam*) GetBlitParamSrc());
                DavinciBlitParam*   p_blit_dest         = ((DavinciBlitParam*) GetBlitParamDest());

                davinci_status = APIDavinci_CopyPixels(p_blit_src, p_blit_dest);

                RESET_BLIT_MODE(p_blit_dest);/*graphics part changes the mode to 0 so reseting it to 4*/

                if(ERR_DAVINCI_OK != davinci_status)
                {
                    WM_LOG_ERROR(("RenderImageBasedOnFormat : RWMX_FORMAT_PIXMAP APIDavinci_CopyPixels  Failed, davinci_status = %d ", davinci_status));
                }
                else
                {
                    WM_LOG_INFO1(("RenderImageBasedOnFormat : RWMX_FORMAT_PIXMAP APIDavinci_CopyPixels Success"));
                }
            }
                break;

            default:
                WM_LOG_FATAL(("RenderImageBasedOnFormat : Error !!! UNKNOWN WM image format from RWM interface : %u, ret_status : 0x%X", p_prop_data_param->format, ret_status));
                break;
        }

        ret_status = ((davinci_status == ERR_DAVINCI_OK)? WM_STATUS_SUCCESS: WM_STATUS_IMAGE_RENDER_FAILED);
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*Wrapper function to setup with RWM libs via VGV libs */
WM_STATUS WmRWM_SetupRapidWatermarking(void)
{
    WM_STATUS               ret_status          = WM_STATUS_FAILED;

    ret_status = WmRwm_IF_HandleInitCompleted();
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("WmRwm_ProcessInitCompleted : WmRwm_IF_HandleInitCompleted failed status =0x%X", ret_status));
    }

    return ret_status;
}
