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
*  File Name            :   cmediasessioneventmgr.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Implementation of class CMediaSessionEventMgr.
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

#include "cmediasessioneventmgr.hpp"
#include "cmsphelper.hpp"
#include "cmediasessionmgr.hpp"

CMediaSessionEventMgr::CMediaSessionEventMgr ()
                     : CLoggedObject ("MSEVM"),
                       m_eventSrcMutex ()
{
}


MSP_STATUS CMediaSessionEventMgr::FindMediaSession (MEDIA_SESSION_EVENT_SRC_TYPE srcType,
                                                    MEDIA_SESSION_EVENT_SRC_HANDLE srcHandle,
                                                    MEDIA_SESSION_HANDLE *pSessHandle)
{
    MSP_STATUS stat = MSP_STATUS_NOT_FOUND;
    MEDIA_SESSION_SRC_INFO *pSrcInfo;
    CLock lock(m_eventSrcMutex);

    do {

        if (E_EVENT_SRC_TYPE_UNDEF == srcType) {

            stat = MSP_STATUS_INVALID_PARAM;
            break;
        }

        for (pSrcInfo = (MEDIA_SESSION_SRC_INFO *) m_eventSrcList[srcType].GetFirst (); pSrcInfo;
             pSrcInfo = (MEDIA_SESSION_SRC_INFO *) m_eventSrcList[srcType].GetNext ()) {

            if (pSrcInfo->src_handle == srcHandle) {

                *pSessHandle = pSrcInfo->sess_handle;
                stat = MSP_STATUS_OK;
                break;
            }
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionEventMgr::AddMediaSessionEventSrc (MEDIA_SESSION_HANDLE sessHandle,
                                                           MEDIA_SESSION_EVENT_SRC_TYPE srcType,
                                                           MEDIA_SESSION_EVENT_SRC_PARAMS srcParams,
                                                           MEDIA_SESSION_EVENT_SRC_HANDLE srcHandle)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_SRC_INFO *pSrcInfo;
    CLock lock(m_eventSrcMutex);

    do {

        if ((INVALID_HANDLE_VALUE == sessHandle) || (E_EVENT_SRC_TYPE_UNDEF == srcType)) {

            stat = MSP_STATUS_INVALID_PARAM;
            break;
        }

        pSrcInfo = (MEDIA_SESSION_SRC_INFO *) malloc (sizeof (MEDIA_SESSION_SRC_INFO));

        if (NULL == pSrcInfo) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        pSrcInfo->sess_handle = sessHandle;
        pSrcInfo->src_handle = srcHandle;
        pSrcInfo->src_params = srcParams;

        m_eventSrcList[srcType].Add ((void *) pSrcInfo);

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionEventMgr::AddMediaSessionEventSources (MEDIA_SESSION_HANDLE sessHandle,
                                                               CList *pEvtSrcList)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_SRC_INFO *pSrcInfo;
    MEDIA_SESSION_EVENT_SRC_INFO *pEvtSrcInfo;
    CLock lock (m_eventSrcMutex);

    do {

        if ((INVALID_HANDLE_VALUE == sessHandle) || (NULL == pEvtSrcList)) {

            stat = MSP_STATUS_INVALID_PARAM;
            break;
        }

        for (pEvtSrcInfo = (MEDIA_SESSION_EVENT_SRC_INFO *) pEvtSrcList->GetFirst (); pEvtSrcInfo;
             pEvtSrcInfo = (MEDIA_SESSION_EVENT_SRC_INFO *) pEvtSrcList->GetLast ()) {

            pSrcInfo = (MEDIA_SESSION_SRC_INFO *) malloc (sizeof (MEDIA_SESSION_SRC_INFO));

            if (NULL == pSrcInfo) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            *pSrcInfo = pEvtSrcInfo->src_info;

            m_eventSrcList[pEvtSrcInfo->src_type].Add ((void *) pSrcInfo);
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionEventMgr::RemoveMediaSessionEventSrc (MEDIA_SESSION_HANDLE sessHandle,
                                                              MEDIA_SESSION_EVENT_SRC_TYPE srcType,
                                                              MEDIA_SESSION_EVENT_SRC_HANDLE srcHandle)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_SRC_INFO *pSrcInfo;
    CLock lock(m_eventSrcMutex);
    ULONG i;

    do {

        if (INVALID_HANDLE_VALUE == sessHandle) {

            stat = MSP_STATUS_INVALID_PARAM;
            break;
        }

        for (i = 0; i < m_eventSrcList[srcType].Count (); i++) {

            pSrcInfo = (MEDIA_SESSION_SRC_INFO *) m_eventSrcList[srcType].Get (i);

            if (pSrcInfo->sess_handle != sessHandle)
                continue;

            m_eventSrcList[srcType].RemoveCurrent ();
            free (pSrcInfo);
            i--;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionEventMgr::RemoveMediaSessionEventSources (MEDIA_SESSION_HANDLE sessHandle,
                                                                  MEDIA_SESSION_EVENT_SRC_PARAMS srcParams)
{
    int i;
    ULONG j;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_SRC_INFO *pSrcInfo;
    CLock lock(m_eventSrcMutex);

    do {

        if (INVALID_HANDLE_VALUE == sessHandle) {

            stat = MSP_STATUS_INVALID_PARAM;
            break;
        }

        for (i = 0; i < MAX_SRC_TYPES; i++) {

            for (j = 0; j < m_eventSrcList[i].Count (); j++) {

                pSrcInfo = (MEDIA_SESSION_SRC_INFO *) m_eventSrcList[i].Get (j);

                if (pSrcInfo->sess_handle != sessHandle)
                    continue;

                if (srcParams.src_lifetime < pSrcInfo->src_params.src_lifetime)
                    continue;

                m_eventSrcList[i].RemoveCurrent ();
                free (pSrcInfo);
                j--;
            }
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionEventMgr::RemoveMediaSession (MEDIA_SESSION_HANDLE sessHandle)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_EVENT_SRC_PARAMS srcParams;

    srcParams.src_lifetime = E_LIFETIME_SESSION_DURATION;

    stat = RemoveMediaSessionEventSources (sessHandle, srcParams);

    return stat;
}

CMediaSessionEventMgr* CMediaSessionEventMgr::GetInstance ()
{
    static CMediaSessionEventMgr eventMgr;

    return (&eventMgr);
}

XSTATUS CMediaSessionEventMgr::PSCNotifyFunc (XCLIENT_ID clientId,
                                              XCLIENT_notifyParams *pNotifyParams)
{
#ifdef ENABLE_SYNC_AND_GO
    CMediaSessionEventMgr *pEvtMgr;
    MEDIA_SESSION_EVENT mspEvent = {0};
    do
    {
        pEvtMgr = CMediaSessionEventMgr::GetInstance ();
        if (NULL == pNotifyParams)
        {
            pEvtMgr->Log (E_LEVEL_INFO, "Catalog notification param is NULL !!!");
            break;
        }
        switch(pNotifyParams->reason)
        {
            case E_XSETUP_NOTIFY_VALUE_CHANGED:
            {
                switch (pNotifyParams->identifier)
                {
                    case E_XSETUP_PROP_END_RECORD_GUARD_TIME:
                    {
                        mspEvent.event = E_MSP_EVENT_XSETUP_PROPERTY_UPDATE;
                        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
                    }
                    break;

                    default:
                        //rest of the property updates are not required to be handled
                        break;
                }
            }
            break;

            default:
                break;
        }
    } while (FALSE);
#endif
        return XSTATUS_OK;
}



/* Call back function for PSC to MSP Communication */
void CMediaSessionEventMgr::PVRDBNotifyClBk(DBC_CLIENT_HANDLE   client_handle,
                            uint32_t            event,
                            void *              payload)
{
    switch(event) {
        case EVENT_DBP_DB_CREATED:
            break;
        case EVENT_DBP_DB_CLOSED:
            DBP_ConfirmStopDeviceActivity();
            break;
        default:
#ifdef ENABLE_SYNC_AND_GO
            CMediaSessionEventMgr::InternalNotificationClBk(client_handle, payload);
#endif
            break;
    }
}

#ifdef ENABLE_SYNC_AND_GO
void CMediaSessionEventMgr::InternalNotificationClBk(DBC_CLIENT_HANDLE   client_handle,
                            void *              payload)
{
        CMediaSessionEventMgr *pEvtMgr;
        MEDIA_SESSION_EVENT mspEvent = {0};
        DBP_NOTIFY_PL    *pl = (DBP_NOTIFY_PL *)payload;
        do {
            pEvtMgr = CMediaSessionEventMgr::GetInstance ();
            if (NULL == pl) {
                pEvtMgr->Log (E_LEVEL_INFO, "DP notification param is NULL !!!");
                break;
            }
            switch  (pl->reason) {
                /* CATALOG: Event added/deleted/changed notifications */
                case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
                    switch (pl->result.unsigned_val) {

                        case EMD_PLANNER_PROP_XTV_EVENT_STATUS:
                        case EMD_PLANNER_PROP_IS_REVIEW_BUFFER:
                        case EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS:
                        case EMD_PLANNER_PROP_IS_CA_VIEWED:
                        case EMD_PLANNER_PROP_RECORD_BOOKING_STATUS:
                            //Find all transcode booking in the catalog for given source program id
                            pEvtMgr->FindAllTranscodeBookings (pl);
                            break;

                        default:
                            //rest of the property updates are not required to be handled
                            break;

                    }
                    break;

                case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
                case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
                        //Find all transcode booking in the catalog for given source program id
                        pEvtMgr->FindAllTranscodeBookings (pl);

                    break;

                case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
                    //check availabe free space meets the threshold value set by session mgr ..
                    // if yes then only inform disk space available to session mgr.
                    if (TRUE == pEvtMgr->IsDiskFreeSpaceThresholdReached ()) {

                            //reset the threshold value set by Session Mgr...
                            pEvtMgr->SetDiskFreeSpaceThreshold (0);

                            mspEvent.event = E_MSP_EVENT_DISK_FREE_SPACE_AVAILABLE;
                            (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
                    }

                    break;

                default:
                    break;

            }
        } while (FALSE);
}
#endif

void CMediaSessionEventMgr::RCMRetryFunc (XRCM_JOB_HANDLE rcmJobHandle)
{
    MSP_STATUS stat;
    CMediaSessionEventMgr *pEvtMgr;
    MEDIA_SESSION_EVENT mspEvent = {0};
    MEDIA_SESSION_HANDLE mediaSessionHandle;

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        stat = pEvtMgr->FindMediaSession (E_EVENT_SRC_TYPE_RCM, rcmJobHandle, &mediaSessionHandle);

        if (stat != MSP_STATUS_OK) {

            pEvtMgr->Log (E_LEVEL_SEVERE, "Media session not found for RCM job %x", rcmJobHandle);
            break;
        }

        mspEvent.sess_handle = mediaSessionHandle;
        mspEvent.src_handle = rcmJobHandle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_RCM;
        mspEvent.event = E_MSP_EVENT_RCM_RETRY;
        mspEvent.data = 0;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}

void CMediaSessionEventMgr::RCMPerformInstructionFunc (RCM_INSTRUCTION_ITERATOR instructionIterator)
{
    MEDIA_SESSION_EVENT mspEvent = {0};

    do {

        mspEvent.sess_handle = INVALID_HANDLE_VALUE;
        mspEvent.src_handle = INVALID_HANDLE_VALUE;
        mspEvent.src_type = E_EVENT_SRC_TYPE_RCM;
        mspEvent.event = E_MSP_EVENT_RCM_INSTRUCTION_SET;
        mspEvent.data = instructionIterator;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}

#ifdef ENABLE_PDL_SUPPORT
void CMediaSessionEventMgr::CTMProgressNotifyFunc (CTM_TRANSFER_HANDLE transferHandle,
                                                   CTM_LISTENER_PROGRESS_NOTIFY_EVENT event,
                                                   CTM_LISTENER_NOTIFY_PARAMS_HANDLE listenerHandle)
{
    XSTATUS status;
    MEDIA_SESSION_HANDLE sessionHandle;
    MEDIA_SESSION_EVENT mspEvent = {0};
    MEDIA_SESSION_CTM_PAYLOAD ctmPayload;
    CMediaSessionEventMgr *pEvtMgr;

    do {
        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        status = CTM_LISTENER_GetCurrByteCount (listenerHandle, &ctmPayload.curr_byte_count);

        if (status != XSTATUS_OK)
            break;

        status = CTM_LISTENER_GetPrevByteCount (listenerHandle, &ctmPayload.prev_byte_count);

        if (status != XSTATUS_OK)
            break;

        status = CTM_LISTENER_GetCurrTimeStamp (listenerHandle, &ctmPayload.curr_time_stamp);

        if (status != XSTATUS_OK)
            break;

        status = CTM_LISTENER_GetPrevTimeStamp (listenerHandle, &ctmPayload.prev_time_stamp);

        if (status != XSTATUS_OK)
            break;

        status = CTM_LISTENER_GetFileByteCount (listenerHandle, &ctmPayload.total_byte_count);

        if (status != XSTATUS_OK)
            break;

        status = CTM_LISTENER_GetUserData (listenerHandle, &sessionHandle);

        if (status != XSTATUS_OK)
            break;

        mspEvent.sess_handle = sessionHandle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_CTM;
        mspEvent.src_handle = transferHandle;
        mspEvent.payload = &ctmPayload;
        mspEvent.payload_size = sizeof (ctmPayload);
        mspEvent.event = event;
        mspEvent.data = E_CTM_NOTIFY_TYPE_PROGRESS;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);

    if (status)
        pEvtMgr->Log (E_LEVEL_SEVERE, "Error getting progress details for xfer %d !!!", transferHandle) ;
}

void CMediaSessionEventMgr::CTMStateNotifyFunc (CTM_SESSION_HANDLE ctmSessionHandle,
                                                CTM_TRANSFER_HANDLE transferHandle,
                                                CTM_CONTENT_TYPE tranferType,
                                                CTM_TRANSFER_EVENT event,
                                                CTM_LISTENER_NOTIFY_PARAMS_HANDLE listenerHandle)
{
    XSTATUS status = XSTATUS_OK;
    MEDIA_SESSION_HANDLE sessionHandle;
    MEDIA_SESSION_EVENT mspEvent = {0};
    CTM_TRANSFER_ERROR ctmError;
    CMediaSessionEventMgr *pEvtMgr;
    CTM_NFY_EXT_INFO_VAL extInfo = {{0}};
    char redirectURL [IP_DEFS_MAX_HTTP_URL_LEN] = {0};
    XI64 contentSize = {{0}}; // in bytes

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        status = CTM_LISTENER_GetUserData (listenerHandle, &sessionHandle);

        if (status != XSTATUS_OK)
            break;

    #if 0

        stat = pEvtMgr->FindMediaSession (E_EVENT_SRC_TYPE_CTM, ctmSessionHandle, &sessionHandle);

        if (stat != MSP_STATUS_OK)
            break;

    #endif

        mspEvent.sess_handle = sessionHandle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_CTM;
        mspEvent.src_handle = transferHandle;
        mspEvent.event = event;
        mspEvent.data = E_CTM_NOTIFY_TYPE_STATE;

        switch (event) {

            case E_CTM_TRANSFER_EV_STARTED:

                status = CTM_LISTENER_GetFileByteCount (listenerHandle, &contentSize);

                if (status != XSTATUS_OK)
                    break;

                mspEvent.payload = &contentSize;
                mspEvent.payload_size = sizeof(XI64);

                break;

            case E_CTM_TRANSFER_EV_ERROR:

                status = CTM_LISTENER_GetErrorCode (listenerHandle, &ctmError);

                if (status != XSTATUS_OK)
                    break;

                mspEvent.xtra_data = ctmError;

                switch (ctmError) {

                    case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
                    case XSTATUS_IP_ERR_CONTENT_GONE:

                        // Get the redirection URL and store the same.

                        status = CTM_LISTENER_GetExtendedInfo (listenerHandle,
                                                               E_CTM_LISTENER_NFY_URL_REDIRECTION,
                                                               &extInfo);

                        pEvtMgr->Log (E_LEVEL_INFO, "Redirection URL is %s", extInfo.pUrlRedirection);

                        mspEvent.payload = redirectURL;
                        mspEvent.payload_size = sizeof (redirectURL);

                        if (0 == strcmp (extInfo.pUrlRedirection, ""))
                            break;

                        strcpy (redirectURL, extInfo.pUrlRedirection);
                        break;

                    default:
                        // Do nothing...
                        break;
                }

                break;

            default:
                break;

            }

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);

    if (status)
        pEvtMgr->Log (E_LEVEL_SEVERE, "Error getting state details for xfer %d !!!", transferHandle) ;
}

void CMediaSessionEventMgr::IMPEXPNotifyFunc (IMPEXP_HANDLE importHandle,
                                              IMPEXP_SESSION_CALLBACK_EVENT event,
                                              XSTATUS stat,
                                              void* tag)
{
    MEDIA_SESSION_EVENT mspEvent = {0};

    do {

        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE) tag;

        mspEvent.src_handle = importHandle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_IMPEXP;

        mspEvent.event = event;
        mspEvent.data = stat;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}
void CMediaSessionEventMgr::FLMNotifyOpenFunc (FLM_CallbackObject* cb,
                                               FLM_STATUS flm_stat)
{

    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionEventMgr *pEvtMgr;

    do {
        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        pEvtMgr->Log (E_LEVEL_INFO,
                               "FLM Open notification for FLM_handle: 0x%x stat: %d sessionHandle: 0x%x",
                               cb->handle, flm_stat, (MEDIA_SESSION_HANDLE)cb->privateData);

        mspEvent.src_handle = cb->handle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_FLM;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)cb->privateData;

        mspEvent.event = E_MSP_EVENT_FLM_OPEN_DONE;
        mspEvent.data = flm_stat;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);

}

void CMediaSessionEventMgr::FLMNotifyCloseFunc (FLM_CallbackObject* cb,
                                                FLM_STATUS flm_stat)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionEventMgr *pEvtMgr;

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        pEvtMgr->Log (E_LEVEL_INFO,
                      "FLM close notification for FLM_handle 0x%x stat %d sessionHandle 0x%x",
                      cb->handle, flm_stat, (MEDIA_SESSION_HANDLE)cb->privateData);

        mspEvent.src_handle = cb->handle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_FLM;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)cb->privateData;
        mspEvent.event = E_MSP_EVENT_FLM_CLOSE_DONE;
        mspEvent.data = flm_stat;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}

 void CMediaSessionEventMgr::FLMNotifySetOptFunc (FLM_CallbackObject* cb,
                                                  FLM_STATUS flm_stat)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionEventMgr *pEvtMgr;

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

     pEvtMgr->Log (E_LEVEL_INFO,
                   "FLM setOpt notification for FLM_handle 0x%x stat %d sessionHandle 0x%x",
                   cb->handle, flm_stat, (MEDIA_SESSION_HANDLE)cb->privateData);

        mspEvent.src_handle = cb->handle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_FLM;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)cb->privateData;
        mspEvent.event = E_MSP_EVENT_FLM_SETOPT_DONE;
        mspEvent.data = flm_stat;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}
 void CMediaSessionEventMgr::FLMNotifyGetInfoFunc (FLM_CallbackObject* cb,
                                                   FLM_STATUS flm_stat)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionEventMgr *pEvtMgr;

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        pEvtMgr->Log (E_LEVEL_INFO,
                      "FLM GetInfo notification for FLM_handle 0x%x stat %d sessionHandle 0x%x ",
                      cb->handle, flm_stat, (MEDIA_SESSION_HANDLE)cb->privateData);

        mspEvent.src_handle = cb->handle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_FLM;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)cb->privateData;
        mspEvent.event = E_MSP_EVENT_FLM_READINFO_DONE;
        mspEvent.data = flm_stat;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}

void CMediaSessionEventMgr::FLMNotifyAbortFunc (FLM_CallbackObject* cb,
                                                FLM_STATUS flm_stat)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionEventMgr *pEvtMgr;

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        pEvtMgr->Log (E_LEVEL_INFO,
                      "FLM abort notification for FLM_handle 0x%x stat %d sessionHandle 0x%x",
                      cb->handle, flm_stat, (MEDIA_SESSION_HANDLE)cb->privateData);

        mspEvent.src_handle = cb->handle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_FLM;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)cb->privateData;
        mspEvent.event = E_MSP_EVENT_FLM_CANCEL_READ_DONE;
        mspEvent.data = flm_stat;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}

void CMediaSessionEventMgr::FLMNotifyReadDataFunc(FLM_CallbackObject* cb,
                                                  FLM_size_t size,
                                                  FLM_STATUS flm_stat)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionEventMgr *pEvtMgr;

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        pEvtMgr->Log (E_LEVEL_INFO,
                      "FLM ReadData notification for FLM_handle 0x%x stat %d sessionHandle 0x%x",
                      cb->handle, flm_stat, size, (MEDIA_SESSION_HANDLE)cb->privateData);

        mspEvent.src_handle = cb->handle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_FLM;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)cb->privateData;
        mspEvent.event = E_MSP_EVENT_FLM_READ_DATA_DONE;
        mspEvent.data = flm_stat;
        mspEvent.xtra_data = size;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);
}

void CMediaSessionEventMgr::FLMNotifyReadHeaderFunc (FLM_CallbackObject* cb,
                                                     FLM_size_t size,
                                                     FLM_STATUS stat)
{
    CMediaSessionEventMgr *pEvtMgr;

    /* Not implemented , as its not required */
    pEvtMgr = CMediaSessionEventMgr::GetInstance ();

    pEvtMgr->Log (E_LEVEL_INFO,
                  "FLM ReadHeader notification for FLM_handle 0x%x is not handled",
                  cb->handle);

}

void CMediaSessionEventMgr::FLMNotifyWriteHeaderFunc (FLM_CallbackObject* cb,
                                                     FLM_size_t size,
                                                     FLM_STATUS stat)
{
    CMediaSessionEventMgr *pEvtMgr;

    pEvtMgr = CMediaSessionEventMgr::GetInstance ();

    /* Not implemented , as of now its not required */
    pEvtMgr->Log (E_LEVEL_INFO,
                 "FLM WriteHeader notification for FLM_handle 0x%x is not hanlded",
                  cb->handle);
}

void CMediaSessionEventMgr::FLMNotifyWriteDataFunc (FLM_CallbackObject* cb,
                                                    FLM_size_t size,
                                                    FLM_STATUS stat)
{
    CMediaSessionEventMgr *pEvtMgr;

    pEvtMgr = CMediaSessionEventMgr::GetInstance ();

    /* Not implemented , as of now its not required */
    pEvtMgr->Log (E_LEVEL_INFO,
                  "FLM WriteData notification for FLM_handle 0x%x is not handled",
                  cb->handle);
}

void CMediaSessionEventMgr::FLMNotifyErrorFunc (FLM_CallbackObject* cb, FLM_STATUS stat)
{
    CMediaSessionEventMgr *pEvtMgr;

    pEvtMgr = CMediaSessionEventMgr::GetInstance ();

    /* Not implemented , as of now its not required */
    pEvtMgr->Log (E_LEVEL_INFO,
                 "FLM Error notification for FLM_handle 0x%x is not handled",
                 cb->handle);
 }
#endif /* ENABLE_PDL_SUPPORT */

void CMediaSessionEventMgr::FindAllTranscodeBookings (DBP_NOTIFY_PL *pNotifyParams)
{
#ifdef ENABLE_SYNC_AND_GO
    int numTransformProgHandles = 0;
    XBOOL value = XFALSE;
    MEDIA_SESSION_CATALOG_UPDATE_LIST catalogUpdate = {0};
    XEVENT_STATUS eventStatus = E_XEVENT_STAT_ILLEGAL;
    XDOWNLOAD_BOOKING_STATUS downloadStatus = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
    UBYTE val;
    MEDIA_SESSION_STATE state;
    int i = 0;
    ULONG m_prog_id = 0;
    ULONG int_trans_prog_id[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
    ULONG int_transcode_msp_state[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};

     do {
        m_prog_id = pNotifyParams->identifier;

        if (EMD_PLANNER_PROP_XTV_EVENT_STATUS == pNotifyParams->result.unsigned_val)
        {
            (CMSPHelper::GetInstance ())->GetDPProperty( m_prog_id,
                                                      E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                                      &value);
            if (value)
            {
                /*Allows to book  downloading PDL events by getting E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS*/
                (CMSPHelper::GetInstance ())->GetDPProperty (m_prog_id,
                                    E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                    (void *) &downloadStatus);

                if (E_XDOWNLOAD_BOOKING_STATUS_ENDED != downloadStatus)
                {
                    break;
                }
            }
            else
            {
                (CMSPHelper::GetInstance ())->GetDPProperty( m_prog_id,
                                            E_XCATALOG_PROP_EVENT_STATUS,
                                            (XULONG*)&eventStatus);

            if (E_XEVENT_STAT_FAILED_RECORDING == eventStatus) {
                break;

                }
            }
        }

        if (  DP_API_STATUS_NOT_OK == FindAllTranscodeDBBookings (m_prog_id, int_trans_prog_id, int_transcode_msp_state, &numTransformProgHandles))
        {
            break;
        }

        if (0 == numTransformProgHandles)
        {
            break;
        }

        for (i = 0; i < numTransformProgHandles; i++) {

            Log (E_LEVEL_INFO, "Catalog property update::trans_prog_id = %d state: %d ", int_trans_prog_id[i], int_transcode_msp_state[i]);

            if (E_SESSION_STATE_SCHEDULED == (MEDIA_SESSION_STATE)int_transcode_msp_state[i])
            {
                catalogUpdate.trans_prog_id = int_trans_prog_id[i];
                catalogUpdate.notify_reason = pNotifyParams->reason;
                catalogUpdate.data =  pNotifyParams->result.unsigned_val;//property number
                catalogUpdate.num_prog_handles = 1;
                AddCatalogUpdateToList (catalogUpdate);
            }
        }
    }while (FALSE);

    return;
#endif /* #ifdef ENABLE_SYNC_AND_GO */
}

void CMediaSessionEventMgr::SetDiskFreeSpaceThreshold (ULONG diskFreeSpaceThreshold)
{
#ifdef ENABLE_SYNC_AND_GO

    CLock lock (m_eventSrcMutex);

    m_diskSpaceThresholdKB = diskFreeSpaceThreshold;

    Log (E_LEVEL_INFO, "SetDiskFreeSpaceThreshold: %x", m_diskSpaceThresholdKB);
    return;
#endif /* #ifdef ENABLE_SYNC_AND_GO */
}

#ifdef ENABLE_SYNC_AND_GO

void CMediaSessionEventMgr::AddCatalogUpdateToList (MEDIA_SESSION_CATALOG_UPDATE_LIST catalogUpdate)
{
    MEDIA_SESSION_CATALOG_UPDATE_LIST *pUpdateInfo;
    CLock lock (m_catalogListMutex);

    do {

        pUpdateInfo = (MEDIA_SESSION_CATALOG_UPDATE_LIST *) malloc (sizeof (MEDIA_SESSION_CATALOG_UPDATE_LIST));

        if (NULL == pUpdateInfo) {

            Abort (__FILE__, __LINE__, "Memory Allocation Failed !!!");
            break;
        }

        *pUpdateInfo = catalogUpdate;

        m_catalogUpdateList.Add ((void *)pUpdateInfo);

    }while (FALSE);
}

void CMediaSessionEventMgr::GetCatalogUpdateList (CList *catalogUpdateList)
{
    MEDIA_SESSION_CATALOG_UPDATE_LIST *pUpdateInfo;
    ULONG i = 0;
    CLock lock (m_catalogListMutex);

    //check for catalog udpates on timer expiry
    for (i = 0; i < m_catalogUpdateList.Count (); i++) {

        pUpdateInfo = (MEDIA_SESSION_CATALOG_UPDATE_LIST *) m_catalogUpdateList.Get (i);

        catalogUpdateList->Add ((void *)pUpdateInfo);

    }
    m_catalogUpdateList.Clear();


}

BOOL CMediaSessionEventMgr::IsDiskFreeSpaceThresholdReached (void)
{
    ULONG diskFreeSpace = 0;
    BOOL thresholdReached = FALSE;
    MSP_STATUS stat = MSP_STATUS_OK;
    CLock lock (m_eventSrcMutex);

    do {
        //If size is zero then SessionMgr is not interested to know free disk space notification...
        // so break hree
        if (!m_diskSpaceThresholdKB)
            break;

        stat = GetDiskFreeSpace (&diskFreeSpace);

        if (stat)
            break;

        //compare the current availbe disk free space with threshold value set by session mgr.
        //If threshold is met, inform free space availability to Session Mgr..
        if (diskFreeSpace < m_diskSpaceThresholdKB)
            break;

        thresholdReached = TRUE;

    }while (FALSE);

    return thresholdReached;
}

MSP_STATUS CMediaSessionEventMgr::GetDiskFreeSpace (ULONG *diskFreeSpace)
{
    XCATHANDLE catHandle;
    BOOL isCatLocked = FALSE;
    XSTATUS status = XSTATUS_OK;
    XBOOL addDeleted = XTRUE;
    XBOOL removeBooked = XTRUE;
    XULONG availableFreeSize = 0;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        *diskFreeSpace = 0;

        catHandle = (CMSPHelper::GetInstance ())->GetCatalogHandle();

        status = XCATALOG_Lock (catHandle);

        if ( XSTATUS_OK != status) {

            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "XCATALOG_Lock fails with err %d for %d", status, catHandle);
            break;
        }

        isCatLocked = TRUE;

        //Get free size available from catalog
        status = XCATALOG_ApproxedFreeDisk (catHandle, addDeleted, removeBooked, &availableFreeSize);

        if ( XSTATUS_OK != status) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_SEVERE, "Get available free disk from xcatalog failed !!!");
            break;
        }

        *diskFreeSpace = availableFreeSize;

    } while (FALSE);

    if (isCatLocked)
        status = XCATALOG_Unlock (catHandle);

    return stat;
}

USHORT CMediaSessionEventMgr::PlayerNotifyFunc (PLAYER_CLIENT_HANDLE handle,
                                                PLAYER_NOTIFY_PAYLOAD *payload)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionEventMgr *pEvtMgr;
    USHORT playerStat = PLAYER_STATUS_OK;

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        pEvtMgr->Log (E_LEVEL_INFO,
                      "Player notification for  player_sess_handle: 0x%x notification : 0x%x  reason: 0x%x",
                      payload->handle, payload->notification, payload->reason);

        mspEvent.src_handle = payload->handle;
        mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
        mspEvent.sess_handle = (MEDIA_SESSION_HANDLE)payload->session_user_data;

        mspEvent.event = payload->notification;
        mspEvent.data =  payload->reason;
        mspEvent.payload = payload->param.u_long;
        mspEvent.payload_size= sizeof (payload->param.u_long);

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);


    }while (FALSE);

    return playerStat;
}

SYSTEM_STATUS CMediaSessionEventMgr::FindAllTranscodeDBBookings(_in_ ULONG prog_id,
                                   _out_ ULONG *trans_id_list,
                                   _out_ ULONG *trans_stat_list,
                                   _out_ int *num_of_available_result)
{
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT result               = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[1]    = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE prop_val[XCATALOG_MAX_TRANS_PROFILE_IDS * 2]
                                            = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    SYSTEM_STATUS status                    = DP_API_STATUS_NOT_OK;
    USHORT count                            = 0;
    USHORT prop_index                       = 0;
    EMD_TRANSCODE_PROP pvr_prop_list[2]        = {
                                                    EMD_TRANSCODE_PROP_TRANSCODEID,
                                                    EMD_TRANSCODE_PROP_MSP_SESSION_STATE
                                                };

    /* Initialize the request properties */
    request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

    /* Initialize the filter properties */
    request.db_type = PVRDB_DB_TYPE_TRANSCODE;
    request.content_req_prop.num_props = 2;//sizeof(pvr_prop_list)/sizeof(EMD_TRANSCODE_PROP);
    request.filter_content.content_property = &ppvr_property[0];
    request.num_of_req_results = XCATALOG_MAX_TRANS_PROFILE_IDS;

    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_TRANSCODE_PROP_PROGRAMID,
        prog_id, request.filter_content.num_of_properties);

    /* Assign properties memory */
    for (count = 0,prop_index = 0; count < (XCATALOG_MAX_TRANS_PROFILE_IDS * request.content_req_prop.num_props); /* Incr in macro */)
    {
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &trans_id_list[prop_index], count);
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &trans_stat_list[prop_index], count);
        prop_index++;
    }

    /* Response properties */
    result.content_res_props = &prop_val[0];

    status = DBP_GetContent(&request, &result);
   *num_of_available_result = result.total_available_results;

   return status;
}
#endif /* ENABLE_SYNC_AND_GO */

