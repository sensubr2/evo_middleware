/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Browser Menu
*  File Name           :  netfrontpanel.c
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apiscrmn.h"
#include "api_dvci.h"
#include "api_ffs.h"
#include "pinman.h"
#include "nfengine_intf.h"
#include "nfengine_inc.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontpanel.h"
#include "netfrontui.h"
#include "netfrontconfig.h"
#include "netfrontmemory.h"

#include "netfrontdebug.h"
#include "nffile.h"

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PANEL_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define NF_MENU_PANEL_HEIGHT    (50)
#define NF_MENU_PANEL_URL       ("file:/menu.htm")

#define NF_MENU_BUTTON_REFRESH  (0x01)
#define NF_MENU_BUTTON_STOP     (0x02)
#define NF_MENU_BUTTON_BACK     (0x04)
#define NF_MENU_BUTTON_FORWARD  (0x08)
#define NF_MENU_BUTTON_HOME     (0x10)
#define NF_MENU_BUTTON_ZOOM     (0x20)
#define NF_MAX_CONTENT_PANEL_HEIGHT_HD        (716)
#define NF_MAX_CONTENT_PANEL_HEIGHT_SD        (572)

NF_ENGINE_DATA_TYPE_EPanel f_hezpanel = NULL;

#ifdef ENABLE_MENU_PANEL
static NF_ENGINE_DATA_TYPE_EPanel             f_menu_hezpanel             = NULL;
static slim_int             f_menu_button_state         = 0;
static BOOLEAN              f_is_menu_displayed         = FALSE;
#endif /* ENABLE_MENU_PANEL */

static BOOLEAN f_is_userkeyboard             = FALSE;

static NF_ENGINE_DATA_TYPE_EPanel             f_kb_hezpanel               = NULL;


static RECT_AREA f_static_menu_area = {0};
static RECT_AREA f_content_panel_area = {0};
static DavinciCanvas *f_vis_static_menu_canvas = NULL;
static PANEL_MODE f_panel_mode = PANEL_MODE_SD;

static STATUS CreatePanel(void);
#ifdef FEATURE_OVERLAY_APP
static STATUS CreateOverlayAppPanel(TAG fg_area);
#endif

/* Configure the Content Area */
STATUS NetfrontPanel_PreInitialise(_in_ TAG fg_area)
{
    STATUS status = ERROR;
    USHORT  x_start = 0,
            y_start = 0,
            width   = 0,
            height  = 0;
#ifdef ENABLE_STATIC_MENU
    ULONG static_menu_height = 0;
#endif

    f_content_panel_area.xpos = NETFRONT_EBL_PANEL_LEFT_MARGIN;
    f_content_panel_area.ypos = NETFRONT_EBL_PANEL_TOP_MARGIN;
    f_static_menu_area.xpos = 0;
    f_static_menu_area.ypos = 0;
    f_static_menu_area.width = 0;
    f_static_menu_area.height = 0;

    status = APIGetAreaPos(fg_area, &x_start, &y_start, &width, &height);

    /* NOTE: Here we are considering current resolution which will be reset
       to SD while ITV transition (except Overlay), ideally we have to check
       NVRAM value for resolution mode - TODO */
    /* By default assumed as SD mode, if the current mode is HD, use the HD
       co-ordinates */

    if (NETFRONTENG_IsHDResolution() == TRUE)
    {
        f_panel_mode = PANEL_MODE_HD;
#ifdef ENABLE_STATIC_MENU
        static_menu_height = NF_STATIC_MENU_HEIGHT_HD;
#endif /* ENABLE_STATIC_MENU */
        f_content_panel_area.width = NF_PANEL_HD_WIDTH;
        f_content_panel_area.height = NF_PANEL_HD_HEIGHT;
        NF_DBG(("NetfrontPanel_PreInitialise: HD mode"));
    }
    else
    {
        f_panel_mode= PANEL_MODE_SD;
#ifdef ENABLE_STATIC_MENU
        static_menu_height = NF_STATIC_MENU_HEIGHT_SD;
#endif /* ENABLE_STATIC_MENU */
        f_content_panel_area.width = NF_PANEL_SD_WIDTH;
        f_content_panel_area.height = NF_PANEL_SD_HEIGHT;
        NF_DBG(("NetfrontPanel_PreInitialise: SD mode"));
    }
    /*Compare with grapics I/P plane size*/
    if(width < f_content_panel_area.width)
    {
        f_content_panel_area.width = width;
    }
    if(height < f_content_panel_area.height)
    {
        f_content_panel_area.height = height;
    }

    f_content_panel_area.height -= (NETFRONT_EBL_PANEL_TOP_MARGIN + NETFRONT_EBL_PANEL_BOTTOM_MARGIN);
    f_content_panel_area.width -= (NETFRONT_EBL_PANEL_LEFT_MARGIN + NETFRONT_EBL_PANEL_RIGHT_MARGIN);

    /* If static menu is enabled, allocate area for static menu and cache it
       globally */
#ifdef ENABLE_STATIC_MENU
    if (NetfrontPanel_IsWidgetApplication() == FALSE)
    {
        f_static_menu_area.xpos = f_content_panel_area.xpos;
        f_static_menu_area.width = f_content_panel_area.width;

        f_static_menu_area.ypos = NETFRONT_EBL_PANEL_TOP_MARGIN;
        f_static_menu_area.height = static_menu_height;

        f_content_panel_area.ypos += static_menu_height;
        f_content_panel_area.height -= static_menu_height;

#if 0
        /* Realign the Menu Content Panel Area excluding static menu area */
        if (f_static_menu_area.ypos < (f_content_panel_area.height / 2))
        {
            /* Static menu is located at the top of the screen */
            if (f_content_panel_area.ypos < (f_static_menu_area.ypos + f_static_menu_area.height))
            {
                /*f_content_panel_area.ypos = f_static_menu_area.ypos + f_static_menu_area.height;*/
                f_content_panel_area.height -= (f_static_menu_area.height + f_static_menu_area.ypos);
            }
        }
        else
        {
            /* Static menu is located at the bottom of the screen */
            /* Not Supported */
            memset(&f_static_menu_area, 0, sizeof(f_static_menu_area));
        }
#endif
    }
#endif /* ENABLE_STATIC_MENU */

    if (NETFRONTENG_IsHDResolution() == TRUE)
    {
        /* Restrict the height to 716 in case of HD */
        if (f_content_panel_area.height > NF_MAX_CONTENT_PANEL_HEIGHT_HD)
        {
            f_content_panel_area.height = NF_MAX_CONTENT_PANEL_HEIGHT_HD;
        }
    }
    else
    {
        /* Restrict the height to 572 in case of SD */
        if (f_content_panel_area.height > NF_MAX_CONTENT_PANEL_HEIGHT_SD)
        {
            f_content_panel_area.height = NF_MAX_CONTENT_PANEL_HEIGHT_SD;
        }
    }

    NF_DBG(("NetfrontPanel_PreInitialise: Content Panel Area [%d:%d:%d:%d] ",
        f_content_panel_area.xpos, f_content_panel_area.ypos,
        f_content_panel_area.width, f_content_panel_area.height));

    return OK;
}

void NetfrontPanel_GetStaticMenuArea(_out_ RECT_AREA *static_menu_area)
{
    *static_menu_area = f_static_menu_area;
}

void NetfrontPanel_GetContentBrowserArea(_out_ RECT_AREA *content_area)
{
    *content_area = f_content_panel_area;
}

STATUS NetfrontPanel_Initialise(TAG fg_area)
{
    STATUS status = OK;

    NF_ENGINE_API_Front_RegisterCB_uiControl(nfc.engine_instance.appEzFront, NetFrontPanelEventHandler, NULL);

    if(NFCFG_IsKeyboardEnabled() == TRUE)
    {
#ifdef NF_VERSION_MAJOR_THREE
        f_kb_hezpanel = NF_ENGINE_API_Front_panelCreateCustom(nfc.engine_instance.appEzFront, 0, 0, f_content_panel_area.width, f_content_panel_area.height);
#else
        f_kb_hezpanel = NF_ENGINE_API_Front_panelCreateCustom(nfc.engine_instance.appEzFront, &f_content_panel_area, slim_true, EBLPANEL_N);
#endif /* NF_VERSION_MAJOR_THREE */
        NF_ENGINE_API_Panel_setLocation(f_kb_hezpanel, (slim_char*)NETFRONT_KEYBOARD_PANEL_URL);
    }

#ifdef FEATURE_OVERLAY_APP
    if (Netfront_IsOverlayApp() == TRUE)
    {
        status = CreateOverlayAppPanel(fg_area);
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        status = CreatePanel();
    }

    if ((status != OK) || (f_hezpanel == NULL))
    {
        NF_FATAL_DBG(("NetfrontPanel_Initialise: Content Panel is not created !!!! "));
        status = ERROR;
    }
    else
    {
        NF_ENGINE_API_Panel_setFocusHandlerType(f_hezpanel, SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);
#ifdef ENABLE_MENU_PANEL
#ifdef FEATURE_OVERLAY_APP
        if (Netfront_IsOverlayApp() == FALSE)
#endif /* FEATURE_OVERLAY_APP */
        {
           NF_ENGINE_API_Panel_setFocusHandlerType(f_menu_hezpanel, SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);

        }
#endif /* ENABLE_MENU_PANEL */

        NetfrontPanel_DisplayStaticMenu();
    }
    return status;
}

void
    NetfrontPanel_Finalize(void)
    {
#ifdef ENABLE_MENU_PANEL
        if (f_menu_hezpanel != NULL)
        {
            if (f_is_menu_displayed == TRUE)
            {
                NF_ENGINE_API_Panel_abort(f_menu_hezpanel);
            }
            NF_ENGINE_API_Panel_delete(f_menu_hezpanel);
        }
        f_menu_hezpanel = NULL;
        f_is_menu_displayed = FALSE;
#endif /* ENABLE_MENU_PANEL */

        if (f_hezpanel != NULL)
        {
            NF_ENGINE_API_Panel_abort(f_hezpanel);
            NF_ENGINE_API_Panel_delete(f_hezpanel);
        }
        f_hezpanel = NULL;

        if (f_vis_static_menu_canvas != NULL)
        {
            APIDavinci_DestroyCanvas(&f_vis_static_menu_canvas);
            f_vis_static_menu_canvas = NULL;
        }
        if(f_kb_hezpanel != NULL)
        {
            if (f_is_userkeyboard == TRUE)
            {
                f_is_userkeyboard = FALSE;
            }
            NF_ENGINE_API_Panel_delete(f_kb_hezpanel);
            f_kb_hezpanel = NULL;
        }
    }

void NETFRONTPANEL_FinalizeKeyboard(void)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    if (f_is_userkeyboard == TRUE)
    {
        f_is_userkeyboard = FALSE;
    }
#endif
}

BOOLEAN
    NetfrontPanel_IsMenuPanelCreated(void)
    {
        BOOLEAN is_menu_created = FALSE;

#ifdef ENABLE_MENU_PANEL
        if (f_menu_hezpanel != NULL)
        {
            is_menu_created = TRUE;
        }
#endif /* ENABLE_MENU_PANEL */
        return is_menu_created;
    }

NF_ENGINE_DATA_TYPE_EPanel
    NetfrontPanel_GetMenuPanel(void)
    {
#ifdef ENABLE_MENU_PANEL
        return f_menu_hezpanel;
#else
        return NULL;
#endif /* ENABLE_MENU_PANEL */
    }

NF_ENGINE_DATA_TYPE_EPanel
    NetfrontPanel_GetContentPanel(void)
    {
        return f_hezpanel;
    }

void NetfrontPanel_SetContentPanel(NF_ENGINE_DATA_TYPE_EPanel panel)
{
    f_hezpanel = panel;
}

void NetfrontPanel_ShowKeyboard(void)
{
    if (f_is_userkeyboard == FALSE)
    {
        f_is_userkeyboard = TRUE;
#ifdef SLIM_CONFIG_USE_HBBTV
        NETFRONTENG_ShowKeyboardApp();
#else
        NF_ENGINE_API_Panel_activate(f_kb_hezpanel);
#endif /* SLIM_CONFIG_USE_HBBTV */
    }
}

BOOLEAN NetfrontPanel_IsContentPanelActive(void)
{
    BOOLEAN is_active = FALSE;
    if (f_is_userkeyboard != TRUE)
    {
        is_active = TRUE;
    }
    return is_active;
}

void NetfrontPanel_HideKeyboard(void)
{
    if (f_is_userkeyboard == TRUE)
    {
        f_is_userkeyboard = FALSE;
#ifdef SLIM_CONFIG_USE_HBBTV
        NETFRONTENG_ShowContentApp();
#else
        NF_ENGINE_API_Panel_activate(f_hezpanel);
#endif /* SLIM_CONFIG_USE_HBBTV */


    }
}

void
    NetfrontPanel_ShowBrowserMenu(void)
    {
#ifdef ENABLE_MENU_PANEL
        if (f_is_menu_displayed == FALSE)
        {
            f_is_menu_displayed = TRUE;
            NF_ENGINE_API_Panel_activate(f_menu_hezpanel);
            MenuCallJavaScript(); /* Call java script function to update the UI buttons */
        }
#endif /* ENABLE_MENU_PANEL */
    }

void
    NetfrontPanel_HideBrowserMenu(void)
    {
#ifdef ENABLE_MENU_PANEL
        if (f_is_menu_displayed == TRUE)
        {
            f_is_menu_displayed = FALSE;
            NF_ENGINE_API_Panel_activate(f_hezpanel);
            NF_ENGINE_API_Front_progress(nfc.engine_instance.appEzFront);
        }
#endif /* ENABLE_MENU_PANEL */
    }

BOOLEAN
    NetfrontPanel_IsMenuDisplayed(void)
    {
#ifdef ENABLE_MENU_PANEL
        return f_is_menu_displayed;
#else
        return FALSE;
#endif /* ENABLE_MENU_PANEL */
    }


void NetfrontPanel_SetMenuButtonState(NF_ENGINE_DATA_TYPE_EPanel panel, slim_int button_state)
{
#ifdef ENABLE_MENU_PANEL
    if (panel == f_hezpanel)
    {
        f_menu_button_state = 0;


        if (NF_ENGINE_DATA_TYPE_BF_BUTTON_STOP_ENABLED & button_state)
        {
            f_menu_button_state |= NF_MENU_BUTTON_STOP;
        }

        if (NF_ENGINE_DATA_TYPE_BF_BUTTON_RELOAD_ENABLED & button_state)
        {
            f_menu_button_state |= NF_MENU_BUTTON_REFRESH;
        }

        if (NF_ENGINE_DATA_TYPE_BF_BUTTON_PREV_ENABLED & button_state)
        {
            f_menu_button_state |= NF_MENU_BUTTON_BACK;
        }

        if (NF_ENGINE_DATA_TYPE_BF_BUTTON_NEXT_ENABLED & button_state)
        {
            f_menu_button_state |= NF_MENU_BUTTON_FORWARD;
        }
        f_menu_button_state |= NF_MENU_BUTTON_HOME;
#ifdef ENABLE_CONTEXTUAL_ZOOM
        f_menu_button_state |= NF_MENU_BUTTON_ZOOM;
#endif /*end of ENABLE_CONTEXTUAL_ZOOM*/
    }
#endif /* ENABLE_MENU_PANEL */
}

slim_int NetfrontPanel_getMenuButtonState(void)
{
#ifdef ENABLE_MENU_PANEL
    return f_menu_button_state;
#else
    return 0;
#endif /* ENABLE_MENU_PANEL */
}

STATUS NetfrontPanel_DisplayStaticMenu(void)
{
    STATUS status = ERROR;
#ifdef ENABLE_STATIC_MENU
    slim_int file_size = 0;
    UBYTE *file_buf = NULL;
    DavinciCanvas *dyn_img_canvas = NULL;
    slim_int ret_value = SLIM_E_GENERIC;
    UBYTE *file_url = NULL;
    UBYTE *file_url_token = NULL;
    USHORT file_url_len = 0;

    if ((f_static_menu_area.width != 0) && (f_static_menu_area.height != 0))
    {
        file_url = NetfrontMemory_Malloc(NETFRONT_MAX_STR_LEN);

        if (file_url != NULL)
        {
            /* Open the file based on the mode */
            if (f_panel_mode == PANEL_MODE_HD)
            {
                APIStrCpy(file_url, NF_STATIC_HD_MENU_IMAGE_FILE);
            }
            else
            {
                APIStrCpy(file_url, NF_STATIC_SD_MENU_IMAGE_FILE);
            }

            /* Strip the "file:/" */
            file_url_token = file_url;
            if (strstr(file_url, "file:/") != NULL)
            {
                file_url_token = file_url_token + strlen("file:/");
            }

            NF_DBG(("NetfrontPanel_DisplayStaticMenu: Static Menu File [%s] ", file_url_token));
            ret_value = NFFILE_Open((const UBYTE*)file_url_token, SLIM_STREAM_READ);
            if (ret_value == FILE_OPEN_ERROR_NOT_FOUND)
            {
                ret_value = FILE_OPEN_ERROR;
            }
            /* Usage of file name ends here - so freeing the memory */
            NetfrontMemory_Free(file_url);
        }

        if (ret_value != SLIM_E_GENERIC)
        {
            file_size = NFFILE_GetSize(ret_value);
            if (file_size > 0)
            {
                file_buf = NetfrontMemory_Malloc(file_size);
                if (file_buf != NULL)
                {
                    file_size = NFFILE_Read(ret_value, file_buf, file_size);
                    if (file_size > 0)
                    {
                        status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",
                            file_buf, file_size, &dyn_img_canvas);
                    }

                    if (status == OK)
                    {
                        NF_DBG(("NetfrontPanel_DisplayStaticMenu: Static Menu Area [%d:%d:%d:%d] ",
                            f_static_menu_area.xpos, f_static_menu_area.ypos,
                            f_static_menu_area.width, f_static_menu_area.height));
                        if (f_vis_static_menu_canvas == NULL)
                        {
                            status = APIDavinci_CreateCanvas("VISIBLE_SCREEN",
                                f_static_menu_area.xpos, f_static_menu_area.ypos,
                                f_static_menu_area.width, f_static_menu_area.height,
                                &f_vis_static_menu_canvas);
                        }
                    }
                    else
                    {
                        NF_DBG(("NetfrontPanel_DisplayStaticMenu: ERROR: status[%d]"
                            , status));
                    }

                    if ((status == OK) && (f_vis_static_menu_canvas != NULL) && (dyn_img_canvas != NULL))
                    {
                        APIDavinci_ClearRect(f_vis_static_menu_canvas,
                            f_static_menu_area.xpos, f_static_menu_area.ypos,
                            f_static_menu_area.width, f_static_menu_area.height);

                        status = APIDavinci_Blit(f_vis_static_menu_canvas, 0, 0,
                            f_static_menu_area.width, f_static_menu_area.height,
                            dyn_img_canvas, 0, 0, f_static_menu_area.width,
                            f_static_menu_area.height,
                            0, BLITMODE_NO_TRANSPARENT);
                    }
                    else
                    {
                        NF_DBG(("NetfrontPanel_DisplayStaticMenu: ERROR: status[%d] "
                            "visCan[%p] DyCan[%p] ", status, f_vis_static_menu_canvas,
                            dyn_img_canvas));
                    }

                    if (dyn_img_canvas != NULL)
                    {
                        APIDavinci_DestroyCanvas(&dyn_img_canvas);
                        dyn_img_canvas = NULL;
                    }

                    NetfrontMemory_Free(file_buf);
                    file_buf = NULL;
                }
            }
            else
            {
                NF_DBG(("NetfrontPanel_DisplayStaticMenu: Unable to get file size - ret_value[%d]", ret_value));
            }
            NFFILE_Close(ret_value);
        }
        else
        {
            NF_DBG(("NetfrontPanel_DisplayStaticMenu: Unable to open image - ret_value[%d]", ret_value));
        }
    }
#endif /* ENABLE_STATIC_MENU */
    return status;
}

BOOLEAN NetfrontPanel_IsWidgetApplication(void)
{
    /* TODO: Add check for full screen mode - widget application cannot have
       static menu enabled - Consider FG Area Tag and the content panel area */
    return FALSE;
}

#ifdef FEATURE_OVERLAY_APP
static STATUS CreateOverlayAppPanel(TAG fg_area)
{
    STATUS status = ERROR;
    USHORT  x_start = 0, y_start = 0, width = 0, height = 0;
    TRect rect ={0};

    status = APIGetAreaPos(fg_area, &x_start, &y_start, &width, &height);
    NF_DBG(("NetfrontPanel_Initialise: Panel created for size x = %d  y = %d "
        "w = %d  h = %d status = %d\n", x_start, y_start, width, height, status));
    if (status == OK)
    {
        rect.fX = 0;
        rect.fY = 0;
#ifdef NF_FULL_SCREEN_MODE
        if(NETFRONTENG_IsHDResolution() == TRUE)
        {
            rect.fWidth = NF_PANEL_HD_WIDTH;
            rect.fHeight = NF_PANEL_HD_HEIGHT;

        }
        else
        {
            rect.fWidth = NF_PANEL_SD_WIDTH;
            rect.fHeight = NF_PANEL_SD_HEIGHT;
        }
#else
        rect.fWidth = width;
        rect.fHeight = height;

#endif /*NF_FULL_SCREEN_MODE*/

#ifdef NF_VERSION_MAJOR_THREE
        f_hezpanel =  NF_ENGINE_API_Front_panelCreateCustom(nfc.engine_instance.appEzFront,
                       rect.fX,
                       rect.fY,
                       rect.fWidth,
                       rect.fHeight);
#else

        f_hezpanel =  NF_ENGINE_API_Front_panelCreateCustom(nfc.engine_instance.appEzFront,
                            &rect, slim_true, EBLPANEL_N);
#endif /* NF_VERSION_MAJOR_THREE */
    }
    return status;
}
#endif

static STATUS CreatePanel(void)
{

    TRect rect = {0};

#ifdef ENABLE_MENU_PANEL
    rect.fX = NF_PANEL_XPOS;
    rect.fY = NF_PANEL_YPOS + f_content_panel_area.height - NF_MENU_PANEL_HEIGHT;
    rect.fWidth = f_content_panel_area.width;
    rect.fHeight = NF_MENU_PANEL_HEIGHT;
#else
    rect.fX = 0;
    rect.fY = 0;
    rect.fWidth = f_content_panel_area.width;
    rect.fHeight = f_content_panel_area.height;

#endif /* ENABLE_MENU_PANEL */

#ifdef NF_VERSION_MAJOR_THREE
    f_hezpanel =  NF_ENGINE_API_Front_panelCreateCustom(nfc.engine_instance.appEzFront,
                rect.fX, rect.fY, rect.fWidth, rect.fHeight);

#else
    f_hezpanel =  NF_ENGINE_API_Front_panelCreateCustom(nfc.engine_instance.appEzFront,
                &rect, slim_true, EBLPANEL_N);
#endif /* NF_VERSION_MAJOR_THREE */

#ifdef ENABLE_MENU_PANEL
    NF_ENGINE_API_Panel_setLocation(f_menu_hezpanel, (slim_char*)NF_MENU_PANEL_URL);
#endif /* ENABLE_MENU_PANEL */

#ifdef ENABLE_STATUS_BAR
    CreateStatusBar(NF_PANEL_XPOS, (NF_PANEL_YPOS + f_content_panel_area.height), f_content_panel_area.width, 20);
#endif
    return OK;
}


/* Progress Implementation for Menu Panel */
#ifdef ENABLE_MENU_PANEL

static void MenuProgress(void* in_arg);
static slim_int MainProgress(TBrowserMain *self);
static slim_int AllProgress(TBrowser *self);

slim_int NetfrontPanel_Progress(TBrowserLib *self)
{
    slim_int timeout, id, cur;
    slim_bool called;

#ifdef SLIM_CONFIG_USE_DOWNLOAD_LIB
    if (self->fLibState == BROWSERLIB_LIB_STATE_DOWNLOAD_APP) {
        return TDownloadApp_Progress(&self->fDownloadApp);
    }
#endif

    if(self->fSuspend)
        return SLIM_INT_MAX;
    switch (self->fState) {
    case BROWSERLIB_STATE_NORMAL:
        TBrowserMain_SwitchToNormalProcess(&self->fBrowserMain);
        break;

    case BROWSERLIB_STATE_WAIT_REPLY:
        TBrowserMain_SwitchToLimitedProcess(&self->fBrowserMain);
        break;
    }
    called = slim_false;

check_timer:
    for (id = 0; id < SLIM_ARRAYSIZE(self->fTimers); id++) {
        if (self->fTimers[id].fProc != slim_nil && self->fTimers[id].fTimeout >= 0) {
            cur = slimGetTickCount();
            if (self->fTimers[id].fTimeout == 0)
                self->fTimers[id].fTimeout = -1; /* don't call next time */
            self->fTimers[id].fTimeout -= cur - self->fTimers[id].fLast;
            self->fTimers[id].fLast = cur;
            if (self->fTimers[id].fTimeout <= 0) {
                called = slim_true;
                (*self->fTimers[id].fProc)(self->fTimers[id].fArg);
            }
        }
    }
    if (!called) {
        TBrowserMain_WakeUp(&self->fBrowserMain);
        called = slim_true; /* Don't goto twice. */
        goto check_timer;
    }
    /* re-check timeout */
    timeout = SLIM_INT_MAX;
    for (id = 0; id < SLIM_ARRAYSIZE(self->fTimers); id++) {
        if (self->fTimers[id].fProc != slim_nil && self->fTimers[id].fTimeout >= 0)
            timeout = SLIM_MIN(timeout, self->fTimers[id].fTimeout);
    }
    return timeout;
}

static void MenuProgress(void* in_arg)
{
    TBrowserMain *self = (TBrowserMain *)in_arg;
    slim_int min_sleep;

    TBrowserMain_KillTimer(self);

    if(TBrowserMain_IsStopped(self))
        return;

    min_sleep = MainProgress(self);

    if(min_sleep == SLIM_INT_MAX)
        return;

    if(self->fTimer){
        /* must be waked up */
        SLIM_ASSERT(TBrowserMain_IsWakingUp(self));
        return;
    }

    TBrowserMain_SetTimer(self, min_sleep); /* Ugh!: handle error */
}

static slim_int MainProgress(TBrowserMain *self)
{
    slim_int min_sleep, sleep;

    if(TBrowserMain_IsRunning(self)){
         /* reentry */
        SLIM_DP(("Reenter to Progress"));
        return SLIM_INT_MAX;
    }

    TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_PROGRESS_RUNNING);

    SLIM_LOG_FUNCENTER(TBrowserMain, Progress, self, (""));
    /* memory crisis */
    if (TBrowserMain_IsMemoryCrisis(self) &&
        TBrowser_NumOfProgressingWindows(self->fBrowser) == 0) {
        TBrowserMain_RecoverMemory(self, self->fFlag & SLIM_BRMAIN_MASK_MEMORYCRISIS);
        TBrowserMain_ClearFlag(self, SLIM_BRMAIN_MASK_MEMORYCRISIS);
    }

    min_sleep = SLIM_INT_MAX;
    if(TBrowser_CommandNum(self->fBrowser) > 0){
        /* dispatch commands */
        SLIM_LOG_FUNCENTER(TBrowserMain, HandleCommand, self, (""));
        min_sleep = TBrowserMain_HandleCommand(self);
        SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
    } else {
        /* progress */
        SLIM_LOG_FUNCENTER(TBrowserMain, PreProgress, self, (""));
        sleep = TBrowserMain_PreProgress(self);
        SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
        if(sleep == 0){
            min_sleep = AllProgress(self->fBrowser);
            SLIM_LOG_FUNCENTER(TBrowserMain, PostProgress, self, (""));
            sleep = TBrowserMain_PostProgress(self);
            SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
        }
        min_sleep = SLIM_MIN(min_sleep, sleep);
    }

    SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
    TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_PROGRESS_RUNNING);
    return min_sleep;
}

static slim_int AllProgress(TBrowser *self)
{
    TBrowserWindowClass *classe;
    TBrowserWindow *window, *start;
    slim_int sleep, min_sleep, count;

    min_sleep = SLIM_INT_MAX;

    SLIM_LOG_FUNCENTER(TBrowser, ContentProgress, self, (""));
    sleep = TBrowser_ContentProgress(self, &count);
    SLIM_LOG_FUNCEXIT(("ret=%d count=%d", sleep, count));
    min_sleep = SLIM_MIN(min_sleep, sleep);

    SLIM_LOG_FUNCENTER(TNSPlugin, Progress, &self->fNSPlugin, (""));
    sleep = TNSPlugin_Progress(&self->fNSPlugin);
    SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
    min_sleep = SLIM_MIN(min_sleep, sleep);

    SLIM_LOG_FUNCENTER(THelperApp, Progress, &self->fHelperApp, (""));
    sleep = THelperApp_Progress(&self->fHelperApp);
    SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
    min_sleep = SLIM_MIN(min_sleep, sleep);

    SLIM_LOG_FUNCENTER(PageDepot, PreProgress, &self->fPageDepotClass, (""));
    sleep = PageDepot_PreProgress(&self->fPageDepotClass);
    SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
    min_sleep = SLIM_MIN(min_sleep, sleep);

    /* browser window - menu */
    sleep = TBrowser_WindowProgress(self, EZBPanel_getBrowserWindow(NetfrontPanel_GetMenuPanel()));

    SLIM_LOG_FUNCENTER(PageDepot, PostProgress, &self->fPageDepotClass, (""));
    sleep = PageDepot_PostProgress(&self->fPageDepotClass);
    SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
    min_sleep = SLIM_MIN(min_sleep, sleep);

    sleep = TNSPlugin_CalcSleepTime(&self->fNSPlugin);
    SLIM_LOG_MSG(("TNSPlugin:CalcSleepTime=%d", sleep));
    min_sleep = SLIM_MIN(min_sleep, sleep);


    if (TBrowser_CommandNum(self) > 0) {
        SLIM_LOG_MSG(("CommandNum > 0"));
        min_sleep = 0;
        LOGGING("TBrowser_AllProgress: Condition 1: min_sleep = %d \n", min_sleep);
    }
    if (self->fBrowserFlag & SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS) {
        self->fBrowserFlag &= ~SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS;
        SLIM_LOG_MSG(("SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS"));
        min_sleep = 0;
    }

    /* avoid busy loop when networking
     * Ugh! this is for HTTP-Task
     */
    if ((count > 0) &&
        (self->fPref.fMinSleepTimeInNetworking > 0) &&
        (min_sleep < self->fPref.fMinSleepTimeInNetworking)) {
        SLIM_LOG_MSG(("count=%d min_sleep=%d MinSleepTimeInNet=%d", count, min_sleep, self->fPref.fMinSleepTimeInNetworking));
        min_sleep = self->fPref.fMinSleepTimeInNetworking;
    }

    return min_sleep;
}
#endif /* ENABLE_MENU_PANEL */

