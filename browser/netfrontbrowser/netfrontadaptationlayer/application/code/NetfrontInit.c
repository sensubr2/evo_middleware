#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#include "type.h"
#include "device.h"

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
#include "apiofs.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apievent.h"
#include "apigfx.h"

#include "appmgr.h"
#include "appmgrevent.h"
#include "appams.h"

#include "api_dvci.h"
#include "api_ieng.h"

#include "appevent.h"

#include "nfengine.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "nfplugin.h"
#include "nfmem.h"
#include "nfp_appman.h"
#include "nfp_keyconfigurator.h"
#include "netfronttimer.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params) NF_INIT_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

#define VERSION_STR     "0.0.0"


UBYTE g_nfbe_comp_id = 0;

static APP_TAG          f_NetfrontBrowserAppTag     = INVALID_APP_TAG;
static BROWSER_STATUS   f_NetfrontBrowserStatus     = NETFRONT_BROWSER_INACTIVE;
static USHORT           f_NetfrontBrowserErrorState = APPMGR_ERROR_NONE;

/* Global variable which hoilds the Netfront Browser Alarm client handle registered with App manager */
static ULONG f_netfront_alarm_client_handle;

extern void NetFrontNavigation_Finalize(void);

static void NetFrontBrowser_Initialise(void);
static STATUS Netfront_Browser_AppMgr_Version(UBYTE **version);
static STATUS Netfront_Browser_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state);
static STATUS NetFront_Browser_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams);
static STATUS NetFront_Browser_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams);
static STATUS Netfront_Browser_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams);
static STATUS Netfront_Browser_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams);
static STATUS Netfront_Browser_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start);



#ifdef FEATURE_OVERLAY_APP
/* Net front Application Engine call back for any state change notifications from App Mgr */
static STATUS Netfront_Browser_AppMgr_StateChange(APPMGR_APPLICATION_HANDLE app_handle,
                                                  APPMGR_OVERLAY_APP_STATE prev_state,
                                                  APPMGR_OVERLAY_APP_STATE curr_state);

/* Net front Application Engine call back for any message notifications from App Mgr */
static STATUS Netfront_Browser_AppMgr_Message_Notification(APPMGR_APP_MESSAGE_DATA *message_data);

static BOOLEAN          f_is_overlay_app            = FALSE;
#endif /* FEATURE_OVERLAY_APP */


BOOLEAN Netfront_IsOverlayApp(void)
{
#ifdef FEATURE_OVERLAY_APP
    return f_is_overlay_app;
#else /* FEATURE_OVERLAY_APP */
    return FALSE;
#endif /* FEATURE_OVERLAY_APP */
}

STATUS AppMgr_NetfrontBrowser_Init(void)
{
    STATUS status = ERROR;
    APPMGR_ENGINE_CALLBACKS eng_callbacks   = {0};

    NF_ENTRY_DBG(("AppMgr_NetfrontBrowser_Init"));

    status = APPMGRRegister (APPMGR_CONTENT_TYPE_HTML, APPMGR_ENGINE_TYPE_ADVANCED, &f_NetfrontBrowserAppTag);
    if (status == OK)
    {
        NetFrontBrowser_Initialise();

        eng_callbacks.version       =  Netfront_Browser_AppMgr_Version;
        eng_callbacks.state         =  Netfront_Browser_AppMgr_State;
        eng_callbacks.start         =  Netfront_Browser_AppMgr_Start;
        eng_callbacks.stop          =  Netfront_Browser_AppMgr_Hide;
        eng_callbacks.redraw        =  NetFront_Browser_AppMgr_ReDraw;
        eng_callbacks.handleTrigger =  NetFront_Browser_AppMgr_HandleTrigger;
        eng_callbacks.errorCode     =  Netfront_Browser_AppMgr_ErrorCode;


        status = APPMGRSetCallbacks(f_NetfrontBrowserAppTag, &eng_callbacks);
    }
    NF_DBG(("AppMgr_NetfrontBrowser_Init status[0x%x]", status));
    NF_EXIT_DBG(("AppMgr_NetfrontBrowser_Init"));
    return status;
}

void NetfrontInit_SetErrorCode(APPMGR_ERROR_CODE error_code)
{
    NF_ENTRY_DBG(("NetfrontInit_SetErrorCode"));

    f_NetfrontBrowserErrorState = error_code;
    NF_DBG(("NetfrontInit_SetErrorCode: f_NetfrontBrowserErrorState[%d]",
                                                f_NetfrontBrowserErrorState));
    NF_EXIT_DBG(("NetfrontInit_SetErrorCode"));
}

static STATUS Netfront_Browser_Show(UBYTE *szHomePageURL,
                             TAG area_tag,
                             TAG offscreen_area_tag,
                             STATUS (*ExitCallbackFunction)(void),
                             BOOLEAN protect_still_plane,
                             BOOLEAN video_shown,
                             TAG onscreen_plane_id)
{
    STATUS status = ERROR;

#ifdef FEATURE_OVERLAY_APP
    if (Netfront_IsOverlayApp() == FALSE)
#endif /* FEATURE_OVERLAY_APP */
    {
        APIEnableStillPlane(FALSE);
    }

    /* Register Netfront with App Manager as a Alarm client */
    APPMGRRegisterForAlarmEvent(f_NetfrontBrowserAppTag, NetFrontTimer_EventAlarmCall,&f_netfront_alarm_client_handle);

#ifdef FEATURE_CMAF
    /* Register configure keys handler with App Manager to allow app to set dynamic keys list
       NOTE: until app reset to KEY_DEFAULT, the configured keys only posted to app till browser session lasts */
    APPMGR_RegisterConfigureKeysListener(KeyEvent_ConfigureKeysHandler);
#endif /* FEATURE_CMAF */

    status = NetfrontEng_Init(szHomePageURL, area_tag, offscreen_area_tag, onscreen_plane_id);

    NF_DBG(("Netfront_Browser_Show: NetfrontEng_Init - status[%d]", status));

#ifdef FEATURE_OVERLAY_APP
    APPMGRRegisterApplicationStateChangeHandler(f_NetfrontBrowserAppTag, (APPENG_STATE_CHANGE_HANDLER)Netfront_Browser_AppMgr_StateChange);
    APPMGRRegisterApplicationMessageHandler(f_NetfrontBrowserAppTag,Netfront_Browser_AppMgr_Message_Notification);
#endif /* FEATURE_OVERLAY_APP */

    return status;
}

static STATUS Netfront_Browser_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start)
{
    STATUS status = ERROR;


    if (start != NULL)
    {
        status = NetfrontEventHandler_Init();

        NF_DBG(("Netfront_Browser_AppMgr_Start: NetfrontEventHandler_Init - status[%d]", status));

        if (OK == status)
        {
            status = NFMEM_Initialize();

            NF_DBG(("Netfront_Browser_AppMgr_Start: NFMEM_Initialize - status[%d]", status));

            if (OK == status)
            {
#ifdef FEATURE_OVERLAY_APP
                f_is_overlay_app = start->is_overlay_app;
#endif /* FEATURE_OVERLAY_APP */

                status = Netfront_Browser_Show(start->szStartURL,
                                                 start->area_tag,
                                                 start->offscreen_area_tag,
                                                 NULL,
                                                 start->protect_still_plane,
                                                 start->video_shown,
                                                 start->onscreen_plane_id);

                NF_DBG(("Netfront_Browser_AppMgr_Start: Netfront_Browser_Show - status[%d]", status));

                if (OK == status)
                {
                    f_NetfrontBrowserStatus = NETFRONT_BROWSER_WORKING;
                    NF_DBG(("Netfront_Browser_AppMgr_Start: Browser Working"));
                }
                else
                {
                    NF_FATAL_DBG(("Netfront_Browser_AppMgr_Start: NF Exited due to Invalid params"));
                }
            }
            else
            {
                NF_FATAL_DBG(("Netfront_Browser_AppMgr_Start: NFMEM Intialize failed"));
            }

            if (OK != status)
            {
                /* Always return OK , because incase of any error NetFront will
                 * set marker event, and exit gracefully
                 */
                status = OK;
                f_NetfrontBrowserStatus = NETFRONT_BROWSER_ERROR;
                APISetMarkerEvent(MARKER_NETFRONT_INITIALIZATION_FAILED);
            }
        }
        else
        {
            NF_ERROR_DBG(("Netfront_Browser_AppMgr_Start: NetfrontEventHandler_Init is failed"));
        }
    }
    else
    {
        NF_ERROR_DBG(("Netfront_Browser_AppMgr_Start: start is NULL"));
    }
    NF_DBG(("Netfront_Browser_AppMgr_Start status[0x%x]", status));
    return status;
}

static STATUS Netfront_Browser_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams)
{
    /* TODO: Map the correct error code if it is exited because of error
       Currently there no scenarios where we are exiting by ERROR, so return as
       ERROR NONE */

    if (errorCodeParams && errorCodeParams->errorCode)
    {
        *(errorCodeParams->errorCode)  = f_NetfrontBrowserErrorState;
    }
    else
    {
        NF_ERROR_DBG(("Netfront_Browser_AppMgr_ErrorCode: errorCodeParams is null"));
    }

    return OK;
}

static STATUS Netfront_Browser_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{
    STATUS status = OK;
    BOOLEAN is_logging_enabled = FALSE;

    f_NetfrontBrowserStatus = NETFRONT_BROWSER_ABORTING;

    status = NetFrontBrowser_Hide();

    /* UnRegister Netfront with App Manager as a Alarm client */
    APPMGRUnRegisterForAlarmEvent(f_netfront_alarm_client_handle);

#ifdef FEATURE_CMAF
    /*UnRegister listener from App Manager for configure keys */
    APPMGR_UnRegisterConfigureKeysListener();
#endif /* FEATURE_CMAF */

#ifdef FEATURE_OVERLAY_APP
    APPMGRPopRunHandlerList();
#endif /* FEATURE_OVERLAY_APP */

    /* Has to be called before APPMGRHideComplete */
    NetFrontNavigation_Finalize();
    NFMEM_Finalize();
    f_NetfrontBrowserStatus = NETFRONT_BROWSER_INACTIVE;

    /* Last Statement Execution for NetFront Engine Exit */
    if (Netfront_IsOverlayApp() == FALSE)
    {
        APPMGRHideComplete(appHandle, appDestroyParams);
    }
#ifdef FEATURE_OVERLAY_APP
    else
    {
        f_is_overlay_app = FALSE;
    }
#endif /* FEATURE_OVERLAY_APP */

    APPAMS_IsTransitionLoggingEnabled(&is_logging_enabled);
    if(is_logging_enabled)
    {
        /* Sending the errorcode as '0' assuming netfront has exited properly without any error */
        APPAMS_SignalShutdown(0);
    }

    NF_DBG(("Netfront_Browser_AppMgr_Hide status[0x%x]", status));
    return status;
}

static STATUS NetFront_Browser_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams)
{
    UBYTE *szURL = NULL;
    PL_OFS_START_URL_TRIGGER    *pl_trigger         = NULL;
    APPMGR_SHOW_DATA            appmgr_show_data    = {0};

    if (triggerParams)
    {
        pl_trigger  = (PL_OFS_START_URL_TRIGGER *) triggerParams->payload;

    if ((pl_trigger!=NULL) && (pl_trigger->payload_len!=0))
    {
        szURL = NetfrontMemory_Malloc(pl_trigger->payload_len);
        if(szURL != NULL)
        {
            memset(szURL, 0, pl_trigger->payload_len);
/* fetching the URI for STBS platform */
#ifdef MHDK_STBS
            APPMGRGetiAppURL(pl_trigger->tag, szURL, pl_trigger->payload_len);
#else
            APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL, pl_trigger->payload_len);
#endif /* MHDK_STBS */
            APPMGRClearApplicationStack();
            appmgr_show_data.url 			= szURL;
            appmgr_show_data.engineType 	= APPMGR_ENGINE_TYPE_LEGACY;
            appmgr_show_data.appType 		= APPMGR_CONTENT_TYPE_UNKNOWN;
            appmgr_show_data.appName 		= NULL;
            APPMGRShowApplication (appmgr_show_data);
            NetfrontMemory_Free(szURL);
        }
    }
    }
    else
    {
        NF_ERROR_DBG(("NetFront_Browser_AppMgr_HandleTrigger: triggerParams is null"));
    }

    return OK;
}

static STATUS NetFront_Browser_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams)
{
    return ERROR;
}

static void NetFrontBrowser_Initialise(void)
{
    f_NetfrontBrowserErrorState = APPMGR_ERROR_NONE;

    /* NFBE - NetFront Browser Engine */
    APPDebugRegisterCompXDebug("NFBE",&g_nfbe_comp_id);
    NF_DBG(("NetFrontBrowser_Initialise: XDebug Component ID [%d] ", g_nfbe_comp_id));
}

static char* Netfront_Browser_GetVersion(void)
{
    return(VERSION_STR __DATE__);
}

static STATUS Netfront_Browser_AppMgr_Version(UBYTE **version)
{
    if (version != NULL)
    {
        *version = (UBYTE *)Netfront_Browser_GetVersion();
    }
    return OK;
}

#ifdef FEATURE_OVERLAY_APP
/* Net front Application Engine call back for any state change notifications from App Mgr */
static STATUS Netfront_Browser_AppMgr_StateChange(APPMGR_APPLICATION_HANDLE app_handle,
                                                  APPMGR_APP_STATE prev_state,
                                                  APPMGR_APP_STATE curr_state)
{
    if(app_handle != APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        /* Application state change notifications are handled only for overlay applications */
        ApplicationManager_ApplicationStateChange(app_handle,curr_state);
#ifdef FEATURE_CMAF
        DOCVISIBILITY_ApplicationStateChange(prev_state,curr_state);
#endif/*FEATURE_CMAF*/
    }
    return OK;
}

/* Net front Application Engine call back for any message notifications from App Mgr */
static STATUS Netfront_Browser_AppMgr_Message_Notification(APPMGR_APP_MESSAGE_DATA *message_data)
{
    if(message_data != NULL)
    {
        /* Notify Application message information to application */
        ApplicationManager_ApplicationNotifyMessage(message_data);
    }
    return OK;
}

#endif /* FEATURE_OVERLAY_APP */

static STATUS Netfront_Browser_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state)
{
    if (state != NULL)
    {
        switch (f_NetfrontBrowserStatus)
        {
            case NETFRONT_BROWSER_INACTIVE:
            case NETFRONT_BROWSER_IDLE:
                *state = APPMGR_APPLICATION_STATE_IDLE;
                break;
            case NETFRONT_BROWSER_ERROR:
            case NETFRONT_BROWSER_WORKING:
            case NETFRONT_BROWSER_ABORTING:
                *state = APPMGR_APPLICATION_STATE_BUSY;
                break;
            default:
                *state = APPMGR_APPLICATION_STATE_IDLE;
                break;
        }
    }
    return OK;
}


BROWSER_STATUS NetfrontInit_GetStatus(void)
{
    return (f_NetfrontBrowserStatus);
}

/* Gets the NF Browser application Engine alarm client handle  */
ULONG Netfront_GetAlarmClientHandle(void)
{
    return f_netfront_alarm_client_handle;
}
