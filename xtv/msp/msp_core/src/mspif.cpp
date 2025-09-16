/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   mspif.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   MSP I/F implemenatation
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        vijayr          Initial version
*
******************************************************************************/

#include "mspinc.h"
#include "cmsphelper.hpp"
#include "cmediasessionmgr.hpp"
#include "cmediasessionfactory.hpp"
#include "cmediasessionviewmgr.hpp"
#include "cmediasessioncontextmgr.hpp"
#include "cmediasessionnotificationmgr.hpp"

MSP_STATUS MSP_CreateSessionContextHandle (IN UCHAR *session_context_name,
                                           OUT SESSION_CONTEXT_HANDLE *session_context_handle)
{
    MSP_STATUS stat;

    do {

        stat =  (CMediaSessionContextMgr::GetInstance())->GetContextHandle (
                                                            (const char *) session_context_name,
                                                            session_context_handle);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_GetContextSessions (IN SESSION_CONTEXT_HANDLE session_context_handle,
                                   OUT List session_handle_list)
{
    MSP_STATUS stat;

    do {

        stat =  (CMediaSessionContextMgr::GetInstance())->GetContextSessions (
                                                                       session_context_handle,
                                                                       session_handle_list);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_DestroyContext (IN SESSION_CONTEXT_HANDLE session_context_handle)
{
    MSP_STATUS stat;

    do {

        stat =  (CMediaSessionContextMgr::GetInstance())->DestroyContext (session_context_handle);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_CreateSession (IN const SESSION_INIT_INFO  *session_init_info,
                              IN SESSION_CONTEXT_HANDLE session_context_handle,
                              OUT MEDIA_SESSION_HANDLE *session_handle)
{
    BOOL isBusy;
    MSP_STATUS stat;
#ifdef ASYNC_MSP_API
    MEDIA_SESSION_EVENT mspEvent = {0};
#endif

    do {

        isBusy = (CMediaSessionMgr::GetInstance ())->GetIsBusyStatus (session_init_info->session_type);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }


        stat = CMediaSessionFactory::CreateSession (session_init_info->session_type, session_handle);


        if (stat != MSP_STATUS_OK)
        {
            break;
        }

#ifdef ASYNC_MSP_API
        mspEvent.event = E_MSP_EVENT_ADD_SESSION;
        mspEvent.data = *session_handle;
        mspEvent.xtra_data = session_context_handle;
        mspEvent.payload = (void *) session_init_info;
        mspEvent.payload_size = sizeof (SESSION_INIT_INFO);

        stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        if (stat != MSP_STATUS_OK)
            break;

        stat = MSP_STATUS_ASYNC;
#else
        stat = (CMediaSessionMgr::GetInstance ())->AddSession (
                                                       *session_handle,
                                                       session_context_handle,
                                                       session_init_info);

        if ((MSP_STATUS_OK != stat) && (MSP_STATUS_ASYNC != stat)) {
            *session_handle = NULL;
        }

#endif

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_StartSession (IN MEDIA_SESSION_HANDLE session_handle,
                             IN MEDIA_SESSION_START_OPTION start_option)
{
    BOOL isBusy;
    MSP_STATUS stat;
    MEDIA_SESSION_STATE currState;
    MEDIA_SESSION_SUSPEND_REASON reason = E_SUSPEND_REASON_UNKNOWN;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();
    MEDIA_SESSION_TYPE sessionType;
#ifdef ASYNC_MSP_API
    MEDIA_SESSION_EVENT mspEvent = {0};
#endif

    do {
        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_TYPE,
                                                     &sessionType);

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        if (FALSE == pSessionMgr->IsValidSession (session_handle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_STATE,
                                                     &currState);

        if (stat != MSP_STATUS_OK)
            break;

        if (E_SESSION_STATE_ACTIVE == currState) {

            stat = MSP_STATUS_INVALID_REQUEST;
            break;
        }

        // CQ 1133011 - DR_HDPVR_#189: PDL - User not allow to manually override
        // suspended asset to resume for download/retry
        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_SUSPEND_REASON,
                                                     &reason);

        if (stat != MSP_STATUS_OK)
            break;

        if ((E_SUSPEND_REASON_STOPPED_RETRY_FAILED == reason) &&
            (E_MSP_PROP_DELAY_AFTER_MAX_RETRIES > 0)) {

            reason = E_SUSPEND_REASON_UNKNOWN;
            stat = pSessionMgr->SetMediaSessionProperty (session_handle,
                                                         E_SESSION_PROP_SUSPEND_REASON,
                                                         &reason);
        }

        if (stat != MSP_STATUS_OK)
            break;


#ifdef ASYNC_MSP_API
        mspEvent.event = E_MSP_EVENT_START_SESSION;
        mspEvent.data = session_handle;
        mspEvent.xtra_data = start_option;

        stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        if (stat != MSP_STATUS_OK)
            break;

        stat = MSP_STATUS_ASYNC;
#else
        stat = pSessionMgr->StartSession (session_handle, start_option);
#endif

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_StopSession (IN MEDIA_SESSION_HANDLE session_handle)
{
    BOOL isBusy;
    MSP_STATUS stat;
    MEDIA_SESSION_TYPE sessionType;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();
#ifdef ASYNC_MSP_API
    MEDIA_SESSION_EVENT mspEvent = {0};
#endif

    do {

        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_TYPE,
                                                     &sessionType);

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        if (FALSE == pSessionMgr->IsValidSession (session_handle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

#ifdef ASYNC_MSP_API
        mspEvent.event = E_MSP_EVENT_STOP_SESSION;
        mspEvent.data = session_handle;
        mspEvent.xtra_data = E_SUSPEND_REASON_STOPPED_BY_USER;

        stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        if (stat != MSP_STATUS_OK)
            break;

        stat = MSP_STATUS_ASYNC;
#else
        stat = pSessionMgr->StopSession (session_handle, E_SUSPEND_REASON_STOPPED_BY_USER);
#endif

    } while (FALSE);

    return stat;
}

/*CR962011-STB IPPV support for Tata Sky PDL.*/
MSP_STATUS MSP_StopSessionEx (IN MEDIA_SESSION_HANDLE session_handle,
                              IN MEDIA_SESSION_SUSPEND_REASON suspend_reason)
{

    BOOL isBusy = FALSE;
    MSP_STATUS stat;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();
    MEDIA_SESSION_TYPE sessionType;
#ifdef ASYNC_MSP_API
    MEDIA_SESSION_EVENT mspEvent = {0};
#endif

    do {
        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_TYPE,
                                                     &sessionType);

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        if ((E_SUSPEND_REASON_STOPPED_BY_USER != suspend_reason)
            && (E_SUSPEND_REASON_INSUFFICIENT_CREDIT != suspend_reason)
            && (E_SUSPEND_REASON_IPPV_SLOT_FULL != suspend_reason)) {

            stat = MSP_STATUS_INVALID_REQUEST;
            break;
        }

        if (FALSE == pSessionMgr->IsValidSession (session_handle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

#ifdef ASYNC_MSP_API
        mspEvent.event = E_MSP_EVENT_STOP_SESSION;
        mspEvent.data = session_handle;
        mspEvent.xtra_data = suspend_reason;

        stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        if (stat != MSP_STATUS_OK)
            break;

        stat = MSP_STATUS_ASYNC;
#else
        stat = pSessionMgr->StopSession (session_handle, suspend_reason);
#endif

    } while (FALSE);

    return stat;
}

/*CR 962011-STB IPPV support for Tata Sky PDL.*/
MSP_STATUS MSP_StartSuspendedSessions (IN MSP_CLIENT_ID client_id,
                                       IN MEDIA_SESSION_SUSPEND_REASON suspend_reason)
{
    BOOL isBusy = FALSE;
    MSP_STATUS stat;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();
#ifdef ASYNC_MSP_API
    MEDIA_SESSION_EVENT mspEvent = {0};
#endif

    do {

        pSessionMgr->GetProperty (E_MSP_PROP_IS_PDL_BUSY, &isBusy);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

#ifdef ASYNC_MSP_API
        mspEvent.event = E_MSP_EVENT_START_SUSPENDED_SESSIONS;
        mspEvent.data = client_id;
        mspEvent.xtra_data = suspend_reason;

        stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        if (stat != MSP_STATUS_OK)
            break;

        stat = MSP_STATUS_ASYNC;
#else
        stat = pSessionMgr->StartSuspendedSessions(client_id, suspend_reason);
#endif

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_DestroySession (IN MEDIA_SESSION_HANDLE session_handle,
                               IN MEDIA_SESSION_DESTROY_OPTION destroy_option)
{
    BOOL isBusy;
    MSP_STATUS stat;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();
    MEDIA_SESSION_TYPE sessionType;
#ifdef ASYNC_MSP_API
    MEDIA_SESSION_EVENT mspEvent = {0};
#endif

    do {

        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_TYPE,
                                                     &sessionType);

        if ((E_TRANSFER_MEDIA_SESSION != sessionType) &&
            ((destroy_option == E_SESSION_DESTROY_ON_SOFTWARE_UPDATE)||
             (destroy_option == E_SESSION_DESTROY_ON_THERMAL_SHUTDOWN))) {

            stat = MSP_STATUS_INVALID_PARAM;
            break;
         }

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        if (FALSE == pSessionMgr->IsValidSession (session_handle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

#ifdef ASYNC_MSP_API
        mspEvent.event = E_MSP_EVENT_REMOVE_SESSION;
        mspEvent.data = session_handle;
        mspEvent.xtra_data = destroy_option;

        stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        if (stat != MSP_STATUS_OK)
            break;

        stat = MSP_STATUS_ASYNC;
#else
        stat = pSessionMgr->RemoveSession (session_handle, destroy_option);
#endif

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_GetMediaSessionProperty (IN MEDIA_SESSION_HANDLE session_handle,
                                        IN SESSION_PROPERTY sess_prop,
                                        OUT PVOID value)
{
    MSP_STATUS stat;

    do {

        stat = (CMediaSessionMgr::GetInstance ())->GetMediaSessionProperty (
                                                                 session_handle,
                                                                 sess_prop,
                                                                 value);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_SetMediaSessionProperty (IN MEDIA_SESSION_HANDLE session_handle,
                                        IN SESSION_PROPERTY sess_prop,
                                        IN PVOID value)
{
    BOOL isBusy;
    MSP_STATUS stat;
    MEDIA_SESSION_TYPE sessionType;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();

    do {

        stat = pSessionMgr->GetMediaSessionProperty (
                                               session_handle,
                                               E_SESSION_PROP_TYPE,
                                               &sessionType);

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        stat = pSessionMgr->SetMediaSessionProperty (
                                               session_handle,
                                               sess_prop,
                                               value);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}


MSP_STATUS MSP_GetProperty (IN MSP_PROPERTY msp_prop,
                            OUT PVOID value)
{
    MSP_STATUS stat;

    do {

        stat = (CMediaSessionMgr::GetInstance ())->GetProperty (
                                                        msp_prop,
                                                        value);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_SetProperty (IN MSP_PROPERTY msp_prop,
                            IN PVOID value)
{
    BOOL isBusy;
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL sessionsAllowed;
    MSP_DISABLE_REASON reason;
    MSP_DISABLE_REASON currReason;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();

    do {

        switch (msp_prop) {

        // Read-only properties
        case E_MSP_PROP_IS_BUSY:
        case E_MSP_PROP_IS_PDL_BUSY:
        case E_MSP_PROP_IS_TRANSCODE_BUSY:
        case E_MSP_PROP_IS_TRANSFER_BUSY:
        case E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON:
        case E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON:
        case E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON:
            stat = MSP_STATUS_INVALID_REQUEST;
            break;

        case E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED:

            isBusy = pSessionMgr->GetIsBusyStatus (E_CDL_MEDIA_SESSION);

            if (isBusy) {

                stat = MSP_STATUS_BUSY;
                break;
            }

            sessionsAllowed =  *((BOOL *) value);

            stat = pSessionMgr->GetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON,
                                             &reason);

            if (sessionsAllowed && (reason != E_MSP_DISABLE_REASON_USER_REQUEST) &&
                (reason != E_MSP_DISABLE_REASON_SESSION_ERROR)) {

                stat = MSP_STATUS_INVALID_REQUEST;
                break;
            }

            if (sessionsAllowed)
                reason = E_MSP_DISABLE_REASON_INVALID;
            else
                reason = E_MSP_DISABLE_REASON_USER_REQUEST;

            // CQ775126 - To enable/disable downloads on user request.
            // User preference is given priority over system disable download reasons..
            // So overwrite the disable reason to USER_REQUEST
            stat = pSessionMgr->SetProperty (
                                          E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON,
                                          &reason);

            if (FALSE == sessionsAllowed)
                break;

            currReason = pSessionMgr->GetReasonToDisableDownloads ();

            // User might be trying to enable downloads but
            // either smart-card or ethernet cable etc., might be unavailable at the moment
            // in which case download should not be enabled.
            if (E_MSP_DISABLE_REASON_INVALID != currReason) {

                sessionsAllowed = FALSE;
                memcpy (value, (void *)&sessionsAllowed, sizeof (sessionsAllowed));

                stat = pSessionMgr->SetProperty (
                                             E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON,
                                             &currReason);
            }

            break;

#ifdef FEATURE_VOD_DLD_SUPPORT

        case E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED:

            isBusy = pSessionMgr->GetIsBusyStatus (E_ABR_VOD_DLD_MEDIA_SESSION);

            if (isBusy) {

                stat = MSP_STATUS_BUSY;
                break;
            }

            sessionsAllowed =  *((BOOL *) value);

            stat = pSessionMgr->GetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON,
                                             &reason);

            if (sessionsAllowed && (reason != E_MSP_DISABLE_REASON_USER_REQUEST) &&
                (reason != E_MSP_DISABLE_REASON_SESSION_ERROR)) {

                stat = MSP_STATUS_INVALID_REQUEST;
                break;
            }

            if (sessionsAllowed)
                reason = E_MSP_DISABLE_REASON_INVALID;
            else
                reason = E_MSP_DISABLE_REASON_USER_REQUEST;

            // CQ775126 - To enable/disable downloads on user request.
            // User preference is given priority over system disable download reasons..
            // So overwrite the disable reason to USER_REQUEST
            stat = pSessionMgr->SetProperty (
                                          E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON,
                                          &reason);

            if (FALSE == sessionsAllowed)
                break;

            currReason = pSessionMgr->GetReasonToDisableDownloads ();

            // User might be trying to enable downloads but
            // either smart-card or ethernet cable etc., might be unavailable at the moment
            // in which case download should not be enabled.
            if (E_MSP_DISABLE_REASON_INVALID != currReason) {

                sessionsAllowed = FALSE;
                memcpy (value, (void *)&sessionsAllowed, sizeof (sessionsAllowed));

                stat = pSessionMgr->SetProperty (
                                             E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON,
                                             &currReason);
            }

            break;

#endif

        case E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED:
#ifdef ENABLE_SYNC_AND_GO
            isBusy = pSessionMgr->GetIsBusyStatus (E_TRANSCODE_MEDIA_SESSION);

            if (isBusy) {

                stat = MSP_STATUS_BUSY;
                break;
            }

            sessionsAllowed =  *((BOOL *) value);

            if (FALSE == sessionsAllowed)
                break;

            stat = pSessionMgr->GetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON,
                                             &reason);

            if (sessionsAllowed && (reason != E_MSP_DISABLE_REASON_USER_REQUEST)) {

                stat = MSP_STATUS_INVALID_REQUEST;
                break;
            }

            if (sessionsAllowed)
                reason = E_MSP_DISABLE_REASON_INVALID;

            //  To enable transcode once the scanning is completed..
            //  Reset the disable reason to invalid
            stat = pSessionMgr->SetProperty (
                                          E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON,
                                          &reason);

            currReason = pSessionMgr->GetReasonToDisableTranscode();

            // User might be trying to enable Trancode but
            // either smart-card or drm  etc., might be unavailable at the moment
            // in which case Transcode should not be enabled.
            if (E_MSP_DISABLE_REASON_INVALID != currReason) {

                sessionsAllowed = FALSE;
                memcpy (value, (void *)&sessionsAllowed, sizeof (sessionsAllowed));

                stat = pSessionMgr->SetProperty (
                                             E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON,
                                             &currReason);
            }
#endif /* ENABLE_SYNC_AND_GO */
            break;

            default:
                break;
        }

        if (stat)
            break;

        stat = pSessionMgr->SetProperty (msp_prop, value);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}


MSP_STATUS MSP_RegNotifyFunc (IN MSP_CLIENT_ID client_id,
                              IN List sess_type_list,
                              IN List sess_handle_list,
                              IN MSP_NOTIFY_FUNC notify_func)
{
    MSP_STATUS stat;

    do {

        stat = (CMediaSessionNotificationMgr::GetInstance ())->AddToNotificationList (
                                                                         client_id,
                                                                         sess_type_list,
                                                                         sess_handle_list,
                                                                         notify_func);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS  MSP_CreateSessionViewHandle (IN MSP_VIEW_CREATE_PARAMS view_params,
                                         OUT MSP_VIEW_HANDLE *view_handle,
                                         OUT BOOL *is_reordering_allowed)
{
    MSP_STATUS stat;

    do {

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (view_params,
                                                                   view_handle,
                                                                   is_reordering_allowed);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS  MSP_DestroySessionViewHandle (IN MSP_VIEW_HANDLE view_handle)
{
    MSP_STATUS stat;

    do {

        stat = (CMediaSessionViewMgr::GetInstance ())->DestroyView (view_handle);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS  MSP_GetSessionList (IN MSP_VIEW_HANDLE view_handle,
                                OUT List sessions_list)
{
    MSP_STATUS stat;

    do {

        stat = (CMediaSessionMgr::GetInstance ())->GetSessionList (view_handle,
                                                                   sessions_list);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_PromoteSession (IN MSP_VIEW_HANDLE view_handle,
                               IN MEDIA_SESSION_HANDLE session_handle,
                               IN ULONG num_steps)
{
    BOOL isBusy;
    MSP_STATUS stat = MSP_STATUS_OK;
    REORDER_PARAMS reorderParams;
    MEDIA_SESSION_TYPE sessionType;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();

    do {

        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_TYPE,
                                                     &sessionType);

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        reorderParams.type = E_REORDER_TYPE_PROMOTE;
        reorderParams.view_handle = view_handle;
        reorderParams.steps = num_steps;

        stat = pSessionMgr->ReorderSession (session_handle, &reorderParams);

    } while (FALSE);

    return stat;
}

MSP_STATUS MSP_DemoteSession (IN MSP_VIEW_HANDLE view_handle,
                              IN MEDIA_SESSION_HANDLE session_handle,
                              IN ULONG num_steps)
{
    BOOL isBusy;
    MSP_STATUS stat = MSP_STATUS_OK;
    REORDER_PARAMS reorderParams;
    MEDIA_SESSION_TYPE sessionType;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();

    do {

        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_TYPE,
                                                     &sessionType);

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        reorderParams.type = E_REORDER_TYPE_DEMOTE;
        reorderParams.view_handle = view_handle;
        reorderParams.steps = num_steps;

        stat = pSessionMgr->ReorderSession (session_handle, &reorderParams);

    } while (FALSE);

    return stat;
}


void MSP_FindSession (IN MEDIA_SESSION_QUERY_INFO query_info,
                      OUT MEDIA_SESSION_HANDLE *session_handle)
{
    MSP_STATUS stat;

    do {

        stat = (CMediaSessionMgr::GetInstance ())->FindSession (&query_info,
                                                                session_handle);

        if (stat != MSP_STATUS_OK) {

            *session_handle = INVALID_HANDLE_VALUE;
            break;
        }

    } while (FALSE);
}

MSP_STATUS MSP_SetSessionPosition (IN MSP_VIEW_HANDLE view_handle,
                                   IN MEDIA_SESSION_HANDLE session_handle,
                                   ULONG new_posn,
                                   ULONG user_data)
{
    MSP_STATUS stat;
    BOOL isBusy;
    MEDIA_SESSION_TYPE sessionType;
    CMediaSessionMgr *pSessionMgr = CMediaSessionMgr::GetInstance ();
    MEDIA_SESSION_EVENT mspEvent = {0};
    REORDER_PARAMS reorderParams ;
    ULONG sessionListPosn = 0;

    do {

        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_TYPE,
                                                     &sessionType);

        if (stat != MSP_STATUS_OK) {
            // GetMediaSessionProperty may return MSP_STATUS_INVALID_HANDLE
            break;
        }

        isBusy = pSessionMgr->GetIsBusyStatus (sessionType);

        if (isBusy) {

            stat = MSP_STATUS_BUSY;
            break;
        }

        if (INVALID_HANDLE_VALUE == view_handle) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        stat = pSessionMgr->GetMediaSessionProperty (session_handle,
                                                     E_SESSION_PROP_LIST_POSN,
                                                     &sessionListPosn);

        if ((new_posn == sessionListPosn) ||
            (new_posn <= 0)) {

            stat = MSP_STATUS_INVALID_PARAM;
            break;
        }

        pSessionMgr->FindReorderTypeAndSteps (sessionListPosn,
                                                new_posn,
                                                &reorderParams);

        reorderParams.view_handle = view_handle;
        reorderParams.new_posn = new_posn;
        reorderParams.user_data = user_data;

        mspEvent.event = E_MSP_EVENT_REORDER_SESSION;
        mspEvent.data = session_handle;
        mspEvent.payload = &reorderParams;
        mspEvent.payload_size = sizeof(reorderParams);

#ifdef ASYNC_MSP_API
        stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        if (stat != MSP_STATUS_OK)
            break;

        stat = MSP_STATUS_ASYNC;
#else
        stat = (CMediaSessionMgr::GetInstance ())->ReorderSession (session_handle, &reorderParams);

#endif
    } while(0);

    return stat;
}

MSP_STATUS MSP_DestoryAllSessions(ULONG *handle,
                                    ULONG *no_of_trans_ids,
                                    MEDIA_SESSION_DESTROY_OPTION destroy_option,
                                    MSP_GROUP_DELETION_CONFIRMATION_CALLBACK callback_fun_ptr)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_EVENT mspEvent = {0};
    MEDIA_SESSION_TYPE sessionType = E_TRANSCODE_MEDIA_SESSION;
    do
    {
        if(E_SESSION_DESTROY_ALL_SESSIONS == destroy_option)
        {
            mspEvent.payload = &sessionType;
            mspEvent.payload_size = sizeof (sessionType);

            mspEvent.mspGroupDel.handle = handle;
            mspEvent.mspGroupDel.payload_size = *no_of_trans_ids;
            mspEvent.mspGroupDel.destroy_option = destroy_option;
            mspEvent.mspGroupDel.cb_func_ptr = callback_fun_ptr;

            if(NULL == (mspEvent.mspGroupDel.payload = (void *)malloc(sizeof(ULONG) * (*no_of_trans_ids))))
            {
                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            memset(mspEvent.mspGroupDel.payload, 0, sizeof(ULONG) * (*no_of_trans_ids));
            memcpy((void *)mspEvent.mspGroupDel.payload, (const void *)handle, (sizeof(ULONG) * (*no_of_trans_ids)));

            mspEvent.event = E_MSP_EVENT_CLEAR_MSP_SESSIONS_IN_GROUP;
        }
        else
        {
            stat = MSP_STATUS_NOT_SUPPORTED;
        }

        if(MSP_STATUS_OK == stat)
        {
            stat = (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
            if (MSP_STATUS_OK != stat)
            {
                stat = MSP_STATUS_ERR;
                free(mspEvent.mspGroupDel.payload);
            }
        }
    }while(FALSE);
    return stat;
}
