/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :
*  File Name           :  nfvideo.c
*  Author              :  sasikumard
*
*  Description         :  Factory pattern for video window handlings
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"

#include "nfengine_intf.h"

#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"

#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appmgr.h"
#include "appbase.h"
#include "memcfg.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"

#include "netappdef.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "nfvideo.h"
#include "netfunctdec.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_VIDEO_DBG(params)
#else
    #define NF_DBG(params)  /* NOP */
#endif /* NF_DEBUG */

typedef struct _VIDEO_WINDOW_DATA
{
    TRect   input_rect;
    TRect   output_rect;
    TRect   given_output_rect;

    BOOLEAN is_enabled;
    BOOLEAN is_full_screen;

    BOOLEAN is_input_window_enabled;
    BOOLEAN is_output_window_enabled;

    UBYTE   video_window_cnt;

} VIDEO_WINDOW_DATA;

static VIDEO_WINDOW_DATA f_nf_window;

static void ResetVideoWindowState(void);
static void AdjustVideoBounds(_in_out_ TRect *output_rect);
static void EraseContentBrowserArea(void);

void NFVIDEO_OpenWindow(void)
{
    NF_ENTRY_DBG(("NFVIDEO_OpenWindow"));

    ResetVideoWindowState();
    ++f_nf_window.video_window_cnt;

    NF_DBG(("NFVIDEO_OpenWindow: video_window_cnt[%d]", f_nf_window.video_window_cnt));
    NF_EXIT_DBG(("NFVIDEO_OpenWindow"));
}

STATUS NFVIDEO_EnableWindow(_in_ BOOLEAN state)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFVIDEO_EnableWindow"));
    NF_PARAM_DBG(("NFVIDEO_EnableWindow: state[%d]", state));

    if (0 < f_nf_window.video_window_cnt)
    {
        status = ENGAPISystemEnableVideoPlane(state);

        if (OK == status)
        {
            f_nf_window.is_enabled = state;
        }
    }
    else
    {
        NF_ERROR_DBG(("NFVIDEO_EnableWindow: Video window is not created"));
    }

    NF_DBG(("NFVIDEO_EnableWindow: status[%d]", status));
    NF_EXIT_DBG(("NFVIDEO_EnableWindow"));
    return(status);
}

BOOLEAN NFVIDEO_IsWindowEnabled(void)
{
    NF_ENTRY_DBG(("NFVIDEO_IsWindowEnabled"));

    NF_DBG(("NFVIDEO_IsWindowEnabled: is_enabled[%d]", f_nf_window.is_enabled));
    NF_EXIT_DBG(("NFVIDEO_IsWindowEnabled"));
    return(f_nf_window.is_enabled);
}

STATUS NFVIDEO_SetInputWindow(_in_ TRect *rect)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFVIDEO_SetInputWindow"));

    if ((NULL != rect) && (0 <= rect->fX) && (0 <= rect->fY) && (0 < rect->fWidth) && (0 < rect->fHeight))
    {
        NF_PARAM_DBG(("NFVIDEO_SetInputWindow: rect[%d %d %d %d]", rect->fX,
            rect->fY, rect->fWidth, rect->fHeight));

        if (0 < f_nf_window.video_window_cnt)
        {
            NF_DBG(("NFVIDEO_SetInputWindow: ENGAPISystemSetInputVideoWindow, rect[%d %d %d %d]",
                rect->fX, rect->fY, rect->fWidth, rect->fHeight));

            status = ENGAPISystemSetInputVideoWindow(rect->fX, rect->fY, rect->fWidth, rect->fHeight);

            if (OK == status)
            {
                f_nf_window.input_rect = *rect;

                status = ENGAPISystemEnableIOVideoWindows(
                                TRUE, f_nf_window.is_output_window_enabled);

                if (OK == status)
                {
                    f_nf_window.is_input_window_enabled = TRUE;
                }
                else
                {
                    NF_ERROR_DBG((
                        "NFVIDEO_SetInputWindow: ENGAPISystemEnableIOVideoWindows failed, status[%d]", status));
                }
            }
            else
            {
                NF_ERROR_DBG((
                    "NFVIDEO_SetInputWindow: ENGAPISystemSetInputVideoWindow failed, status[%d]", status));
            }
        }
        else
        {
            NF_ERROR_DBG(("NFVIDEO_SetInputWindow: Video window is not created"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFVIDEO_SetInputWindow: Invalid arg(s)"));
    }

    NF_DBG(("NFVIDEO_SetInputWindow: status[%d]", status));
    NF_EXIT_DBG(("NFVIDEO_SetInputWindow"));
    return(status);
}

STATUS NFVIDEO_SetOutputWindow(_in_ TRect *rect)
{
    TRect   output_rect       = {0};
    BOOLEAN cur_input_window  = FALSE,
            cur_output_window = FALSE;
    STATUS  status            = ERROR;

    NF_ENTRY_DBG(("NFVIDEO_SetOutputWindow"));

    if ((NULL != rect) && (0 <= rect->fX) && (0 <= rect->fY) && (0 < rect->fWidth) && (0 < rect->fHeight))
    {
        output_rect = *rect;

        NF_PARAM_DBG(("NFVIDEO_SetOutputWindow: rect[%d %d %d %d]", rect->fX,
            rect->fY, rect->fWidth, rect->fHeight));

        if (0 < f_nf_window.video_window_cnt)
        {
            NF_DBG(("NFVIDEO_SetOutputWindow: is_full_screen[%d]", f_nf_window.is_full_screen));

            if (TRUE == f_nf_window.is_full_screen)
            {
                EraseContentBrowserArea();

                f_nf_window.given_output_rect = output_rect;
                status = OK;
            }
            else
            {
                ENGAPISystemGetIOVideoWindowsEnableStatus(&cur_input_window, &cur_output_window);

                if ((FALSE == cur_output_window)
                    || (0 != memcmp(&f_nf_window.given_output_rect, &output_rect, sizeof(TRect))))
                {
                    NF_DBG(("NFVIDEO_SetOutputWindow: Rect coordinates are different"));
                    f_nf_window.given_output_rect = output_rect;

                    AdjustVideoBounds(&output_rect);

                    f_nf_window.output_rect              = output_rect;
                    f_nf_window.is_output_window_enabled = TRUE;

                    if (TRUE == NETFRONTENG_IsActive())
                    {
                        NF_DBG(("NFVIDEO_SetOutputWindow: ENGAPISystemSetOutputVideoWindow, rect[%d %d %d %d]",
                            output_rect.fX, output_rect.fY, output_rect.fWidth, output_rect.fHeight));

                        status = ENGAPISystemSetOutputVideoWindow(output_rect.fX, output_rect.fY, output_rect.fWidth, output_rect.fHeight);

                        if (OK == status)
                        {
                            status = ENGAPISystemEnableIOVideoWindows(
                                        f_nf_window.is_input_window_enabled, TRUE);

                            if (OK != status)
                            {
                                NF_ERROR_DBG((
                                    "NFVIDEO_SetOutputWindow: ENGAPISystemEnableIOVideoWindows failed, status[%d]", status));
                            }
                        }
                        else
                        {
                            NF_ERROR_DBG(("NFVIDEO_SetOutputWindow: ENGAPISystemSetOutputVideoWindow"
                                " failed, status[%d]", status));
                        }
                    }
                    else
                    {
                        NF_DBG(("NFVIDEO_SetOutputWindow: Video rescale is not done, NetFront running in background"));
                        status = OK;
                    }
                }
                else
                {
                    NF_DBG(("NFVIDEO_SetOutputWindow: Action not taken, "
                        "cur_output_window[%d]", cur_output_window));
                    status = OK;
                }
            }
        }
        else
        {
            NF_ERROR_DBG(("NFVIDEO_SetOutputWindow: Video window is not created"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFVIDEO_SetOutputWindow: Invalid arg(s)"));
    }

    NF_DBG(("NFVIDEO_SetOutputWindow: status[%d]", status));
    NF_EXIT_DBG(("NFVIDEO_SetOutputWindow"));
    return(status);
}

STATUS NFVIDEO_SetFullScreen(_in_ BOOLEAN is_fullscreen)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFVIDEO_SetFullScreen"));
    NF_PARAM_DBG(("NFVIDEO_SetFullScreen: is_fullscreen[%d]", is_fullscreen));

    if (0 < f_nf_window.video_window_cnt)
    {
        if (TRUE == is_fullscreen)
        {
            if (FALSE == f_nf_window.is_full_screen)
            {
                status = ENGAPISystemEnableIOVideoWindows(FALSE, FALSE);

                if (OK == status)
                {
                    EraseContentBrowserArea();

                    f_nf_window.is_input_window_enabled  = FALSE;
                    f_nf_window.is_output_window_enabled = FALSE;
                    f_nf_window.is_full_screen           = TRUE;
                }
                else
                {
                    NF_ERROR_DBG(("NFVIDEO_SetFullScreen: ENGAPISystemEnableIOVideoWindows failed, status[%d]", status));
                }
            }
        }
        else
        {
            if (TRUE == f_nf_window.is_full_screen)
            {
                NF_DBG(("NFVIDEO_SetFullScreen: ENGAPISystemSetOutputVideoWindow, "
                    "output_rectfWidth[%d %d %d %d]", f_nf_window.output_rect.fX,
                    f_nf_window.output_rect.fY, f_nf_window.output_rect.fWidth,
                    f_nf_window.output_rect.fHeight));

                status = ENGAPISystemSetOutputVideoWindow(
                    f_nf_window.output_rect.fX, f_nf_window.output_rect.fY,
                    f_nf_window.output_rect.fWidth, f_nf_window.output_rect.fHeight);

                if (OK == status)
                {
                    f_nf_window.is_full_screen = FALSE;

                    status = ENGAPISystemEnableIOVideoWindows(
                                f_nf_window.is_input_window_enabled, TRUE);

                    if (OK == status)
                    {
                        f_nf_window.is_output_window_enabled = TRUE;
                    }
                    else
                    {
                        NF_ERROR_DBG((
                            "NFVIDEO_SetOutputWindow: ENGAPISystemEnableIOVideoWindows failed, status[%d]", status));
                    }
                }
                else
                {
                    NF_ERROR_DBG(("NFVIDEO_SetOutputWindow: ENGAPISystemSetOutputVideoWindow failed, "
                        "status[%d]", status));
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NFVIDEO_SetFullScreen: Video window is not created"));
    }

    NF_DBG(("NFVIDEO_SetFullScreen: status[%d]", status));
    NF_EXIT_DBG(("NFVIDEO_SetFullScreen"));
    return(status);
}

BOOLEAN NFVIDEO_IsFullScreen(void)
{
    NF_ENTRY_DBG(("NFVIDEO_IsFullScreen"));

    NF_DBG(("NFVIDEO_IsFullScreen: is_full_screen[%d]", f_nf_window.is_full_screen));
    NF_EXIT_DBG(("NFVIDEO_IsFullScreen"));
    return(f_nf_window.is_full_screen);
}

STATUS NFVIDEO_ClearRect(_in_ TRect *viewarea_rect, _in_ TRect *dirty_rect)
{
    TRect  *rect  = NULL;
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFVIDEO_ClearRect"));

    if ((NULL != viewarea_rect) && (0 <= viewarea_rect->fX) && (0 <= viewarea_rect->fY)
        && (0 < viewarea_rect->fWidth) && (0 < viewarea_rect->fHeight))
    {
        NF_PARAM_DBG(("NFVIDEO_ClearRect: viewarea_rect[%d %d %d %d]", viewarea_rect->fX,
            viewarea_rect->fY, viewarea_rect->fWidth, viewarea_rect->fHeight));

        if (0 < f_nf_window.video_window_cnt)
        {
            if (FALSE == f_nf_window.is_full_screen)
            {
                status = OK;

                if ((NULL != dirty_rect) && (0 <= dirty_rect->fX) && (0 <= dirty_rect->fY))
                {
                    NF_PARAM_DBG(("NFVIDEO_ClearRect: dirty_rect[%d %d %d %d]", dirty_rect->fX,
                        dirty_rect->fY, dirty_rect->fWidth, dirty_rect->fHeight));

                    TRect_Offset(dirty_rect, viewarea_rect->fX, viewarea_rect->fY);
                    rect = dirty_rect;
                }
                else
                {
                    NF_PARAM_DBG(("NFVIDEO_ClearRect: dirty_rect is NULL"));
                    rect = viewarea_rect;
                }

                NF_DBG(("NFVIDEO_ClearRect: APIDavinci_ClearRect, rect[%d %d %d %d]",
                    rect->fX, rect->fY, rect->fWidth, rect->fHeight));

                if (NetfrontPanel_IsContentPanelActive())
                {
                    APIDavinci_ClearRect(NetFrontWavePeer_GetOnScreenCanvas(),
                    rect->fX, rect->fY, rect->fWidth, rect->fHeight);
                }
            }
            else
            {
                NF_DBG(("NFVIDEO_ClearRect: Action not taken, b'coz video on fullscreen"));
                status = OK;
            }
        }
        else
        {
            NF_ERROR_DBG(("NFVIDEO_ClearRect: Video window is not created"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NFVIDEO_ClearRect: Invalid arg(s)"));
    }

    NF_DBG(("NFVIDEO_ClearRect: status[%d]", status));
    NF_EXIT_DBG(("NFVIDEO_ClearRect"));
    return(status);
}

STATUS NFVIDEO_RetainState(void)
{
    STATUS status = OK;

    NF_ENTRY_DBG(("NFVIDEO_RetainState"));

    if (0 < f_nf_window.video_window_cnt)
    {
        if (TRUE == f_nf_window.is_input_window_enabled)
        {
            NF_DBG(("NFVIDEO_RetainState: ENGAPISystemSetInputVideoWindow, input_rect[%d %d %d %d]",
                f_nf_window.input_rect.fX, f_nf_window.input_rect.fY,
                f_nf_window.input_rect.fWidth, f_nf_window.input_rect.fHeight));

            status |= ENGAPISystemSetInputVideoWindow(
                f_nf_window.input_rect.fX, f_nf_window.input_rect.fY,
                f_nf_window.input_rect.fWidth, f_nf_window.input_rect.fHeight);

            if (OK != status)
            {
                NF_ERROR_DBG((
                    "NFVIDEO_RetainState: ENGAPISystemSetInputVideoWindow failed, status[%d]", status));
            }
        }

        if (TRUE == f_nf_window.is_output_window_enabled)
        {
            NF_DBG(("NFVIDEO_RetainState: ENGAPISystemSetOutputVideoWindow, output_rect[%d %d %d %d]",
                f_nf_window.output_rect.fX, f_nf_window.output_rect.fY,
                f_nf_window.output_rect.fWidth, f_nf_window.output_rect.fHeight));

            status |= ENGAPISystemSetOutputVideoWindow(
                f_nf_window.output_rect.fX, f_nf_window.output_rect.fY,
                f_nf_window.output_rect.fWidth, f_nf_window.output_rect.fHeight);

            if (OK != status)
            {
                NF_ERROR_DBG((
                    "NFVIDEO_RetainState: ENGAPISystemSetOutputVideoWindow failed, status[%d]", status));
            }
        }

        if (OK == status)
        {
            NF_DBG(("NFVIDEO_RetainState: ENGAPISystemEnableIOVideoWindows, "
                "is_input_window_enabled[%d] is_output_window_enabled[%d]",
                f_nf_window.is_input_window_enabled,
                f_nf_window.is_output_window_enabled));

            status = ENGAPISystemEnableIOVideoWindows(
                        f_nf_window.is_input_window_enabled,
                        f_nf_window.is_output_window_enabled);


            if (status != OK)
            {
                NF_ERROR_DBG(("NFVIDEO_RetainState: ENGAPISystemEnableIOVideoWindows failed, status[%d]", status));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("NFVIDEO_RetainState: Video window is not created"));
        status = ERROR;
    }

    NF_DBG(("NFVIDEO_RetainState: status[%d]", status));
    NF_EXIT_DBG(("NFVIDEO_RetainState"));
    return(status);
}

void NFVIDEO_CloseWindow(void)
{
    NF_ENTRY_DBG(("NFVIDEO_CloseWindow"));

    if (0 < f_nf_window.video_window_cnt)
    {
        --f_nf_window.video_window_cnt;

        if (0 == f_nf_window.video_window_cnt)
        {
            ResetVideoWindowState();
        }
    }
    else
    {
        NF_ERROR_DBG(("NFVIDEO_CloseWindow: Video window is not created"));
    }

    NF_DBG(("NFVIDEO_CloseWindow: video_window_cnt[%d]", f_nf_window.video_window_cnt));
    NF_EXIT_DBG(("NFVIDEO_CloseWindow"));
}

void NFVIDEO_CloseAllWindows(void)
{
    NF_ENTRY_DBG(("NFVIDEO_CloseAllWindows"));

    if (0 < f_nf_window.video_window_cnt)
    {
        ResetVideoWindowState();
        f_nf_window.video_window_cnt = 0;
    }

    NF_DBG(("NFVIDEO_CloseAllWindows: video_window_cnt[%d]", f_nf_window.video_window_cnt));
    NF_EXIT_DBG(("NFVIDEO_CloseAllWindows"));
}

STATUS NFVIDEO_GetGivenOutputRect(_out_ TRect *rect)
{
    STATUS status = ERROR;

    NF_ENTRY_DBG(("NFVIDEO_GetGivenOutputRect"));

    if (slim_nil != rect)
    {
        *rect  = f_nf_window.given_output_rect;
        status = OK;
    }

    NF_DBG(("NFVIDEO_GetGivenOutputRect: status[%d]", status));
    NF_EXIT_DBG(("NFVIDEO_GetGivenOutputRect"));
    return(status);
}

/*******************************************************************************
                                Internal FUNCTIONS
*******************************************************************************/
static void ResetVideoWindowState(void)
{
    f_nf_window.is_enabled     = FALSE;
    f_nf_window.is_full_screen = FALSE;

    f_nf_window.is_input_window_enabled  = FALSE;
    f_nf_window.is_output_window_enabled = FALSE;

    memset(&f_nf_window.input_rect, 0, sizeof(f_nf_window.input_rect));
    memset(&f_nf_window.output_rect, 0, sizeof(f_nf_window.output_rect));
    memset(&f_nf_window.given_output_rect, 0, sizeof(f_nf_window.given_output_rect));
}

static void AdjustVideoBounds(_in_out_ TRect *output_rect)
{
    TAG          onscreen_plane_id = NULL;
    DavinciPlaneParams davinci_plane     = {0};
    RECT_AREA    content_area      = {0};
    TRect        rect              = {0};
    slim_double  hor_factor        = 1,
                 ver_factor        = 1;
    STATUS       status            = ERROR;

    rect = *output_rect;

    NETFRONTENG_GetOnScreenPlaneId(&onscreen_plane_id);
    NetfrontPanel_GetContentBrowserArea(&content_area);

    if (NULL != onscreen_plane_id)
    {
        status = APIDavinci_GetPlaneParameters(onscreen_plane_id, &davinci_plane);

        if (OK == status)
        {
            hor_factor = (slim_double)davinci_plane.outputWindow.width / davinci_plane.inputWindow.width;
            ver_factor = (slim_double)davinci_plane.outputWindow.height / davinci_plane.inputWindow.height;
        }
    }

    output_rect->fX      = (rect.fX + content_area.xpos) * hor_factor + davinci_plane.outputWindow.x;
    output_rect->fY      = (rect.fY + content_area.ypos) * ver_factor + davinci_plane.outputWindow.y;
    output_rect->fWidth  = rect.fWidth * hor_factor;
    output_rect->fHeight = rect.fHeight * ver_factor;

    NF_DBG(("AdjustVideoBounds: Output Rect[%d: %d: %d: %d]",
        output_rect->fX, output_rect->fY, output_rect->fWidth, output_rect->fHeight));
}

static void EraseContentBrowserArea(void)
{
    RECT_AREA content_area = {0};

    /* Netfront redraws the entire canvas whenever there is an update in the screen,
       hence as workaround clearing the viewing area */
    NetfrontPanel_GetContentBrowserArea(&content_area);

    APIDavinci_ClearRect(NetFrontWavePeer_GetOnScreenCanvas(), content_area.xpos,
        content_area.ypos, content_area.width, content_area.height);
}


