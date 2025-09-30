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
*  Task/Module Name    :  Event Handler
*  File Name           :  netfronteventhandler.c
*  Author              :
*
*  Description         :
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xtv1_037.h"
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
#include "apiplay.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apievent.h"
#include "apihdtv.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#include "appmgr.h"
#include "api_dvci.h"
#include "api_ieng.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "appevent.h"
#include "appmgrevent.h"
#include "player.h"
#include "memcfg.h"
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "blocked.h"
#include "parental.h"
#include "mosaic.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "pinman.h"
#include "stream.h"

#include "nfengine.h"

#include "nfcfg.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontpanel.h"
#include "netfrontkey.h"
#include "netfrontui.h"
#include "netfrontdebug.h"
#include "netfrontpeernet.h"
#include "netfrontdialog.h"
#include "nfzoomInOut.h"
#include "netfronteventhandler.h"
#include "nfplugin.h"
#include "netfronttimer.h"
#include "nfp_keyconfigurator.h"
#include "nfp_ipconfig.h"
#include "nfp_keyboard.h"
#include "nfutil.h"
#include "nfpeerhandler.h"
#include "netfrontconfig.h"
#include "nffile.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include "servicelist.h"
#endif

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_EVENTHANDLER_DBG(x)
#else
    #define NF_DBG(x)
#endif /* NF_DEBUG */

#define KEY_CODE_MASK_NONE  (0)

typedef enum _NF_ENG_MODE
{
    NF_ENG_MODE_BROWSER,
    NF_ENG_MODE_KEYBOARD,
    NF_ENG_MODE_DIALOG,
    NF_ENG_MODE_ZOOM,
    NF_ENG_MODE_MAX
} NF_ENG_MODE;

typedef STATUS (*FPTRHandler)(ULONG event, void *payload);
typedef STATUS (*FPTRStaticOperation)(ULONG mask);

static STATUS NetfrontStandbyHandler(ULONG event, void *payload);
static STATUS NetfrontDummyHandler(ULONG event, void *payload);
static STATUS NetfrontMarkerHandler(ULONG event, void *payload);
static STATUS NetFrontKeyEventHandler(ULONG event, void *payload);
static STATUS HandleCAStatusChange(ULONG event, void* payload);
static STATUS HandleSpecialKeys(ULONG event, void *payload);
static void HandleDefaultBackKey(void);
static slim_word ConvertNFCFGConfiguredDefaultKeyEvent(ULONG event);
static slim_word ConvertNonDefaultKeyEvent(ULONG event);
static slim_word ConvertDefaultKeyEvent(ULONG event);
static STATUS MapKeyEvent(ULONG event, slim_word *nf_key_code);
static slim_word GetKeyChar(slim_word keycode);
static BOOLEAN IsKeyDownState(void *payload);
static STATUS BrowserModeHandler(ULONG event, void *payload);
static void SendKeyPressEvent(slim_word key_code, slim_word key_char);
static void SendKeyReleaseEvent(slim_word key_code, slim_word key_char);
static STATUS SendKeyEvent(ULONG event, void *payload);
static NF_ENG_MODE GetNFEngineMode(void);
static BOOLEAN IsValidKeyForMode(ULONG event, NF_ENG_MODE mode);
static STATUS ModeBasedHandler(NF_ENG_MODE mode, ULONG event, void *payload);
static STATUS BrowserModeHandler(ULONG event, void *payload);
static STATUS HandleStaticKeys(ULONG event, void *payload);

static STATUS StaticOpBack(ULONG mask);
static STATUS StaticOpBackExit(ULONG mask);
static STATUS StaticOpForward(ULONG mask);
static STATUS StaticOpRefresh(ULONG mask);
static STATUS StaticOpHome(ULONG mask);
static STATUS StaticOpHelp(ULONG mask);
static STATUS StaticOpExit(ULONG mask);
static STATUS StaticOpConsume(ULONG mask);

static STATUS KeyInputHandler(ULONG event, void *payload);
static STATUS KeyInputDialogueBox(ULONG event, void *payload);
static STATUS ZoomKeyHandler(ULONG event, void *payload);

static STATUS HandleChannelChangeEvent (ULONG event, void *payload);
static STATUS HandleServiceStatus(ULONG event, void *payload);
static STATUS Netfront_HDMIEventHandler(_in_ ULONG event, _in_ void *payload);
static STATUS Netfront_SWDOWNLOAD_EventHandler(_in_ ULONG event, _in_ void* payload);

static STATUS Netfront_XtvSimHandler(_in_ ULONG event, _in_ void* payload);
static STATUS Netfront_StreamStateHandler(_in_ ULONG event, _in_ void* payload);

#ifdef FEATURE_ANIMAGIK_V3
STATUS AnimationStateChangeEventHandler(_in_ ULONG event, _in_ void *payload);
#endif /* FEATURE_ANIMAGIK_V3 */

static const EVENTHDL netfront_browser_event_handler_list[] =
{
    {EV_IR_KEY_STANDBY,                         EVENT_MASK_NONE,    NetfrontStandbyHandler},
    {EV_FP_KEY_STANDBY,                         EVENT_MASK_NONE,    NetfrontStandbyHandler},
#ifdef ENABLE_VIRTUAL_KEYPAD
    {EV_TIMER_EXPIRED,                          EVENT_MASK_NONE,    Netfront_Sms_key_TimerExpired},
#endif /*ENABLE_VIRTUAL_KEYPAD */
    {EV_KEY,                                    EV_KEY_MASK,        NetFrontKeyEventHandler},
    {EV_MARKER,                                 EVENT_MASK_NONE,    NetfrontMarkerHandler},
    {EV_CA_IVG_STATUS,                          EVENT_MASK_NONE,    NetfrontDummyHandler},
    {EV_CA_EVENT,                               EV_CA_EVENT_MSK,    HandleCAStatusChange},
    {EV_OFS_COMM_LINK_STATUS,                   EVENT_MASK_NONE,    NFPEER_NetworkStatusHandler},
    {AP_EV_MISC_SOCKET_EVENT,                   EVENT_MASK_NONE,    NetfrontPeerNet_Handler},
#ifdef ENABLE_PLUGIN_SERVICE_SELECTION
    {EV_OFS_START_URL_TRIGGER,                  EVENT_MASK_NONE,    NetfrontStartTriggerHandler},
    {EV_TICK_SECOND,                            EVENT_MASK_NONE,    NetfrontSecondTicker},
    {EV_TICK_MINUTE,                            EVENT_MASK_NONE,    NFCOOKIES_MinuteTicker},

#endif /* ENABLE_PLUGIN_SERVICE_SELECTION */
    {EV_SERVICE_STATUS,                         EVENT_MASK_NONE,    HandleServiceStatus},
#ifdef NFP_SERVICE_GROUP_ACQUISITION_ASYNC
    {EV_VOD_NODE_GROUP_ID_ACQ_STATUS,           EVENT_MASK_NONE,    CableVODEventHandler},
    {EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS,       EVENT_MASK_NONE,    CableVODEventHandler},
#endif
    {EV_HDCP_STATUS,		                    EVENT_MASK_NONE,    Netfront_HDMIEventHandler},
    {AP_EV_EPG_RESTRICTION_PARENTAL_RATING,		EVENT_MASK_NONE,    HandleCAStatusChange},
    {AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL,     EVENT_MASK_NONE,    HandleCAStatusChange},
    {EV_HDMI_DVI_HOTPLUG,                       EVENT_MASK_NONE,    Netfront_HDMIEventHandler},
    {EV_USER_CONFIRM_DOWNLOAD,                  EVENT_MASK_NONE,    Netfront_SWDOWNLOAD_EventHandler},
    {AP_EV_XCATALOG_NOTIFY_RECORD,              EVENT_MASK_NONE,    Netfront_XtvSimHandler},
    {AP_EV_XPVR_NOTIFY,                         AP_EV_XPVR_NOTIFY_MASK, Netfront_StreamStateHandler},
    {AP_EV_ITV_STATE_CHANGE,                    EVENT_MASK_NONE,    NFPeer_StateChange},
    {AP_EV_ITV_FULL_SCREEN_CHANGE,              EVENT_MASK_NONE,    NFPeer_FullScreenChange},
    {AP_EV_ITV_CHANNEL_CHANGE,                  EVENT_MASK_NONE,    HandleChannelChangeEvent},
#ifdef ENABLE_PLUGIN_IP_SUPPORT
    {AP_EV_ITV_PING_STATUS,                     EVENT_MASK_NONE,    IPCONFIG_HandlePingStatus},
   #endif /* ENABLE_PLUGIN_IP_SUPPORT */
    {EV_OFS_OBJECT_ACQUIRED,                    EV_OFS_MASK,        NFFILE_Handler},
#ifdef FEATURE_ANIMAGIK_V3
    {EV_ANIMATION_STATUS,                       EVENT_MASK_NONE,    AnimationStateChangeEventHandler},
#endif /* FEATURE_ANIMAGIK_V3 */
    {AP_EV_MISC_NAME_RESOUTION_REQUEST_STATUS_EVENT, EVENT_MASK_NONE, DNSPEER_ResolutionEventHandler},
    {EV_NONE,                                   EVENT_MASK_NONE,    NULL}
};

static NF_KEY_EVENT_MAP f_static_key_list[] = NF_STATIC_OPERATIONS;
/* Default Key Map List */
static NF_KEY_EVENT_MAP *f_default_key_map_list = NULL;
static USHORT f_default_key_map_list_size = 0;
/* Non Default Key Map List */
static NF_KEY_EVENT_MAP *f_non_default_key_map_list = NULL;
static USHORT f_non_default_key_map_list_size = 0;

static BOOLEAN f_is_default_back_handling = FALSE;
/* Key Handling List Based on Mode of the NF ADP layer */
static FPTRHandler f_ptr_key_handler[NF_ENG_MODE_MAX] = {
            BrowserModeHandler,
            KeyInputHandler,
            KeyInputDialogueBox,
            ZoomKeyHandler
            };

/* Static Menu Operation List */
static FPTRStaticOperation f_static_op_list[NF_STATIC_OP_MAX] =
    {
        StaticOpBack,
        StaticOpBackExit,
        StaticOpForward,
        StaticOpRefresh,
        StaticOpHome,
        StaticOpHelp,
        StaticOpExit,
        StaticOpConsume
    };

STATUS NetfrontEventHandler_Init(void)
{
    STATUS status = ERROR;

    NFCFG_GetDefaultKeyMapList(&f_default_key_map_list, &f_default_key_map_list_size);
    NFCFG_GetNonDefaultKeyMapList(&f_non_default_key_map_list, &f_non_default_key_map_list_size);

/* Back Key can be used for navigation back in the history of browser, if no
   history available, browser will be killed. This will be enabled on project
   need basis based on the macro ENABLE_DEFAULT_BACK_KEY_HANDLING */
#ifdef ENABLE_DEFAULT_BACK_KEY_HANDLING
    f_is_default_back_handling = TRUE;
#endif

    /* Set up the event handlers */
#ifdef FEATURE_OVERLAY_APP
        status = APPMGRPushRunHandlerList(netfront_browser_event_handler_list);
#else
        status = APPMGR_SetHandlerList((EVENTHDL *)(netfront_browser_event_handler_list));
#endif /* FEATURE_OVERLAY_APP */

    return status;
}

void NETFRONTEVENTHANDLER_DefaultKeyHandling(ULONG df_keycode)
{
    NF_ENTRY_DBG(("NETFRONTEVENTHANDLER_DefaultKeyHandling"));
    switch(df_keycode)
    {
        case SLIM_VK_BACK_SPACE:
        case SLIM_VK_CUSTOM_BACK:
        case SLIM_VK_ESCAPE:
            if((f_is_default_back_handling == TRUE) && (NetfrontPanel_IsContentPanelActive() == TRUE))
            {
                HandleDefaultBackKey();
            }
            else
            {
                NF_ERROR_DBG(("NETFRONTEVENTHANDLER_DefaultKeyHandling: Default back key is not Handled"));
            }
       default:
       break;
    }
   NF_EXIT_DBG(("NETFRONTEVENTHANDLER_DefaultKeyHandling"));
}

static STATUS HandleCAStatusChange(ULONG event, void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

#ifdef FEATURE_OVERLAY_APP
    if ((Netfront_IsOverlayApp() == TRUE) &&
        (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
    {
        status = STATUS_DEFER_DEFAULT;
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
#ifdef ENABLE_PLUGIN_CA_INFO
        status = CaInfo_CAStatusChange(event, payload);
#endif /* ENABLE_PLUGIN_CA_INFOs */

#ifdef SLIM_CONFIG_USE_HBBTV
        status = SERVICELIST_HandleCAStatusChange(event, payload);
#endif

#ifdef  ENABLE_DYNAMIC_SYS_EVENT_CONFIG
        if(event == AP_EV_EPG_RESTRICTION_PARENTAL_RATING || event == AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL)
        {
            status = SYSEVENT_SearchEventFromList(event);
        }
        else
        {
            status = SYSEVENT_SearchEventFromList(event & EV_CA_EVENT_MSK);
        }
#endif /* ENABLE_DYNAMIC_SYS_EVENT_CONFIG */
    }

    return status;
}

static STATUS NetFrontKeyEventHandler(ULONG event, void *payload)
{
    STATUS ret_status = STATUS_DEFER_DEFAULT;
    NF_ENG_MODE mode = NF_ENG_MODE_MAX;

#ifdef FEATURE_OVERLAY_APP
    if ((Netfront_IsOverlayApp() == TRUE) &&
        (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
    {
        ret_status = STATUS_DEFER_DEFAULT;
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        mode = GetNFEngineMode();
        switch (mode)
        {
            case NF_ENG_MODE_DIALOG:
            case NF_ENG_MODE_KEYBOARD:
            case NF_ENG_MODE_ZOOM:
                ret_status = ModeBasedHandler(mode, event, payload);
                break;

            case NF_ENG_MODE_BROWSER:
                ret_status = BrowserModeHandler(event, payload);
                break;

            default:
                NF_DBG(("NetFrontKeyEventHandler: Unknown Mode [%d] ", mode));
                break;
        }
    }

    return ret_status;
}

static STATUS NetfrontStandbyHandler(ULONG event, void *payload)
{
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    if (IsKeyDownState(payload) == TRUE)
    {
        if (Netfront_IsOverlayApp() == FALSE)
        {
            APISetMarkerEvent(MARKER_NETFRONT_EXIT_ALL);
        }
    }
    else
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */
    {
        /* EPG puts the box in standby only on key release (KEY_UP), so
           we are also handling for only Key release */
#ifdef FEATURE_OVERLAY_APP
        if (Netfront_IsOverlayApp() == TRUE)
        {
            /* ULive00666041 - Check if the Projects supports EPG controlled standby or not */
            if(NFCFG_IsExitOnStandby() == TRUE)
            {
                APPMGRExitOverlayApplication();
            }
        }
        else
#endif /* FEATURE_OVERLAY_APP */
        {
            APISetMarkerEvent(MARKER_NETFRONT_EXIT_ALL);
        }
    }
    return STATUS_DEFER_DEFAULT;
}


static STATUS NetfrontDummyHandler(ULONG event, void *payload)
{
    return OK;
}

static STATUS NetfrontMarkerHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_MARKER *pl = (PL_MARKER *)payload;

    if (NULL != pl)
    {
        switch (pl->marker)
        {
            case MARKER_EV_KEYBOARD_TRIGGER:
            {
                NF_DBG(("Handling the marker event MARKER_EV_KEYBOARD_TRIGGER"));
                KEYBOARD_Handler();
                status = OK;
                break;
            }

            case MARKER_NETFRONT_INITIALIZATION_FAILED:
            {
                NF_FATAL_DBG(("Handling the marker event MARKER_NETFRONT_INITIALIZATION_FAILED"));
                NetfrontEng_Exit(APPMGR_NF_EXIT);
                status = OK;
                break;
            }

            case MARKER_NETFRONT_TERMINATE_APPLICATION:
            {
                NF_FATAL_DBG(("Handling the marker event MARKER_NETFRONT_TERMINATE_APPLICATION"));
                NetfrontEng_Exit(APPMGR_NF_EXIT);
                status = OK;
                break;
            }

            case MARKER_NETFRONT_EXIT:
            {
                NF_DBG(("Handling the marker event MARKER_NETFRONT_EXIT"));
                NetfrontEng_Exit(APPMGR_NF_EXIT);
                status = OK;
                break;
            }
    		case MARKER_NETFRONT_GET_HOST_BY_NAME:
    		{
#ifdef ENABLE_PLUGIN_IP_SUPPORT
    			NF_DBG(("Handling the marker event MARKER_NETFRONT_GET_HOST_BY_NAME"));
    			IpConfig_HandleGetHostByNameRequest();
#endif /*ENABLE_PLUGIN_IP_SUPPORT*/
    		}
    		break;
    		case MARKER_NETFRONT_MEDIA_FILE_STATUS:
    			NF_DBG(("Handling the marker event MARKER_NETFRONT_FILE_STATUS"));
    			NfpMediaFactory_HandelMarkerEvent();
    			status = OK;
    		break;

    		case MARKER_NETFRONT_URL_LAUNCH_TRIGGER:
    		{
#ifdef ENABLE_PLUGIN_SERVICE_SELECTION
                 NF_DBG(("Handling the marker event MARKER_NETFRONT_URL_LAUNCH_TRIGGER"));
    		     SERVICES_LaunchTriggerURL();
    		     status = OK;
#endif/* ENABLE_PLUGIN_SERVICE_SELECTION */
            }
    		break;

            case MARKER_NETFRONT_EXIT_ALL:
    		{
    		    NetfrontEng_Exit(APPMGR_EXIT_ALL);
    		}
    		    break;

            case MARKER_NETFRONT_CANVAS_STATE_CHANGE:
            {
                CANVAS_SendStateChangeEvent();
                status = OK;
            }
            break;

#ifdef FEATURE_ANIMAGIK_V3
            case MARKER_NETFRONT_ANIMATION_STATE_CHANGE:
            {
                ANIMAGIK_SendStateChangeEvent();
                status = OK;
            }
            break;
#endif /* FEATURE_ANIMAGIK_V3 */

#ifdef FEATURE_CMAF
            case MARKER_NETFRONT_WEBINTENT_ON_INTENT:
            {
                WEBINTENT_OnIntentEvent();
                status = OK;
            }
            break;
#endif /* FEATURE_CMAF */

            default:
                break;
        }
    }
    else
    {
        NF_FATAL_DBG(("NetfrontMarkerHandler: pl is NULL"));
    }

    return status;
}

STATUS StaticOpBack(ULONG mask)
{
    if (GetNFEngineMode() == NF_ENG_MODE_BROWSER)
    {
        NF_ENGINE_API_Panel_gotoBackForw(NetfrontPanel_GetContentPanel(), -1);
    }
    return OK;
}

static STATUS StaticOpBackExit(ULONG mask)
{
    if (GetNFEngineMode() == NF_ENG_MODE_BROWSER)
    {
        if (NF_ENGINE_API_Panel_canBackForw(f_hezpanel, -1) == slim_false)
        {
            NetfrontEng_Exit(APPMGR_NF_EXIT);
        }
        else
        {
            NF_ENGINE_API_Panel_gotoBackForw(f_hezpanel, -1);
        }
    }
    return OK;
}

static STATUS StaticOpForward(ULONG mask)
{
    if (GetNFEngineMode() == NF_ENG_MODE_BROWSER)
    {
        NF_ENGINE_API_Panel_gotoBackForw(NetfrontPanel_GetContentPanel(), 1);
    }
    return OK;
}

static STATUS StaticOpRefresh(ULONG mask)
{
    if (GetNFEngineMode() == NF_ENG_MODE_BROWSER)
    {
        if (NFUTIL_IsErrorPageDisplayed() == TRUE)
        {
            NetFrontEng_LaunchErrorPageTriggerURL();
        }
        else
        {
            /* Normal Browser Page (User browsed) */
        NF_ENGINE_API_Panel_reload(NetfrontPanel_GetContentPanel(), mask);
    }
    }
    return OK;
}

static STATUS StaticOpHome(ULONG mask)
{
    if (GetNFEngineMode() == NF_ENG_MODE_BROWSER)
    {
        NetfrontEng_SetHomePage(NetfrontPanel_GetContentPanel());
    }
    return OK;
}

static STATUS StaticOpHelp(ULONG mask)
{
    if (GetNFEngineMode() == NF_ENG_MODE_BROWSER)
    {
#ifdef NF_HELP_PAGE_URL
        /* Launch Help Page */
        NF_ENGINE_API_Panel_setLocation(NetfrontPanel_GetContentPanel(), NF_HELP_PAGE_URL);
#endif
    }
    return OK;
}

static STATUS StaticOpExit(ULONG mask)
{
    NetfrontEng_Exit(APPMGR_NF_EXIT);
    return OK;
}

static STATUS StaticOpConsume(ULONG mask)
{
    return OK;
}

static STATUS HandleStaticKeys(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    ULONG menu_list_count = 0;
    ULONG menu_list_idx = 0;
    ULONG op_code = 0;
    ULONG mask = 0;

    menu_list_count = sizeof(f_static_key_list) / sizeof(NF_KEY_EVENT_MAP);
    for (menu_list_idx = 0; menu_list_idx < menu_list_count; menu_list_idx++)
    {
        if (event == f_static_key_list[menu_list_idx].event)
        {
            op_code = f_static_key_list[menu_list_idx].code;
            mask = f_static_key_list[menu_list_idx].mask;
            if ((IsKeyDownState(payload) == TRUE) &&
                (f_static_op_list[op_code] != NULL))
            {
                f_static_op_list[op_code](mask);
            }
            status= OK;
            break;
        }
    }
    return status;
}

static STATUS HandleSpecialKeys(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    if(NetfrontPanel_IsContentPanelActive())
    {
        status = HandleStaticKeys(event, payload);
    }

#ifdef ENABLE_MENU_PANEL
    if (event == EV_IR_KEY_YELLOW)
    {
        if (IsKeyDownState(payload) == TRUE)
        {
            if (NetfrontPanel_IsMenuDisplayed() == FALSE)
            {
                NetfrontPanel_ShowBrowserMenu();
            }
            else
            {
                NetfrontPanel_HideBrowserMenu();
            }
        }
        status = OK;
        break;
    }
#endif /* ENABLE_MENU_PANEL */

    return status;
}

static void HandleDefaultBackKey(void)
{
    if((NFUTIL_IsErrorPageDisplayed() == TRUE) && (NETFRONTEZBCALLBACK_GetLaunchUrlFlag() == TRUE))
    {
        APISetMarkerEvent(MARKER_NETFRONT_EXIT);
    }
    else if (NetfrontPanel_IsMenuDisplayed() == TRUE)
    {
        NetfrontPanel_HideBrowserMenu();
    }
    else if (NF_ENGINE_API_Panel_canBackForw(f_hezpanel, -1) == slim_false)
    {
        NF_DBG(("HandleDefaultBackKey: No History Entry to go back - Browser Exits!!!!"));
        APISetMarkerEvent(MARKER_NETFRONT_EXIT);
    }
    else
    {
        NF_ENGINE_API_Panel_abort(f_hezpanel);
        NF_ENGINE_API_Panel_gotoBackForw(f_hezpanel, -1);
    }
}

static void SendKeyPressEvent(slim_word key_code, slim_word key_char)
{
    if (NULL != NetfrontEng_getEZFront())
    {
        NF_ENGINE_API_Front_onKeyPress(NetfrontEng_getEZFront(), key_code, key_char, KEY_CODE_MASK_NONE);
    }
    else
    {
        NF_FATAL_DBG(("SendKeyPressEvent: onKeyPress is not processed due to NF Initialization fail"));
    }
}

static void SendKeyReleaseEvent(slim_word key_code, slim_word key_char)
{
    if (NULL != NetfrontEng_getEZFront())
    {
        NF_ENGINE_API_Front_onKeyRelease(NetfrontEng_getEZFront(), key_code, key_char);
    }
    else
    {
        NF_FATAL_DBG(("SendKeyReleaseEvent: onKeyRelease is not processed due to NF Initialization fail"));
    }
}

static STATUS SendKeyEvent(ULONG event, void *payload)
{
    STATUS          ret_status = STATUS_DEFER_DEFAULT;
    slim_word       keycode = SLIM_VK_UNDEFINED;
    slim_word       keychar = SLIM_CHAR_UNDEFINED;
    BOOLEAN         is_key_enabled = TRUE;
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    APPMGR_KEY_PAYLOAD *key_payload = (APPMGR_KEY_PAYLOAD*)payload;
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

    ret_status = MapKeyEvent(event, &keycode);
    if ( ret_status == OK && keycode != SLIM_VK_UNDEFINED)
    {
        keychar = GetKeyChar(keycode);
    }
    NF_DBG(("SendKeyEvent: event[0x%x] - keycode[0x%x] keychar[%d]",
        event, keycode, keychar));

#ifdef PATCH_IGNORE_KEYS_ON_LOADING
    if(NetfrontEng_GetPageLoadingStatus() == TRUE)
    {
        is_key_enabled = FALSE;
    }
#endif /*PATCH_IGNORE_KEYS_ON_LOADING*/

#ifdef MEMORY_TEST
    if (IsKeyDownState(payload) == TRUE)
    {
        NFMEM_Stats(TRUE);
    }
#endif /* MEMORY_TEST */


    /* TODO: AppMgr Event consumes all the key UPs if the application type is
       ITV, so if NetFront is started in individual application mode instead
       of overlay mode, it will not receive the key UPs. It requires AppMgr
       changes before implementing the changes - So for now take descision by
       Overlay mode */
    if ((ret_status == OK) && (is_key_enabled == TRUE))
    {
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
        if ((Netfront_IsOverlayApp() == TRUE) && (key_payload != NULL))
        {
            if (key_payload->state == KEY_DOWN)
            {
                SendKeyPressEvent(keycode, keychar);
            }
            else
            {
                SendKeyReleaseEvent(keycode, keychar);
            }
        }
        else
        {
            /* Non Overlay Mode, key UP will not be recieved */
            SendKeyPressEvent(keycode, keychar);
            SendKeyReleaseEvent(keycode, keychar);
        }
#else /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

        SendKeyPressEvent(keycode, keychar);
        SendKeyReleaseEvent(keycode, keychar);

#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */
    }

    return ret_status;
}

static BOOLEAN IsKeyDownState(void *payload)
{
    BOOLEAN is_down_key = TRUE;
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    APPMGR_KEY_PAYLOAD *key_payload = NULL;
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    key_payload = (APPMGR_KEY_PAYLOAD*)payload;
    if (key_payload != NULL)
    {
        if (key_payload->state == KEY_DOWN)
        {
            is_down_key = TRUE;
        }
        else
        {
            is_down_key = FALSE;
        }
    }
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

    return is_down_key;
}

static NF_ENG_MODE GetNFEngineMode(void)
{
    NF_ENG_MODE mode = NF_ENG_MODE_MAX;

#ifdef ENABLE_CONTEXTUAL_ZOOM
    if (GetBrowserZoomEnable() == TRUE)
    {
        mode= NF_ENG_MODE_ZOOM;
    }
    else
#endif
    if (KEYINPUT_IsInTextEditorMode() == TRUE)
    {
        mode = NF_ENG_MODE_KEYBOARD;
    }
#ifdef ENABLE_DIALOG_BOX
    else if (NetfrontDialog_IsInDialogBoxMode() == TRUE)
    {
        mode = NF_ENG_MODE_DIALOG;
    }
#endif /*ENABLE_DIALOG_BOX*/
    else
    {
        mode = NF_ENG_MODE_BROWSER;
    }

    return mode;
}

static BOOLEAN IsValidKeyForMode(ULONG event, NF_ENG_MODE mode)
{
    BOOLEAN valid_key_for_mode = FALSE;

    /* This list contains the default key which aer used in keyboard, dialog
       box and zoom mode - If any extra keys has to be handled specific to
       a mode, it has to be added in this list */

    switch (event)
    {
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:
        case EV_IR_KEY_CANCEL:
        case EV_FP_KEY_CANCEL:
        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:
        case EV_IR_KEY_RIGHT:
        case EV_FP_KEY_RIGHT:
        case EV_IR_KEY_UP:
        case EV_FP_KEY_UP:
        case EV_IR_KEY_DOWN:
        case EV_FP_KEY_DOWN:
        case EV_IR_KEY_ONE:
        case EV_IR_KEY_TWO:
        case EV_IR_KEY_THREE:
        case EV_IR_KEY_FOUR:
        case EV_IR_KEY_FIVE:
        case EV_IR_KEY_SIX:
        case EV_IR_KEY_SEVEN:
        case EV_IR_KEY_EIGHT:
        case EV_IR_KEY_NINE:
        case EV_IR_KEY_ZERO:
            if ((mode == NF_ENG_MODE_KEYBOARD) ||
                (mode == NF_ENG_MODE_DIALOG) ||
                (mode == NF_ENG_MODE_ZOOM))
            {
                valid_key_for_mode = TRUE;
            }
            break;

        default:
            break;
    }

    return valid_key_for_mode;
}

static STATUS ModeBasedHandler(NF_ENG_MODE mode, ULONG event, void *payload)
{
    STATUS ret_status = STATUS_DEFER_DEFAULT;
    APPMGR_KEY_PAYLOAD *key_payload = NULL;

    key_payload = (APPMGR_KEY_PAYLOAD*)payload;
    if ((IsValidKeyForMode(event, mode) == TRUE) &&
        (f_ptr_key_handler[mode] != NULL))
    {
        if (IsKeyDownState(payload) == TRUE)
        {
            f_ptr_key_handler[mode](event, payload);
        }
        /* All the mode based keys will be consumed by default */
        ret_status = OK;
    }
    else
    {
        if (HandleStaticKeys(event, payload) == OK)
        {
            ret_status = OK;
        }
    }
    return ret_status;
}

static STATUS BrowserModeHandler(ULONG event, void *payload)
{
    STATUS ret_status = STATUS_DEFER_DEFAULT;

    if (HandleSpecialKeys(event, payload) == OK)
    {
        ret_status = OK;
    }
    else
    {
        /* Map & Send Event to NetFront Engine */
        ret_status = SendKeyEvent(event, payload);
    }
    return ret_status;
}


static slim_word ConvertNFCFGConfiguredDefaultKeyEvent(ULONG event)
{
    slim_word nf_key_code = SLIM_VK_UNDEFINED;
    USHORT list_idx = 0;

    for (list_idx = 0; list_idx < f_default_key_map_list_size; list_idx++)
    {
        if (f_default_key_map_list[list_idx].event == event)
        {
            nf_key_code = f_default_key_map_list[list_idx].code;
            break;
        }
    }
    return nf_key_code;
}



static slim_word ConvertNonDefaultKeyEvent(ULONG event)
{
    slim_word nf_key_code = SLIM_VK_UNDEFINED;
    USHORT list_idx = 0;

    for (list_idx = 0; list_idx < f_non_default_key_map_list_size; list_idx++)
    {
        if (f_non_default_key_map_list[list_idx].event == event)
        {
            nf_key_code = f_non_default_key_map_list[list_idx].code;
            break;
        }
    }
    return nf_key_code;
}

static STATUS MapKeyEvent(ULONG event, slim_word *nf_key_code)
{
    STATUS ret_status = STATUS_DEFER_DEFAULT;
    BOOLEAN is_consume = FALSE;
    BOOLEAN is_non_default_key = FALSE;

    /* Default Key List - Consumed by Default by the NetFront, Application can
    	override the key list with custom list via plugin
    Non-Default Key List - Not consumed until the application explicitly
   		registers for the key to be consumed
	*/
	/* Priority given to NonDefaultKeyEvent list first, so applicxation has
   	 	to register all the keys which it wants to handle
   	if key is not registeresd in NON default then only it searches in
   		defaultkey list
	*/
	*nf_key_code = ConvertNonDefaultKeyEvent(event);
	if (*nf_key_code == SLIM_VK_UNDEFINED)
    {
    	*nf_key_code = ConvertDefaultKeyEvent(event);
    }
    else
    {
    	is_non_default_key = TRUE;
    }
    if (*nf_key_code != SLIM_VK_UNDEFINED)
    {
        is_consume = KeyConfigurator_SearchKeyFromList(*nf_key_code, is_non_default_key);
    	ret_status = (is_consume == TRUE) ? OK:STATUS_DEFER_DEFAULT;
    }
    NF_DBG(("MapKeyEvent: ret_status:%d *nf_key_code: %x",ret_status,*nf_key_code));
    return ret_status;
}


static slim_word ConvertDefaultKeyEvent(ULONG event)
{
    slim_word nf_key_code = SLIM_VK_UNDEFINED;

    switch (event)
    {
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:          nf_key_code = SLIM_VK_ENTER;        break;

/* Removed: Default configuration will be available in netfrontconfig.h if not
   overridden in nfcfg_project.h via macro NF_CUSTOM_KEY_EVENT_MAP. If
   overridden, CANCEL key has to be mapped explicity by nfcfg_project. This is
   done since some project requires to map it to escape and some projects need
   it to map to back space.
        case EV_IR_KEY_CANCEL:
        case EV_FP_KEY_CANCEL:          nf_key_code = SLIM_VK_ESCAPE ;       break;
*/
        case EV_IR_KEY_UP:
        case EV_FP_KEY_UP:              nf_key_code = SLIM_VK_UP;           break;
        case EV_IR_KEY_DOWN:
        case EV_FP_KEY_DOWN:            nf_key_code = SLIM_VK_DOWN;         break;
        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:            nf_key_code = SLIM_VK_LEFT;         break;
        case EV_IR_KEY_RIGHT:
        case EV_FP_KEY_RIGHT:           nf_key_code = SLIM_VK_RIGHT;        break;
        case EV_IR_KEY_ZERO:
        case EV_FP_KEY_ZERO:            nf_key_code = SLIM_VK_0;            break;
        case EV_IR_KEY_ONE:
        case EV_FP_KEY_ONE:             nf_key_code = SLIM_VK_1;            break;
        case EV_IR_KEY_TWO:
        case EV_FP_KEY_TWO:             nf_key_code = SLIM_VK_2;            break;
        case EV_IR_KEY_THREE:
        case EV_FP_KEY_THREE:           nf_key_code = SLIM_VK_3;            break;
        case EV_IR_KEY_FOUR:
        case EV_FP_KEY_FOUR:            nf_key_code = SLIM_VK_4;            break;
        case EV_IR_KEY_FIVE:
        case EV_FP_KEY_FIVE:            nf_key_code = SLIM_VK_5;            break;
        case EV_IR_KEY_SIX:
        case EV_FP_KEY_SIX:             nf_key_code = SLIM_VK_6;            break;
        case EV_IR_KEY_SEVEN:
        case EV_FP_KEY_SEVEN:           nf_key_code = SLIM_VK_7;            break;
        case EV_IR_KEY_EIGHT:
        case EV_FP_KEY_EIGHT:           nf_key_code = SLIM_VK_8;            break;
        case EV_IR_KEY_NINE:
        case EV_FP_KEY_NINE:            nf_key_code = SLIM_VK_9;            break;

        default:
            nf_key_code = ConvertNFCFGConfiguredDefaultKeyEvent(event);
            break;
    }

    NF_DBG(("ConvertKeyEvent: event = 0x%x keycode = 0x%x ", event, nf_key_code));
    return nf_key_code;
}


/* NOTES ON KEY MAPPING
   --------------------
   keycode - Actual key value of the key pressed
   keychar - ASCII value of the key pressed
   Example:
   Pressing 'a' the values will be keycode = 65 & keychar = 97 ('a'- ASCII code)
   Pressing 'A' the values will be keycode = 65 & keychar = 65 ('A'- ASCII code)
    The keycode value always gives actual key value where as keychar will give
    the ASCII value based on CAP LOCK and SHIFT key.

   onkeyup & onkeydown - Received for all key events
   onkeypress - Received for only alpha-numeric key for which the ASCII code
     is defined, it includes SELECT also as it has ASCII value

   Since STB remote does not have alphabetic keys, we are not mapping any of
   those keys.
*/
static slim_word GetKeyChar(slim_word keycode)
{
    slim_word nf_key_char = SLIM_CHAR_UNDEFINED;

    switch (keycode)
    {
        case SLIM_VK_ENTER:             nf_key_char = '\n';                 break;
        case SLIM_VK_0:                 nf_key_char = '0';                  break;
        case SLIM_VK_1:                 nf_key_char = '1';                  break;
        case SLIM_VK_2:                 nf_key_char = '2';                  break;
        case SLIM_VK_3:                 nf_key_char = '3';                  break;
        case SLIM_VK_4:                 nf_key_char = '4';                  break;
        case SLIM_VK_5:                 nf_key_char = '5';                  break;
        case SLIM_VK_6:                 nf_key_char = '6';                  break;
        case SLIM_VK_7:                 nf_key_char = '7';                  break;
        case SLIM_VK_8:                 nf_key_char = '8';                  break;
        case SLIM_VK_9:                 nf_key_char = '9';                  break;
        default:
            break;
    }
    return nf_key_char;
}


/* Need to decide on the location the below mentioned APIs
   after finializing the appraoch for muti-browser and FUSION requirements */
#define MSG_MAX_LENGHT (256)

#ifdef ENABLE_TEXT_INPUT_VIA_KEYPAD
slim_bool EZPlus_texteditorproc(NF_ENGINE_DATA_TYPE_EFront self, void* arg, NF_ENGINE_DATA_TYPE_EFepParam *in_param)
{
    BOOLEAN pwd = FALSE;
    slim_char bufmsg[MSG_MAX_LENGHT] ;
    slim_int  buf_len = MSG_MAX_LENGHT;
    TBrowserWindow* browser_window = NF_ENGINE_API_Panel_getBrowserWindow(f_hezpanel);
	slim_bool ret = slim_true;

	KEYINPUT_SetTextEditorMode(slim_true);

    if (browser_window != NULL)
    {
        TPWSContext * tPwscontext = browser_window->fPlateWindowContext;
        if(tPwscontext != NULL)
        {
            TAWSControlInfo out_info = {0};
            TPLPlate* focused_target = TPL_GetFocusedTarget((TPL *)tPwscontext->fImplementation);
            KEYINPUT_SetTextEditorArg(focused_target);
            TPLPlate_GetControlInfo(focused_target, &out_info);
            if(out_info.fInputType == 1) /*1 is value of password feild see the depot.h SLIM_PAGEINPUT_PASSWORD*/
            {
              pwd = TRUE;
            }
        }
    }
    memset(bufmsg, 0, buf_len);
    NF_ENGINE_API_Front_textEditorGetText(self,KEYINPUT_GetTextEditorArg(), bufmsg, &buf_len);
    if(bufmsg[0] == '\0')
      buf_len = 0;
    Handle_Netfront_key_input(FALSE,pwd,bufmsg,buf_len);

    return ret;
}

#endif /* end of ENABLE_TEXT_INPUT_VIA_KEYPAD*/

void CompleteTextEditor(slim_char *buffer,slim_int len, BOOLEAN selectButton)
{
    if (NULL != NetfrontEng_getEZFront())
    {
        KEYINPUT_SetTextEditorMode(slim_false);
        NF_ENGINE_API_Front_textEditorSetText(NetfrontEng_getEZFront(), KEYINPUT_GetTextEditorArg(), buffer, len);
        NF_ENGINE_API_Front_completeTextInput(NetfrontEng_getEZFront());
    }
    else
    {
        NF_FATAL_DBG(("CompleteTextEditor: Text is unable to update due to NF Initialization fail"));
    }
}

static STATUS KeyInputHandler(ULONG event, void *payload)
{
    STATUS ret = STATUS_DEFER_DEFAULT;
#ifdef ENABLE_VIRTUAL_KEYPAD
	ret = NetfrontKeyInput_Handler(event, payload);
#endif /*ENABLE_VIRTUAL_KEYPAD*/
	return ret;
}

static STATUS KeyInputDialogueBox(ULONG event, void *payload)
{
    STATUS ret = STATUS_DEFER_DEFAULT;
#ifdef ENABLE_DIALOG_BOX
		ret = NetfrontKeyInputDialogueBox(event, payload);
#endif /*ENABLE_DIALOG_BOX*/
	return ret;
}


static STATUS ZoomKeyHandler(ULONG event, void *payload)
{
    STATUS ret = STATUS_DEFER_DEFAULT;
#ifdef ENABLE_CONTEXTUAL_ZOOM
	ret = ZoomInOutKeyHandler(event, payload);
#endif /*ENABLE_CONTEXTUAL_ZOOM*/
	return ret;
}




static STATUS Netfront_HDMIEventHandler(_in_ ULONG event, _in_ void *payload)
{
  STATUS status = STATUS_DEFER_DEFAULT;
#ifdef FEATURE_OVERLAY_APP
  if ((Netfront_IsOverlayApp() == TRUE) &&
	  (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
  {
	  status = STATUS_DEFER_DEFAULT;
  }
  else
#endif /* FEATURE_OVERLAY_APP */
 {
  	#ifdef ENABLE_DYNAMIC_SYS_EVENT_CONFIG
    	status = SYSEVENT_SearchEventFromList(event);
  	#endif /*ENABLE_DYNAMIC_SYS_EVENT_CONFIG*/
  }
  return status;

}

static STATUS Netfront_SWDOWNLOAD_EventHandler(_in_ ULONG event, _in_ void* payload)
{
	STATUS status = STATUS_DEFER_DEFAULT;
#ifdef FEATURE_OVERLAY_APP
    if ((Netfront_IsOverlayApp() == TRUE) &&
	   (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
    {
	   status = STATUS_DEFER_DEFAULT;
    }
  else
#endif /* FEATURE_OVERLAY_APP */
  {

	#ifdef ENABLE_DYNAMIC_SYS_EVENT_CONFIG
		status = SYSEVENT_SearchEventFromList(event);
	#endif /*ENABLE_DYNAMIC_SYS_EVENT_CONFIG*/
  }
	return status;
}
static STATUS Netfront_XtvSimHandler(_in_ ULONG event, _in_ void* payload)
{

	STATUS status = STATUS_DEFER_DEFAULT;
#ifdef FEATURE_OVERLAY_APP
	if ((Netfront_IsOverlayApp() == TRUE) &&
	   (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
	{
	   status = STATUS_DEFER_DEFAULT;
	}
  else
#endif /* FEATURE_OVERLAY_APP */
	  {

	#ifdef ENABLE_DYNAMIC_SYS_EVENT_CONFIG
			status = SYSEVENT_SearchEventFromList(event);
	#endif /*ENABLE_DYNAMIC_SYS_EVENT_CONFIG*/
	  }

	return status;

}

static STATUS Netfront_StreamStateHandler(_in_ ULONG event, _in_ void* payload)
{
	STATUS status = STATUS_DEFER_DEFAULT;
	XNOTIFY_PAYLOAD *params = NULL;

    if(payload != NULL)
    {
        params = (XNOTIFY_PAYLOAD *)payload;
	    NF_DBG(("Netfront_StreamStateHandler: event[0x%x], params->reason[%d]", event, params->reason));
    	switch (params->reason)
    	{
    		case E_XPVR_NOTIFY_START_LIVE:
			case E_XPVR_NOTIFY_STOP_LIVE:
    		case E_XPVR_NOTIFY_START_PLAY:
    		case E_XPVR_NOTIFY_STOP_PLAY:
#ifdef FEATURE_OVERLAY_APP
	    NF_DBG(("Netfront_StreamStateHandler: APPMGRGetOverlayAppState[%d]", APPMGRGetOverlayAppState()));
        	    if ((Netfront_IsOverlayApp() == TRUE) &&
        		   (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
        	    {
        		   status = STATUS_DEFER_DEFAULT;
        	    }
    		    else
#endif /* FEATURE_OVERLAY_APP */
    		    {

#ifdef ENABLE_DYNAMIC_SYS_EVENT_CONFIG
    				status = SYSEVENT_SearchEventFromList(SYS_EVENT_STREAM_STATE);
#endif /*ENABLE_DYNAMIC_SYS_EVENT_CONFIG*/
    		    }
                break;

    		default:
    			break;
    	}
    }
    else
    {
        NF_DBG(("Netfront_StreamStateHandler: Payload is NULL"));
    }
    NF_DBG(("Netfront_StreamStateHandler: Status[0x%x]", status));
    return status;
}

static STATUS HandleChannelChangeEvent (ULONG event, void *payload)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    STATUS status = STATUS_DEFER_DEFAULT;

    status = SERVICELIST_HandleChannelChange(event, payload);
#endif

    return OK;
}

static STATUS HandleServiceStatus(ULONG event, void *payload)
{
    STREAM_TYPE stream_type       = STREAM_TYPE_NONE;
    XCONNECTION decoder_xconn     = XCONNECTION_INVALID,
                payload_xconn     = XCONNECTION_INVALID,
                null_xconn        = XCONNECTION_INVALID;
    XSTATUS     xstatus           = XSTATUS_ERROR;
    STATUS      event_status      = STATUS_DEFER_DEFAULT,
                null_xconn_status = ERROR;
    BOOLEAN     is_valid_event    = FALSE;

#ifdef FEATURE_OVERLAY_APP
    if ((TRUE == Netfront_IsOverlayApp())
        && (APPMGR_APP_STATE_ACTIVE_FOCUSSED != APPMGRGetOverlayAppState()))
    {
        NF_DBG(("HandleServiceStatus: Overlay app is not in ACTIVE_FOCUSSED state"));
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        if (NULL != payload)
        {
            xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&decoder_xconn, &stream_type);

            if (XSTATUS_OK == xstatus)
            {
                payload_xconn     = (XCONNECTION)((APPMGR_SERVICE_STATUS *)payload)->xConnection;
                null_xconn_status = APIGetXConnectionByType(&null_xconn, XCONNTYPE_NULL_CONSUMER);

                NF_DBG(("HandleServiceStatus: stream_type[%d] decoder_xconn[%ld] payload_xconn[%ld] "
                    "null_xconn_status[%d] null_xconn[%ld]", stream_type, decoder_xconn,
                    payload_xconn, null_xconn_status, null_xconn));

                if (((STREAM_TYPE_LIVE == stream_type) && (decoder_xconn == payload_xconn))
                    || ((OK == null_xconn_status) && (STREAM_TYPE_NONE == stream_type) && (null_xconn == payload_xconn)))
                {
                    is_valid_event = TRUE;
                }
            }
            else
            {
                NF_ERROR_DBG(("HandleServiceStatus: ENGAPIStreamStateGetCurrentDecoderInfo "
                    "failed, xstatus[%d]", xstatus));
            }

            NF_DBG(("HandleServiceStatus: is_valid_event[%d]", is_valid_event));

            if (TRUE == is_valid_event)
            {
#ifdef SLIM_CONFIG_USE_HBBTV
                event_status = SERVICELIST_HandleServiceStatus(event, payload);
#endif /* SLIM_CONFIG_USE_HBBTV */

#ifdef ENABLE_PLUGIN_SERVICE_SELECTION
                if (OK != event_status)
                {
                    event_status = SERVICES_HandleServiceStatus(event, payload);
                }
#endif /* ENABLE_PLUGIN_SERVICE_SELECTION */
            }

#ifdef ENABLE_DYNAMIC_SYS_EVENT_CONFIG
            event_status = SYSEVENT_SearchEventFromList(event);
#endif /* ENABLE_DYNAMIC_SYS_EVENT_CONFIG */
        }
        else
        {
            NF_ERROR_DBG(("HandleServiceStatus: payload is NULL"));
        }
    }

    NF_DBG(("HandleServiceStatus: event_status[%d]", event_status));
    return event_status;
}

#ifdef FEATURE_ANIMAGIK_V3
STATUS AnimationStateChangeEventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    if (NULL != payload)
    {
        status = ANIMAGIK_StateChangeEventHandler(payload);
    }
    else
    {
        NF_ERROR_DBG(("AnimationStateChangeEventHandler: payload is NULL"));
    }

    return(status);
}
#endif /* FEATURE_ANIMAGIK_V3 */

