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
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Initialization
*  File Name           :  wkenginit.c
*  Author              :
*
*  Description         :
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiinit.h"
#include "apiplay.h"
#include "apigfx.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"

#include "ucos.h"
#include <pthread.h>

#include "appmgr.h"
#include "appmgrevent.h"
#include "api_dvci.h"

#include "appevent.h"
#include "system_common.h"
#include "systemtime.h"

#include "qtbrowser.h"
#include "wkengine.h"
#include "wkglue.h"
#include "EvoFile.h"
#include "wkdebug.h"
#include "wkcommon.h"
#include "wkevent.h"
#include "napiglue.h"
#include "EvoMain.h"
#include "wkmutex.h"

#define WK_DBG(x) WK_INIT_DBG(x)

#define WK_THREAD_STACK_SIZE (256 * 1024)

/* ULive02398124 :Changing the UCOS Priority of the WK
Thread from 226 to 237 to ensure it is not shared with
APP Task which has 226 priority */
#define WK_THREAD_PRIORITY   (237)

#ifdef FEATURE_WEBKIT_LEGACY_PLUGINS
static MHAP_NAPIGLUE_plugins_t plugins[] =
{
    {"MHA_INTERNAL:EVOLUTION",
     NP_Initialize,
     NP_Shutdown,
     NP_GetMIMEDescription,
     NP_GetValue }
};
#define NUMBER_OF_PLUGINS 1

#endif /* FEATURE_WEBKIT_LEGACY_PLUGINS */

static STATUS WebKitBrowser_AppMgr_Version(UBYTE **version);
static STATUS WebKitBrowser_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state);
static STATUS WebKitBrowser_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams);
static STATUS WebKitBrowser_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams);
static STATUS WebKitBrowser_AppMgr_Stop(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams);
static STATUS WebKitBrowser_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams);
static STATUS WebKitBrowser_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start);
static STATUS WebKitBrowser_AppMgr_Show(APPMGR_ApplicationHandle appHandle, APPMGR_APP_SHOWVIEW_PARAMS *showViewParams);
static STATUS WebKitBrowser_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_HIDEVIEW_PARAMS *hideViewParams);

static APP_TAG f_wk_browser_tag = INVALID_APP_TAG;
static BOOLEAN f_is_overlay_app = FALSE;
static TAG f_wk_fg_tag;
static int f_graphicsWindowCounter = 0;

STATUS AppMgr_WebkitBrowser_Init(void)
{
    STATUS status = ERROR;
    QTBROWSER_CREATE_PARAM create_param = {0};
    APPMGR_ENGINE_CALLBACKS engineCallbacks = { 0 };
    SYSTEM_STATUS systemTimeStatus = SYSTEMTIME_STATUS_FAILED;
    const char* envThreadPriority = getenv("QT_MAIN_THREAD_PRIORITY");

    /* Initialized Debug modules (CMCF Diag or Xdebug) */
    WKDEBUG_Init();
    WK_ENTRY_DBG();

    status = APPMGRRegister (APPMGR_CONTENT_TYPE_HTML, APPMGR_ENGINE_TYPE_ADVANCED, &f_wk_browser_tag);
    if (status == OK) {
        engineCallbacks.version = WebKitBrowser_AppMgr_Version;
        engineCallbacks.state = WebKitBrowser_AppMgr_State;
        engineCallbacks.start = WebKitBrowser_AppMgr_Start;
        engineCallbacks.stop = WebKitBrowser_AppMgr_Stop;
        engineCallbacks.redraw = WebKitBrowser_AppMgr_ReDraw;
        engineCallbacks.handleTrigger = WebKitBrowser_AppMgr_HandleTrigger;
        engineCallbacks.errorCode = WebKitBrowser_AppMgr_ErrorCode;

        /* below callbacks are not used in the existing adaptation layer so commented out
        engineCallbacks.showView = WebKitBrowser_AppMgr_Show;
        engineCallbacks.hideView = WebKitBrowser_AppMgr_Hide;
        engineCallbacks.messageReceived = NULL;
        engineCallbacks.lowMemoryHandler = NULL;
        */

        status = APPMGRSetCallbacks(f_wk_browser_tag, &engineCallbacks);
    }

    WK_DBG(("AppMgr_WebkitBrowser_Init status[%#x]", status));
    initLauncherSyncSem();

    /* Created once and not destroyed - can be looked back in future */
    WKMUTEX_MutexInit();

    systemTimeStatus = SYSTEMTIME_Init();
    if (systemTimeStatus != SYSTEMTIME_STATUS_OK) {
        WK_ERROR_DBG(("SYSTEMTIME_Init failed - status [%d]", systemTimeStatus));
    }

    if (envThreadPriority) {
        /* FIXME: Once this file is converted to C++, read it from BrowserConfig.*/
        create_param.priority = atoi(envThreadPriority);
    } else {
        create_param.priority = WK_THREAD_PRIORITY;
    }

    create_param.stack_size = WK_THREAD_STACK_SIZE;

    QTBrowser_Create(&create_param);
    WK_DBG(("Qt Main Thread created with priority[%d], stack size[%d]", create_param.priority, create_param.stack_size));

    /* TODO: discuss with team on value */
    if (blockLauncherTask(-1) != 0) {
        status = ERROR;
    }

    WK_EXIT_DBG();
    return status;
}

static STATUS WebKitBrowser_AppMgr_Version(UBYTE **version)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return OK;
}

static STATUS WebKitBrowser_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return OK;
}

static STATUS WebKitBrowser_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return OK;
}

static STATUS WebKitBrowser_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return OK;
}

static STATUS WebKitBrowser_AppMgr_Stop(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{
    WK_ENTRY_DBG();
    QTBrowser_Stop(appHandle);
#ifdef FEATURE_CMAF
   APPMGR_UnRegisterConfigureKeysListener();
#endif
    WKKEYEVENT_ResetConfigState();
    /*UnRegister listener from App Manager for configure keys */
    WKEVENT_Finalize();
    WKGLUE_GraphicsClientTerminate(NULL, f_is_overlay_app);
    WK_IEX_DBG(("[IEX]-Webkit - WebKitBrowser_AppMgr_Stop"));
    f_graphicsWindowCounter--;
    WK_DBG(("f_graphicsWindowCounter : [%d]", f_graphicsWindowCounter));
    APPMGRHideComplete(appHandle, appDestroyParams);
    WK_EXIT_DBG();
    return OK;
}

static STATUS WebKitBrowser_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams)
{
    WK_ENTRY_DBG();
    if (errorCodeParams && errorCodeParams->errorCode)
        *(errorCodeParams->errorCode) = APPMGR_ERROR_NONE;
    WK_EXIT_DBG();
    return OK;
}

static STATUS WebKitBrowser_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start)
{
    WK_ENTRY_DBG();

    f_wk_fg_tag = start->area_tag;
    f_is_overlay_app = start->is_overlay_app;
#ifndef ENABLE_QT5
    WK_DBG(("f_graphicsWindowCounter : [%d]", f_graphicsWindowCounter));
    if (f_graphicsWindowCounter == 0){
        f_graphicsWindowCounter++;
        WKGLUE_GraphicsClientInitialize((void *) start, f_is_overlay_app);
#ifdef FEATURE_WEBKIT_LEGACY_PLUGINS
        napiglue_registerPlugins(plugins, NUMBER_OF_PLUGINS);
#endif
    }
#endif /* !ENABLE_QT5 */
    /* Register configure keys handler with App Manager to allow app to set dynamic keys list
           NOTE: until app reset to KEY_DEFAULT, the configured keys only posted to app till the browser session lasts */
#ifdef FEATURE_CMAF
    APPMGR_RegisterConfigureKeysListener(WKKEYEVENT_ConfigureKeysHandler);
#endif
    WKEVENT_Init();

    QTBrowser_Start(start->szStartURL, appHandle);

#ifdef FEATURE_OVERLAY_APP
    APPMGRRegisterApplicationStateChangeHandler(f_wk_browser_tag,
        (APPENG_STATE_CHANGE_HANDLER)WKEVENT_AppMgrStateChangeHandler);
    APPMGRRegisterApplicationMessageHandler(f_wk_browser_tag,
        WKEVENT_AppMgrMsgHandler);
#endif

    WK_IEX_DBG(("[IEX]-Webkit - WebKitBrowser_AppMgr_Start "));
    WK_EXIT_DBG();

    return OK;
}

static STATUS WebKitBrowser_AppMgr_Show(APPMGR_ApplicationHandle appHandle, APPMGR_APP_SHOWVIEW_PARAMS *showViewParams)
{
    WK_ENTRY_DBG();

    QTBrowser_ShowApp(appHandle);

    WK_EXIT_DBG();
    return OK;
}

static STATUS WebKitBrowser_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_HIDEVIEW_PARAMS *hideViewParams)
{
    WK_ENTRY_DBG();

    QTBrowser_HideApp(appHandle);

    WK_EXIT_DBG();
    return OK;
}

/* Do not use this function, use below one */
BOOLEAN WebKitBrowser_IsOverlayApp(void)
{
    return f_is_overlay_app;
}

BOOLEAN WKENGINIT_IsOverlayApp(void)
{
    return f_is_overlay_app;
}


void WKENGINIT_Exit(WK_EXIT_STATE exit_state)
{
    BOOLEAN is_exit_all = FALSE;
    int marker_event = MARKER_WEBKIT_EXIT_CURRENT;

    WK_ENTRY_DBG();
    WK_DBG(("exit_state[%d]", exit_state));

    if (WK_EXIT_STATE_ALL == exit_state)
    {
        is_exit_all = TRUE;
        marker_event = MARKER_WEBKIT_EXIT_ALL;
    }

#ifdef ENABLE_MULTI_PROCESS
#ifdef FEATURE_OVERLAY_APP
    if (WKENGINIT_IsOverlayApp() == TRUE)
        APPMGRExitOverlayApplication();
    else
#endif /* FEATURE_OVERLAY_APP */
        APPMGRApplicationFinished(is_exit_all);
#else
    APISetMarkerEvent(marker_event);
#endif /* ENABLE_MULTI_PROCESS */

    WK_EXIT_DBG();
}

TAG WKENGINIT_GetGraphicsAreaTag(void)
{
    WK_DBG(("Area Tag:[%ld]", f_wk_fg_tag));
    return f_wk_fg_tag;
}
