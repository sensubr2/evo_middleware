/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner                                     *
*  Task/Module Name    :  Personal planner manager (PPM)                      *
*  File Name           :  ppm_session.c                                       *
*  Author              :  ShrinivasK                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module manages all session notifications       *
*                      :                                                      *
******************************************************************************/
#include <stdint.h>
#include <string.h>
#include <stdbool.h>        /* For bool data type in apippm.h */

/* System common headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "locator.h"

/* PPM includes */
#include "apippm.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "dvbsim.h"
#include "stream.h"
#include "purchase.h"
#include "ppm.h"
#include "ppm_metadata.h"
#include"ppm_session.h"
#include "appenglog.h"

#if (defined FEATURE_UNIFIED_PLANNER_SUPPORT && (defined FEATURE_IP_PDL || defined FEATURE_SYNC_AND_GO))

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)        EPGE_PPM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
/* session monitor managed by PPM for silent purchase and ppb notifications (from stream) */
static XULONG f_active_session_monitor_handle = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;

static SessionCompletedCB f_session_completed_callback = NULL;

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
/* @brief : On session start, create session monitor */
static void PPM_HandlePDLSessionStartedEvent(_in_ XPROGRAM_ID xprog_id);

/* @brief : On session stop, destroy session monitor */
static void PPM_HandlePDLSessionStoppedEvent(_in_ XPROGRAM_ID xprog_id);

/* @brief : PDL Session events */
static void PPM_HandlePDLSessionNotification(_in_ XPROGRAM_ID xprog_id,
    _in_ PPM_API_SESSION_NOTIFICATION_REASON reason, _in_ ULONG session_handle);

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
/* @brief : Query purchase options */
static void PPM_QueryPurchaseOption(_in_ XPROGRAM_ID xprog_id,
    _in_ BOOLEAN enough_content);
#endif

/*******************************************************************************
 *                  Public Function Definitions                                *
 ******************************************************************************/
/* @brief : Process session notification in AppEngine PPM. */
void PPM_HandleSessionNotification(_in_ UBYTE* content_identifier,
    _in_ PPM_API_SESSION_TYPE session_type,
    _in_ PPM_API_SESSION_NOTIFICATION_REASON reason, _in_ ULONG session_handle)
{
    LOCATOR loc = { 0 };

    if ((NULL != content_identifier)
        && (OK != APPBASE_GetLocatorFromCU(content_identifier, &loc)))
    {
        EPGE_ERROR_DBG(("Invalid locator, not processing session event"));
        return;
    }

     if ((NULL != f_session_completed_callback) &&
            (PPM_API_SESSION_STATUS_COMPLETED == reason))
    {
        f_session_completed_callback();
    }

    switch (session_type)
    {
     case PPM_API_SESSION_TYPE_DOWNLOAD:
        PPM_HandlePDLSessionNotification(loc.loc.xtv_prog_id, reason,
                                         session_handle);
        break;

     case PPM_API_SESSION_TYPE_TRANSCODE:
        break;

     case PPM_API_SESSION_TYPE_TRANSFER:
        break;

     default :
        EPGE_DBG(("Unknown session type"));
        break;
    }
}

/* @brief : Clear the session moniotor id, maintained by PPM. */
void PPM_SESSION_ClearCachedMonitorID(void)
{
    f_active_session_monitor_handle = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;
}

/* @brief : Get the session monitor for current download session. */
ULONG PPM_SESSION_GetCachedMonitorID(void)
{
    return f_active_session_monitor_handle;
}

void PPM_SESSION_SetSessionCompletedCallback(SessionCompletedCB callback)
{
    f_session_completed_callback = callback;
}

/*******************************************************************************
 *                  Static Function Definitions                                *
 ******************************************************************************/
/* @brief : On session start, create session monitor */
static void PPM_HandlePDLSessionStartedEvent(_in_ XPROGRAM_ID xprog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    PPB_CONFIG ppb_config = { 0 };
    XULONG monitor_id = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;
    BOOLEAN enough_content = FALSE;
    BOOLEAN is_purchase_monitor = FALSE;

    EPGE_ENTRY_DBG(("PPM_HandlePDLSessionStartedEvent"));

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
    is_purchase_monitor = TRUE;
#endif

    /* 01. Check if there is a valid session monitor */
    if (f_active_session_monitor_handle !=
        XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL)
    {
        EPGE_DBG(("PPM_HandlePDLSessionStartedEvent: Prev. Monitor was not destroyed"));
    }
    else
    {
        /* 02. If not create a session monitor */
        ppb_config.ppb_mode = PLAYBACK_POSSIBLE_MODE_USER_GIVEN_SET1;
        ppb_config.offset = 0;

        xstatus =
            ENGAPIStreamCreateMonitor(xprog_id, &ppb_config, &monitor_id,
                                      &enough_content, is_purchase_monitor);

        EPGE_DBG(("PPM_HandlePDLSessionStartedEvent : xstatus = [%d] enough_content = [%d] monitor_id = [%d]",
                  xstatus, enough_content, monitor_id));

        if (xstatus == XSTATUS_OK)
        {
            /* 03. Cache session monitor */
            f_active_session_monitor_handle = monitor_id;

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
            PPM_QueryPurchaseOption(xprog_id, enough_content);
#endif
        }
    }
    EPGE_EXIT_DBG(("PPM_HandlePDLSessionStartedEvent"));
}

/* @brief : On session stop, destroy session monitor */
static void PPM_HandlePDLSessionStoppedEvent(_in_ XPROGRAM_ID xprog_id)
{
    (void) xprog_id;        /* unused arg */

    EPGE_ENTRY_DBG(("PPM_HandlePDLSessionStoppedEvent"));

    if (f_active_session_monitor_handle != XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL)
    {
        ENGAPIStreamDestroyMonitor(f_active_session_monitor_handle);
        f_active_session_monitor_handle = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;
    }

    EPGE_EXIT_DBG(("PPM_HandlePDLSessionStoppedEvent"));
}

/* @brief : PDL Session events */
static void PPM_HandlePDLSessionNotification(_in_ XPROGRAM_ID xprog_id,
    _in_ PPM_API_SESSION_NOTIFICATION_REASON reason, _in_ ULONG session_handle)
{
    EPGE_ENTRY_DBG(("PPM_HandlePDLSessionNotification"));

    EPGE_DBG(("PPM_HandlePDLSessionNotification : session_handle = [%d], reason = [%d], xprog_id = [%d]",
              session_handle, reason, xprog_id));

    switch (reason)
    {
     case PPM_API_SESSION_STATUS_STARTED:
     case PPM_API_SESSION_STATUS_RETRY_ATTEMPT:
     case PPM_API_SESSION_STATUS_REDIRECT_ATTEMPT:
        PPM_HandlePDLSessionStartedEvent(xprog_id);
        break;

     case PPM_API_SESSION_STATUS_COMPLETED:
     case PPM_API_SESSION_STATUS_STOPPED:
     case PPM_API_SESSION_STATUS_DESTROYED:
        PPM_HandlePDLSessionStoppedEvent(xprog_id);
        break;

     case PPM_API_SESSION_STATUS_PROGRESS:
     case PPM_API_SESSION_STATUS_ERROR_OCCURED:
     case PPM_API_SESSION_STATUS_WAITING_FOR_RETRY:
     case PPM_API_SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED:
     case PPM_API_SESSION_STATUS_DOWNLOAD_SESSIONS_ENABLED:
     case PPM_API_SESSION_STATUS_TRANSCODE_SESSIONS_DISABLED:
     case PPM_API_SESSION_STATUS_TRANSCODE_SESSIONS_ENABLED:
     default:
        EPGE_ERROR_DBG(("Invalid reason"));
        break;
    }

    EPGE_EXIT_DBG(("PPM_HandlePDLSessionNotification"));
}

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
static void PPM_QueryPurchaseOption(_in_ XPROGRAM_ID xprog_id,
    _in_ BOOLEAN enough_content)
{
    PURCHASE_REQUEST_CALLER req_caller = 0;
    LOCATOR xtv_evt_locator = { 0 };

    xtv_evt_locator.loc.xtv_prog_id = xprog_id;
    xtv_evt_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;

    req_caller =
        (enough_content == TRUE) ?
                PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY :
                PURCHASE_REQUEST_CALLER_SESSION_START;

    EPGE_DBG(("PPM_QueryPurchaseOption : xprog_id = [%d] req_caller = [%d]",
              xprog_id, enough_content));

    PURCHASE_QueryPurchaseOption(&xtv_evt_locator, NULL, req_caller);
}
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

#endif
