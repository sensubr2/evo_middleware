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
*  Task/Module Name    :  Watermark common functionality                      *
*  File Name           :  wm_common.c                                         *
*  Description         :  Internal function of watermark                      *
*  Author              :  dchellam                                            *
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
#include "apievent.h"

#include "davinciapi.h"
#include "davinciapi_type.h"
#include "api_dvci.h"

#include "wm_api.h"
#include "wm_internal.h"
#include "wm_task.h"
#include "wm_common.h"
#include "wm_log.h"
#include "n3t008.h"
#include "wm_utils.h"

#ifdef CIVOL_WATER_MARKING_USED
#include "wm_civolution.h"
#endif /* CIVOL_WATER_MARKING_USED */


WM_MODEL  g_wm_current_model = WM_MODE_CIVOL;

#define WM_SET_CURRENT_WATERMARKING_TYPE(v)  g_wm_current_model=v;
#define WM_GET_CURRENT_WATERMARKING_TYPE(v)  v=g_wm_current_model;

/*******************************************************************************
*  Static declaration
*******************************************************************************/
static WATERMARK_STATE_INFO f_wm_state = {0};

/*******************************************************************************
*  Static function declaration
*******************************************************************************/

/* creates the plane, canvas and embedder */
static WM_STATUS InitGraphicsWmPlane(void);

/* initialization of plane , surface and canvas*/
static WM_STATUS CreateGraphicsWmPlane(DavinciPlaneParams* davinci_plane_info, void** plane_id_tag);

/* destroys the plane, canvas and embedder */
static WM_STATUS DestroyGraphicsWmPlane(void* h_plane_id, DavinciCanvas* dest_canvas);

/* initialization of graphics plane, canvas and timers*/
static WM_STATUS SetGraphicsWmPlaneParams(DavinciPlaneParams* plane_params, int32_t cur_osd_width, int32_t cur_osd_height);
#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
static WM_STATUS ClearPlane(void);

static WM_STATUS AbortCivolWaterMarking(void);

static WM_STATUS AbortRwmWaterMarking(void);

static WM_STATUS HandleTrasitionCivolToRwm(void);

static WM_STATUS HandleTransitionRwmToCivol(void);
#endif /*(CIVOL_WATER_MARKING_USED) && (RWM_WATER_MARKING_USED) */

/*******************************************************************************
*  Static function
*******************************************************************************/

/*get the pointer to structure WATERMARK_STATE*/
WATERMARK_STATE_INFO* GetWmStateInfo(void)
{
    return (&f_wm_state);
}

/* initialization of graphics plane, canvas and timers*/
static WM_STATUS SetGraphicsWmPlaneParams(DavinciPlaneParams* plane_params, int32_t cur_osd_width, int32_t cur_osd_height)
{
    WM_DECLARE_FUNCTION("SetGraphicsWmPlaneParams");
    WM_LOG_FN_ENTRY();

    plane_params->size.width = cur_osd_width;
    plane_params->size.height = cur_osd_height;
    plane_params->inputWindow.width = cur_osd_width;
    plane_params->inputWindow.height = cur_osd_height;
    plane_params->outputWindow.width = cur_osd_width;
    plane_params->outputWindow.height = cur_osd_height;
    plane_params->zOrder = WM_PLANE_ZORDER;
    plane_params->visible = WM_PLANE_VISIBLE;
    plane_params->globalAlpha = WM_PLANE_GLOBAL_ALPHA;
    plane_params->type = WM_PLANE_PLANETYPE;
    plane_params->name = (UBYTE*) WM_ONSCREEN_PLANE_NAME;

    /*Assign the AppID based on Watermarking type*/
#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
    if(f_wm_state.wm_type == WM_MODE_CIVOL)
    {
        plane_params->appID = (void*) WM_PLANE_APP_ID_FOR_CIVOLUTION;
    }
    else
    {
        plane_params->appID = (void*) WM_PLANE_APP_ID_FOR_RWM;
    }
#elif defined(CIVOL_WATER_MARKING_USED)
    plane_params->appID = (void*) WM_PLANE_APP_ID_FOR_CIVOLUTION;

#elif defined (RWM_WATER_MARKING_USED)
    plane_params->appID = (void*) WM_PLANE_APP_ID_FOR_RWM;

#endif

    WM_LOG_INFO1(("SetGraphicsWmPlaneParams : davinci plane params - name:[%s] appID[%u] zOrder:[%ld] globalAlpha:[%ld] type:[%ld] size.width:[%ld] size.height[%ld]"
               "visible:[%d] ",plane_params->name, plane_params->appID, plane_params->zOrder,plane_params->globalAlpha,
               plane_params->type,plane_params->size.width,plane_params->size.height,plane_params->visible));

    WM_LOG_INFO1(("SetGraphicsWmPlaneParams : Window - inputWindow.width:[%d] inputWindow.height:[%d] inputWindow.x:[%d] inputWindow.y:[%d] outputWindow.width:[%d]"
               "outputWindow.height:[%d] outputWindow.x:[%ld] outputWindow.y:[%d] ",plane_params->inputWindow.width,
                plane_params->inputWindow.height,plane_params->inputWindow.x,plane_params->inputWindow.y,
                plane_params->outputWindow.width,plane_params->outputWindow.height,plane_params->outputWindow.x,
                plane_params->outputWindow.y));

    WM_LOG_FN_EXIT(WM_STATUS_SUCCESS);
    return WM_STATUS_SUCCESS;
}


/* initialization of graphics plane, canvas and timers*/
static WM_STATUS CreateGraphicsWmPlane(DavinciPlaneParams* davinci_plane_info, void** plane_id_tag)
{
    WM_STATUS   ret_status      = WM_STATUS_FAILED;
    STATUS      davinci_status  = ERR_DAVINCI_FAILED;

    WM_DECLARE_FUNCTION("CreateGraphicsWmPlane");
    WM_LOG_FN_ENTRY();

    if((NULL != davinci_plane_info) && (NULL != plane_id_tag))
    {
        do
        {
            /* creates plane */
            davinci_status = APIDavinci_CreatePlane(davinci_plane_info, plane_id_tag);
            if (ERR_DAVINCI_OK != davinci_status)
            {
                WM_LOG_FATAL(("CreateGraphicsWmPlane : APIDavinci_CreatePlane Failed status =0x%X", davinci_status));
                break;
            }

            /* sets plane visibility to false */
            davinci_status = APIDavinci_SetVisibility((*plane_id_tag), false);
            if (ERR_DAVINCI_OK != davinci_status)
            {
                WM_LOG_FATAL(("CreateGraphicsWmPlane : APIDavinci_SetVisibility Failed status =0x%X", davinci_status));
                break;
            }
        } while(false);

        ret_status = ((davinci_status == ERR_DAVINCI_OK)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*creates the plane, canvas and embedder*/
static WM_STATUS InitGraphicsWmPlane(void)
{
    WM_STATUS           ret_status      = WM_STATUS_FAILED;
    int32_t             cur_osd_width   = 0;
    int32_t             cur_osd_height  = 0;
    void*               h_plane_id      = NULL;
    DavinciPlaneParams  plane_params    = {0};

    WM_DECLARE_FUNCTION("InitGraphicsWmPlane");
    WM_LOG_FN_ENTRY();

    do
    {
        /*gets current screen width and height*/
        cur_osd_width = WmUtils_GetCurrentScreenWidth();
        cur_osd_height = WmUtils_GetCurrentScreenHeight();

        /* populate plane params*/
        ret_status = SetGraphicsWmPlaneParams(&plane_params , cur_osd_width, cur_osd_height);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("InitGraphicsWmPlane : Plane Params  init failed status =0x%X", ret_status));
            break;
        }

        /* graphics plane,canvas creations*/
        ret_status = CreateGraphicsWmPlane(&plane_params, &h_plane_id);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("InitGraphicsWmPlane : Graphics Init for Watermark failed status =0x%X", ret_status));
            break;
        }

        if(WM_STATUS_SUCCESS == ret_status)
        {
            /* plane init done, update WATERMARK_STATE_INFO */
            f_wm_state.is_plane_initialized = true;
            f_wm_state.scrn_width = cur_osd_width;
            f_wm_state.scrn_height = cur_osd_height;
            f_wm_state.h_plane_id = h_plane_id;
        }
    }   while(false);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* destroys the plane, canvas and embedder */
static WM_STATUS DestroyGraphicsWmPlane(void* h_plane_id, DavinciCanvas* dest_canvas)
{
    WM_STATUS   ret_status      = WM_STATUS_FAILED;
    STATUS      davinci_status  = ERR_DAVINCI_FAILED;

    WM_DECLARE_FUNCTION("DestroyGraphicsWmPlane");
    WM_LOG_FN_ENTRY();

    do
    {
        if(WM_MODE_CIVOL== WmCommonGetWatermarkingtype())
        {
            /*3rd party instance destroying*/
            ret_status = WmCivol_TermWaterMarking();
            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_FATAL((" DestroyGraphicsWmPlane : WmCivol_TermWaterMarking failed status =0x%X", ret_status));
                break;
            }
        }
        else
        {
            /* Internal instance destroying*/
            ret_status = WmRwm_TermWaterMarking();
            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_FATAL((" DestroyGraphicsWmPlane : WmRwm_TermWaterMarking failed status =0x%X", ret_status));
                break;
            }
        }
        /* null check for watercanvas instances*/
        if((NULL == h_plane_id) || (NULL == dest_canvas))
        {
            WM_LOG_FATAL((" DestroyGraphicsWmPlane : watermark_info->h_plane_id  wm_canvas_info->dest_canvas == NULL status =0x%X", ret_status));
            break;
        }

        /* destroys canvas*/
        davinci_status = APIDavinci_DestroyCanvas(&dest_canvas);
        if(ERR_DAVINCI_OK != davinci_status)
        {
            WM_LOG_FATAL((" DestroyGraphicsWmPlane : APIDavinci_DestroyCanvas Failed for canvas status =0x%X", davinci_status));
            break;
        }

        /* destroys plane */
        davinci_status = APIDavinci_DestroyPlane(h_plane_id);
        if(ERR_DAVINCI_OK != davinci_status)
        {
            WM_LOG_FATAL((" DestroyGraphicsWmPlane : APIDavinci_DestroyPlane Failed status =0x%X", davinci_status));
            break;
        }

    }while(false);

    ret_status = ((davinci_status == ERR_DAVINCI_OK)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
static WM_STATUS ClearPlane(void)
{
    WM_STATUS                 ret_status = WM_STATUS_FAILED;
    WATERMARK_STATE_INFO*     p_wm_info = GetWmStateInfo();
    STATUS                    davinci_status= ERR_DAVINCI_FAILED;
    WM_DECLARE_FUNCTION("ClearPlane");
    WM_LOG_FN_ENTRY();

     WM_STATE_RESET(p_wm_info->wm_state, 0);

     if(WM_STATE_IS_SET(p_wm_info->wm_state, WM_STATE_ENABLED_BY_SELF) ||
            WM_STATE_IS_SET(p_wm_info->wm_state, WM_STATE_ENABLED_BY_USER))
     {
         davinci_status = APIDavinci_ClearRect(p_wm_info->dest_canvas, 0, 0, p_wm_info->scrn_width, p_wm_info->scrn_height);
         if(ERR_DAVINCI_OK != davinci_status)
         {
             WM_LOG_ERROR(("WmCommon_ClearPlane : APIDavinci_ClearRect Failed status = 0x%X",
             davinci_status));
             ret_status = WM_STATUS_FAILED;
         }
         else
         {
             WM_LOG_INFO1(("WmCommon_ClearPlane : APIDavinci_ClearRect Success planeId=0x%X, state[0x%X] newMask[0x%X]",
             p_wm_info->h_plane_id, p_wm_info->wm_state, 0));
             ret_status = WM_STATUS_SUCCESS;
         }
    }
    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS AbortCivolWaterMarking(void)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("AbortCivolWaterMarking");
    WM_LOG_FN_ENTRY();

    /*Disable  Civolution watremarking and clear the plane*/
    ret_status = WmCivol_DisableCivolWaterMarking(WM_STATE_ENABLED_BY_USER);
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("AbortCivolWaterMarking : WmCivol_DisableCivolWaterMarking for Watermark failed status = 0x%X", ret_status));
    }
    /*Destroy Plane created for Civolution*/
    ret_status = WmCommon_ProcessPlaneDestroy(0, NULL);
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("AbortCivolWaterMarking : WmCommon_ProcessPlaneDestroy for Watermark failed status = 0x%X", ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS AbortRwmWaterMarking(void)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("AbortRwmWaterMarking");
    WM_LOG_FN_ENTRY();

    /*Disable RWM watermarking*/
    ret_status = WmRwm_DisableRapidWaterMarking(WM_STATE_ENABLED_BY_USER);
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("AbortRwmWaterMarking : WmRwm_DisableRapidWaterMarking for Watermark failed status = 0x%X", ret_status));
    }

    /*clear the plane*/
    ret_status = ClearPlane();
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("AbortRwmWaterMarking : ClearPlane for Watermark failed status = 0x%X", ret_status));
    }

    /*Destroy the plane created for RWM*/
    ret_status = WmCommon_ProcessPlaneDestroy(0, NULL);
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("AbortRwmWaterMarking : WmCommon_ProcessPlaneDestroy failed status =0x%X", ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS HandleTrasitionCivolToRwm(void)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("HandleTrasitionCivolToRwm");
    WM_LOG_FN_ENTRY();

    ret_status = AbortCivolWaterMarking();
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("HandleTrasitionCivolToRwm : AbortCivolWaterMarking failed status =0x%X", ret_status));
    }

    /*Identifying the the Watermarking type while creating the plane */
    f_wm_state.wm_type = WM_MODE_RWM;

    /* initialize and enable RWM watermarking*/
    ret_status = WmCommon_ProcessPlaneInit(0,NULL);
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("HandleTrasitionCivolToRwm : WmCommon_ProcessPlaneDestroy failed status =0x%X", ret_status));
    }
    else
    {
        /*Update the current Watermaking type*/
        WM_SET_CURRENT_WATERMARKING_TYPE(WM_MODE_RWM);
    }
    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static WM_STATUS HandleTransitionRwmToCivol(void)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("HandleTrasitionCivolToRwm");
    WM_LOG_FN_ENTRY();

    ret_status = AbortRwmWaterMarking();
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("HandleTransitionRwmToCivol : AbortRwmWaterMarking failed status =0x%X", ret_status));
    }

    /*Identifying the the Watermarking type while creating creating the plane */
    f_wm_state.wm_type = WM_MODE_CIVOL;

    /* initialize and enable Civolution watermarking*/
    ret_status = WmCommon_ProcessPlaneInit(0, NULL);
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("HandleTransitionRwmToCivol : WmCommon_ProcessPlaneDestroy failed status =0x%X", ret_status));
    }

    ret_status= WmCivol_Restart();
    if(WM_STATUS_SUCCESS != ret_status)
    {
        WM_LOG_FATAL(("HandleTransitionRwmToCivol : WmCivol_Restart for Watermark failed status = 0x%X", ret_status));
    }
    else
    {
        WM_SET_CURRENT_WATERMARKING_TYPE(WM_MODE_CIVOL);
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmCommon_ProcessWmModelChange(uint32_t event, void* payload)
{
    WM_STATUS       ret_status    = WM_STATUS_FAILED;
    WM_MODEL        wm_type       = -1;
    WM_MODEL        new_wm_type   = -1;
    WM_DECLARE_FUNCTION("WmCommon_ProcessWmModelChange");
    WM_LOG_FN_ENTRY();

    event = event; /* To avoid warnings */
    new_wm_type = ((WM_PL_SWITCH_WM_MODEL*)payload)->wm_model;

    WM_GET_CURRENT_WATERMARKING_TYPE(wm_type);
    if(wm_type != new_wm_type)
    {
        if(WM_MODE_RWM == new_wm_type)
        {
            /*Trigger RWM watermarking*/
            ret_status =  HandleTrasitionCivolToRwm();
        }
        else if (WM_MODE_CIVOL == new_wm_type)
        {
            /*Trigger Civolution watermarking*/
            ret_status = HandleTransitionRwmToCivol();
        }
        else
        {
            WM_LOG_FATAL(("WmCommon_ProcessWmModelChange invalid event\n"));
        }
    }
    else
    {
        WM_LOG_INFO1(("WmCommon_ProcessWmModelChange:  wm_type = %d already present\n",wm_type));
        ret_status = WM_STATUS_SUCCESS;
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}
#endif /* (CIVOL_WATER_MARKING_USED) && (RWM_WATER_MARKING_USED) */

WM_MODEL WmCommonGetWatermarkingtype(void)
{
    WM_MODEL       wm_type       = -1;

#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
    WM_GET_CURRENT_WATERMARKING_TYPE(wm_type) /*Fetch the current watermarking type  in Coexistence scenario*/

#elif defined(CIVOL_WATER_MARKING_USED)
    wm_type = WM_MODE_CIVOL;

#elif defined (RWM_WATER_MARKING_USED)
    wm_type = WM_MODE_RWM;

#endif
    return wm_type;
}

WM_STATUS WmCommon_ProcessInitCompleted(uint32_t event, void* payload)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;
    static bool     init_rwm_once    = false;

    WM_DECLARE_FUNCTION("WmCommon_ProcessInitCompleted");
    WM_LOG_FN_ENTRY();

    event = event; /* To avoid warnings */
    payload = payload; /* To avoid warnings */

    if(WM_MODE_CIVOL == WmCommonGetWatermarkingtype())
    {
        ret_status = WmCivol_PlaneInitCompleted();
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCommon_ProcessInitCompleted : WmCivol_PlaneInitCompleted failed status =0x%X", ret_status));
        }
    }
    else
    {
        ret_status = WmRwm_PlaneInitCompleted();
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCommon_ProcessInitCompleted : WmRwm_PlaneInitCompleted failed status =0x%X", ret_status));
        }
    }
#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
    /*Register verifier interface*/
    if(init_rwm_once != true)
    {
        ret_status = WmRWM_SetupRapidWatermarking();
        init_rwm_once = true;
    }
#endif /* (CIVOL_WATER_MARKING_USED) && (RWM_WATER_MARKING_USED) */
    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmCommon_ProcessEnableWatermarking(uint32_t event, void* payload)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WmCommon_ProcessEnableWatermarking");
    WM_LOG_FN_ENTRY();

    event = event; /* To avoid warnings */
    payload = payload; /* To avoid warnings */

    if(WM_MODE_CIVOL == WmCommonGetWatermarkingtype())
    {
        /* Watermarking type is Civolution*/
        ret_status = WmCivol_EnableCivolWaterMarking(WM_STATE_ENABLED_BY_USER);
    }
    else
    {
        /* Watermarking type is RWM*/
        ret_status = WmRwm_EnableRapidWaterMarking(WM_STATE_ENABLED_BY_USER);
    }
    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmCommon_ProcessDisableWatermarking(uint32_t event, void* payload)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WmCommon_ProcessDisableWatermarking");
    WM_LOG_FN_ENTRY();
    event = event; /* To avoid warnings */
    payload = payload; /* To avoid warnings */

    if(WM_MODE_CIVOL == WmCommonGetWatermarkingtype())
    {
        /* Watermarking type is Civolution*/
        ret_status = WmCivol_DisableCivolWaterMarking(WM_STATE_ENABLED_BY_USER);
    }
    else
    {
        /* Watermarking type is RWM*/
        ret_status = WmRwm_DisableRapidWaterMarking(WM_STATE_ENABLED_BY_USER);
    }
    return ret_status;
    WM_LOG_FN_EXIT(ret_status);
}


/* initalization of the graphics part of watermark */
WM_STATUS WmCommon_ProcessPlaneInit(uint32_t event, void* payload)
{
    WM_STATUS       ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WmCommon_ProcessPlaneInit");
    WM_LOG_FN_ENTRY();

    event = event; /* To avoid warnings */
    payload = payload; /* To avoid warnings */

    if(false == f_wm_state.is_plane_initialized)
    {
        /* very first time request during boot up*/
        ret_status = InitGraphicsWmPlane();

        if(WM_STATUS_SUCCESS == ret_status)
        {
            WM_STATE_SET(f_wm_state.wm_state, WM_STATE_CONFIGURED);

            ret_status = WaterMark_PostEventToWmThread(WM_EVENT_PLANE_INIT_COMPLETED, NULL, 0);

            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_FATAL(("WmCommon_ProcessPlaneInit : WM_EVENT_PLANE_INIT_COMPLETED failed status = 0x%X", ret_status));
            }
        }
        else
        {
            WM_LOG_FATAL(("WmCommon_ProcessPlaneInit : configure_graphics_plane failed status = 0x%X", ret_status));
        }
    }
    else
    {
        ret_status = WaterMark_PostEventToWmThread(WM_EVENT_RESOLUTION_CHANGE, NULL, 0);
        if(WM_STATUS_SUCCESS != ret_status)
        {
            WM_LOG_FATAL(("WmCommon_ProcessPlaneInit : WM_EVENT_RESOLUTION_CHANGE failed status = 0x%X", ret_status));
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* destroy of the graphics part of watermark */
WM_STATUS WmCommon_ProcessPlaneDestroy(uint32_t event, void* payload)
{
    WATERMARK_STATE_INFO*   p_wm_state  = GetWmStateInfo();
    WM_STATUS               ret_status  = WM_STATUS_FAILED;

    WM_DECLARE_FUNCTION("WmCommon_ProcessPlaneDestroy");
    WM_LOG_FN_ENTRY();

    event = event; /* To avoid warnings */
    payload = payload; /* To avoid warnings */

    if ( NULL != p_wm_state )
    {
        if(true == p_wm_state->is_plane_initialized)
        {
            /* Destroying canvas and embeder */
            ret_status = DestroyGraphicsWmPlane(p_wm_state->h_plane_id, p_wm_state->dest_canvas);

            if(WM_STATUS_SUCCESS == ret_status)
            {
                /* state is set to false */
                p_wm_state->is_plane_initialized = false;
                p_wm_state->h_plane_id = NULL;
                p_wm_state->dest_canvas = NULL;
                p_wm_state->scrn_width = 0;
                p_wm_state->scrn_height = 0;
                WM_STATE_RESET(f_wm_state.wm_state, WM_STATE_CONFIGURED);
            }
            else
            {
                WM_LOG_FATAL(("WmCommon_ProcessPlaneDestroy : DestroyGraphicsWmPlane failed status = 0x%X", ret_status));
            }
        }
        else
        {
            WM_LOG_FATAL(("WmCommon_ProcessPlaneDestroy : there is no plane initialised status = 0x%X", ret_status));
        }
    }
    else
    {
        WM_LOG_FATAL(("WmCommon_ProcessPlaneDestroy : GetWmStateInfo failed status = 0x%X", ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmCommon_ProcessResolutionChange(uint32_t event, void* payload)
{
    WM_STATUS               ret_status      = WM_STATUS_FAILED;

#ifdef CIVOL_WATER_MARKING_USED
    int32_t                 cur_scrn_width  = WmUtils_GetCurrentScreenWidth();
    int32_t                 cur_scrn_height = WmUtils_GetCurrentScreenHeight();
    WATERMARK_STATE_INFO*   p_wm_state      = GetWmStateInfo();

    WM_DECLARE_FUNCTION("WmCommon_ProcessResolutionChange");
    WM_LOG_FN_ENTRY();

    event = event; /* To avoid warnings */
    payload = payload; /* To avoid warnings */

    /* during interactive app if resolution change then we need to delete the existing dimension of the plane
     *  and reconfigure the plane/canvas according the new resolution when current dimension does not match
     *  with new changes resolution dimension.
     */
    if((p_wm_state->scrn_width != cur_scrn_width) || (p_wm_state->scrn_height != cur_scrn_height))
    {
        do
        {
            /* If wm is enabled , disable it to recreate the plane and canvas */
            /* Disables watermark before destroying canvas */
            ret_status = WmCivol_DisableCivolWaterMarking(WM_STATE_ENABLED_BY_SELF);
            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_FATAL(("WmCommon_ProcessResolutionChange :  WmCivol_DisableCivolWaterMarking for Watermark failed status = 0x%X", ret_status));
                break;
            }

            /* Destroying canvas and embeder */
            ret_status = DestroyGraphicsWmPlane(p_wm_state->h_plane_id, p_wm_state->dest_canvas);
            if(WM_STATUS_SUCCESS != ret_status)
            {
                WM_LOG_FATAL(("WmCommon_ProcessResolutionChange : DestroyGraphicsWmPlane failed status = 0x%X", ret_status));
                break;
            }

            /* state is set to false */
            p_wm_state->is_plane_initialized    = false;
            p_wm_state->h_plane_id              = NULL;
            p_wm_state->dest_canvas             = NULL;

            /* config done sucessfully so internally we are enabling the operation */
            ret_status = InitGraphicsWmPlane();

            if(WM_STATUS_SUCCESS == ret_status)
            {
                ret_status = WaterMark_PostEventToWmThread(WM_EVENT_PLANE_INIT_COMPLETED, NULL, 0);

                if(WM_STATUS_SUCCESS != ret_status)
                {
                    WM_LOG_FATAL(("WmCommon_ProcessResolutionChange : WM_EVENT_PLANE_INIT_COMPLETED failed status = 0x%X", ret_status));
                    break;
                }
            }
            else
            {
                WM_LOG_FATAL(("WmCommon_ProcessResolutionChange : InitGraphicsWmPlane failed status = 0x%X", ret_status));
                break;
            }

            /* all other status of p_wm_state will be updated inside respective function*/
         }while(false);
    }
    else
    {
        WM_LOG_FATAL(("WmCommon_ProcessResolutionChange : No resolution change in graphics status = 0x%X", ret_status));
    }

    WM_LOG_FN_EXIT(ret_status);
#else
    /* Yet to handle for RWM watermarking solution
        Need RWM team support with different screen resolution size RWM image generation.
     */
#endif /* CIVOL_WATER_MARKING_USED */

    return ret_status;
}

