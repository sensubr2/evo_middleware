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

    do {

        pEvtMgr = CMediaSessionEventMgr::GetInstance ();

        if (NULL == pNotifyParams) {

            pEvtMgr->Log (E_LEVEL_INFO, "Catalog notification param is NULL !!!");
            break;
        }

        switch  (pNotifyParams->reason) {

            case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:

                switch (pNotifyParams->result.unsigned_val) {

                    case E_XCATALOG_PROP_EVENT_STATUS:
                    case E_XCATALOG_PROP_REVIEW_BUFFER:
                    case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:
                    case E_XCATALOG_PROP_CA_VIEWED:

                        //Find all transcode booking in the catalog for given source program id
                        pEvtMgr->FindAllTranscodeBookings (pNotifyParams);
                        break;

                    default:
                        //rest of the property updates are not required to be handled
                        break;

                }
                break;

            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:

                    //Find all transcode booking in the catalog for given source program id
                    pEvtMgr->FindAllTranscodeBookings (pNotifyParams);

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

            case E_XSETUP_NOTIFY_VALUE_CHANGED:

                switch (pNotifyParams->identifier) {

                    case E_XSETUP_PROP_END_RECORD_GUARD_TIME:

                        mspEvent.event = E_MSP_EVENT_XSETUP_PROPERTY_UPDATE;
                        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

                        break;

                    default:
                        //rest of the property updates are not required to be handled
                        break;
                }
                break;

            default:
                break;

        }
    } while (FALSE);
#endif

    return XSTATUS_OK;
}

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

void CMediaSessionEventMgr::FindAllTranscodeBookings (XCLIENT_notifyParams *pNotifyParams)
{
#ifdef ENABLE_SYNC_AND_GO
    int numTransformProgHandles = 0;
    XCATHANDLE catHandle;
    XPROGHANDLE srcProgHandle = INVALID_PROG_HANDLE;
    BOOL isCatLocked = FALSE;
    XSTATUS status = XSTATUS_OK;
    XBOOL value = XFALSE;
    MEDIA_SESSION_CATALOG_UPDATE_LIST catalogUpdate = {0};
    XEVENT_STATUS eventStatus = E_XEVENT_STAT_ILLEGAL;
    UBYTE val;
    MEDIA_SESSION_STATE state;
	int i = 0;

    do {

        catHandle = (CMSPHelper::GetInstance ())->GetCatalogHandle();

        status = XCATALOG_Lock (catHandle);

        if ( XSTATUS_OK != status) {

            Abort (__FILE__, __LINE__, "XCATALOG_Lock fails with err %d for %d", status, catHandle);
            break;
        }

        isCatLocked = TRUE;

        status = XCATALOG_FindById (catHandle,
                                    &srcProgHandle,
                                    pNotifyParams->identifier);

        if ( XSTATUS_OK != status)
            break;

        if (INVALID_PROG_HANDLE == srcProgHandle) {

            Log (E_LEVEL_INFO, "FindAllTranscodeBookings: source prog Handle is INVALID ");
            break;
        }

        if (E_XCATALOG_PROP_EVENT_STATUS == pNotifyParams->result.unsigned_val) {

            status = XCATALOG_GetPropBool (catHandle,
                                           srcProgHandle,
                                           E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                           &value);

            //if the catalog property udpate is E_XCATALOG_PROP_EVENT_STATUS for a PDL event
            // then no need to handle as we listen for PDL booking status update separately
            if (value) {
                Log (E_LEVEL_INFO, "Ignore Event Status Update for Download Event..");
                break;
            }

            status = XCATALOG_GetPropNumber (catHandle,
                                           srcProgHandle,
                                           E_XCATALOG_PROP_EVENT_STATUS,
                                             (XULONG*)&eventStatus);

            if (E_XEVENT_STAT_FAILED_RECORDING == eventStatus) {
                break;

            }
        }

        status = XCATALOG_FindAllTranscodeBookings (catHandle,
                                                    srcProgHandle,
                                                    &numTransformProgHandles,
                                                    catalogUpdate.prog_handles);

        if ( XSTATUS_OK != status)
            break;

        if (0 == numTransformProgHandles)
            break;

        Log (E_LEVEL_INFO, "catalog property update reason: %d for prop_no : [%d] numTransformProgHandles:[%d] transform_prg_handle: [%d]!!!",
                           pNotifyParams->reason, pNotifyParams->result.unsigned_val, numTransformProgHandles, catalogUpdate.prog_handles[0]) ;

        catalogUpdate.src_handle = srcProgHandle;
        catalogUpdate.notify_reason = pNotifyParams->reason;
        catalogUpdate.data =  pNotifyParams->result.unsigned_val; //property number
        catalogUpdate.num_prog_handles = numTransformProgHandles;

        for (i = 0; i < numTransformProgHandles; i++) {

            status = XCATALOG_GetPropNumber (catHandle,
                                             catalogUpdate.prog_handles[i],
                                             E_XCATALOG_PROP_MSP_SESSION_STATE,
                                             (XULONG *) &val);
            state = (MEDIA_SESSION_STATE) val;

            Log (E_LEVEL_INFO, "Catalog property update:: state: %d ", state);

            if (E_SESSION_STATE_SCHEDULED == (MEDIA_SESSION_STATE)state) {

                AddCatalogUpdateToList (catalogUpdate);
                break;
            }
        }

    }   while (FALSE);

    if (isCatLocked)
        status = XCATALOG_Unlock (catHandle);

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
    int i = 0;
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
#endif /* ENABLE_SYNC_AND_GO */

