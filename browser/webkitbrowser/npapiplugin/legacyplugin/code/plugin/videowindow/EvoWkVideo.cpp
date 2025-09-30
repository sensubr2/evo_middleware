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
*  Project Name        :  Webkit Browser
*  Task/Module Name    :
*  File Name           :  EvoWkVideo.cpp
*  Author              :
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
#include "npfunctions.h"
extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_dvci.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "davinciapi_type.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "tv_core.h"
#include "appbase.h"
#include "storage.h"
#include "apisvm.h"
#include "apidld.h"
#include "system.h"
#include "wkdebug.h"
}

#include "EvoWkVideo.h"

#define WK_DBG(x) WK_PLUGIN_VIDEO_WINDOW_DBG(x)

typedef struct _VIDEO_WINDOW_DATA
{
    EvoTRect   input_window;
    EvoTRect   output_window;
    EvoTRect   given_output_window;
    BOOLEAN    is_enabled;
    BOOLEAN    is_full_screen;
    BOOLEAN    is_input_window_enabled;
    BOOLEAN    is_output_window_enabled;
    UBYTE      video_window_cnt;
} VIDEO_WINDOW_DATA;

static VIDEO_WINDOW_DATA f_wkWindow;

static void ResetVideoWindowState(void);
static void adjustVideoBounds(_in_out_ EvoTRect *outputWindow);

void EvoWkVideo_OpenWindow(void)
{
    WK_ENTRY_DBG();

    ResetVideoWindowState();
    ++f_wkWindow.video_window_cnt;

    WK_DBG(("video_window_cnt [%d]", f_wkWindow.video_window_cnt));
    WK_EXIT_DBG();
}

STATUS EvoWkVideo_EnableWindow(_in_ BOOLEAN state)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    WK_DBG(("state[%d]", state));

    if (0 < f_wkWindow.video_window_cnt) {
        status = ENGAPISystemEnableVideoPlane(state);
        if(status == OK) {
        /*it is madatory to update the status of video window with Graphics after updating ENGAPISystemEnableVideoPlane()*/
            status = WKGLUE_UpdateGraphicsForVideoPlaneEnableStatus(state);
        }
        if (OK == status) {
            f_wkWindow.is_enabled = state;
        }
    } else {
        WK_DBG(("Video window is not created"));
    }

    WK_DBG(("status[%d]", status));

    WK_EXIT_DBG();

    return status;
}

BOOLEAN EvoWkVideo_IsWindowEnabled(void)
{
    WK_ENTRY_DBG();

    WK_DBG(("is_enabled[%d]", f_wkWindow.is_enabled));

    WK_EXIT_DBG();

    return(f_wkWindow.is_enabled);
}

STATUS EvoWkVideo_SetInputWindow(_in_ EvoTRect *rect)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if ((NULL != rect) && (0 <= rect->fX) && (0 <= rect->fY) && (0 < rect->fWidth)
        && (0 < rect->fHeight)) {
        WK_DBG(("rect[%d %d %d %d]", rect->fX, rect->fY, rect->fWidth, rect->fHeight));

        if (0 < f_wkWindow.video_window_cnt) {
            WK_DBG(("ENGAPISystemSetInputVideoWindow, rect[%d %d %d %d]",
                rect->fX, rect->fY, rect->fWidth, rect->fHeight));

            status = ENGAPISystemSetInputVideoWindow(rect->fX, rect->fY,
                rect->fWidth, rect->fHeight);

            if (OK == status) {
                f_wkWindow.input_window = *rect;

                status = ENGAPISystemEnableIOVideoWindows(TRUE, f_wkWindow.is_output_window_enabled);
                if(OK == status) {
                    /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
                    if the "haveOutputWindow" is FALSE, then reset the output video window in Graphics,
                    if the "haveOutputWindow" is TURE, then get the output video window and set it in Graphics,
                    */
                    WindowArea outputVideoWindow = {0, 0, 0, 0};
                    STATUS getRectStatus = OK;
                    if(f_wkWindow.is_output_window_enabled) {
                             getRectStatus = ENGAPISystemGetOutputVideoWindow(&outputVideoWindow);
                    }
                    if(OK == getRectStatus) {
                        WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
                    }
                }

                if (OK == status) {
                    f_wkWindow.is_input_window_enabled = TRUE;
                } else {
                    WK_DBG(("ENGAPISystemEnableIOVideoWindows failed, status[%d]",
                              status));
                }
            } else {
                WK_DBG(("ENGAPISystemSetInputVideoWindow failed, status[%d]", status));
            }
        } else {
            WK_DBG(("Video window is not created"));
        }
    } else {
        WK_DBG(("Invalid arg(s)"));
    }

    WK_DBG(("status[%d]", status));

    WK_EXIT_DBG();

    return status;
}

STATUS EvoWkVideo_SetOutputWindow(_in_ EvoTRect *rect)
{
    EvoTRect   output_window       = {0};
    BOOLEAN cur_input_window  = FALSE,
            cur_output_window = FALSE;
    STATUS  status            = ERROR;

    WK_ENTRY_DBG();

    if ((NULL != rect) && (0 <= rect->fX) && (0 <= rect->fY)
        && (0 < rect->fWidth) && (0 < rect->fHeight)) {
        output_window = *rect;

        WK_DBG(("rect[%d %d %d %d]", rect->fX, rect->fY, rect->fWidth,
            rect->fHeight));

        if (0 < f_wkWindow.video_window_cnt) {
            WK_DBG(("is_full_screen[%d]", f_wkWindow.is_full_screen));

            if (TRUE == f_wkWindow.is_full_screen) {
                f_wkWindow.given_output_window = output_window;
                status = OK;
            } else {
                ENGAPISystemGetIOVideoWindowsEnableStatus(&cur_input_window,
                    &cur_output_window);
                if ((FALSE == cur_output_window)
                    || (0 != memcmp(&f_wkWindow.given_output_window,
                        &output_window, sizeof(EvoTRect)))) {
                    WK_DBG(("Rect coordinates are different"));
                    f_wkWindow.given_output_window = output_window;

                    adjustVideoBounds(&output_window);

                    f_wkWindow.output_window              = output_window;
                    f_wkWindow.is_output_window_enabled = TRUE;

                    WK_DBG(("ENGAPISystemSetOutputVideoWindow, rect[%d %d %d %d]",
                        output_window.fX, output_window.fY, output_window.fWidth,
                            output_window.fHeight));

                    status = ENGAPISystemSetOutputVideoWindow(output_window.fX,
                            output_window.fY, output_window.fWidth,
                            output_window.fHeight);

                    if (OK == status) {
                        status = ENGAPISystemEnableIOVideoWindows(f_wkWindow.is_input_window_enabled, TRUE);
                        if(OK == status){
                            /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
                                if the "haveOutputWindow" is FALSE, then reset the output video window in Graphics,
                                if the "haveOutputWindow" is TURE, then get the output video window and set it in Graphics,
                                */
                            WindowArea outputVideoWindow = {0, 0, 0, 0};
                            if(ENGAPISystemGetOutputVideoWindow(&outputVideoWindow) == OK){
                                WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
                            }
                        }
                        if (OK != status) {
                            WK_DBG(("ENGAPISystemEnableIOVideoWindows failed,"
                                "status[%d]", status));
                        }
                    } else {
                        WK_DBG(("ENGAPISystemSetOutputVideoWindow failed,"
                        "status[%d]", status));
                    }
                } else {
                    WK_DBG(("Action not taken, cur_output_window[%d]", cur_output_window));
                    status = OK;
                }
            }
        } else {
            WK_DBG(("Video window is not created"));
        }
    } else {
        WK_DBG(("Invalid arg(s)"));
    }

    WK_DBG(("status[%d]", status));

    WK_EXIT_DBG();

    return status;
}

STATUS EvoWkVideo_SetFullScreen(_in_ BOOLEAN is_fullscreen)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    WK_DBG(("is_fullscreen[%d]", is_fullscreen));

    if (0 < f_wkWindow.video_window_cnt) {
        if (TRUE == is_fullscreen) {
            if (FALSE == f_wkWindow.is_full_screen) {
                WindowArea outputVideoWindow = {0, 0, 0, 0};
                status = ENGAPISystemEnableIOVideoWindows(FALSE, FALSE);
                /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
                    if the "haveOutputWindow" is FALSE, then reset the output video window in Graphics,
                    if the "haveOutputWindow" is TURE, then get the output video window and set it in Graphics,
                    */
                WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
                if (OK == status) {
                    f_wkWindow.is_input_window_enabled  = FALSE;
                    f_wkWindow.is_output_window_enabled = FALSE;
                    f_wkWindow.is_full_screen           = TRUE;
                } else {
                    WK_DBG(("ENGAPISystemEnableIOVideoWindows failed, status[%d]",
                        status));
                }
            }
        } else {
            if (TRUE == f_wkWindow.is_full_screen) {
                WK_DBG(("ENGAPISystemSetOutputVideoWindow, output_windowwidth[%d %d %d %d]",
                    f_wkWindow.output_window.fX, f_wkWindow.output_window.fY,
                    f_wkWindow.output_window.fWidth, f_wkWindow.output_window.fHeight));

                status = ENGAPISystemSetOutputVideoWindow(
                    f_wkWindow.output_window.fX, f_wkWindow.output_window.fY,
                    f_wkWindow.output_window.fWidth, f_wkWindow.output_window.fHeight);

                if (OK == status) {
                    f_wkWindow.is_full_screen = FALSE;

                    status = ENGAPISystemEnableIOVideoWindows(f_wkWindow.is_input_window_enabled, TRUE);
                    if(OK == status) {
                        /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
                        if the "haveOutputWindow" is FALSE, then reset the output video window in Graphics,
                        if the "haveOutputWindow" is TURE, then get the output video window and set it in Graphics,
                        */
                        WindowArea outputVideoWindow = {0, 0, 0, 0};
                        if(ENGAPISystemGetOutputVideoWindow(&outputVideoWindow) == OK){
                            WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
                        }
                    }
                    if (OK == status) {
                        f_wkWindow.is_output_window_enabled = TRUE;
                    } else {
                        WK_DBG(("ENGAPISystemEnableIOVideoWindows failed,status[%d]",
                            status));
                    }
                } else {
                    WK_DBG(("ENGAPISystemSetOutputVideoWindow failed, status[%d]",
                        status));
                }
            }
        }
    } else {
        WK_DBG(("Video window is not created"));
    }

    WK_DBG(("status[%d]", status));

    WK_EXIT_DBG();

    return status;
}

BOOLEAN EvoWkVideo_IsFullScreen(void)
{
    WK_ENTRY_DBG();

    WK_DBG(("is_full_screen[%d]", f_wkWindow.is_full_screen));

    WK_EXIT_DBG();

    return(f_wkWindow.is_full_screen);
}

STATUS EvoWkVideo_RetainState(void)
{
    STATUS status = OK;

    WK_ENTRY_DBG();

    if (0 < f_wkWindow.video_window_cnt) {
        if (TRUE == f_wkWindow.is_input_window_enabled) {
            WK_DBG(("ENGAPISystemSetInputVideoWindow, input_window[%d %d %d %d]",
                f_wkWindow.input_window.fX, f_wkWindow.input_window.fY,
                f_wkWindow.input_window.fWidth, f_wkWindow.input_window.fHeight));

            status |= ENGAPISystemSetInputVideoWindow(
                f_wkWindow.input_window.fX, f_wkWindow.input_window.fY,
                f_wkWindow.input_window.fWidth, f_wkWindow.input_window.fHeight);

            if (OK != status) {
                WK_DBG(("ENGAPISystemSetInputVideoWindow failed, status[%d]", status));
            }
        }

        if (TRUE == f_wkWindow.is_output_window_enabled) {
            WK_DBG(("ENGAPISystemSetOutputVideoWindow, output_window[%d %d %d %d]",
                f_wkWindow.output_window.fX, f_wkWindow.output_window.fY,
                f_wkWindow.output_window.fWidth, f_wkWindow.output_window.fHeight));

            status |= ENGAPISystemSetOutputVideoWindow(
                f_wkWindow.output_window.fX, f_wkWindow.output_window.fY,
                f_wkWindow.output_window.fWidth, f_wkWindow.output_window.fHeight);

            if (OK != status) {
                WK_DBG(("ENGAPISystemSetOutputVideoWindow failed, status[%d]", status));
            }
        }

        if (OK == status) {
            WK_DBG(("ENGAPISystemEnableIOVideoWindows, is_input_window_enabled[%d]"
                "is_output_window_enabled[%d]", f_wkWindow.is_input_window_enabled,
                f_wkWindow.is_output_window_enabled));

            status = ENGAPISystemEnableIOVideoWindows(
                        f_wkWindow.is_input_window_enabled,
                        f_wkWindow.is_output_window_enabled);
            if(OK == status) {
                /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
                if the "haveOutputWindow" is FALSE, then reset the output video window in Graphics,
                if the "haveOutputWindow" is TURE, then get the output video window and set it in Graphics,
                */
                WindowArea outputVideoWindow = {0, 0, 0, 0};
                STATUS getRectStatus = OK;
                if(f_wkWindow.is_output_window_enabled) {
                    getRectStatus = ENGAPISystemGetOutputVideoWindow(&outputVideoWindow);
                }
                if(OK == getRectStatus) {
                    WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
                }
            }

            if (status != OK) {
                WK_DBG(("ENGAPISystemEnableIOVideoWindows failed, status[%d]", status));
            }
        }
    } else {
        WK_DBG(("Video window is not created"));
        status = ERROR;
    }

    WK_DBG(("status[%d]", status));

    WK_EXIT_DBG();

    return status;
}

void EvoWkVideo_CloseWindow(void)
{
    WK_ENTRY_DBG();

    if (0 < f_wkWindow.video_window_cnt) {
        --f_wkWindow.video_window_cnt;

        if (0 == f_wkWindow.video_window_cnt) {
            ResetVideoWindowState();
        }
    } else {
        WK_DBG(("Video window is not created"));
    }

    WK_DBG(("video_window_cnt[%d]", f_wkWindow.video_window_cnt));

    WK_EXIT_DBG();
}

void EvoWkVideo_CloseAllWindows(void)
{
    WK_ENTRY_DBG();

    if (0 < f_wkWindow.video_window_cnt) {
        ResetVideoWindowState();
        f_wkWindow.video_window_cnt = 0;
    }

    WK_DBG(("video_window_cnt[%d]", f_wkWindow.video_window_cnt));

    WK_EXIT_DBG();
}

/*******************************************************************************
                                Internal FUNCTIONS
*******************************************************************************/
static void ResetVideoWindowState(void)
{
    f_wkWindow.is_enabled     = FALSE;
    f_wkWindow.is_full_screen = FALSE;

    f_wkWindow.is_input_window_enabled  = FALSE;
    f_wkWindow.is_output_window_enabled = FALSE;

    memset(&f_wkWindow.input_window, 0, sizeof(f_wkWindow.input_window));
    memset(&f_wkWindow.output_window, 0, sizeof(f_wkWindow.output_window));
    memset(&f_wkWindow.given_output_window, 0, sizeof(f_wkWindow.given_output_window));
}

static void adjustVideoBounds(_in_out_ EvoTRect *outputWindow)
{
    EvoTRect rect = {0};
    double horizontalFactor = 1.0;
    double verticalFactor = 1.0;

    rect = *outputWindow;

#ifndef ENABLE_MULTI_PROCESS
    TAG onscreenPlaneID = NULL;
    DavinciPlaneParams davinciPlane = {0};
    
    STATUS status = APIDavinci_GetPlaneParameters(onscreenPlaneID, &davinciPlane);

    if (OK == status) {
        horizontalFactor = static_cast<double>(davinciPlane.outputWindow.width / davinciPlane.inputWindow.width);
        verticalFactor = static_cast<double>(davinciPlane.outputWindow.height / davinciPlane.inputWindow.height);
    } else {
        WK_ERROR_DBG(("APIDavinci_GetPlaneParameters status : [%d]", status));
    }
#endif
    outputWindow->fWidth  = rect.fWidth * horizontalFactor;
    outputWindow->fHeight = rect.fHeight * verticalFactor;

    WK_DBG(("Output Rect[%d %d %d %d]", outputWindow->fX, outputWindow->fY,
        outputWindow->fWidth, outputWindow->fHeight));

}

