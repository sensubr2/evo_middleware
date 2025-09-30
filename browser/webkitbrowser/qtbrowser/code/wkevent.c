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
*  File Name           :  wkevent.c
*  Author              :
*
*  Description         :
*
******************************************************************************/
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
#ifdef FEATURE_HID_SUPPORT
#include "apidev.h"
#endif
#include "apiplay.h"
#include "apitype.h"
#include "apigfx.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apioig.h"
#include "apievent.h"
#include "apiprov.h"
#include "apierror.h"
#include "apicagen.h"

#include "ucos.h"
#include <pthread.h>

#include "appmgr.h"
#include "appmgrevent.h"
#include "api_dvci.h"

#include "appevent.h"

#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
#include "msl_legacy_event.h"
#endif

#include "wkcfg.h"
#include "qtbrowser.h"
#include "wkcommon.h"
#include "wkengine.h"
#include "wkglue.h"
#include "EvoFile.h"
#include "wkdebug.h"
#include "wkmutex.h"
#include "wkevent.h"

#define WK_DBG(x) WK_EVENT_DBG(x)

#define EV_SVM_MASK_    0xFFFFFF00UL

/* Event Callbacks Entry Functions */
static STATUS keyEventHandler(ULONG event, void *payload);
static STATUS markerEventHandler(ULONG event, void *payload);
static STATUS caStatusHandler(ULONG event, void *payload);
static STATUS cardStatusHandler(ULONG event, void *payload);
static STATUS pingStatusHandler(ULONG event, void *payload);
static STATUS networkStatusHandler(ULONG event, void *payload);
static STATUS cableVodEventHandler(ULONG event, void *payload);
static STATUS globalEventHandler(ULONG event, void *payload);
static STATUS globalEventHandlerImpl(ULONG event, void* payload, BOOLEAN isMainHandler);
static STATUS svmHandler(ULONG event, void *payload);
static STATUS startUrlTriggerHandler(ULONG event, void *payload);
static STATUS secondTickerHandler(ULONG event, void *payload);
#ifdef FEATURE_HID_SUPPORT
static STATUS pnpHandler(ULONG event, void *payload);
#endif

/* Local Functions */
static BOOLEAN isValidState(void);
static void wkExit(BOOLEAN isExitAll);
static STATUS serviceStatus(ULONG event, void *payload);

#ifdef ENABLE_MULTI_PROCESS
/* Sync Event Callbacks Entry Functions */
static STATUS keyEventSyncHandler(ULONG event, void *payload);
static STATUS markerEventSyncHandler(ULONG event, void *payload);
static STATUS globalEventSyncHandler(ULONG event, void *payload);
static STATUS caStatusSyncHandler(ULONG event, void *payload);
static STATUS cardStatusSyncHandler(ULONG event, void *payload);
static STATUS networkStatusSyncHandler(ULONG event, void *payload);
static STATUS svmSyncHandler(ULONG event, void *payload);
static STATUS startUrlTriggerSyncHandler(ULONG event, void *payload);
static STATUS secondTickerSyncHandler(ULONG event, void *payload);
#ifdef FEATURE_HID_SUPPORT
static STATUS pnpSyncHandler(ULONG event, void *payload);
#endif

/* Local Functions */
static STATUS serviceStatusSync(ULONG event);

/* List of Events which needs to be handled only by Adaptation layer */
static const EVENTHDL f_wk_main_handler[] =
{
    {EV_SYSTEM,                                 EV_SYSTEM,          globalEventHandler,   globalEventSyncHandler},
    {EV_NONE,                                   EVENT_MASK_NONE,    NULL,                 NULL}
};

/* List of Events which needs to be handled by Global Event handler and Adaptation layer */
static const EVENTHDL f_wk_handler_list[] =
{
    {EV_KEY,                                    EV_KEY_MASK,        keyEventHandler,        keyEventSyncHandler},
    {EV_MARKER,                                 EVENT_MASK_NONE,    markerEventHandler,     markerEventSyncHandler},
    {EV_SERVICE_MONITOR,                        EV_SVM_MASK_,       svmHandler,             svmSyncHandler},
    {EV_CA_EVENT_VIEWING_STATUS,                EV_CA_EVENT_MSK,    caStatusHandler,        caStatusSyncHandler},
    {AP_EV_EPG_RESTRICTION_PARENTAL_RATING,     EVENT_MASK_NONE,    caStatusHandler,        caStatusSyncHandler},
    {AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL,     EVENT_MASK_NONE,    caStatusHandler,        caStatusSyncHandler},
    {EV_CA_CARD_STATUS,                         EVENT_MASK_NONE,    cardStatusHandler,      cardStatusSyncHandler},
    {EV_OFS_COMM_LINK_STATUS,                   EVENT_MASK_NONE,    networkStatusHandler,   networkStatusSyncHandler},
#if 0
    {EV_VOD_NODE_GROUP_ID_ACQ_STATUS,           EVENT_MASK_NONE,    cableVodEventHandler,   networkStatusSyncHandler},
    {EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS,       EVENT_MASK_NONE,    cableVodEventHandler,   networkStatusSyncHandler},
#endif
    {EV_OFS_START_URL_TRIGGER,                  EVENT_MASK_NONE,    startUrlTriggerHandler, startUrlTriggerSyncHandler},
    {EV_TICK_SECOND,                            EVENT_MASK_NONE,    secondTickerHandler,    secondTickerSyncHandler},
#ifdef FEATURE_HID_SUPPORT
    {EV_PNP_DEVICE,                             EV_PNP_DEVICE_MASK, pnpHandler,             pnpSyncHandler},
#endif
    {EV_NONE,                                   EVENT_MASK_NONE,    NULL,                   NULL}
};
#else

/* List of Events which needs to be handled only by Adaptation layer */
static const EVENTHDL f_wk_main_handler[] =
{
    {EV_SYSTEM,                                 EV_SYSTEM,          globalEventHandler},
    {EV_NONE,                                   EVENT_MASK_NONE,    NULL}
};

/* List of Events which needs to be handled by Global Event handler and Adaptation layer */
static const EVENTHDL f_wk_handler_list[] =
{
    {EV_KEY,                                    EV_KEY_MASK,        keyEventHandler},
    {EV_MARKER,                                 EVENT_MASK_NONE,    markerEventHandler},
    {EV_SERVICE_MONITOR,                        EV_SVM_MASK_,       svmHandler},
    {EV_CA_EVENT_VIEWING_STATUS,                EV_CA_EVENT_MSK,    caStatusHandler},
    {AP_EV_EPG_RESTRICTION_PARENTAL_RATING,     EVENT_MASK_NONE,    caStatusHandler},
    {AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL,     EVENT_MASK_NONE,    caStatusHandler},
    {EV_CA_CARD_STATUS,                         EVENT_MASK_NONE,    cardStatusHandler},
    {EV_OFS_COMM_LINK_STATUS,                   EVENT_MASK_NONE,    networkStatusHandler},
    {AP_EV_ITV_PING_STATUS,                     EVENT_MASK_NONE,    pingStatusHandler},
    {EV_VOD_NODE_GROUP_ID_ACQ_STATUS,           EVENT_MASK_NONE,    cableVodEventHandler},
    {EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS,       EVENT_MASK_NONE,    cableVodEventHandler},
    {EV_OFS_START_URL_TRIGGER,                  EVENT_MASK_NONE,    startUrlTriggerHandler},
    {EV_TICK_SECOND,                            EVENT_MASK_NONE,    secondTickerHandler},
#ifdef FEATURE_HID_SUPPORT
    {EV_PNP_DEVICE,                             EV_PNP_DEVICE_MASK, pnpHandler},
#endif
    {EV_NONE,                                   EVENT_MASK_NONE,    NULL}
};
#endif

static CA_HANDLER_DATA f_npapi_ca;
static CARD_STATUS_HANDLER_DATA f_npapi_card;
static SERVICESELECTIONSTATUS_HANDLER_DATA f_npapi_service;
static GlobalEventHandlerData f_globalEventHandler;
static NW_SATUS_HANDLER_DATA f_npapi_nw;
static StateChangeCallback f_stateChangeHandler;

#ifdef FEATURE_OVERLAY_APP
static APPMGR_STATE_CLBK f_npapi_appmgr_state;
static APPMGR_MSG_CLBK f_npapi_appmgr_msg;
#endif

void WKEVENT_Init(void)
{
#ifdef FEATURE_OVERLAY_APP
    APPMGRPushRunHandlerList(f_wk_main_handler);
#else
    APPMGR_SetHandlerList((EVENTHDL *)(f_wk_main_handler));
#endif /* FEATURE_OVERLAY_APP */
}

void WKEVENT_Finalize(void)
{
#ifdef FEATURE_OVERLAY_APP
    APPMGRPopRunHandlerList();
#endif
}

#ifdef ENABLE_MULTI_PROCESS
void WKEVENT_RegisterGlobalEventHandler(void* userData, GlobalEventHandlerCallback handler,
    GlobalEventSyncHandlerCallback syncHandler)
{
    GLOBAL_MODULE_LOCK;
    f_globalEventHandler.userData = userData;
    f_globalEventHandler.handler = handler;
    f_globalEventHandler.syncHandler = syncHandler;
    GLOBAL_MODULE_UNLOCK;
}
#else
void WKEVENT_RegisterGlobalEventHandler(void* userData, GlobalEventHandlerCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_globalEventHandler.userData = userData;
    f_globalEventHandler.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}
#endif

void WKEVENT_RegisterCaStatusHandler(void* user_data, CaStatusCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_npapi_ca.user_data = user_data;
    f_npapi_ca.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}

void WKEVENT_RegisterCardStatusHandler(void* user_data, CaStatusCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_npapi_card.user_data = user_data;
    f_npapi_card.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}

void WKEVENT_RegisterServiceSelectionStatusHandler(void* user_data,
                                ServiceSelectionStatusCallback handler,
                                StartUrlTriggerCallback urlTriggerHandler,
                                SecondTickerCallback    secondsTickerHandler)
{
     GLOBAL_MODULE_LOCK;
     f_npapi_service.user_data           = user_data;
     f_npapi_service.handler             = handler;
     f_npapi_service.urlTriggerHandler   = urlTriggerHandler;
     f_npapi_service.secondTickerHandler = secondsTickerHandler;
     GLOBAL_MODULE_UNLOCK;
}

void WKEVENT_RegisterNWStatusHandler(void* user_data, NWStatusCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_npapi_nw.user_data = user_data;
    f_npapi_nw.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}

void WKEVENT_RegisterAppStateChangeCallback(StateChangeCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_stateChangeHandler = handler;
    GLOBAL_MODULE_UNLOCK;
}

#ifdef ENABLE_MULTI_PROCESS
static STATUS keyEventSyncHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    if (isValidState()) {
        /* In case of multiprocess handle the Standby Key here */
        if ((event == EV_IR_KEY_STANDBY) || (event == EV_FP_KEY_STANDBY)) {
            if ((!WKENGINIT_IsOverlayApp()) || WEBKIT_BROWSER_EXIT_ON_STANDBY) {
                WK_DBG(("keyEventSyncHandler: StandBy Key Pressed - Exit Browser"));
                WKENGINIT_Exit(WK_EXIT_STATE_ALL);
            }
        } else {
            status = WKKEYEVENT_IsRegisteredKey(event);
        }
    }

    return status;
}

static STATUS markerEventSyncHandler(ULONG event, void *payload)
{
#if 0 /* Enable this code once App Mgr sends payload in proxy handler */
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_MARKER *pl = (PL_MARKER *)payload;

    if (NULL != pl)
    {
        switch (pl->marker) {
            case MARKER_WEBKIT_EXIT_CURRENT:
                status = OK;
                break;

            case MARKER_WEBKIT_EXIT_ALL:
                status = OK;
                break;

            default:
                break;
        }
    }
#endif
    return OK;
}

static STATUS globalEventSyncHandler(ULONG event, void *payload)
{
    return globalEventHandlerImpl(event, payload, FALSE);
}

static STATUS svmSyncHandler(ULONG event, void *payload) {
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    if (isValidState()) {
        switch (event) {
        case EV_SERVICE_STATUS:
            status = serviceStatusSync(event);
            break;
        case EV_COMPONENT_STATUS:
            /* TODO: as of today no boradcast option with sync handler
               change this status once available */
            status = handleComponentStatus(payload, TRUE);
            break;
        default:
            break;
        }
    }
    GLOBAL_MODULE_UNLOCK;

    return status;
}

static STATUS serviceStatusSync(ULONG event) {
    STATUS status = STATUS_DEFER_DEFAULT;
    if (f_npapi_service.handler != NULL) {
        status = OK;
    }

    return status;
}

static STATUS caStatusSyncHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    if (f_npapi_ca.handler != NULL) {
        status = OK;
    }
    GLOBAL_MODULE_UNLOCK;

    return status;
}

static STATUS cardStatusSyncHandler(ULONG event, void *payload)
{
   STATUS status = STATUS_DEFER_DEFAULT;

   GLOBAL_MODULE_LOCK;
   if (f_npapi_card.handler != NULL)
   {
       status = OK;
   }
   GLOBAL_MODULE_UNLOCK;

   return status;
}

static STATUS networkStatusSyncHandler(ULONG event, void *payload)
{
   STATUS status = STATUS_DEFER_DEFAULT;

   GLOBAL_MODULE_LOCK;
   if (f_npapi_nw.handler != NULL)
   {
       status = OK;
   }
   GLOBAL_MODULE_UNLOCK;

   return status;
}

static STATUS startUrlTriggerSyncHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    if (isValidState()) {
        if (f_npapi_service.urlTriggerHandler != NULL) {
            status = OK;
        }
    }
    GLOBAL_MODULE_UNLOCK;

    return status;
}

static STATUS secondTickerSyncHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    if (f_npapi_service.secondTickerHandler != NULL) {
        status = OK;
    }
    GLOBAL_MODULE_UNLOCK;

    return status;
}
#endif

static void wkExit(BOOLEAN isExitAll)
{
    WK_ENTRY_DBG();

#ifdef FEATURE_OVERLAY_APP
    if (WKENGINIT_IsOverlayApp() == TRUE)
        APPMGRExitOverlayApplication();
    else
#endif /* FEATURE_OVERLAY_APP */
        APPMGRApplicationFinished(isExitAll);

    WK_EXIT_DBG();
}

static STATUS markerEventHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_MARKER *pl = (PL_MARKER *)payload;

    if (NULL != pl)
    {
        switch (pl->marker)
        {
            case MARKER_WEBKIT_EXIT_CURRENT:
            {
                wkExit(FALSE);
                status = OK;
            }
            break;

            case MARKER_WEBKIT_EXIT_ALL:
            {
                wkExit(TRUE);
                status = OK;
            }
            break;

            default:
                break;
        }
    }

    return status;
}

static STATUS keyEventHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

#if defined (FEATURE_LONG_REPEAT_KEY_SUPPORT) || defined (FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    APPMGR_KEY_PAYLOAD *key_payload = (APPMGR_KEY_PAYLOAD*)payload;
#endif

#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
    is_consume = MSL_Legacy_KeyConfigurator_SearchKeyFromList(event, TRUE);
    status = (is_consume == TRUE) ? OK:STATUS_DEFER_DEFAULT;
#endif

    WK_DBG(("keyEventHandler: event[0x%x]", event));

        /* In case of singe process handle the standby key here */
#ifndef ENABLE_MULTI_PROCESS
    if ((event == EV_IR_KEY_STANDBY) || (event == EV_FP_KEY_STANDBY)){
        if ((!WKENGINIT_IsOverlayApp()) || WEBKIT_BROWSER_EXIT_ON_STANDBY) {
            WK_DBG(("keyEventHandler: StandBy Key Pressed - Exit Browser"));
            WKENGINIT_Exit(WK_EXIT_STATE_ALL);
        }
    } else
#endif /* ENABLE_MULTI_PROCESS */
    {
#if defined (FEATURE_LONG_REPEAT_KEY_SUPPORT) || defined (FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)

        /* Rally user story ID : US2544
            The following changes are made for non-overlay HTML5 application (EVO14)
            If support for overlay mode is required, then the related changes will
            have to be made within this block to handle the key press/release.
        */
        if (key_payload != NULL)
        {
            if (key_payload->state == APPMGR_KEY_DOWN)
            {
                status = WKKEYEVENT_Send(event, KEY_PRESS);
            }
            else if (key_payload->state == APPMGR_KEY_UP)
            {
                status = WKKEYEVENT_Send(event, KEY_RELEASE);
            }
            else if (key_payload->state == APPMGR_KEY_REPEAT)
            {
                status = WKKEYEVENT_Send(event, KEY_PRESS);
            }
        }
        else
        {
            status = WKKEYEVENT_Send(event, KEY_PRESS);
            status = WKKEYEVENT_Send(event, KEY_RELEASE);
        }
#else
        status = WKKEYEVENT_Send(event, KEY_PRESS);
        status = WKKEYEVENT_Send(event, KEY_RELEASE);
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */
    }
    return status;
}


static STATUS caStatusHandler(ULONG event, void * payload)
{
   STATUS status = STATUS_DEFER_DEFAULT;

   GLOBAL_MODULE_LOCK;
   /* Notify MAARS if MAARS is used, else notify NPAPI plugin */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
   status = MSL_Legacy_Events_NotifyOnCaEvent(event, payload);
#else
   if (f_npapi_ca.handler != NULL)
   {
      status = f_npapi_ca.handler(f_npapi_ca.user_data, event, payload);
   }
#endif
   GLOBAL_MODULE_UNLOCK;
   return status;
}

static STATUS cardStatusHandler(ULONG event, void * payload)
{
   STATUS status = STATUS_DEFER_DEFAULT;

   GLOBAL_MODULE_LOCK;
   /* Notify MAARS if MAARS is used, else notify NPAPI plugin */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
   status = MSL_Legacy_Events_NotifyOnCaEvent(event, payload);
#else
   if (f_npapi_card.handler != NULL)
   {
      status = f_npapi_card.handler(f_npapi_card.user_data, event, payload);
   }
#endif
   GLOBAL_MODULE_UNLOCK;
   return status;
}

static STATUS svmHandler(ULONG event, void *payload) {

    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    if (isValidState()) {
        switch (event) {
        case EV_SERVICE_STATUS:
            status = serviceStatus(event, payload);
            break;
        case EV_COMPONENT_STATUS:
            status = handleComponentStatus(payload, FALSE);
            break;
        default:
            break;
        }
    }
    GLOBAL_MODULE_UNLOCK;

    return status;
}

static STATUS serviceStatus(ULONG event, void *payload)
{
   STATUS status = STATUS_DEFER_DEFAULT;
   STATUS mp_status = STATUS_DEFER_DEFAULT;

    if ((mp_status == STATUS_CONTINUE) || (mp_status == STATUS_DEFER_DEFAULT))
    {
        /* Notify MAARS if MAARS is used, else notify NPAPI plugin */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
        status  = MSL_Legacy_Events_NotifyOnServiceEvent(event, payload);
#else
        if (f_npapi_service.handler != NULL)
        {
            /* As per NetFront implementation, if the application has registered
               for service status, then all EV_SERVICE_MONITOR events are consumed.
               Adhering to the same implementation in single process.
               MPF is already following the NetFront approach. */
            f_npapi_service.handler(f_npapi_service.user_data, event, payload);
            status = OK;
        }
#endif
    }

    if ((mp_status == OK) || (mp_status == STATUS_CONTINUE))
    {
        status = OK;
    }

    return status;
}

static STATUS pingStatusHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    /* Notify MAARS if MAARS is used */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
    status  = MSL_Legacy_Events_NotifyOnIpEvent(event, payload);
#endif
    return status;
}

static STATUS networkStatusHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    /* Notify MAARS if MAARS is used */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
    status  = MSL_Legacy_Events_NotifyOnIpEvent(event, payload);
#endif
    if (f_npapi_nw.handler != NULL)
    {
        status = f_npapi_nw.handler(f_npapi_nw.user_data, event, payload);
    }
    GLOBAL_MODULE_UNLOCK;
    return status;
}

static STATUS cableVodEventHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    /* Notify MAARS if MAARS is used */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
    status  = MSL_Legacy_Events_NotifyOnCableVodEvent(event, payload);
#endif
    return status;
}

static STATUS startUrlTriggerHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;

    if (isValidState()) {
       if (f_npapi_service.urlTriggerHandler) {
           status = f_npapi_service.urlTriggerHandler(f_npapi_service.user_data, event, payload);
       }
    }
    GLOBAL_MODULE_UNLOCK;

    return status;
}

static STATUS secondTickerHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    if (f_npapi_service.secondTickerHandler) {
        status = f_npapi_service.secondTickerHandler(f_npapi_service.user_data, event, payload);
    }
    GLOBAL_MODULE_UNLOCK;

    return status;
}

#ifdef FEATURE_OVERLAY_APP

void WKEVENT_SetAppMgrStateChangeCallback(void* user_data, AppMgrStateChangeCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_npapi_appmgr_state.user_data = user_data;
    f_npapi_appmgr_state.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}

void WKEVENT_SetAppMgrMessageNotify(void* user_data, AppMgrMessageNotifyCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_npapi_appmgr_msg.user_data = user_data;
    f_npapi_appmgr_msg.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}

/* Webkit Application Engine call back for any state change notifications from App Mgr */
STATUS WKEVENT_AppMgrStateChangeHandler(APPMGR_APPLICATION_HANDLE app_handle,
    APPMGR_APP_STATE prev_state, APPMGR_APP_STATE curr_state)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;

    if(app_handle != APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        /* Notify MAARS if MAARS is used, else notify NPAPI plugin */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
        status = MSL_Legacy_Events_NotifyOnAppStateChange(app_handle, curr_state);
#else
        /* Application state change notifications are handled only for
           overlay applications */
        if (f_npapi_appmgr_state.handler != NULL)
        {
            f_npapi_appmgr_state.handler(f_npapi_appmgr_state.user_data,
                app_handle, curr_state);
        }
        if((f_stateChangeHandler != NULL) &&
            ((prev_state == APPMGR_APP_STATE_MINIMIZED) &&
            (curr_state == APPMGR_APP_STATE_ACTIVE_FOCUSSED)))
        {
            f_stateChangeHandler(STATE_CHANGE_TRANSITION_MIMIMIZED_TO_FOCUSSED,NULL);
        }
        status = OK;
#endif
    }
    GLOBAL_MODULE_UNLOCK;
    return status;
}

/* Webkit Application Engine call back for any message notifications from App Mgr */
STATUS WKEVENT_AppMgrMsgHandler(APPMGR_APP_MESSAGE_DATA *message_data)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    GLOBAL_MODULE_LOCK;
    if(message_data != NULL)
    {
       /* Notify MAARS if MAARS is used, else notify NPAPI plugin */
#ifdef ENABLE_MAARS_SERVICE_FOR_PLUGINS
        status = MSL_Legacy_Events_NotifyOnMessage(message_data);
#else
        /* Notify Application message information to application */
        if (f_npapi_appmgr_msg.handler != NULL)
        {
            f_npapi_appmgr_msg.handler(f_npapi_appmgr_msg.user_data,
                message_data);
        }
        status = OK;
#endif
    }
    GLOBAL_MODULE_UNLOCK;
    return OK;
}
#endif

static STATUS globalEventHandler(ULONG event, void* payload)
{
    return globalEventHandlerImpl(event, payload, TRUE);
}

static STATUS globalEventHandlerImpl(ULONG event, void* payload, BOOLEAN isMainHandler)
{
    STATUS status = STATUS_NOT_HANDLED;
    const EVENTHDL* h = 0;

    /*  Global Handler Return Values
     *  OK                      - No further action
     *  STATUS_CONTINUE         - Give it to WebKit Handler also
     *  STATUS_DEFER_DEFAULT    - Give it to AppEngine only
     */

    if (isMainHandler) {
        if (f_globalEventHandler.handler) {
            status = f_globalEventHandler.handler(f_globalEventHandler.userData, event, payload);
        }
    } else {
#ifdef ENABLE_MULTI_PROCESS
        if (f_globalEventHandler.syncHandler) {
            status = f_globalEventHandler.syncHandler(event, payload);
        }
#endif
    }

    if ((status == STATUS_CONTINUE) || (status == STATUS_NOT_HANDLED)) {
        h = f_wk_handler_list;
        while (h->Handler) {
            if ((event & h->event_mask) == h->event) {
                if (isMainHandler) {
                    status = (*h->Handler)(event, payload);
                } else {
#ifdef ENABLE_MULTI_PROCESS
                    status = (*h->ProxyHandler)(event, payload);
#endif
                }
                break;
            } else {
                h++;
            }
        }
    }

    if (status == STATUS_NOT_HANDLED) {
        status = STATUS_DEFER_DEFAULT;
    }

    return status;
}

static BOOLEAN isValidState(void) {
    BOOLEAN isValid = FALSE;

    if ((WebKitBrowser_IsOverlayApp() == FALSE)
#ifdef FEATURE_OVERLAY_APP
        || ((WebKitBrowser_IsOverlayApp() == TRUE)
        && (APPMGRGetOverlayAppState() == APPMGR_APP_STATE_ACTIVE_FOCUSSED))
#endif
        ) {

        isValid = TRUE;
    }
    return isValid;
}

#ifdef FEATURE_HID_SUPPORT
static STATUS pnpHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_PNP_DEVICE_STATUS_EX *pl = (PL_PNP_DEVICE_STATUS_EX *)payload;

    GLOBAL_MODULE_LOCK;

    if (pl && pl->device_type == PNP_DEVICE_HID) {
        WK_DBG(("Devclass: %ld Protocol: %ld deviceName: %s event:%d",
                 pl->device_info.usb_hid.device_class,
                 pl->device_info.usb_hid.protocol,
                 pl->device_info.usb_hid.device_name,
                 event));

        WKDEVICE_EventSend(pl->device_info.usb_hid.protocol,
                           pl->device_info.usb_hid.device_name,
                           event);
        status = OK;
    }

    GLOBAL_MODULE_UNLOCK;
    return status;
}

#ifdef ENABLE_MULTI_PROCESS
static STATUS pnpSyncHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_PNP_DEVICE_STATUS_EX *pl = (PL_PNP_DEVICE_STATUS_EX *)payload;

    GLOBAL_MODULE_LOCK;

    if (pl && pl->device_type == PNP_DEVICE_HID) {
        status = OK;
    }

    GLOBAL_MODULE_UNLOCK;
    return status;
}
#endif
#endif

