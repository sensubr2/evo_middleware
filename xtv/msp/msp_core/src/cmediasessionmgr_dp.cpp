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
*  File Name            :   cmediasessionmgr.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Implementation of class CMediaSessionMgr.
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

#include "cmediasessionmgr.hpp"

CMediaSessionMgr::CMediaSessionMgr () : CLoggedObject ("MSM")
{
    m_initStatus = MSP_STATUS_INIT_FAILED;
    m_activeSessionsViewHandle = INVALID_HANDLE_VALUE;
#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
    m_devStopReason = E_XINIT_STOP_REASON_UNDEF;
#endif
}

CMediaSessionMgr* CMediaSessionMgr::GetInstance ()
{
    static CMediaSessionMgr sessMgr;

    return &sessMgr;
}

MSP_STATUS CMediaSessionMgr::Init ()
{
    MSP_STATUS stat;
    BOOL reorderAllowed;
    MSP_VIEW_CREATE_PARAMS viewParams = {0};
    CLock lock (m_sessionMgrMutex);

    do {
        // Default mode @ start must be manual...
        m_mspMode = E_MSP_MODE_MANUAL;
        m_pScheduler = (CMediaSessionScheduler *) CManualScheduler::GetInstance ();

    #ifdef WIN32
        m_mspMode = E_MSP_MODE_AUTOMATIC;
        m_pScheduler = (CMediaSessionScheduler *) CAutomaticScheduler::GetInstance ();
    #endif

        InitDefaultConfigurationValues ();

        // All of the managers are instantiated here
        // so that the required semaphores can be initialised
        // during init itself.

        CMediaSessionEventMgr::GetInstance ();

        CMediaSessionNotificationMgr::GetInstance ();

        CMediaSessionContextMgr::GetInstance ();

        CMediaSessionViewMgr::GetInstance ();

        /*CQ1286582  */
        CMediaSessionAlarmMgr::GetInstance ();

        viewParams.client_id = XCLIENT_ILLEGAL_ID;
        viewParams.sess_filter = E_FILTER_DEFERRED_SESSIONS;
        viewParams.sess_sort_order = E_SORT_ACTIVE_ON_TOP;
        viewParams.session_type = E_UNDEFINED_MEDIA_SESSION;
        viewParams.data = 0;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &m_deferredViewHandle,
                                                                   &reorderAllowed);
        if (stat != MSP_STATUS_OK)
            break;

        /*  A View has been created with all the active sessions */
        viewParams.client_id = XCLIENT_ILLEGAL_ID;
        viewParams.sess_filter = E_FILTER_ACTIVE_SESSIONS;
        viewParams.sess_sort_order = E_SORT_REV_LIST_POSN;
        viewParams.session_type = E_UNDEFINED_MEDIA_SESSION;
        viewParams.data = 0;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &m_activeSessionsViewHandle,
                                                                   &reorderAllowed);
        if (stat != MSP_STATUS_OK)
            break;

        stat = (CManualScheduler::GetInstance ())->Init ();

        if (stat != MSP_STATUS_OK)
            break;

        stat = (CAutomaticScheduler::GetInstance ())->Init ();

        if (stat != MSP_STATUS_OK)
            break;

        stat = (CMediaSessionCAHelper::GetInstance ())->Init ();

        if (stat != MSP_STATUS_OK)
            break;

        stat = (CMediaSessionNWMonitor::GetInstance ())->Init ();

        if (stat != MSP_STATUS_OK)
            break;

        m_isPDLBusy = FALSE;
        m_isTranscodeBusy = FALSE;
        m_isTransferBusy = FALSE;
        m_isAbrVodDldBusy = FALSE;

        stat = (CMSPHelper::GetInstance ())->Init ();

        if ((MSP_STATUS_OK != stat) && (MSP_STATUS_DISK_FAIL != stat))
            break;

        if (MSP_STATUS_DISK_FAIL != stat) {
           stat = CreateAndLoadSessions ();
        }
        else {
            DisableRelevantSessions (E_MSP_DISABLE_REASON_NOT_IN_PVR_MODE);
            stat = MSP_STATUS_OK;
        }

        if (MSP_STATUS_OK != stat)
            break;

    #ifndef WIN32
        DisableRelevantSessions (E_MSP_DISABLE_REASON_TIME_UNAVAILABLE);
    #else
        EnableAllSessions ();
    #endif

        m_initStatus = MSP_STATUS_OK;

    } while (FALSE);

    if (stat) {

        Abort(__FILE__,__LINE__,"Session Mgr Init Failed !!! Stat=%d", stat);
        DisableRelevantSessions (E_MSP_DISABLE_REASON_INIT_FAILED);
    }

    return m_initStatus;
}

void CMediaSessionMgr::InitDefaultConfigurationValues ()
{
    // Move the same to a ConfigMgr as the list grows
    // and when we need persistence as well.

    m_maxActiveDldSessions = DEFAULT_MAX_ACTIVE_DLD_SESSIONS;
    m_retryCount = DEFAULT_RETRY_COUNT;
    m_retryTimeInterval = DEFAULT_RETRY_TIME_INTERVAL;
    m_dldProgressParams.byte_granularity = DEFAULT_DLD_PRG_BYTE_GRANULARITY;
    m_dldProgressParams.min_notify_time_interval = DEFAULT_DLD_PRG_MIN_NOTIFY_TIME_INTERVAL;
    m_dldProgressParams.max_notify_time_interval = DEFAULT_DLD_PRG_MAX_NOTIFY_TIME_INTERVAL;
    m_dldMultipleServers = DEFAULT_DLD_MULTIPLE_SERVERS;
    m_dldPasUrl[0] = '\0';
    m_dldUrlSuffix[0] = '\0';
    m_dldIncludeResumeOrder = DEFAULT_DLD_INC_RESUME_ORDER;
    m_retryPolicy = E_MSP_RETRY_POLICY_SESSION_INTERNAL;
    m_dldIncRetryFailed = DEFAULT_DLD_INC_RETRY_FAILED;
    m_dldDelayAfterMaxRetry = DEFAULT_DELAY_AFTER_MAX_RETRIES; /*CQ1118985 - CR 209 - HD PVR Enhancement*/
#ifdef ENABLE_SYNC_AND_GO
    m_maxActiveTranscodeSessions = DEFAULT_MAX_ACTIVE_TRANSCODE_SESSIONS;
    m_maxActiveTransferSessions = DEFAULT_MAX_ACTIVE_TRANSFER_SESSIONS;
    m_catalogUpdateTimerInterval = DEFAULT_RETRY_TIME_INTERVAL;
    m_IsTranscodeSessionsStartAlarmSet = FALSE;
    m_enableAlarmForTranscodeSessionsStart   = TRUE;
    m_transcodeResumeDelay =  TRANSCODE_RESUME_MINIMUM_DELAY;
#ifdef TRANSCODE_RESUME_DELAY_ON_BOOT_UP
    /*If TRANSCODE_RESUME_DELAY_ON_BOOT_UP is difined then
    project specific delay is assigned to transcode resume delay else
    minimum delay will be the transcode resume delay*/
    if(TRANSCODE_RESUME_DELAY_ON_BOOT_UP > TRANSCODE_RESUME_MINIMUM_DELAY)
    {
        m_transcodeResumeDelay =  TRANSCODE_RESUME_DELAY_ON_BOOT_UP;
    }
#endif  /* TRANSCODE_RESUME_DELAY_ON_BOOT_UP */
#endif /* ENABLE_SYNC_AND_GO */
    m_updateListPositionsOnStart = FALSE;
}

#ifdef FEATURE_VOD_DLD_SUPPORT
MSP_STATUS CMediaSessionMgr::CreateAbrDownloadSession (XPROGRAM_ID program_id)
{
    MEDIA_SESSION_HANDLE sessionHandle;
    SESSION_INIT_INFO initInfo;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        memset (&initInfo, 0, sizeof (initInfo));

        initInfo.session_type = E_ABR_VOD_DLD_MEDIA_SESSION;

        initInfo.type.cdl.prog_id=program_id;

        (CMSPHelper::GetInstance ())->GetDPProperty (program_id,
                                                          E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                          &initInfo.type.cdl.config_info);


        stat =  CMediaSessionFactory::CreateSession (E_ABR_VOD_DLD_MEDIA_SESSION, &sessionHandle);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in creating session !!!", stat);
            break;
        }

        stat =  AddAbrVodDldSession (sessionHandle, &initInfo, E_INIT_TYPE_REBOOT);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in adding session !!!", stat);
        }
    }while (FALSE);

    return stat;
}
#endif

MSP_STATUS CMediaSessionMgr::CreateDownloadSession (XPROGRAM_ID program_id)
{
    MEDIA_SESSION_HANDLE sessionHandle;
    SESSION_INIT_INFO initInfo;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        memset (&initInfo, 0, sizeof (initInfo));

        initInfo.session_type = E_CDL_MEDIA_SESSION;

        /* (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle, */
        /*                                                   E_XCATALOG_PROP_PROGRAM_ID, */
        /*                                                   &initInfo.type.cdl.prog_id); */

        initInfo.type.cdl.prog_id=program_id;



        (CMSPHelper::GetInstance ())->GetDPProperty (program_id,
                                                          E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                          &initInfo.type.cdl.config_info);


        stat =  CMediaSessionFactory::CreateSession (E_CDL_MEDIA_SESSION, &sessionHandle);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in creating session !!!", stat);
            break;
        }

        stat =  AddDownloadSession (sessionHandle, &initInfo, E_INIT_TYPE_REBOOT);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in adding session !!!", stat);
        }
    }while (FALSE);

    return stat;
}
MSP_STATUS CMediaSessionMgr::CreateDownloadSession (XPROGHANDLE progHandle)
{
    MEDIA_SESSION_HANDLE sessionHandle;
    SESSION_INIT_INFO initInfo;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        memset (&initInfo, 0, sizeof (initInfo));

        initInfo.session_type = E_CDL_MEDIA_SESSION;

        (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_PROGRAM_ID,
                                                          &initInfo.type.cdl.prog_id);

        (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                          &initInfo.type.cdl.config_info);

        stat =  CMediaSessionFactory::CreateSession (E_CDL_MEDIA_SESSION, &sessionHandle);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in creating session !!!", stat);
            break;
        }

        stat =  AddDownloadSession (sessionHandle, &initInfo, E_INIT_TYPE_REBOOT);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in adding session !!!", stat);
        }
    }while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::CreateTranscodeSession (XPROGHANDLE progHandle)
{
#ifdef ENABLE_SYNC_AND_GO
    MEDIA_SESSION_HANDLE sessionHandle;
    SESSION_INIT_INFO initInfo;
    MSP_STATUS stat = MSP_STATUS_OK;
    XPROGRAM_ID srcProgId;
    XPROGRAM_ID destProgId;

    do {

        memset (&initInfo, 0, sizeof (initInfo));

        initInfo.session_type = E_TRANSCODE_MEDIA_SESSION;

        (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_SOURCE_PROG_ID,
                                                          &srcProgId);

        (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                           E_XCATALOG_PROP_PROGRAM_ID,
                                                           &destProgId);

        stat= (CMSPHelper::GetInstance ())->CreateContentIdentifier (
                                                        srcProgId,
                                                        initInfo.type.transcode.src_content_identifier,
                                                        sizeof(initInfo.type.transcode.src_content_identifier));
        if (OK != stat) {

            Log (E_LEVEL_INFO, "Content Identifier creation failed for progId : %d ", srcProgId);
            break;
        }

        stat = (CMSPHelper::GetInstance ())->CreateContentIdentifier (
                                                        destProgId,
                                                        initInfo.type.transcode.dest_content_identifier,
                                                        sizeof(initInfo.type.transcode.dest_content_identifier));
        if (OK != stat) {

            Log (E_LEVEL_INFO, "Content Identifier creation failed for progId : %d ", destProgId);
            break;
        }


        (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,
                                                          &initInfo.type.transcode.profile_id);

        stat =  CMediaSessionFactory::CreateSession (E_TRANSCODE_MEDIA_SESSION, &sessionHandle);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in creating session !!!", stat);
            break;
        }

        stat =  AddTranscodeSession (sessionHandle, &initInfo, E_INIT_TYPE_REBOOT);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in adding session !!!", stat);
        }

    }while (FALSE);

    return stat;
#else
    return MSP_STATUS_ERR;
#endif
}

MSP_STATUS CMediaSessionMgr::UpdateSessionsState (MEDIA_SESSION_TYPE session_type)
{
    CMediaSession *pSession;
    MEDIA_SESSION_STATE sessionState;
    BOOL toBeDeleted = TRUE;
    MEDIA_SESSION_SUSPEND_REASON suspendReason;
    XPROGRAM_ID progId;
    MSP_STATUS stat = MSP_STATUS_OK;
    ULONG nCount = 0;
    ULONG i = 0;
    XTRANSCODE_BOOKING_STATUS bookingStatus = E_XTRANSCODE_BOOKING_STATUS_ENDED;

    // Only active and suspended items need special handling in case of reboots..
    // 1. Active and suspended items are to deferred.
    // 2. Stopping items are to be suspended / deferred as the case may be

    nCount = m_managedSessions[session_type].Count();
    for (i = 0; i < nCount; i++)
    {
        pSession = (CMediaSession *) m_managedSessions[session_type].Get(i);
        if(NULL == pSession)
        {
            Log (E_LEVEL_SEVERE, " pSession is NULL");
            break;
        }
        pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);
        pSession->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

        if (sessionState !=  E_SESSION_STATE_ACTIVE && sessionState !=  E_SESSION_STATE_SUSPENDED)
            continue;

        switch (suspendReason) {

            case E_SUSPEND_REASON_UNKNOWN:
            case E_SUSPEND_REASON_DEFERRED:
            case E_SUSPEND_REASON_DECODER_UNAVAILABLE:
            case E_SUSPEND_REASON_STOPPED_FOR_SOFTWARE_UPDATE:

                sessionState = E_SESSION_STATE_QUEUED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
                stat = AddToDeferredList ((MEDIA_SESSION_HANDLE) pSession);
                break;

            case E_SUSPEND_REASON_STOPPED_BY_USER:

                sessionState = E_SESSION_STATE_SUSPENDED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
                break;

            case E_SUSPEND_REASON_STOPPED_FOR_DELETION:

                pSession->SetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                stat = HandleSessionCompleted ((MEDIA_SESSION_HANDLE) pSession, TRUE);
            break;

            case E_SUSPEND_REASON_ABORTED_BY_USER:

                Log (E_LEVEL_INFO , "sabitha: TODO E_SUSPEND_REASON_ABORTED_BY_USER");
                /* For emd, transcoding is not done now */
                (CMSPHelper::GetInstance ())->SetCatalogProperty ((MEDIA_SESSION_HANDLE)pSession,
                                                                  E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                                                  (void *) &bookingStatus);

                stat = HandleSessionCompleted ((MEDIA_SESSION_HANDLE) pSession, TRUE);
                break;

            default:

                pSession->GetProperty (E_SESSION_PROP_PROG_ID, &progId);
                Abort (__FILE__, __LINE__, "Unexpected suspend reason %d set for prog_id %d!!!",
                         suspendReason, progId);
                break;
        }
    }
    return stat;
}

MSP_STATUS CMediaSessionMgr::CreateSession (XPROGRAM_ID programId)
{

    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;

    do {

        //Identify session type
        sessionType = (CMSPHelper::GetInstance ())->GetMediaSessionType(programId);

        if (E_UNDEFINED_MEDIA_SESSION == sessionType) {
            break;
        }

        //check session is completed
        if (TRUE == (CMSPHelper::GetInstance ())->IsSessionComplete (programId, sessionType)) {
            break;
        }

        switch (sessionType) {

            case E_CDL_MEDIA_SESSION:
                stat = CreateDownloadSession (programId);
                break;

            case E_TRANSCODE_MEDIA_SESSION:
                stat = CreateTranscodeSession (programId);
                break;
#ifdef FEATURE_VOD_DLD_SUPPORT
            case E_ABR_VOD_DLD_MEDIA_SESSION:
                stat = CreateAbrDownloadSession(programId);
                break;
#endif /* FEATURE_VOD_DLD_SUPPORT */
            default:
                break;
        }
    }while(FALSE);

    return stat;
}
MSP_STATUS CMediaSessionMgr::CreateSession (XPROGHANDLE progHandle)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;

    do {

        //Identify session type
        sessionType = (CMSPHelper::GetInstance ())->GetMediaSessionType(progHandle);

        if (E_UNDEFINED_MEDIA_SESSION == sessionType) {
            break;
        }

        //check session is completed
        if (TRUE == (CMSPHelper::GetInstance ())->IsSessionComplete (progHandle, sessionType)) {
            break;
        }

        switch (sessionType) {

            case E_CDL_MEDIA_SESSION:
                stat = CreateDownloadSession (progHandle);
                break;

            case E_TRANSCODE_MEDIA_SESSION:
                stat = CreateTranscodeSession (progHandle);
                break;

            default:
                break;
        }
    }while(FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::CreateAndLoadSessions  ()
{
    XSTATUS status = XSTATUS_OK;
    MSP_STATUS stat = MSP_STATUS_OK;
    ULONG numItems = 0;
    ULONG cnt = 0;
    ULONG *pprogid      = NULL;
    USHORT sessionType  = 0;
    UBYTE where[256]    = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_RES_PROP_VALUE  *p_ppvr_result_prop = NULL;
    DBP_CONTENT_PROPERTY ppvr_property[4]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  result              = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    ULONG prop_id_list[]                    = {EMD_PLANNER_PROP_PROGRAMID};

    do {

        /* Request properties for PDL */
        req_res.request = &request;
        request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
        request.content_req_prop.prop_id_list = &prop_id_list[0];
        request.filter_content.content_property = &ppvr_property[0];
        request.num_of_req_results = 1;

        /* Responce properties */
        req_res.result = &result;

        while (sessionType <= E_ABR_VOD_DLD_MEDIA_SESSION)
        {
            if (E_CDL_MEDIA_SESSION == sessionType)
            {
                request.filter_content.num_of_properties = 0;

                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                    TRUE, request.filter_content.num_of_properties);
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_TEMP_BOOKED,
                    FALSE, request.filter_content.num_of_properties);
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DELETED,
                    FALSE, request.filter_content.num_of_properties);

#ifdef FEATURE_VOD_DLD_SUPPORT
                ULONG query_length = 0;

                request.filter_str = &where[0];

                query_length = DBP_FormatContentQueryEx(PVRDB_DB_TYPE_PLANNER, &request.filter_content,
                                                  (UBYTE *)SQL_EQUALS, (UBYTE *)SQL_AND, &where[query_length]);
                query_length += sprintf((char *)(&where[query_length]), SQL_AND);

                request.filter_content.num_of_properties = 0;
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IP_EVENT_TYPE,
                    MSP_IP_EVENT_TYPE_ABR_VOD, request.filter_content.num_of_properties);

                query_length = DBP_FormatContentQueryEx(PVRDB_DB_TYPE_PLANNER, &request.filter_content,
                                                  (UBYTE *)SQL_NOT_EQUALS, (UBYTE *)SQL_AND, &where[query_length]);

#endif
            }
            else if (E_ABR_VOD_DLD_MEDIA_SESSION == sessionType)
            {
#ifdef FEATURE_VOD_DLD_SUPPORT
                request.filter_content.num_of_properties = 0;
                request.filter_str = NULL;

                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                    TRUE, request.filter_content.num_of_properties);
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_TEMP_BOOKED,
                    FALSE, request.filter_content.num_of_properties);
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DELETED,
                    FALSE, request.filter_content.num_of_properties);
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IP_EVENT_TYPE,
                    MSP_IP_EVENT_TYPE_ABR_VOD, request.filter_content.num_of_properties);
#else
                sessionType++;
                continue;
#endif
            }
            else if (E_TRANSCODE_MEDIA_SESSION == sessionType)
            {
#ifdef ENABLE_SYNC_AND_GO
                request.db_type = PVRDB_DB_TYPE_TRANSCODE;
                request.filter_str = &where[0];
                request.filter_content.num_of_properties = 0;
                prop_id_list[0] = EMD_TRANSCODE_PROP_TRANSCODEID;

                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_TRANSCODE_PROP_TRANSCODE_STATE,
                    DBP_BOOKING_STATUS_ENDED, request.filter_content.num_of_properties);
                DBP_FormatContentQueryEx(PVRDB_DB_TYPE_TRANSCODE, &request.filter_content,
                    (UBYTE *)SQL_NOT_EQUALS, (UBYTE *)SQL_OR, &where[0]);
                request.filter_content.num_of_properties = 0;
#else
                sessionType++;
                continue;
#endif
            }
            else if (E_TRANSFER_MEDIA_SESSION == sessionType)
            {
                sessionType++;
                continue;
            }

            sstatus = DBP_GetContentCountEx(&req_res);
            status = SYSTEM_STATUS_TO_XSTATUS(sstatus);

            numItems = result.total_available_results;

            if (status) {
                Log (E_LEVEL_SEVERE, "DBP_GetContentCountEx returns error %d", status);
                break;
            }

            p_ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *) malloc (
                                        sizeof (DBP_CONTENT_RES_PROP_VALUE) * numItems);
            if (p_ppvr_result_prop == NULL)
            {
                status = XSTATUS_ERROR;
                Log (E_LEVEL_SEVERE, "CreateAndLoadSessions: malloc returns error for p_ppvr_result_prop for numItems[%d]", numItems);
                break;
            }

            pprogid = (ULONG *) malloc (sizeof (ULONG) * numItems);
            if (pprogid == NULL)
            {
                status = XSTATUS_ERROR;
                Log (E_LEVEL_SEVERE, "CreateAndLoadSessions: malloc returns error for numItems[%d]", numItems);
                break;
            }

            /* Sort as NONE and Index to begin with as Zero. */
            request.num_of_req_results = result.total_available_results;

            /* Initialize the result properties */
            for (cnt = 0; cnt < numItems; cnt++)
            {
                /* printf("initializing result properties \n"); */
                p_ppvr_result_prop[cnt].integer_value = &pprogid[cnt];
            }

            result.content_res_props = &p_ppvr_result_prop[0];

            /* Find the Program ID by providing Locator and Start time */
            sstatus = DBP_GetContent(&request, &result);
            status = SYSTEM_STATUS_TO_XSTATUS(sstatus);

            if (status) {

                Log (E_LEVEL_SEVERE, "CreateAndLoadSessions: status[0x%x] num_of_results_filled[%d] "
                    "total_available_results[%d]\n",
                    status, result.num_of_results_filled,
                    result.total_available_results);
                break;
            }

            /* For EMD, createSession interface uses the program id */
            for (cnt = 0; cnt < numItems; cnt++)
            {
                stat = CreateSession (pprogid[cnt]);
                if (stat)
                    break;
            }

            /* Reset */
            result.total_available_results = 0;
            request.filter_content.num_of_properties = 0;
            sessionType++;

            if (p_ppvr_result_prop != NULL)
            {
                free(p_ppvr_result_prop);
                p_ppvr_result_prop = NULL;
            }

            if (pprogid != NULL)
            {
                free(pprogid);
                pprogid = NULL;
            }
        }

        if (status)
            stat = MSP_STATUS_ERR;

        if (stat)
            break;

        sessionType = 0;

        while (sessionType < MAX_MEDIA_SESSION_TYPES) {

            stat = UpdateSessionsState ((MEDIA_SESSION_TYPE) sessionType);

            if (stat)
                break;

            stat = UpdatePositionsInCatalog ((MEDIA_SESSION_TYPE) sessionType);

            sessionType++;
        }

    } while (FALSE);

    if (p_ppvr_result_prop != NULL)
    {
        free(p_ppvr_result_prop);
    }

    if (pprogid != NULL)
    {
        free(pprogid);
    }

    return stat;
}

void CMediaSessionMgr::ClearDisabledSessionsStartInstructions (MEDIA_SESSION_TYPE sessionType)
{
    ULONG i;
    CMediaSession *pSession;
    SCHEDULER_INSTRUCTION *pInstruction;
    CList *pInstructionList = &m_schedulerInstructionList[sessionType];
    BOOL isToBeStarted = FALSE;

    do {

        Log (E_LEVEL_INFO, "Removing start instructions for disabled sessions (session type %d)", sessionType);

        for (i = 0; i < pInstructionList->Count (); i++) {

            pInstruction = (SCHEDULER_INSTRUCTION *)pInstructionList->Get (i);

            if (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION != pInstruction->instruction_type)
                continue;

            pSession = (CMediaSession *) pInstruction->session_handle;

            switch (sessionType) {

                case E_CDL_MEDIA_SESSION:

                    if (FALSE == m_dldSessionsAllowed) {

                        pInstructionList->RemoveCurrent ();
                        free (pInstruction);
                        i--;
                    }
                    break;

#ifdef ENABLE_SYNC_AND_GO
                case E_TRANSCODE_MEDIA_SESSION:

                    if (FALSE == m_transcodeSessionsAllowed) {

                        pInstructionList->RemoveCurrent ();
                        free (pInstruction);
                        i--;

                        //reset the toBeStarted flag as we are removing the start instructions...
                        pSession->SetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted);
                    }
                    break;

                case E_TRANSFER_MEDIA_SESSION:

                    if (FALSE == m_transferSessionsAllowed) {

                        pInstructionList->RemoveCurrent ();
                        free (pInstruction);
                        i--;
                    }
                    break;
#endif /* ENABLE_SYNC_AND_GO */

#ifdef FEATURE_VOD_DLD_SUPPORT
                case E_ABR_VOD_DLD_MEDIA_SESSION:

                    if (FALSE == m_AbrVoddldSessionsAllowed) {

                        Log (E_LEVEL_INFO, "Removing start instructions for session %p", pSession);
                        pInstructionList->RemoveCurrent ();
                        free (pInstruction);
                        i--;
                    }
                    break;
#endif
                default:
                    Abort (__FILE__, __LINE__, "Unhandled session type %d", sessionType);
                    break;
            }
        }

    } while (FALSE);
}

void CMediaSessionMgr::SetIsBusyStatus (MEDIA_SESSION_TYPE sessionType, BOOL* isBusy)
{
    switch (sessionType) {

        case E_CDL_MEDIA_SESSION:
            SetProperty (E_MSP_PROP_IS_PDL_BUSY, (void*)isBusy);
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_TRANSCODE_MEDIA_SESSION:
            SetProperty (E_MSP_PROP_IS_TRANSCODE_BUSY, (void*)isBusy);
            break;

        case E_TRANSFER_MEDIA_SESSION:
            SetProperty (E_MSP_PROP_IS_TRANSFER_BUSY, (void*)isBusy);
            break;
#endif /* ENABLE_SYNC_AND_GO */

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_ABR_VOD_DLD_MEDIA_SESSION:
            Log (E_LEVEL_INFO, "Setting abr vod media session busy status to %d", *isBusy);
            SetProperty (E_MSP_PROP_IS_ABR_VOD_DLD_BUSY, (void*)isBusy);
            break;

#endif /* FEATURE_VOD_DLD_SUPPORT */

        default:
            Log (E_LEVEL_INFO, "Unhandled session type %d", sessionType);
            break;
    }
}

BOOL CMediaSessionMgr::GetIsBusyStatus (MEDIA_SESSION_TYPE sessionType)
{
    BOOL isBusy = FALSE;

    switch (sessionType) {

        case E_CDL_MEDIA_SESSION:
            GetProperty (E_MSP_PROP_IS_PDL_BUSY, (void*)&isBusy);
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_TRANSCODE_MEDIA_SESSION:
            GetProperty (E_MSP_PROP_IS_TRANSCODE_BUSY, (void*)&isBusy);
            break;

        case E_TRANSFER_MEDIA_SESSION:
            GetProperty (E_MSP_PROP_IS_TRANSFER_BUSY, (void*)&isBusy);
            break;
#endif /* ENABLE_SYNC_AND_GO */

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_ABR_VOD_DLD_MEDIA_SESSION:
            GetProperty (E_MSP_PROP_IS_ABR_VOD_DLD_BUSY, (void*)&isBusy);
            Log (E_LEVEL_INFO, "Abr Vod Dld Busy %d", isBusy);
            break;
#endif /* FEATURE_VOD_DLD_SUPPORT */

        default:
            Log (E_LEVEL_INFO, "Unhandled session type %d", sessionType);
            break;
    }

    return isBusy;
}

MSP_STATUS CMediaSessionMgr::ExecuteSchedulerInstructions (MEDIA_SESSION_TYPE sessionType)
{
    ULONG i;
    ULONG numActiveSessions = 0;
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL isBusy = FALSE, isToBeStarted = TRUE;
    BOOL bContinueExecution = TRUE;
    SCHEDULER_INSTRUCTION *pInstruction;
    CMediaSession *pSession;
    MEDIA_SESSION_STATE sessionState;
    MEDIA_SESSION_SUSPEND_REASON suspendReason;
    CList *pInstructionList = &m_schedulerInstructionList[sessionType];
    BOOL isStopping = FALSE;
    MSP_STATUS retStat = MSP_STATUS_OK;
#if (defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
    BOOL isDldSessionsAllowed = FALSE;
    BOOL isTranscodeSessionsAllowed = FALSE;
    BOOL isTransferSessionsAllowed= FALSE;
   BOOL isAbrVodDldSessionsAllowed = FALSE;
#endif


    do {

        if (0 == pInstructionList->Count ())
            break;

        // Mark as busy before executing all scheduler instructions.
        // This would prevent recursion due to disabling of sessions
        // due to internal errors.

        isBusy = TRUE;
        SetIsBusyStatus (sessionType, &isBusy);

        // Mark all sessions that are to be started first so that we would remember
        // the same even after reboots
        for (pInstruction = (SCHEDULER_INSTRUCTION *)pInstructionList->GetFirst (); pInstruction;
               pInstruction = (SCHEDULER_INSTRUCTION *)pInstructionList->GetNext ()) {

            if ((E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION == pInstruction->instruction_type) &&
                (E_SCHEDULER_INSTRUCTION_STATUS_TO_BE_EXECUTED == pInstruction->instruction_status)) {

                pSession = (CMediaSession *) pInstruction->session_handle;

                /* Remove start instruction if session is already destroyed..
                   This can happen only when start instruction has been generated and
                   immediately we get delete request for the same session. */
                if (FALSE == IsValidSession(pInstruction->session_handle)) {

                    Log (E_LEVEL_INFO, "ExecuteSchedulerInstructions: Session 0x%x is inValid remove instruction from the list",
                                        pInstruction->session_handle);
                    pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                    pInstructionList->RemoveCurrent ();
                    free (pInstruction);
                    continue;
                }
                pSession->SetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted);
            }
        }

        // If downloads are disabled, then remove any start instructions for the same.
        // Ideally, there must not have been a start instruction in the first place.
        // But rules revamp is easier when we support multiple session types.

        ClearDisabledSessionsStartInstructions (sessionType);

        for (i = 0; i < pInstructionList->Count (); i++) {

            pInstruction = (SCHEDULER_INSTRUCTION *)pInstructionList->Get (i);

            switch (pInstruction->instruction_type) {

                case E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION:

                    pSession = (CMediaSession *) pInstruction->session_handle;

                    pSession->GetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

                    if (!isStopping) {
                        suspendReason = E_SUSPEND_REASON_DEFERRED;
                        pSession->SetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

                        stat = pSession->Stop ();
                    }
                    else {
                        /* Change the stat to ASYNC as we are waiting for session stop..*/
                        stat = MSP_STATUS_ASYNC;
                        Log (E_LEVEL_INFO, "Stop Is Invoked Already !!! ");
                    }

                    switch (stat) {

                        case MSP_STATUS_OK:

                            sessionState = E_SESSION_STATE_QUEUED;
                            pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
                            AddToDeferredList (pInstruction->session_handle);
                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                            pInstructionList->RemoveCurrent ();
                            free (pInstruction);
                            --i;
                            break;

                        case MSP_STATUS_ASYNC:

                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTING;
                            bContinueExecution = FALSE;
                            break;

                        default:

                            stat = MSP_STATUS_ERR;
                            Abort (__FILE__, __LINE__, "Status %d on invoking %x session stop !!!", stat, pSession);
                            DisableSessions (sessionType, E_MSP_DISABLE_REASON_UNEXPECTED_ERR);
                            break;
                    }
                    break;

                case E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION:

                    // Power ON the Hard Disk before starting download
                    stat = (CMSPHelper::GetInstance())->SetDiskPowerNeed (TRUE);

                    pSession = (CMediaSession *) pInstruction->session_handle;

                    // Reset resume order for session that will be started
                    RemoveFromDeferredList (pInstruction->session_handle);

                    pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);

                    // Don't invoke start if it is already started ..
                    // just remove start instruction from the instruction list
                    if (E_SESSION_STATE_ACTIVE != sessionState) {

                        stat = pSession->Start ();
                    }

                    switch (stat) {

                        case MSP_STATUS_OK:

                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                            pInstructionList->RemoveCurrent ();
                            free (pInstruction);
                            --i;
                            sessionState = E_SESSION_STATE_ACTIVE;
                            pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
                            GetActiveToTop (pSession, sessionType);
                            break;

                        case MSP_STATUS_ASYNC:

                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTING;
                            bContinueExecution = FALSE;
                            break;

                        case MSP_STATUS_DISK_ALLOC_FAILED:

                            sessionState = E_SESSION_STATE_QUEUED;
                            pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                            pInstructionList->RemoveCurrent ();
                            free (pInstruction);
                            --i;
                            // Add to deferred list
                            AddToDeferredList ((MEDIA_SESSION_HANDLE) pSession);
                            DisableSessions (sessionType, E_MSP_DISABLE_REASON_DISK_CONFLICT);
                            SetDiskFreeSpaceThreshold (pSession);
                            break;

                        case MSP_STATUS_ERR_UNKNOWN:
                Log (E_LEVEL_INFO , "sabitha: TODO MSP_STATUS_ERR_UNKNOWN");
#if 0
//EMD_FUTURE_SPRINT_WORK

                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                            pInstructionList->RemoveCurrent ();
                            free (pInstruction);
                            --i;

                            pSession->GetProperty (E_SESSION_PROP_PROG_HANDLE, &progHandle);
                            (void) HandleTransformItemFailed (progHandle, TRANSCODE_ERR_UNKNOWN, FALSE);
#endif
                            HandleSessionStartError ();
                            break;

                        case MSP_STATUS_ERR_NO_CONTENT:

                            Log (E_LEVEL_INFO , "sabitha: TODO MSP_STATUS_ERR_NO_CONTENT");
#if 0
//EMD_FUTURE_SPRINT_WORK
                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                            pInstructionList->RemoveCurrent ();
                            free (pInstruction);
                            --i;

                            pSession->GetProperty (E_SESSION_PROP_PROG_HANDLE, &progHandle);
                            (void) HandleTransformItemFailed (progHandle, TRANSCODE_ERR_SOURCE_FAILED, FALSE);
#endif
                            HandleSessionStartError ();
                            break;

                        case MSP_STATUS_ERR_ALREADY_COMPLETED:
                        case MSP_STATUS_ERR_TRANSFER_FAILED:

                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                            pInstructionList->RemoveCurrent ();
                            free (pInstruction);
                            --i;

                            (void) HandleSessionCompleted ((MEDIA_SESSION_HANDLE) pSession, FALSE);

                            HandleSessionStartError ();

                            break;

                        default:

                            sessionState = E_SESSION_STATE_QUEUED;
                            pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
                            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
                            pInstructionList->RemoveCurrent ();
                            free (pInstruction);
                            --i;
                            // Add to deferred list
                            AddToDeferredList ((MEDIA_SESSION_HANDLE) pSession);
                            Abort (__FILE__, __LINE__, "Status %d on starting %x session !!!", stat, pSession);
                            DisableSessions (sessionType, E_MSP_DISABLE_REASON_UNEXPECTED_ERR);
                            break;
                    }
                    break;
            }

            if (!bContinueExecution)
                break;
        }

        isBusy = (0 == pInstructionList->Count ())? FALSE:TRUE;

        SetIsBusyStatus (sessionType, &isBusy);

    } while (FALSE);

    GetProperty (E_MSP_PROP_IS_BUSY, &isBusy);

    if (FALSE == isBusy) {

        retStat =  GetNumActiveSessions (&numActiveSessions);

        /* Release the Hard Disk for power saving mode if there are no active downloads */
        if ((MSP_STATUS_OK == retStat) && (0 == numActiveSessions)) {
            (CMSPHelper::GetInstance())->SetDiskPowerNeed (FALSE);
        }

#if (defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
        GetProperty(E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED, &isDldSessionsAllowed);

        GetProperty(E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED, &isAbrVodDldSessionsAllowed);

        GetProperty(E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED, &isTranscodeSessionsAllowed);

        GetProperty(E_MSP_PROP_TRANSFER_SESSIONS_ALLOWED, &isTransferSessionsAllowed);


        if(((FALSE == isDldSessionsAllowed)  ||
            (FALSE == isAbrVodDldSessionsAllowed)  ||
            (FALSE == isTranscodeSessionsAllowed) ||
            (FALSE == isTransferSessionsAllowed)) &&
            (m_devStopReason != E_XINIT_STOP_REASON_UNDEF)) {

            Log (E_LEVEL_INFO, "XINIT_ClientStoppedDevice!!! m_deviceHandle = %x", m_deviceHandle);

            //Need to clean up all sessions on USB removal
            DestroyAllSessions ();

            XINIT_ClientStoppedDevice((CMSPHelper::GetInstance())->GetXinitUserHandle(),
                                       m_deviceHandle,
                                       XSTATUS_OK);

            m_devStopReason = E_XINIT_STOP_REASON_UNDEF;
        }
#endif

    }
    Log (E_LEVEL_INFO, "ExecuteSchedulerInstructions: return status : %d", stat);
    return stat;
}

void CMediaSessionMgr::HandleSessionStartError (void)
{
    MEDIA_SESSION_EVENT mspEvent = {0};

    mspEvent.src_type = E_EVENT_SRC_TYPE_INTERNAL;
    mspEvent.sess_handle = INVALID_HANDLE_VALUE;
    mspEvent.event = E_MSP_EVENT_CHECK_QUEUE_FOR_ITEMS;

    (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

}

void CMediaSessionMgr::DestroyAllSessions (void)
{
#ifdef ENABLE_TWO_STEP_INIT
    CMediaSession *pSession;
    USHORT sessionType = E_CDL_MEDIA_SESSION;
    ULONG i  =0;

    Log (E_LEVEL_INFO, " Destroy All Sessions on USB removal....!!!!");

    while (sessionType < MAX_MEDIA_SESSION_TYPES) {

        for (i = 0; i < m_managedSessions[sessionType].Count (); i++) {

            pSession = (CMediaSession *) m_managedSessions[sessionType].Get (i);

            delete pSession;

            m_managedSessions[sessionType].RemoveCurrent ();

            i--;
        }

        sessionType++;
    }
#endif /*ENABLE_TWO_STEP_INIT*/
}

void CMediaSessionMgr::SetDiskFreeSpaceThreshold (CMediaSession *pSession)
{
#ifdef ENABLE_SYNC_AND_GO
    XPROGHANDLE progHandle = INVALID_PROG_HANDLE;
    XULONG programExpectedSize = 0;

    pSession->GetProperty (E_SESSION_PROP_SRC_PROG_HANDLE, &progHandle);

    (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                      E_XCATALOG_PROP_PROGRAM_SIZE_KB,
                                                      &programExpectedSize);

    (CMediaSessionEventMgr::GetInstance ())->SetDiskFreeSpaceThreshold (programExpectedSize);
#endif
}

MSP_STATUS CMediaSessionMgr::AddSession (MEDIA_SESSION_HANDLE sessionHandle,
                                         SESSION_CONTEXT_HANDLE sessionContextHandle,
                                         const SESSION_INIT_INFO *pInitParams)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    SCHEDULER_EVENT schEvent;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_STATE state;
    CLock lock(m_sessionMgrMutex);
    BOOL toBeDeleted = FALSE;

    do {

        if (INVALID_HANDLE_VALUE == sessionHandle) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        if (sessionContextHandle != INVALID_HANDLE_VALUE) {

            stat = (CMediaSessionContextMgr::GetInstance ())->AddToContext (
                                                                       sessionContextHandle,
                                                                       sessionHandle);

            if (stat != MSP_STATUS_OK) {

                Log (E_LEVEL_SEVERE, "Addition to context failed !!! Stat = %d", stat);
                break;
            }

            pSession->SetProperty (E_SESSION_PROP_CONTEXT_HANDLE, &sessionContextHandle);
        }

        switch (pInitParams->session_type) {

            case E_CDL_MEDIA_SESSION:
                stat = AddDownloadSession (sessionHandle, pInitParams, E_INIT_TYPE_NORMAL);
                break;

            case E_TRANSCODE_MEDIA_SESSION:
                stat = AddTranscodeSession (sessionHandle, pInitParams, E_INIT_TYPE_NORMAL);
                break;

            case E_TRANSFER_MEDIA_SESSION:
                stat = AddTransferSession(sessionHandle, pInitParams, E_INIT_TYPE_NORMAL);
                break;

#ifdef FEATURE_VOD_DLD_SUPPORT
            case E_ABR_VOD_DLD_MEDIA_SESSION:
                stat = AddAbrVodDldSession(sessionHandle, pInitParams, E_INIT_TYPE_NORMAL);
                break;
#endif /* FEATURE_VOD_DLD_SUPPORT */

            default:
                break;
        }

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Add Session failed for session Type = %d  Stat = %d", pInitParams->session_type, stat);
            break;
        }

        stat = UpdatePositionsInCatalog (pInitParams->session_type);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Catalog updation failed !!! Stat = %d", stat);
            break;
        }


        schEvent.data = (ULONG) NULL;

        schEvent.session_handle = sessionHandle;
        schEvent.event_type = E_SCH_EVT_TYPE_ADD_SESSION;
        schEvent.session_type = pInitParams->session_type;
        stat = m_pScheduler->ProcessEvent (&schEvent,
                                           m_managedSessions,
                                           m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {

            Abort (__FILE__, __LINE__, "Scheduler process event failed!!! Stat = %d", stat);
            break;
        }

        stat = ExecuteSchedulerInstructions (pInitParams->session_type);

        if ((stat != MSP_STATUS_OK) && (stat != MSP_STATUS_ASYNC)) {

            break;
        }

        pSession->GetProperty(E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);

        if (toBeDeleted) {

            pSession->SetProperty(E_SESSION_PROP_REPORT_ERR_TO_CLIENT, NULL);

            DestroySessionAndRemoveEntryFromQueue (sessionHandle);
        }
        else {

            pSession->GetProperty (E_SESSION_PROP_STATE, &state);

            if (!stat && (E_SESSION_STATE_ACTIVE != state)) {

                // "Pending" is notified when session goes into
                // either queued, suspended or scheduled state(s).

                (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                sessionHandle,
                                                                E_MSP_NOTIFY_SESSION_PENDING,
                                                                0);
            }
        }

    } while (FALSE);

    return stat;
}

#ifdef FEATURE_VOD_DLD_SUPPORT
MSP_STATUS CMediaSessionMgr::AddAbrVodDldSession (MEDIA_SESSION_HANDLE sessionHandle,
                                                 const SESSION_INIT_INFO *pInitParams,
                                                 SESSION_INIT_TYPE initType)
{
    int posn = 0;
    BOOL toBeDeleted = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    CMediaSession *pAddSession = (CMediaSession *) sessionHandle;
    DOWNLOAD_SESSION_INIT_PARAMS dldSessionInitParams;
    MEDIA_SESSION_STATE state;
    MEDIA_SESSION_SUSPEND_REASON suspendReason;

    do {

        Log (E_LEVEL_INFO, "Adding Abr Vod download session to session queue %p", sessionHandle);

        dldSessionInitParams.config_info = pInitParams->type.abr_vod_dld.config_info;
        dldSessionInitParams.init_type = initType;
        dldSessionInitParams.prog_id = pInitParams->type.abr_vod_dld.prog_id;

        stat = pAddSession->Init ((void *) &dldSessionInitParams);

        if (stat !=  MSP_STATUS_OK) {

            // Init has failed.. Delete session & notify others...
            // No list addition yet. No need to remove and do cleanups etc.
            Log (E_LEVEL_SEVERE, "Adding Abr Vod download session Init failed...!!");
            delete pAddSession;
            break;
        }

        // In case of reboot, position is already set in catalog, read from the same.
        if (E_INIT_TYPE_REBOOT == initType) {

            pAddSession->GetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            // Not a likely case that position is not set in catalog.
            // Only case is that a reboot occured in b/w booking & session creation
            // Since flow is such that a session is always created following booking,
            // one item can be such as a situation if a reboot / crash occured just
            // after booking.

            // Do not proceed with session creation and delete the item
            // if position wasn't set.

            if (0 == posn) {
                pAddSession->SetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                HandleSessionCompleted ((MEDIA_SESSION_HANDLE) pAddSession, TRUE);
                break;
            }

            stat = AddToManagedList (sessionHandle);

            if (stat != MSP_STATUS_OK)
                break;
        }
        else {

            posn = FindListPosition (pAddSession, pInitParams);
/*
            Single Client Implementation
            ----------------------------

            if (E_SESSION_ADD_TO_BOTTOM == pInitParams->type.cdl.queue_option) {

                posn = m_managedSessions.Count () + 1;
            }
            else {

                posn = 1;
            }
*/

            pAddSession->SetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            stat = AddToManagedList (sessionHandle);

            if (stat != MSP_STATUS_OK)
                break;

            switch (pInitParams->type.abr_vod_dld.start_type) {

                case E_SESSION_START_TYPE_IMMEDIATE:

                    state = E_SESSION_STATE_QUEUED;
                    break;

                case E_SESSION_START_TYPE_SCHEDULED:

                    state = E_SESSION_STATE_SCHEDULED;
                    pAddSession->SetProperty (E_SESSION_PROP_START_TIME,
                                              (void *) &(pInitParams->type.abr_vod_dld.start_time));
                    break;

                case E_SESSION_START_TYPE_MANUAL:

                    state = E_SESSION_STATE_SUSPENDED;
                    suspendReason = E_SUSPEND_REASON_STOPPED_BY_USER;
                    pAddSession->SetProperty (E_SESSION_PROP_SUSPEND_REASON,
                                              &suspendReason);
                    break;

                default:
                    break;
            }

            pAddSession->SetProperty (E_SESSION_PROP_STATE, &state);

        }

    } while (FALSE);

    Log (E_LEVEL_INFO, "Add Abr Vod download session status %d", stat);

    return stat;
}

#endif

MSP_STATUS CMediaSessionMgr::AddDownloadSession (MEDIA_SESSION_HANDLE sessionHandle,
                                                 const SESSION_INIT_INFO *pInitParams,
                                                 SESSION_INIT_TYPE initType)
{
    int posn = 0;
    BOOL toBeDeleted = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    CMediaSession *pAddSession = (CMediaSession *) sessionHandle;
    DOWNLOAD_SESSION_INIT_PARAMS dldSessionInitParams;
    MEDIA_SESSION_STATE state;
    MEDIA_SESSION_SUSPEND_REASON suspendReason;

    do {

        Log (E_LEVEL_INFO, "Adding download session 0x%x", sessionHandle);

        dldSessionInitParams.config_info = pInitParams->type.cdl.config_info;
        dldSessionInitParams.init_type = initType;
        dldSessionInitParams.prog_id = pInitParams->type.cdl.prog_id;

        stat = pAddSession->Init ((void *) &dldSessionInitParams);

        if (stat !=  MSP_STATUS_OK) {

            // Init has failed.. Delete session & notify others...
            // No list addition yet. No need to remove and do cleanups etc.
            delete pAddSession;
            break;
        }

        // In case of reboot, position is already set in catalog, read from the same.

        if (E_INIT_TYPE_REBOOT == initType) {

            pAddSession->GetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            // Not a likely case that position is not set in catalog.
            // Only case is that a reboot occured in b/w booking & session creation
            // Since flow is such that a session is always created following booking,
            // one item can be such as a situation if a reboot / crash occured just
            // after booking.

#if 0
            // Since, we sort items on E_XSORT_TIME which uses booking
            // time internally, all other sessions should have already been created.
            // Simply add this to the end.
            if (0 == posn) {

                posn = m_managedSessions.Count () + 1;

                pAddSession->SetProperty (E_SESSION_PROP_LIST_POSN, &posn);
            }
#endif

            // Do not proceed with session creation and delete the item
            // if position wasn't set.

            if (0 == posn) {

                pAddSession->SetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                HandleSessionCompleted ((MEDIA_SESSION_HANDLE) pAddSession, TRUE);
                break;
            }

            stat = AddToManagedList (sessionHandle);

            if (stat != MSP_STATUS_OK)
                break;
        }
        else {

            posn = FindListPosition (pAddSession, pInitParams);
/*
            Single Client Implementation
            ----------------------------

            if (E_SESSION_ADD_TO_BOTTOM == pInitParams->type.cdl.queue_option) {

                posn = m_managedSessions.Count () + 1;
            }
            else {

                posn = 1;
            }
*/

            pAddSession->SetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            stat = AddToManagedList (sessionHandle);

            if (stat != MSP_STATUS_OK)
                break;

            switch (pInitParams->type.cdl.start_type) {

                case E_SESSION_START_TYPE_IMMEDIATE:

                    state = E_SESSION_STATE_QUEUED;
                    break;

                case E_SESSION_START_TYPE_SCHEDULED:

                    state = E_SESSION_STATE_SCHEDULED;
                    pAddSession->SetProperty (E_SESSION_PROP_START_TIME,
                                              (void *) &(pInitParams->type.cdl.start_time));
                    break;

                case E_SESSION_START_TYPE_MANUAL:

                    state = E_SESSION_STATE_SUSPENDED;
                    suspendReason = E_SUSPEND_REASON_STOPPED_BY_USER;
                    pAddSession->SetProperty (E_SESSION_PROP_SUSPEND_REASON,
                                              &suspendReason);
                    break;

                default:
                    break;
            }

            pAddSession->SetProperty (E_SESSION_PROP_STATE, &state);

        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::AddToManagedList (MEDIA_SESSION_HANDLE sessionHandle)
{
    int i, nCount;
    ULONG posn, addPosn;
    MSP_STATUS stat= MSP_STATUS_OK;
    CMediaSession *pAddSession, *pSession;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION ;

    do {

        pAddSession = (CMediaSession *) sessionHandle;

        pAddSession->GetProperty (E_SESSION_PROP_LIST_POSN, &addPosn);

        pAddSession->GetProperty(E_SESSION_PROP_TYPE, &session_type);

        if (E_UNDEFINED_MEDIA_SESSION == session_type) {

            Log (E_LEVEL_INFO, "AddToManagedList : Session type %d", session_type);
            break;
        }

        Log (E_LEVEL_INFO, "AddToManagedList : Session type %d", session_type);

        nCount = m_managedSessions[session_type].Count ();

        for (i = 0; i < nCount; i++) {

            pSession = (CMediaSession *) m_managedSessions[session_type].Get (i);

            pSession->GetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            if (addPosn > posn)
                continue;
            else
                break;
        }

        if (i == nCount)
            m_managedSessions[session_type].Add ((void *) sessionHandle);
        else
            m_managedSessions[session_type].Insert ((void *) sessionHandle);

    } while (FALSE);

    Log (E_LEVEL_INFO, "AddToManagedList : Status %d", stat);

    return stat;
}

MSP_STATUS CMediaSessionMgr::UpdatePositionsInCatalog (MEDIA_SESSION_TYPE sessionType)
{
    int i, nCount;
    ULONG posn; /* to align with m_listPosn declaration of ULONG in ctranscodesession.hpp */
    CMediaSession *pSession ;
    MSP_STATUS stat = MSP_STATUS_OK;
    CList *managedSession = &m_managedSessions[sessionType];

    do {
        /* Transfer sessions are not persisted across reboots, so no catalog update required */
        if(sessionType == E_TRANSFER_MEDIA_SESSION) {
            break;
        }

        // Update Positions in Catalog
        nCount = managedSession->Count ();

        for (i = 0; i < nCount; i++) {

            pSession = (CMediaSession *) managedSession->Get (i);

            posn = i + 1;

            stat = pSession->SetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            if (stat != MSP_STATUS_OK) {

                break;
            }
        }

    } while (FALSE);

    return stat;
}

void CMediaSessionMgr::ReconfigureSessions (MEDIA_SESSION_TYPE sessionType)
{
    MSP_STATUS stat;
    CMediaSession *pSession;
    MEDIA_SESSION_TYPE sessType;
    CList *managedSession = &m_managedSessions[sessionType];

    do {

        for (pSession = (CMediaSession *) managedSession->GetFirst (); pSession;
             pSession = (CMediaSession *) managedSession->GetNext ()) {

            pSession->GetProperty (E_SESSION_PROP_TYPE, &sessType);

            if (sessionType != sessType)
                continue;

            stat = pSession->ReloadConfigParams ();

            if (stat != MSP_STATUS_OK) {

                Log (E_LEVEL_SEVERE, "ReloadConfigParams failed for session 0x%x", pSession);
                // Continue with next session.
            }
        }

    } while (FALSE);
}

MSP_STATUS CMediaSessionMgr::AddToDeferredList (MEDIA_SESSION_HANDLE sessionHandle)
{
    int i, deferredCount;
    MSP_STATUS stat;
    List deferredList = NULL;
    ULONG resumeOrder;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;
    CMediaSessionView *pView;

    do {


        pSession = (CMediaSession *) sessionHandle;

        pSession->GetProperty(E_SESSION_PROP_TYPE,&session_type);

        deferredList = List_New ();

        // set view's m_sessionType to session type that we need, E_UNDEFINED_MEDIA_SESSION for all session types
        pView = (CMediaSessionView *) m_deferredViewHandle;
        pView->SetSessionType (session_type);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_deferredViewHandle,
                                                                        m_managedSessions,
                                                                        deferredList);
        deferredCount = List_GetNumberOfItems (deferredList);

        for (i = 0; i < deferredCount; i++) {

            pSession = (CMediaSession *) List_GetDataAtIndex (deferredList, i);
            resumeOrder = i + 2;
            pSession->SetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder);
        }

        pSession = (CMediaSession *) sessionHandle;
        resumeOrder = 1;
        stat = pSession->SetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder);

    } while (FALSE);

    if (deferredList)
        List_Delete (deferredList);

    return stat;
}

MSP_STATUS CMediaSessionMgr::RemoveFromDeferredList (MEDIA_SESSION_HANDLE sessionHandle)
{
    int i, deferredCount;
    MSP_STATUS stat;
    List deferredList;
    ULONG resumeOrder;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;
    CMediaSessionView *pView;

    do {
        pSession = (CMediaSession *) sessionHandle;

        pSession->GetProperty(E_SESSION_PROP_TYPE,&session_type);

        deferredList = List_New ();

        // set view's filter data to session type that we need
        pView = (CMediaSessionView *) m_deferredViewHandle;
        pView->SetSessionType (session_type);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_deferredViewHandle,
                                                                        m_managedSessions,
                                                                        deferredList);

        if (INVALID_INDEX == List_Find (deferredList, (void *) sessionHandle)) {

            stat = MSP_STATUS_NOT_FOUND;
            break;
        }

        List_RemoveData (deferredList, (void *) sessionHandle);

        resumeOrder = 0;
        stat = pSession->SetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder);

        deferredCount = List_GetNumberOfItems (deferredList);

        for (i = 0; i < deferredCount; i++) {

            pSession = (CMediaSession *) List_GetDataAtIndex (deferredList, i);
            resumeOrder = i + 1;
            pSession->SetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder);
        }

    } while (FALSE);

    if (deferredList)
        List_Delete (deferredList);

    return stat;
}


MSP_STATUS CMediaSessionMgr::HandleAsyncStarted (MEDIA_SESSION_HANDLE sessionHandle)
{
    ULONG i;
    BOOL isBusy = FALSE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState;
    SCHEDULER_INSTRUCTION *pInstruction;
    CList *pInstructionList =  NULL;
    CMediaSession *pSession = (CMediaSession *) sessionHandle;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    do {


        // Start is always on a scheduler instruction.
        // Search for instruction specifying start.
        // As long as sequential scheduling is followed, this will be the first instruction
        // always

        pSession->GetProperty (E_SESSION_PROP_TYPE, &session_type);

        pInstructionList = &m_schedulerInstructionList[session_type];

        // Clear pending start instruction.
        for (i = 0; i < pInstructionList->Count (); i++) {

            pInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->Get (i);

            // Two scheduler instructions for the session handle is not foreseen

            if ((pInstruction->session_handle != sessionHandle))
                continue;

            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
            pInstructionList->RemoveCurrent ();
            free (pInstruction);
            i--;

            sessionState = E_SESSION_STATE_ACTIVE;
            pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
            break;
        }

        if (0 == pInstructionList->Count ()) {

            // Clear busy flag if there are no more pending instructions.
            isBusy = FALSE;
            SetIsBusyStatus (session_type, &isBusy);
            break;
        }

        // This is required only when sequential scheduling is followed.
        stat = ExecuteSchedulerInstructions (session_type);

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::HandleAsyncStopped (MEDIA_SESSION_HANDLE sessionHandle)
{
    ULONG i;
    BOOL isBusy;
    SCHEDULER_EVENT schEvent;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState;
    SCHEDULER_INSTRUCTION *pInstruction;
    MEDIA_SESSION_SUSPEND_REASON reason;
    CList *pInstructionList = NULL;
    CMediaSession *pSession = (CMediaSession *) sessionHandle;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    do {
        pSession->GetProperty (E_SESSION_PROP_TYPE, &session_type);

        pInstructionList = &m_schedulerInstructionList[session_type];

        // We expect suspend reason to be set when we get the EV_STOPPED / EV_ERROR_OCCURED

        // Clear pending stop instruction if any.
        for (i = 0 ; i < pInstructionList->Count (); i++) {

            pInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->Get (i);

            // As long as sequential scheduling is followed, this will be the first instruction
            // always

            if ((pInstruction->session_handle != sessionHandle))
                continue;

            pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE;
            pInstructionList->RemoveCurrent ();
            free (pInstruction);
            i--;
            break;
        }
        if (0 == pInstructionList->Count ()) {

            // Clear busy flag if there are no more pending instructions.
            isBusy = FALSE;
            SetIsBusyStatus (session_type, &isBusy);
        }

        pSession->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

        switch (reason) {

            case E_SUSPEND_REASON_STOPPED_FOR_DELETION:
            case E_SUSPEND_REASON_ABORTED_BY_USER:
            case E_SUSPEND_REASON_STOPPED_FOR_SOFTWARE_UPDATE:
            case E_SUSPEND_REASON_STOPPED_FOR_THERMAL_SHUTDOWN:
                stat = HandleSessionCompleted (sessionHandle, TRUE);
                break;

            /*CR 962011-STB IPPV support for Tata Sky PDL.*/
            case E_SUSPEND_REASON_INSUFFICIENT_CREDIT:
            /* 1262467 - CLONE of 1144636: DR_HDPVR_#198: PDL -
             *Incorrect OSD message appears if try to resume any suspended IPPV asset */
            case E_SUSPEND_REASON_IPPV_SLOT_FULL:

            case E_SUSPEND_REASON_STOPPED_BY_USER:

                sessionState = E_SESSION_STATE_SUSPENDED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

                schEvent.data = (ULONG) NULL;
                schEvent.session_handle = sessionHandle;
                schEvent.event_type = E_SCH_EVT_TYPE_SUSPEND_SESSION;
                schEvent.session_type = session_type;

                stat = m_pScheduler->ProcessEvent (&schEvent,
                                                   m_managedSessions,
                                                   m_schedulerInstructionList);

                if (stat != MSP_STATUS_OK) {

                    Abort (__FILE__, __LINE__, "Unexpected error !!!");
                    break;
                }

                stat = ExecuteSchedulerInstructions (session_type);
                break;

            case E_SUSPEND_REASON_DEFERRED:

                // We get to this state only via scheduler instruction.

                sessionState = E_SESSION_STATE_QUEUED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

                AddToDeferredList (sessionHandle);

                // This is required only when sequential scheduling is followed.
                stat = ExecuteSchedulerInstructions (session_type);
                break;

            default:

                Abort (__FILE__, __LINE__, "Unexpected suspend reason %d!!!", reason);
                break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::HandleSessionError (MEDIA_SESSION_HANDLE sessionHandle,
                                                 SESSION_ERROR_TYE errType,
                                                 MSP_DISABLE_REASON reason)
{
    SCHEDULER_EVENT schEvent;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
    MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
    BOOL isMultipleDldServers = FALSE;
    CMediaSession *pSession = (CMediaSession *) sessionHandle;
    ULONG retryTimeInterval = 0;
    MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;
    MEDIA_SESSION_ALARM_EVENT *alarmEvent = NULL;

    do {

        schEvent.data = (ULONG) NULL;
        schEvent.session_handle = sessionHandle;

        pSession->GetProperty (E_SESSION_PROP_TYPE, &sessionType);

        Log (E_LEVEL_INFO, "HandleSessionError --> Err Type %d", errType);

        GetProperty (E_MSP_PROP_DOWNLOAD_MULTIPLE_SERVERS, &isMultipleDldServers);
        GetProperty (E_MSP_PROP_RETRY_TIME_INTERVAL, &retryTimeInterval);

        switch (errType) {

            case E_SESSION_ERROR_TYPE_RETRYABLE:

                if (FALSE == isMultipleDldServers) {

                    DisableSessions (E_CDL_MEDIA_SESSION, E_MSP_DISABLE_REASON_SESSION_ERROR);

                    alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

                    if (NULL == alarmEvent) {
                        Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Event Failed !!!");
                        break;
                    }

                    alarmEvent->event = (ULONG) E_MSP_TASK_ENABLE_DOWNLOADS;
                    alarmEvent->data = 0;
                    alarmEvent->session_handle = INVALID_HANDLE_VALUE;

                    // Re-enable after fixed time interval.
                    (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (
                                                            ((CTime) (CTime::GetCurrentTime ()) + (XDURATION) retryTimeInterval),
                                                            alarmEvent,
                                                            &alarmHandle);
                    break;
                }

                // Reason must have already been set by the session itself
                sessionState = E_SESSION_STATE_SUSPENDED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

                schEvent.event_type = E_SCH_EVT_TYPE_SUSPEND_SESSION;
                schEvent.session_type = sessionType;

                stat = m_pScheduler->ProcessEvent (&schEvent,
                                                   m_managedSessions,
                                                   m_schedulerInstructionList);

                if (stat != MSP_STATUS_OK) {

                    Log (E_LEVEL_SEVERE, "Scheduler Error !!! Stat = %d", stat);
                    Abort (__FILE__, __LINE__, "Unexpected error !!!");
                    break;
                }

                stat = ExecuteSchedulerInstructions (sessionType);
                break;

            case E_SESSION_ERROR_TYPE_NON_RETRYABLE:

                // Reason must have already been set by the session itself
                sessionState = E_SESSION_STATE_SUSPENDED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

                schEvent.event_type = E_SCH_EVT_TYPE_SUSPEND_SESSION;
                schEvent.session_type = sessionType;

                stat = m_pScheduler->ProcessEvent (&schEvent,
                                                   m_managedSessions,
                                                   m_schedulerInstructionList);

                if (stat != MSP_STATUS_OK) {

                    Log (E_LEVEL_SEVERE, "Scheduler Error !!! Stat = %d", stat);
                    Abort (__FILE__, __LINE__, "Unexpected error !!!");
                    break;
                }

                stat = ExecuteSchedulerInstructions (sessionType);
                break;

            case E_SESSION_ERROR_TYPE_INTERNAL_NON_RECOVERABLE:

                DisableSessions (sessionType, E_MSP_DISABLE_REASON_UNEXPECTED_ERR);
                break;

            case E_SESSION_ERROR_TYPE_FATAL:

                // Fatal errors are handled similar to session completion.
                stat = HandleSessionCompleted (sessionHandle, TRUE);
                break;

            case E_SESSION_ERROR_TYPE_INTERNAL_RECOVERABLE:

                sessionState = E_SESSION_STATE_QUEUED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

                DisableSessions (sessionType, reason);

                if (E_MSP_DISABLE_REASON_DISK_CONFLICT == reason) {

                    SetDiskFreeSpaceThreshold (pSession);
                }
                break;

            default:
                break;

        }


    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::HandleSessionCompleted (MEDIA_SESSION_HANDLE sessionHandle,
                                                     BOOL runScheduler)
{
    BOOL toBeDeleted = FALSE;
    XPROGRAM_ID progId;
    SCHEDULER_EVENT schEvent;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState;
    SESSION_CONTEXT_HANDLE contextHandle = INVALID_HANDLE_VALUE;
    CMediaSession *pSession = (CMediaSession *) sessionHandle;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;
    ULONG completedSessionPosition = 0;
    /* XULONG num_of_program_ids = 1; */
    /* DP_DEL_CONTENT delete_content; */
    /* printf("sabitha :CMediaSessionMgr::HandleSessionCompleted \n"); */

    do {

        sessionState = E_SESSION_STATE_COMPLETED;

        pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

        pSession->SetProperty (E_SESSION_PROP_LIST_POSN, &completedSessionPosition);

        pSession->GetProperty(E_SESSION_PROP_TYPE,&session_type);

        pSession->GetProperty (E_SESSION_PROP_CONTEXT_HANDLE, &contextHandle);

        if (contextHandle != INVALID_HANDLE_VALUE) {

            (CMediaSessionContextMgr::GetInstance ())->RemoveFromContext (
                                                                contextHandle,
                                                                sessionHandle);
        }

        pSession->GetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);

        /* get the program id for deletion */
        pSession->GetProperty (E_SESSION_PROP_PROG_ID, &progId);

        // Remove from deferred list
        RemoveFromDeferredList (sessionHandle);

        delete pSession;

        // Remove from managed list
        m_managedSessions[session_type].Remove ((void *) sessionHandle);
        if (toBeDeleted) {

            /* Deletion of entries to be handled in future sprints */
            /* catHandle = (CMSPHelper::GetInstance ())->GetCatalogHandle (); */
            /* XCATALOG_CommitDeleteItem (catHandle, progHandle); */
            /* Delete the entry from ppvr db */
            /*Delete the entry from ppvr database will be taken by below call itself */

            /* Delete entry from catalog using data provider module */
            /* delete_content.content.prog_id = progId; */
            /* delete_content.db_type = PVRDB_DB_TYPE_PLANNER; */
            /* (void)DBP_DeleteLocalCatalog(&delete_content, num_of_program_ids); */
            (void)DBP_MiscAction(DBP_MISC_ACTION_XCATALOG_DELETE_ITEM, (void *)progId);
        }

        UpdatePositionsInCatalog (session_type);

        if (FALSE == runScheduler)
            break;

        schEvent.data = (ULONG) NULL;
        schEvent.session_handle = INVALID_HANDLE_VALUE;
        schEvent.event_type = E_SCH_EVT_TYPE_COMPLETE_SESSION;
        schEvent.session_type = session_type;

        stat = m_pScheduler->ProcessEvent (&schEvent,
                                           m_managedSessions,
                                           m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {

            Abort (__FILE__, __LINE__, "Unexpected error !!!");
            break;
        }

        stat = ExecuteSchedulerInstructions (session_type);

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::ProcessSessionMgrEvents (MEDIA_SESSION_EVENT *pEvent)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_HANDLE sessionHandle = INVALID_HANDLE_VALUE;
    MEDIA_SESSION_QUERY_INFO queryInfo;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
    MEDIA_SESSION_ALARM_EVENT alarmEvent =  {0};
#if (defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
    XSTATUS status = XSTATUS_OK;
    BOOL isBusy = FALSE;
#endif

    do {

          Log (E_LEVEL_INFO, " ProcessSessionMgrEvents  : src_type  0x%x event 0x%x", pEvent->src_type, pEvent->event);

          // This is meant for the manager
        switch (pEvent->src_type) {

            case E_EVENT_SRC_TYPE_INTERNAL:

                switch (pEvent->event) {

                    case E_MSP_EVENT_ADD_SESSION:

                        stat = AddSession (pEvent->data,
                                           pEvent->xtra_data,
                                           (SESSION_INIT_INFO *) pEvent->payload);
                        break;

                    case E_MSP_EVENT_START_SESSION:

                        stat = StartSession (pEvent->data,
                                            (MEDIA_SESSION_START_OPTION) pEvent->xtra_data);
                        break;

                    case E_MSP_EVENT_STOP_SESSION:

                        stat = StopSession (pEvent->data,
                                           (MEDIA_SESSION_SUSPEND_REASON) pEvent->xtra_data);
                        break;

                    /*CR 962011-STB IPPV support for Tata Sky PDL.*/
                    case E_MSP_EVENT_START_SUSPENDED_SESSIONS:

                        stat = StartSuspendedSessions ((MSP_CLIENT_ID) pEvent->data,
                                                       (MEDIA_SESSION_SUSPEND_REASON) pEvent->xtra_data);
                        break;

                    case E_MSP_EVENT_REMOVE_SESSION:
                        Log (E_LEVEL_INFO, " E_MSP_EVENT_REMOVE_SESSION  : session_handle  0x%x ", pEvent->data);

                        stat = RemoveSession (pEvent->data,
                                             (MEDIA_SESSION_DESTROY_OPTION) pEvent->xtra_data);
                        break;

                    case E_MSP_EVENT_DELETE_CATALOG_ITEM:
                        /*
                         * Continue deletion if session info not found. Otherwise remove session.
                         */
                        sessionType = *((MEDIA_SESSION_TYPE *) pEvent->payload);
                        GetQueryTypeFromSessionType (sessionType, &queryInfo.query_type);
                        queryInfo.type.prog_id = (XPROGRAM_ID) pEvent->data;
                        FindSession (&queryInfo, &sessionHandle);

                        /*
                         * On box reboot before Card/DRM detection delete an event via
                         * App->DB->Xctlg->MSP should continue the deletion in xcatlaog.
                         * Calling DB delete will be continous loop. Resume should happen
                         * before this
                         */
                        if (INVALID_HANDLE_VALUE == sessionHandle)
                        {
                            /*
                             * DBP_DeleteContent will delete in DP and trigger XCATALOG delete also.
                             */
                            DBP_DeleteContent((ULONG)queryInfo.type.prog_id);
                            break;
                        }

                        stat = RemoveSession (sessionHandle, E_SESSION_DESTROY_REMOVE_HISTORY);
                        break;

                    case E_MSP_EVENT_ETHERNET_DISCONNECTED:
                        DisableRelevantSessions (E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE);
                        break;

                    case E_MSP_EVENT_ETHERNET_CONNECTED:
                        EnableRelevantSessions (E_MSP_ENABLE_REASON_IP_NW_AVAILABLE);
                        break;

#ifdef FEATURE_VOD_DLD_SUPPORT
                    case E_MSP_EVENT_CONN_STATUS_DISCONNECTED:
                        DisableAbrVodDownloadSessions (E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE);
                        break;

                    case E_MSP_EVENT_CONN_STATUS_CONNECTED:
                        EnableAbrVodDownloadSessions ();
                        break;
#endif

                    case E_MSP_EVENT_SMART_CARD_READY:
                        EnableRelevantSessions (E_MSP_ENABLE_REASON_SMART_CARD_READY);
                        break;

                    case E_MSP_EVENT_SMART_CARD_NOT_READY:
                        DisableRelevantSessions (E_MSP_DISABLE_REASON_SMART_CARD_NOT_READY);
                        break;

                    case E_MSP_EVENT_XTV_NOT_ENTITLED:
                        DisableRelevantSessions (E_MSP_DISABLE_REASON_NOT_ENTITLED_XTV);
                        break;

                    case E_MSP_EVENT_XTV_ENTITLED:
                        EnableRelevantSessions (E_MSP_ENABLE_REASON_XTV_ENTITLED);
                        break;

                    case E_MSP_EVENT_TIME_AVAILABLE:
                        EnableRelevantSessions (E_MSP_ENABLE_REASON_TIME_AVAILABLE);
                        break;

                    case E_MSP_EVENT_SIDELOADING_NOT_ENTITLED:
                        DisableRelevantSessions (E_MSP_DISABLE_REASON_NOT_ENTITLED_SIDELOADING);
                        break;

                    case E_MSP_EVENT_SIDELOADING_ENTITLED:
                        EnableRelevantSessions (E_MSP_ENABLE_REASON_SIDELOADING_ENTITLED);
                        break;

                    case E_MSP_EVENT_SMART_CARD_PAIRED:
                        EnableSessions (E_TRANSCODE_MEDIA_SESSION);
                        break;

                    case E_MSP_EVENT_SMART_CARD_NOT_PAIRED:
                        DisableSessions (E_TRANSCODE_MEDIA_SESSION, E_MSP_DISABLE_REASON_SMART_CARD_NOT_PAIRED);
                        break;

#ifdef ENABLE_DRM_SUPPORT
                    case E_MSP_EVENT_DRM_READY:
                        EnableTransferSessions();
                        EnableTranscodeSessions();
                        break;

                    case E_MSP_EVENT_DRM_NOT_READY:
                        /* This event is posted when DRM GW service is not ready, so disabling only transfer sessions*/
                        DisableTransferSessions(E_MSP_DISABLE_REASON_DRM_NOT_READY);
                        break;

                     case E_MSP_EVENT_DRM_PVR_READY:
                        EnableTranscodeSessions ();
                        break;

                     case E_MSP_EVENT_DRM_PVR_NOT_READY:
                        DisableTranscodeSessions(E_MSP_DISABLE_REASON_DRM_PVR_NOT_READY);
                        break;
#endif

#if (defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
                    case E_MSP_EVENT_XINIT_MODE_CHANGE:
                        if (pEvent->data == XINIT_MODE_FULL_PVR)
                        {
                            stat = (CMSPHelper::GetInstance ())->XtvInit();

                            if (MSP_STATUS_OK == stat)
                                stat = CreateAndLoadSessions();

                            if (MSP_STATUS_OK == stat)
                                EnableAllSessions ();

                            status = ((MSP_STATUS_OK == stat)? XSTATUS_OK : XSTATUS_ERROR);

                            stat = XINIT_ClientEnteredMode((CMSPHelper::GetInstance ())->GetXinitUserHandle(),
                                                            pEvent->data,
                                                            status);
                        }
                        else if (pEvent->data == XINIT_MODE_LIVE_ONLY)
                        {
                            stat = (CMSPHelper::GetInstance ())->XtvClose ();

                            status = ((MSP_STATUS_OK == stat)? XSTATUS_OK : XSTATUS_ERROR);

                            stat = XINIT_ClientEnteredMode((CMSPHelper::GetInstance ())->GetXinitUserHandle(),
                                                            pEvent->data,
                                                            status);
                        }
                        break;

                    case E_MSP_EVENT_STOP_DEVICE_ACTIVITY:
                        m_deviceHandle = (XDEVMAN_PHYSICAL_DEVICE_HANDLE)pEvent->xtra_data;
                        m_devStopReason = (XINIT_STOP_DEVICE_REASON)pEvent->data;

                        DisableRelevantSessions (E_MSP_DISABLE_REASON_NOT_IN_PVR_MODE);

                        GetProperty (E_MSP_PROP_IS_BUSY, &isBusy);

                        if((FALSE == isBusy) &&
                           (m_devStopReason != E_XINIT_STOP_REASON_UNDEF))
                        {

                            //Need to clean up all sessions on USB removal
                            DestroyAllSessions ();

                            Log (E_LEVEL_INFO, "XINIT_ClientStoppedDevice!!! m_deviceHandle = %x", m_deviceHandle);

                            XINIT_ClientStoppedDevice((CMSPHelper::GetInstance())->GetXinitUserHandle(),
                                                       m_deviceHandle,
                                                       XSTATUS_OK);

                            m_devStopReason = E_XINIT_STOP_REASON_UNDEF;
                        }
                        break;
#endif

                    case E_MSP_EVENT_TIMER_MSG:

                        memcpy (&alarmEvent, pEvent->payload, pEvent->payload_size);

                        switch ((int)alarmEvent.event) {

                            case E_MSP_TASK_ENABLE_DOWNLOADS:
                                EnableSessions (E_CDL_MEDIA_SESSION);
#ifdef FEATURE_VOD_DLD_SUPPORT
                                EnableSessions (E_ABR_VOD_DLD_MEDIA_SESSION);
#endif
                                break;
                            case E_MSP_TASK_ENABLE_ALL:
                                EnableSessions (E_CDL_MEDIA_SESSION);
#ifdef FEATURE_VOD_DLD_SUPPORT
                                EnableSessions (E_ABR_VOD_DLD_MEDIA_SESSION);
#endif
                                break;
                            case E_MSP_TASK_DISABLE_DOWNLOADS:
                                // If we get an alarm to disable downloads, it is assumed to be a user request
                                DisableSessions (E_CDL_MEDIA_SESSION, E_MSP_DISABLE_REASON_USER_REQUEST);
#ifdef FEATURE_VOD_DLD_SUPPORT
                                DisableSessions (E_ABR_VOD_DLD_MEDIA_SESSION, E_MSP_DISABLE_REASON_USER_REQUEST);
#endif
                                break;
                            case E_MSP_TASK_DISABLE_ALL:
                                DisableSessions (E_CDL_MEDIA_SESSION, E_MSP_DISABLE_REASON_USER_REQUEST);

#ifdef FEATURE_VOD_DLD_SUPPORT
                                DisableSessions (E_ABR_VOD_DLD_MEDIA_SESSION, E_MSP_DISABLE_REASON_USER_REQUEST);
#endif
                                break;

                            case E_MSP_TASK_TRANSCODE_SESSION_TIMER_MSG:
#ifdef ENABLE_SYNC_AND_GO
                                HandleSessionAlarmEventForTranscode (alarmEvent.data);
#endif /*ENABLE_SYNC_AND_GO */
                                break;

                            case E_MSP_TASK_CATALOG_UPDATE_TIMER_MSG:

                                HandleCatalogUpdateTimerMsg ();
                                break;

                            case E_MSP_TASK_TRANSCODE_START_TIMER_MSG:
#ifdef ENABLE_SYNC_AND_GO
                                m_IsTranscodeSessionsStartAlarmSet = FALSE;
#endif /*ENABLE_SYNC_AND_GO */
                                EnableTranscodeSessions ();
                                break;

                            default:
                                stat = MSP_STATUS_NOT_SUPPORTED;
                                break;
                        }
                        break;

                    case E_MSP_EVENT_DISK_FREE_SPACE_AVAILABLE:
                         //TBD...in case of reordering,,msp has to reset the size and enable the queue if disabled due to disk conflict...
                        EnableTranscodeSessions ();
                        break;

                    case E_MSP_EVENT_REORDER_SESSION:
                        ReorderSession (pEvent->data,
                                        (REORDER_PARAMS *) pEvent->payload);
                        break;

                    case E_MSP_EVENT_XSETUP_PROPERTY_UPDATE:
                        HandleXSetupPropertyUpdate ();
                        break;

                    case E_MSP_EVENT_CHECK_QUEUE_FOR_ITEMS:
                        RunScheduler ();
                        break;

                    case E_MSP_EVENT_CLEAR_MSP_SESSIONS_IN_GROUP:
                        HandleRemoveSessionInGroups(pEvent);
                        break;

                    default:
                        Log (E_LEVEL_SEVERE, "Unhandled internal event %d", pEvent->event);
                        break;
                }

                break;

            case E_EVENT_SRC_TYPE_VERIFIER:

                stat = (CMediaSessionCAHelper::GetInstance ())->ProcessEvent (pEvent->event,
                                                                              pEvent->data);
                break;

            default:
                Log (E_LEVEL_SEVERE, "Not handled yet. Src Type %d Event %d",
                                      pEvent->src_type, pEvent->event);
                break;
        }

    } while (FALSE);

    return stat;
}
void CMediaSessionMgr::HandleRemoveSessionInGroups(MEDIA_SESSION_EVENT *mspEvent)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_HANDLE sessionHandle = INVALID_HANDLE_VALUE;
    MEDIA_SESSION_QUERY_INFO queryInfo;
    ULONG *trans_ids_list = NULL;
    ULONG trans_ids_num = 0,i =0,num_of_active_transcodes = 0;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
    ULONG active_trans_prog_ids[DEFAULT_MAX_ACTIVE_TRANSCODE_SESSIONS] = {0};
    MEDIA_SESSION_EVENT local_msp_event = {0};

    do
    {
        if(mspEvent == NULL)
        {
            stat = MSP_STATUS_INVALID_PARAM;
            break;
        }
        sessionType = *((MEDIA_SESSION_TYPE *) mspEvent->payload);
        GetQueryTypeFromSessionType (sessionType, &queryInfo.query_type);

        trans_ids_list = (ULONG *)mspEvent->mspGroupDel.payload;
        trans_ids_num = mspEvent->mspGroupDel.payload_size;

        for(i=0;i < trans_ids_num;i++)
        {
            queryInfo.type.prog_id = (XPROGRAM_ID) trans_ids_list[i];
            FindSession (&queryInfo, &sessionHandle);
            if (INVALID_HANDLE_VALUE != sessionHandle)
            {
                stat = RemoveQueuedSession(sessionHandle);
                if (stat == MSP_STATUS_CANNOT_REMOVE_SESSION)
                {
                    active_trans_prog_ids[num_of_active_transcodes++] = trans_ids_list[i];
                    trans_ids_list[i] = ILLEGAL_PROGRAM_ID;
                }
            }
            sessionHandle = INVALID_HANDLE_VALUE;
        }

        Log (E_LEVEL_INFO, "Calling callback function");
        mspEvent->mspGroupDel.cb_func_ptr((void *)trans_ids_list, trans_ids_num, mspEvent->mspGroupDel.handle);

        if(mspEvent->mspGroupDel.destroy_option == E_SESSION_DESTROY_ALL_SESSIONS)
        {
            /* Post delete message for active transcode sessions */
            local_msp_event.event = E_MSP_EVENT_DELETE_CATALOG_ITEM;
            local_msp_event.payload = &sessionType;
            local_msp_event.payload_size = sizeof (sessionType);

            for(i=0;i<num_of_active_transcodes;i++)
            {
                Log (E_LEVEL_INFO, "Posting E_MSP_EVENT_DELETE_CATALOG_ITEM for active_trans_prog_id = 0x%lx",
                    active_trans_prog_ids[i]);
                local_msp_event.data = active_trans_prog_ids[i];
                (CMSPHelper::GetInstance ())->PostMSPEvent (&local_msp_event);
            }
        }

        UpdatePositionsInCatalog (E_TRANSCODE_MEDIA_SESSION);

        RunScheduler ();
    }while(FALSE);

    if(trans_ids_list)
    {
        free(trans_ids_list);
        trans_ids_list = NULL;
    }

    return ;
}

void CMediaSessionMgr::RunScheduler (MEDIA_SESSION_TYPE sessionType, BOOL isSessionsAllowed)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    SCHEDULER_EVENT schEvent;

    do {

        schEvent.data = 0;
        schEvent.session_handle = INVALID_HANDLE_VALUE;

        if (isSessionsAllowed) {
            schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
        }
        else {

            schEvent.event_type = E_SCH_EVT_TYPE_DISABLE_SESSION;
        }

        schEvent.session_type = sessionType;

        stat = m_pScheduler->ProcessEvent (&schEvent,
                                           m_managedSessions,
                                           m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {

            Abort (__FILE__, __LINE__, "Unexpected error !!!");
            break;
        }

        stat = ExecuteSchedulerInstructions (sessionType);

    } while (FALSE);

    return;
}

void CMediaSessionMgr::RunScheduler (void)
{
    if (FALSE == m_isPDLBusy)
        RunScheduler (E_CDL_MEDIA_SESSION, m_dldSessionsAllowed);

#ifdef ENABLE_SYNC_AND_GO
    if (FALSE == m_isTranscodeBusy)
        RunScheduler (E_TRANSCODE_MEDIA_SESSION, m_transcodeSessionsAllowed);

    if (FALSE == m_isTransferBusy)
        RunScheduler (E_TRANSFER_MEDIA_SESSION, m_transferSessionsAllowed);
#endif /* ENABLE_SYNC_AND_GO*/

#ifdef FEATURE_VOD_DLD_SUPPORT
    if (FALSE == m_isAbrVodDldBusy)
        RunScheduler (E_ABR_VOD_DLD_MEDIA_SESSION, m_AbrVoddldSessionsAllowed);
#endif

    return;
}

MSP_STATUS CMediaSessionMgr::ProcessEvents (MEDIA_SESSION_EVENT *pEvent)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    CMediaSession  *pSession = NULL;
    MEDIA_SESSION_PROCESS_EVENT_RESULT processResult;
    CLock lock(m_sessionMgrMutex);

    do {

        // Too many verifier messages...
        if (pEvent->src_type != E_EVENT_SRC_TYPE_VERIFIER) {

            Log (E_LEVEL_INFO, "Processing event %d from %d(%d) for session 0x%x",
                 pEvent->event, pEvent->src_type, pEvent->src_handle, pEvent->sess_handle);
        }

        if (INVALID_HANDLE_VALUE == pEvent->sess_handle) {

            stat = ProcessSessionMgrEvents (pEvent);
            break;
        }

        // This is meant for a specific session.
        if (!IsValidSession (pEvent->sess_handle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        memset (&processResult, 0, sizeof(processResult));

        pSession = (CMediaSession *) pEvent->sess_handle;

        stat = pSession->ProcessEvent ((MEDIA_SESSION_EVENT *) pEvent,
                                       &processResult);

        // The process result structure would be changed
        // to incorporate things such as error classification
        // to assist the manager in performing the appropriate
        // course of action.

        if (E_SESSION_TRANSFER_EVENT_UNDEF == processResult.transfer_event) {

            // The manager doesn't have to do anything in this case
            break;
        }


        switch (processResult.transfer_event) {

            case E_SESSION_TRANSFER_EVENT_STARTED:

                stat = HandleAsyncStarted (pEvent->sess_handle);
                break;

            case E_SESSION_TRANSFER_EVENT_STOPPED:

                stat = HandleAsyncStopped (pEvent->sess_handle);
                break;

            case E_SESSION_TRANSFER_EVENT_COMPLETED:

                stat = HandleSessionCompleted (pEvent->sess_handle, TRUE);
                break;

            case E_SESSION_TRANSFER_EVENT_ERROR_OCCURED:

                stat = HandleSessionError (pEvent->sess_handle,
                                           processResult.error_type,
                                           processResult.reason);
                break;

            default:
                Log (E_LEVEL_SEVERE, "Unanticipated transfer event %d", processResult.transfer_event);
                break;
        }

        // We may have stopped executing instructions for disabling & enabling in case
        // the scheduler was busy.

        RunScheduler ();

    } while (FALSE);

    // Free the payload in any case.
    if (pEvent->payload)
        free (pEvent->payload);

    return stat;
}


MSP_STATUS CMediaSessionMgr::GetSessionList (MSP_VIEW_HANDLE viewHandle, List sessList)
{
    MSP_STATUS stat;
    CLock lock(m_sessionMgrMutex);

    do {

        stat =  (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (viewHandle,
                                                                         m_managedSessions,
                                                                         sessList);

        if (stat != MSP_STATUS_OK) {

            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::StartSession (MEDIA_SESSION_HANDLE sessionHandle,
                                           MEDIA_SESSION_START_OPTION startOption)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState;
    CMediaSession *pSession;
    SCHEDULER_EVENT schEvent;
    CLock lock(m_sessionMgrMutex);
    ULONG value = 0;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    do {

        if (FALSE == IsValidSession (sessionHandle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        stat = pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);

        if (stat != MSP_STATUS_OK)
            break;

        if (E_SESSION_STATE_ACTIVE == sessionState) {

            stat = MSP_STATUS_INVALID_REQUEST;
            break;
        }

        /* reset the retryCount to 0 at StartUp */
        pSession->SetProperty(E_SESSION_PROP_RETRY_ATTEMPT, &value);

        if (stat != MSP_STATUS_OK)
            break;

        pSession->GetProperty (E_SESSION_PROP_TYPE,&session_type);

        switch (startOption) {

            case E_SESSION_START_NOW:

                schEvent.session_handle = sessionHandle;
                schEvent.event_type = E_SCH_EVT_TYPE_USER_START_SESSION;
                schEvent.session_type = session_type;

                stat = m_pScheduler->ProcessEvent (&schEvent,
                                                   m_managedSessions,
                                                   m_schedulerInstructionList);

                if (stat != MSP_STATUS_OK) {

                    Abort (__FILE__, __LINE__, "Unexpected error !!!");
                    break;
                }

                stat = ExecuteSchedulerInstructions (session_type);

                if ((stat != MSP_STATUS_OK) && (stat != MSP_STATUS_ASYNC)) {

                    Log (E_LEVEL_SEVERE, "Error executing scheduler instructions !!! Stat = %d", stat);
                    break;
                }
                break;

            case E_SESSION_START_IN_TURN:

                if (E_SESSION_STATE_SUSPENDED != sessionState) {

                    stat = MSP_STATUS_INVALID_REQUEST;
                    break;
                }

                sessionState = E_SESSION_STATE_QUEUED;
                stat = pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
                break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::StopSession (MEDIA_SESSION_HANDLE sessionHandle,
                                          MEDIA_SESSION_SUSPEND_REASON suspendReason)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState;
    SCHEDULER_EVENT schEvent;
    CMediaSession *pSession;
    CLock lock(m_sessionMgrMutex);
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    do {

        if (FALSE == IsValidSession (sessionHandle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        pSession->SetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

        // Even a queued session can be paused.
        // Hence, current state is not important.

        pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);

        if (E_SESSION_STATE_ACTIVE != sessionState) {

            RemoveFromDeferredList (sessionHandle);
            sessionState = E_SESSION_STATE_SUSPENDED;
            pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
            break;
        }

        stat = pSession->Stop ();

        pSession->GetProperty (E_SESSION_PROP_TYPE, &session_type);

        switch (stat) {

            case MSP_STATUS_OK:

                sessionState = E_SESSION_STATE_SUSPENDED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

                schEvent.data = (ULONG) NULL;
                schEvent.session_handle = sessionHandle;
                schEvent.event_type = E_SCH_EVT_TYPE_SUSPEND_SESSION;
                schEvent.session_type = session_type;

                stat = m_pScheduler->ProcessEvent (&schEvent,
                                                   m_managedSessions,
                                                   m_schedulerInstructionList);

                if (stat != MSP_STATUS_OK) {

                    Abort (__FILE__, __LINE__, "Unexpected error !!!");
                    break;
                }

                stat = ExecuteSchedulerInstructions (session_type);
                break;

            case MSP_STATUS_ASYNC:

                // Do nothing...
                // Will be handled in AsyncStopped
                break;

            default:

                Abort (__FILE__, __LINE__, "Unexpected status !!!");
                break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::RemoveQueuedSession (MEDIA_SESSION_HANDLE sessionHandle)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
    XPROGHANDLE transProgHandle = INVALID_PROG_HANDLE;

    do {
        if (FALSE == IsValidSession (sessionHandle)) {
            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        pSession = (CMediaSession *) sessionHandle;
        pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);
        pSession->GetProperty (E_SESSION_PROP_TYPE, &sessionType);

        switch(sessionState)
        {
            /* In case of E_SESSION_STATE_SCHEDULED, cancel the alarm and remove the session */
            case E_SESSION_STATE_SCHEDULED:
                pSession->GetProperty(E_SESSION_PROP_PROG_HANDLE, &transProgHandle);
                CMediaSessionAlarmMgr::GetInstance ()->CancelAlarm (transProgHandle);
            case E_SESSION_STATE_QUEUED:
                delete pSession;
                m_managedSessions[sessionType].Remove ((void *) sessionHandle);
                stat = MSP_STATUS_OK;
                break;

            case E_SESSION_STATE_UNDEF:
            case E_SESSION_STATE_COMPLETED:
                stat = MSP_STATUS_OK;
                Log (E_LEVEL_INFO, "No active session. nothing to do !!! ");
                break;

            case E_SESSION_STATE_ACTIVE:
            case E_SESSION_STATE_SUSPENDED:
                stat = MSP_STATUS_CANNOT_REMOVE_SESSION;
                Log (E_LEVEL_INFO, "Stop and remove session handled in HandleRemoveSessionInGroups()");
                break;

            default:
                stat = MSP_STATUS_ERR;
                break;
        }
    } while (FALSE);
    return stat;
}

MSP_STATUS CMediaSessionMgr::RemoveSession (MEDIA_SESSION_HANDLE sessionHandle,
                                            MEDIA_SESSION_DESTROY_OPTION destroyOption)
{
    BOOL toBeDeleted = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState;
    MEDIA_SESSION_SUSPEND_REASON reason;
    CMediaSession *pSession;
    CLock lock(m_sessionMgrMutex);
    BOOL isStopping = FALSE;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
#ifdef ENABLE_SYNC_AND_GO
    XPROGHANDLE transformProgHandle = INVALID_PROG_HANDLE;
#endif

    do {

        if (FALSE == IsValidSession (sessionHandle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);
        pSession->GetProperty (E_SESSION_PROP_TYPE, &sessionType);

        switch (destroyOption) {

            case E_SESSION_DESTROY_NORMAL:

                reason = E_SUSPEND_REASON_ABORTED_BY_USER;
                break;

            case E_SESSION_DESTROY_REMOVE_HISTORY:

                reason = E_SUSPEND_REASON_STOPPED_FOR_DELETION;
                pSession->SetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                break;

            // Applicable only for TRANSFER Session
            case E_SESSION_DESTROY_ON_SOFTWARE_UPDATE:
                reason = E_SUSPEND_REASON_STOPPED_FOR_SOFTWARE_UPDATE;
                break;

            // Applicable only for TRANSFER Session.
            case E_SESSION_DESTROY_ON_THERMAL_SHUTDOWN:
                reason = E_SUSPEND_REASON_STOPPED_FOR_THERMAL_SHUTDOWN;
                break;

            default:
                break;
        }

#ifdef ENABLE_SYNC_AND_GO
        if ((E_TRANSCODE_MEDIA_SESSION == sessionType) &&
            ((E_SESSION_STATE_QUEUED == sessionState) ||
            (E_SESSION_STATE_SCHEDULED == sessionState))){

            pSession->GetProperty (E_SESSION_PROP_PROG_HANDLE,
                                   &transformProgHandle);

            UpdateTranscodeBookingStatus (transformProgHandle);

            if (E_SESSION_STATE_SCHEDULED == sessionState) {

               CMediaSessionAlarmMgr::GetInstance ()->CancelAlarm (transformProgHandle);
            }
        }
#endif /* ENABLE_SYNC_AND_GO */

        pSession->SetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

        if (E_SESSION_STATE_ACTIVE == sessionState || (E_TRANSCODE_MEDIA_SESSION == sessionType && E_SESSION_STATE_SUSPENDED == sessionState)) {

            pSession->GetProperty (E_SESSION_PROP_IS_STOPPING, &isStopping);

            if (!isStopping) {
                stat = pSession->Stop ();
            }
            else {
                /* Change the stat to ASYNC as we are waiting for session stop..*/
                stat = MSP_STATUS_ASYNC;
                Log (E_LEVEL_INFO, "Stop Is Invoked Already !!! ");
            }
        }

        switch (stat) {

            case MSP_STATUS_OK:
                stat = HandleSessionCompleted (sessionHandle, TRUE);
                break;
            case MSP_STATUS_ASYNC:
                // Do nothing.. Will be handled on session
                break;
            default:
                break;
        }

    } while (FALSE);

    return stat;
}

BOOL CMediaSessionMgr::IsValidSession (MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bIsValidSession = FALSE;
    CLock lock (m_sessionMgrMutex);

    do {
        if (INVALID_INDEX != m_managedSessions[E_CDL_MEDIA_SESSION].Find ((void *) sessHandle)) {

            bIsValidSession = TRUE;
            break;
        }

#ifdef ENABLE_SYNC_AND_GO
        if (INVALID_INDEX != m_managedSessions[E_TRANSFER_MEDIA_SESSION].Find ((void *) sessHandle)) {

            bIsValidSession = TRUE;
            break;
        }

        if (INVALID_INDEX != m_managedSessions[E_TRANSCODE_MEDIA_SESSION].Find ((void *) sessHandle)) {

            bIsValidSession = TRUE;
            break;
        }
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
        if (INVALID_INDEX != m_managedSessions[E_ABR_VOD_DLD_MEDIA_SESSION].Find ((void *) sessHandle)) {

            bIsValidSession = TRUE;
            break;
        }
#endif

    } while (FALSE);

    return bIsValidSession;
}

// These properties need to be moved to configuration manager
// and use INI files or XSETUP properties.

MSP_STATUS CMediaSessionMgr::GetProperty (MSP_PROPERTY mspProperty, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL isBusy = FALSE;
    CLock lock(m_sessionMgrMutex);

    switch (mspProperty) {

        case E_MSP_PROP_IS_BUSY:

            if ( (TRUE == m_isAbrVodDldBusy) || (TRUE == m_isPDLBusy) || (TRUE == m_isTranscodeBusy) || (TRUE == m_isTransferBusy)) {
                isBusy = TRUE;
            }
            m_isBusy = isBusy;
            memcpy (value, &m_isBusy, sizeof (m_isBusy));
            break;

        case E_MSP_PROP_IS_PDL_BUSY:
            memcpy (value, &m_isPDLBusy, sizeof (m_isPDLBusy));
            break;

        case E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS:
            memcpy (value, &m_maxActiveDldSessions, sizeof (m_maxActiveDldSessions));
            break;

        case E_MSP_PROP_RETRY_COUNT:
            memcpy (value, &m_retryCount, sizeof (m_retryCount));
            break;

        case E_MSP_PROP_RETRY_TIME_INTERVAL:
            memcpy (value, &m_retryTimeInterval, sizeof (m_retryTimeInterval));
            break;

        case E_MSP_PROP_DLD_PRG_PARAMS:
            memcpy (value, &m_dldProgressParams, sizeof (m_dldProgressParams));
            break;

        case E_MSP_PROP_MODE:
            memcpy (value, &m_mspMode, sizeof (m_mspMode));
            break;

        case E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED:
            Log (E_LEVEL_SEVERE, "GetProperty:: m_dldSessionsAllowed = %d", m_dldSessionsAllowed);
            memcpy (value, &m_dldSessionsAllowed, sizeof (m_dldSessionsAllowed));
            break;

        case E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON:
            memcpy (value, &m_dldDisableReason, sizeof (m_dldDisableReason));
            break;

        case E_MSP_PROP_DOWNLOAD_MULTIPLE_SERVERS:
            memcpy (value, &m_dldMultipleServers, sizeof (m_dldMultipleServers));
            break;

        case E_MSP_PROP_DLD_PAS_URL:
            strcpy((char *)value,(char *)m_dldPasUrl);
            break;

        case E_MSP_PROP_URLSUFFIX_FOR_CDN:
            /* CQ 958871 - STB Reconciliation support for Tata Sky PDL. */
            Log (E_LEVEL_SEVERE, "URL Suffix set is = %s", (char *)m_dldUrlSuffix);
            strcpy((char *)value,(char *)m_dldUrlSuffix);
            break;

        case E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER:
            memcpy (value, &m_dldIncludeResumeOrder, sizeof (m_dldIncludeResumeOrder));
            break;

        case E_MSP_PROP_DOWNLOAD_RETRY_POLICY:
            memcpy(value, &m_retryPolicy, sizeof (m_retryPolicy));
            break;

        case E_MSP_PROP_INC_RETRY_FAILED:
            memcpy(value, &m_dldIncRetryFailed, sizeof (m_dldIncRetryFailed));
            break;

        case E_MSP_PROP_DELAY_AFTER_MAX_RETRIES:
            //CQ 1118985 - Delay after max retry completed.
            memcpy(value, &m_dldDelayAfterMaxRetry, sizeof (m_dldDelayAfterMaxRetry));
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS:
            memcpy(value, &m_maxActiveTranscodeSessions, sizeof(m_maxActiveTranscodeSessions));
            break;

        case E_MSP_PROP_MAX_ACTIVE_TRANSFER_SESSIONS:
            memcpy(value, &m_maxActiveTransferSessions, sizeof(m_maxActiveTransferSessions));
            break;

        case E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON:
            memcpy (value, &m_transcodeDisableReason, sizeof (m_transcodeDisableReason));
            break;

        case E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON:
            memcpy (value, &m_transferDisableReason, sizeof (m_transferDisableReason));
            break;

        case E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED:
            memcpy (value, &m_transcodeSessionsAllowed, sizeof (m_transcodeSessionsAllowed));
            break;

        case E_MSP_PROP_TRANSFER_SESSIONS_ALLOWED:
            memcpy (value, &m_transferSessionsAllowed, sizeof (m_transferSessionsAllowed));
            break;

        case E_MSP_PROP_IS_TRANSCODE_BUSY:
            memcpy (value, &m_isTranscodeBusy, sizeof (m_isTranscodeBusy));
            break;

        case E_MSP_PROP_IS_TRANSFER_BUSY:
            memcpy (value, &m_isTransferBusy, sizeof (m_isTransferBusy));
            break;
#endif /* ENABLE_SYNC_AND_GO */

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_MSP_PROP_IS_ABR_VOD_DLD_BUSY:
            memcpy (value, &m_isAbrVodDldBusy, sizeof (m_isAbrVodDldBusy));
            Log (E_LEVEL_SEVERE, "GetProperty:: m_isAbrVodDldBusy = %d", m_isAbrVodDldBusy);
            break;

        case E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED:
            Log (E_LEVEL_SEVERE, "GetProperty:: m_AbrVoddldSessionsAllowed = %d", m_AbrVoddldSessionsAllowed);
            memcpy (value, &m_AbrVoddldSessionsAllowed, sizeof (m_AbrVoddldSessionsAllowed));
            break;

        case E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON:
            memcpy (value, &m_AbrVoddldDisableReason, sizeof (m_AbrVoddldDisableReason));
            Log (E_LEVEL_SEVERE, "GetProperty:: m_AbrVoddldDisableReason = %d", m_AbrVoddldDisableReason);
            break;
#endif /* FEATURE_VOD_DLD_SUPPORT */

         case E_MSP_UPDATE_LIST_POSITION_ON_START:
             memcpy (value, &m_updateListPositionsOnStart, sizeof (m_updateListPositionsOnStart));
             break;

        default:
            stat = MSP_STATUS_INVALID_REQUEST;
            break;
    }

    return stat;
}

MSP_STATUS CMediaSessionMgr::SetProperty (MSP_PROPERTY mspProperty, PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    ULONG newValue;
    BOOL executeScheduler = FALSE;
    SCHEDULER_EVENT schEvent;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;

    CLock lock(m_sessionMgrMutex);

    do {

        switch (mspProperty) {

            case E_MSP_PROP_IS_BUSY:
                memcpy (&m_isBusy, value, sizeof (m_isBusy));
                break;

            case E_MSP_PROP_IS_PDL_BUSY:
                memcpy (&m_isPDLBusy, value, sizeof (m_isPDLBusy));
                break;

            case E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS:

                newValue = *((ULONG *) value);

                if (newValue == 0) {

                    // Max active sessions must be >= 1 always.
                    stat = MSP_STATUS_INVALID_REQUEST;
                    break;
                }

                memcpy (&m_maxActiveDldSessions, value, sizeof (m_maxActiveDldSessions));

                sessionType = E_CDL_MEDIA_SESSION;

                // Event type is set to mdoe change to re-enforce mode specific rules
                executeScheduler = TRUE;
                schEvent.data = 0;
                schEvent.session_handle = INVALID_HANDLE_VALUE;
                schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
                schEvent.session_type = sessionType;

                break;

            case E_MSP_PROP_RETRY_COUNT:
                memcpy (&m_retryCount, value, sizeof (m_retryCount));
                break;

            case E_MSP_PROP_RETRY_TIME_INTERVAL:
                memcpy (&m_retryTimeInterval, value, sizeof (m_retryTimeInterval));
                break;

            // The following chnage needs to be propagated to all active download sessions.
            case E_MSP_PROP_DLD_PRG_PARAMS:
                memcpy (&m_dldProgressParams, value,sizeof (m_dldProgressParams));
                ReconfigureSessions (E_CDL_MEDIA_SESSION);
                break;

            case E_MSP_PROP_MODE:
                memcpy (&m_mspMode, value, sizeof (m_mspMode));

                switch (m_mspMode) {

                    case E_MSP_MODE_AUTOMATIC:
                        m_pScheduler = CAutomaticScheduler::GetInstance ();
                        break;

                    case E_MSP_MODE_MANUAL:
                        m_pScheduler = CManualScheduler::GetInstance ();
                        break;
                }

                sessionType = E_CDL_MEDIA_SESSION;

                executeScheduler = TRUE;
                schEvent.data = 0;
                schEvent.session_handle = INVALID_HANDLE_VALUE;
                schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
                schEvent.session_type = sessionType;
                break;

            case E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED:
                memcpy (&m_dldSessionsAllowed, value, sizeof (m_dldSessionsAllowed));
                Log (E_LEVEL_SEVERE, "SetProperty:: m_dldSessionsAllowed = %d", m_dldSessionsAllowed);
                sessionType = E_CDL_MEDIA_SESSION;
                schEvent.session_type = sessionType;

                if (m_dldSessionsAllowed) {

                    schEvent.data = 0;
                    schEvent.session_handle = INVALID_HANDLE_VALUE;
                    schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                       INVALID_HANDLE_VALUE,
                                                                       E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_ENABLED,
                                                                       0);
                }
                else {

                    // Clear all start instructions from scheduler list...
                    ClearDisabledSessionsStartInstructions (sessionType);

                    schEvent.data = 0;
                    schEvent.session_handle = INVALID_HANDLE_VALUE;
                    schEvent.event_type = E_SCH_EVT_TYPE_DISABLE_SESSION;

                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                       INVALID_HANDLE_VALUE,
                                                                       E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_DISABLED,
                                                                       m_dldDisableReason);
                }

                // Execute scheduler instructions for stopping / starting sessions only
                // when "busy" state gets cleared.

                if (FALSE == m_isPDLBusy)
                    executeScheduler = TRUE;

                break;

            case E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON:
                memcpy (&m_dldDisableReason, value, sizeof (m_dldDisableReason));
                break;

            case E_MSP_PROP_DOWNLOAD_MULTIPLE_SERVERS:
                memcpy (&m_dldMultipleServers, value, sizeof (m_dldMultipleServers));
                break;

            case E_MSP_PROP_DLD_PAS_URL:
                if((value != NULL) && (strlen((char *)value) < MAX_PAS_URL_LENGTH))
                {
                    strcpy((char *)m_dldPasUrl, (char *)value);
                }
                else
                {
                    stat = MSP_STATUS_INVALID_PARAM;
                }
                break;

            case E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER:
                memcpy (&m_dldIncludeResumeOrder, value,  sizeof (m_dldIncludeResumeOrder));
                break;

            case E_MSP_PROP_DOWNLOAD_RETRY_POLICY:
                memcpy(&m_retryPolicy, value, sizeof (m_retryPolicy));
                break;

            case E_MSP_PROP_INC_RETRY_FAILED:
                memcpy(&m_dldIncRetryFailed, value, sizeof (m_dldIncRetryFailed));
                break;

            case E_MSP_PROP_URLSUFFIX_FOR_CDN:
                /* CQ 958871 - STB Reconciliation support for Tata Sky PDL. */
                if((value != NULL) && (strlen((char *)value) < MAX_DLD_URL_SUFFIX_LEN)){
                    strcpy((char *)m_dldUrlSuffix, (char *)value);
                }
                else {
                    stat = MSP_STATUS_INVALID_PARAM;
                }
                break;

            case E_MSP_PROP_DELAY_AFTER_MAX_RETRIES:
                //CQ 1118985 - Delay after max retry completed.
                memcpy(&m_dldDelayAfterMaxRetry, value, sizeof (m_dldDelayAfterMaxRetry));
                break;

            case E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED:
#ifdef ENABLE_SYNC_AND_GO
                memcpy (&m_transcodeSessionsAllowed, value, sizeof (m_transcodeSessionsAllowed));

                sessionType = E_TRANSCODE_MEDIA_SESSION;

                schEvent.session_type = sessionType;
                schEvent.data = 0;
                schEvent.session_handle = INVALID_HANDLE_VALUE;

                if (m_transcodeSessionsAllowed) {

                    schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                               INVALID_HANDLE_VALUE,
                                                               E_MSP_NOTIFY_MSP_TRANSCODE_SESSIONS_ENABLED,
                                                               0);
                }
                else {

                    // Clear all start instructions from scheduler list...
                    ClearDisabledSessionsStartInstructions (sessionType);

                    schEvent.event_type = E_SCH_EVT_TYPE_DISABLE_SESSION;

                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                               INVALID_HANDLE_VALUE,
                                                               E_MSP_NOTIFY_MSP_TRANSCODE_SESSIONS_DISABLED,
                                                               m_transcodeDisableReason);
                }

                // Execute scheduler instructions for stopping / starting sessions only
                // when "busy" state gets cleared.

                if (FALSE == m_isTranscodeBusy)
                    executeScheduler = TRUE;
#endif
                break;

            case E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS:
#ifdef ENABLE_SYNC_AND_GO

                sessionType = E_TRANSCODE_MEDIA_SESSION;

                newValue = *((ULONG *) value);

                if (newValue == 0) {

                    // Max active sessions must be >= 1 always.
                    stat = MSP_STATUS_INVALID_REQUEST;
                    break;
                }

                memcpy (&m_maxActiveTranscodeSessions, value, sizeof (m_maxActiveTranscodeSessions));

                // Event type is set to mdoe change to re-enforce mode specific rules
                executeScheduler = TRUE;
                schEvent.data = 0;
                schEvent.session_handle = INVALID_HANDLE_VALUE;
                schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
                schEvent.session_type = E_TRANSCODE_MEDIA_SESSION;
#endif /* ENABLE_SYNC_AND_GO */

                break;

            case E_MSP_PROP_MAX_ACTIVE_TRANSFER_SESSIONS:
#ifdef ENABLE_SYNC_AND_GO

                sessionType = E_TRANSFER_MEDIA_SESSION;

                newValue = *((ULONG *) value);

                if (newValue == 0) {

                    // Max active sessions must be >= 1 always.
                    stat = MSP_STATUS_INVALID_REQUEST;
                    break;
                }

                memcpy (&m_maxActiveTransferSessions, value, sizeof (m_maxActiveTransferSessions));

                // Event type is set to mdoe change to re-enforce mode specific rules
                executeScheduler = TRUE;
                schEvent.data = 0;
                schEvent.session_handle = INVALID_HANDLE_VALUE;
                schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
                schEvent.session_type = E_TRANSFER_MEDIA_SESSION;
                break;

            case E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON:
                memcpy (&m_transcodeDisableReason, value, sizeof (m_transcodeDisableReason));
                break;

            case E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON:
                memcpy (&m_transferDisableReason, value, sizeof (m_transferDisableReason));
                break;

            case E_MSP_PROP_TRANSFER_SESSIONS_ALLOWED:
                memcpy (&m_transferSessionsAllowed, value, sizeof (m_transferSessionsAllowed));

                sessionType = E_TRANSFER_MEDIA_SESSION;

                schEvent.session_type = sessionType;
                schEvent.data = 0;
                schEvent.session_handle = INVALID_HANDLE_VALUE;

                if (!m_transferSessionsAllowed) {

                    // Clear all start instructions from scheduler list...
                    ClearDisabledSessionsStartInstructions (sessionType);

                    schEvent.event_type = E_SCH_EVT_TYPE_DISABLE_SESSION;

                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                 INVALID_HANDLE_VALUE,
                                                                 E_MSP_NOTIFY_MSP_TRANSFER_SESSIONS_DISABLED,
                                                                 m_transferDisableReason);

                    // Execute scheduler instructions for stopping / starting sessions only
                    // when "busy" state gets cleared.

                    if (FALSE == m_isTransferBusy) {
                        executeScheduler = TRUE;
                    }
                }
#endif /* ENABLE_SYNC_AND_GO */
                break;

            case E_MSP_PROP_IS_TRANSCODE_BUSY:
                memcpy (&m_isTranscodeBusy, value, sizeof (m_isTranscodeBusy));
                break;

            case E_MSP_PROP_IS_TRANSFER_BUSY:
                memcpy (&m_isTransferBusy, value, sizeof (m_isTransferBusy));
                break;

            case E_MSP_UPDATE_LIST_POSITION_ON_START:
                memcpy(&m_updateListPositionsOnStart, value, sizeof (m_updateListPositionsOnStart));
                break;

#ifdef FEATURE_VOD_DLD_SUPPORT
            case E_MSP_PROP_IS_ABR_VOD_DLD_BUSY:
                memcpy (&m_isAbrVodDldBusy, value, sizeof (m_isAbrVodDldBusy));
                Log (E_LEVEL_SEVERE, "SetProperty:: m_isAbrVodDldBusy = %d", m_isAbrVodDldBusy);
                break;

            case E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED:
                memcpy (&m_AbrVoddldSessionsAllowed, value, sizeof (m_AbrVoddldSessionsAllowed));
                Log (E_LEVEL_SEVERE, "SetProperty:: m_AbrVoddldSessionsAllowed = %d", m_AbrVoddldSessionsAllowed);
                sessionType = E_ABR_VOD_DLD_MEDIA_SESSION;
                schEvent.session_type = sessionType;

                if (m_AbrVoddldSessionsAllowed) {

                    schEvent.data = 0;
                    schEvent.session_handle = INVALID_HANDLE_VALUE;
                    schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                       INVALID_HANDLE_VALUE,
                                                                       E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_ENABLED,
                                                                       0);
                }
                else {

                    // Clear all start instructions from scheduler list...
                    ClearDisabledSessionsStartInstructions (sessionType);

                    schEvent.data = 0;
                    schEvent.session_handle = INVALID_HANDLE_VALUE;
                    schEvent.event_type = E_SCH_EVT_TYPE_DISABLE_SESSION;

                    (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (
                                                                       INVALID_HANDLE_VALUE,
                                                                       E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED,
                                                                       m_AbrVoddldDisableReason);
                }

                // Execute scheduler instructions for stopping / starting sessions only
                // when "busy" state gets cleared.

                if (FALSE == m_isAbrVodDldBusy)
                    executeScheduler = TRUE;

                break;

            case E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON:
                memcpy (&m_AbrVoddldDisableReason, value, sizeof (m_AbrVoddldDisableReason));
                Log (E_LEVEL_SEVERE, "SetProperty:: m_AbrVoddldDisableReason = %d", m_AbrVoddldDisableReason);
                break;

#endif /* FEATURE_VOD_DLD_SUPPORT */

            default:
                stat = MSP_STATUS_INVALID_REQUEST;
                break;
        }

        if (stat || !executeScheduler)
            break;

        stat = m_pScheduler->ProcessEvent (&schEvent,
                                           m_managedSessions,
                                           m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {

            Abort (__FILE__, __LINE__, "Unexpected error !!!");
            break;
        }

        stat = ExecuteSchedulerInstructions (sessionType);

        if ((stat != MSP_STATUS_OK) && (stat != MSP_STATUS_ASYNC)) {

            Log (E_LEVEL_SEVERE, "Error executing scheduler instructions !!! Stat = %d", stat);
            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::GetMediaSessionProperty (MEDIA_SESSION_HANDLE sessionHandle,
                                                      SESSION_PROPERTY sessionProp,
                                                      PVOID value)
{
    MSP_STATUS stat;
    CLock lock(m_sessionMgrMutex);
    CMediaSession *pSession;

    do {

        if (FALSE == IsValidSession (sessionHandle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        stat = pSession->GetProperty (sessionProp, value);

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::SetMediaSessionProperty (MEDIA_SESSION_HANDLE sessionHandle,
                                                      SESSION_PROPERTY sessionProp,
                                                      PVOID value)
{
    MSP_STATUS stat;
    CLock lock(m_sessionMgrMutex);
    CMediaSession *pSession;

    do {

        if (FALSE == IsValidSession (sessionHandle)) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        switch (sessionProp) {

            case E_SESSION_PROP_START_TIME:
                stat = pSession->SetProperty (sessionProp, value);
                break;

            // CQ 1133011 - DR_HDPVR_#189: PDL - User not allow to manually override
            // suspended asset to resume for download/retry
            case E_SESSION_PROP_SUSPEND_REASON:
                stat = pSession->SetProperty (sessionProp, value);
                break;

            default:
                stat = MSP_STATUS_INVALID_REQUEST;
                break;
        }

    } while (FALSE);

    return stat;
}

void CMediaSessionMgr::DisableAbrVodDownloadSessions (MSP_DISABLE_REASON reason)
{

#ifdef FEATURE_VOD_DLD_SUPPORT

    BOOL enable = FALSE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason;
    CLock lock(m_sessionMgrMutex);

    do {
        // Change the reason only when current reason is invalid...
        GetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON, &currReason);

        if (currReason != E_MSP_DISABLE_REASON_INVALID)
            break;

        stat = SetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON, &reason);

        if (stat)
            break;

        stat = SetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED, &enable);

    } while (FALSE);
#endif
}
void CMediaSessionMgr::DisableDownloadSessions (MSP_DISABLE_REASON reason)
{
    BOOL enable = FALSE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason;
    CLock lock(m_sessionMgrMutex);

    do {
        // Change the reason only when current reason is invalid...
        GetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON, &currReason);

        if (currReason != E_MSP_DISABLE_REASON_INVALID)
            break;

        stat = SetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON, &reason);

        if (stat)
            break;

        stat = SetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED, &enable);

    } while (FALSE);

}

void CMediaSessionMgr::DisableTranscodeSessions (MSP_DISABLE_REASON reason)
{
#ifdef ENABLE_SYNC_AND_GO
    BOOL enable = FALSE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason;
    CLock lock(m_sessionMgrMutex);

    do {
        // Change the reason only when current reason is invalid...
        GetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON, &currReason);

        if (currReason != E_MSP_DISABLE_REASON_INVALID)
            break;

        stat = SetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON, &reason);

        if (stat)
            break;

        stat = SetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED, &enable);

    } while (FALSE);
#endif
}

void CMediaSessionMgr::DisableTransferSessions (MSP_DISABLE_REASON reason)
{
#ifdef ENABLE_SYNC_AND_GO
    BOOL enable = FALSE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason;
    CLock lock(m_sessionMgrMutex);

    do {
        // Change the reason only when current reason is invalid...
        GetProperty (E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON, &currReason);

        if (currReason != E_MSP_DISABLE_REASON_INVALID)
            break;

        stat = SetProperty (E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON, &reason);

        if (stat)
            break;

        stat = SetProperty (E_MSP_PROP_TRANSFER_SESSIONS_ALLOWED, &enable);

    } while (FALSE);
#endif
}

void CMediaSessionMgr::DisableSessions (MEDIA_SESSION_TYPE sessionType, MSP_DISABLE_REASON reason)
{
    switch (sessionType) {

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_ABR_VOD_DLD_MEDIA_SESSION:
            DisableAbrVodDownloadSessions (reason);
            break;
#endif

        case E_CDL_MEDIA_SESSION:
            DisableDownloadSessions (reason);
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_TRANSCODE_MEDIA_SESSION:
            DisableTranscodeSessions (reason);
            break;

        case E_TRANSFER_MEDIA_SESSION:
            DisableTransferSessions (reason);
            break;
#endif /* ENABLE_SYNC_AND_GO */

        default:
            break;
    }
}

void CMediaSessionMgr::DisableRelevantSessions (MSP_DISABLE_REASON reason)
{
    switch (reason) {

        case E_MSP_DISABLE_REASON_NOT_IN_PVR_MODE:
            DisableDownloadSessions (reason);
            DisableAbrVodDownloadSessions (reason);
            DisableTranscodeSessions (reason);
            DisableTransferSessions (reason);
            break;

        case E_MSP_DISABLE_REASON_INIT_FAILED:
            DisableDownloadSessions (reason);
            DisableAbrVodDownloadSessions (reason);
            DisableTranscodeSessions (reason);
            DisableTransferSessions (reason);
            break;

        case E_MSP_DISABLE_REASON_TIME_UNAVAILABLE:
            DisableDownloadSessions (reason);
            DisableAbrVodDownloadSessions (reason);
            DisableTranscodeSessions (reason);
            break;

        case E_MSP_DISABLE_REASON_SMART_CARD_NOT_READY:
            DisableDownloadSessions (reason);
            DisableAbrVodDownloadSessions (reason);
            DisableTranscodeSessions (reason);
            DisableTransferSessions (reason);
            break;

        case E_MSP_DISABLE_REASON_NOT_ENTITLED_SIDELOADING:
            DisableTranscodeSessions (reason);
            DisableTransferSessions (reason);
            break;

        case E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE:
            DisableDownloadSessions (reason);
            DisableAbrVodDownloadSessions (reason);
            DisableTransferSessions (reason);
            break;

        case E_MSP_DISABLE_REASON_NOT_ENTITLED_XTV:
            DisableDownloadSessions (reason);
            DisableAbrVodDownloadSessions (reason);
            DisableTranscodeSessions (reason);
            DisableTransferSessions (reason);
            break;

        default:
            break;
    }
}


MSP_DISABLE_REASON CMediaSessionMgr::GetCurrentDisableReason (void)
{
    MSP_DISABLE_REASON disableReason = E_MSP_DISABLE_REASON_INVALID;

    do {

        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsCardReady ()) {

            disableReason = E_MSP_DISABLE_REASON_SMART_CARD_NOT_READY;
            break;
        }

        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsXTVEntitled ()) {

            disableReason = E_MSP_DISABLE_REASON_NOT_ENTITLED_XTV;
            break;
        }

#if (defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
        if (((CMSPHelper::GetInstance ())->GetXinitCurrentMode()) != XINIT_MODE_FULL_PVR) {

            disableReason = E_MSP_DISABLE_REASON_NOT_IN_PVR_MODE;
            break;
        }
#endif

    } while (FALSE);


    return disableReason;
}

MSP_DISABLE_REASON CMediaSessionMgr::GetReasonToDisableDownloads (void)
{
    MSP_DISABLE_REASON disableReason = E_MSP_DISABLE_REASON_INVALID;
    CTime currTime = (CTime) CTime::GetCurrentTime ();

    do {

        // CQ775126 - To enable/disable downloads on user request.
        // Download stopped on user request...so not to enable untill
        // user resumes it.
        if (E_MSP_DISABLE_REASON_USER_REQUEST == m_dldDisableReason) {
            disableReason = E_MSP_DISABLE_REASON_USER_REQUEST;
            break;
        }

        if (currTime == 0) {

            disableReason = E_MSP_DISABLE_REASON_TIME_UNAVAILABLE;
            break;
        }

        if (FALSE == (CMediaSessionNWMonitor::GetInstance ())->IsEthernetConnectionAvailable ()) {

            disableReason = E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE;
            break;
        }

        disableReason = GetCurrentDisableReason ();

    } while (FALSE);

    Log (E_LEVEL_INFO, "GetReasonToDisableDownloads returns %d", disableReason);

    return disableReason;
}

MSP_DISABLE_REASON CMediaSessionMgr::GetReasonToDisableAbrVodDownloads (void)
{
    MSP_DISABLE_REASON disableReason = E_MSP_DISABLE_REASON_INVALID;

#ifdef FEATURE_VOD_DLD_SUPPORT

    CTime currTime = (CTime) CTime::GetCurrentTime ();

    do {

        if (E_MSP_DISABLE_REASON_USER_REQUEST == m_AbrVoddldDisableReason) {
            disableReason = E_MSP_DISABLE_REASON_USER_REQUEST;
            break;
        }

        if (currTime == 0) {

            disableReason = E_MSP_DISABLE_REASON_TIME_UNAVAILABLE;
            break;
        }

        if (FALSE == (CMediaSessionNWMonitor::GetInstance ())->IsEthernetConnectionAvailable ()) {

            disableReason = E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE;
            break;
        }

        VWS_NWM_CONN_STATUS conn_status = (CMediaSessionNWMonitor::GetInstance ())->GetConnectivityStatus();

        if ((VWS_NWM_CONN_STATUS_DISCONNECTED == conn_status) ||
            (VWS_NWM_CONN_STATUS_NONE == conn_status)) {

            disableReason = E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE;
            break;
        }

        disableReason = GetCurrentDisableReason ();

    } while (FALSE);

    Log (E_LEVEL_INFO, "GetReasonToDisableAbrVodDownloads returns %d", disableReason);

#endif

    return disableReason;
}

void CMediaSessionMgr::EnableAbrVodDownloadSessions (void)
{

#ifdef FEATURE_VOD_DLD_SUPPORT

    BOOL enable = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason, reason = E_MSP_DISABLE_REASON_INVALID;

    CLock lock(m_sessionMgrMutex);

    Log (E_LEVEL_INFO, "EnableAbrVodDownloadSessions");

    do {

        GetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON, &currReason);

        reason = GetReasonToDisableAbrVodDownloads ();

        if (reason != E_MSP_DISABLE_REASON_INVALID) {

            if (currReason != reason) {

                enable = FALSE;

                stat = SetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON, &reason);

                if (stat != MSP_STATUS_OK)
                    break;

                stat = SetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED, &enable);
            }
            break;
        }

        stat = SetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON, &reason);

        if (stat != MSP_STATUS_OK)
            break;

        stat = SetProperty (E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED, &enable);

    }while (FALSE);
#endif
}

void CMediaSessionMgr::EnableDownloadSessions ()
{
    BOOL enable = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason, reason = E_MSP_DISABLE_REASON_INVALID;

    CLock lock(m_sessionMgrMutex);

    do {

        GetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON, &currReason);

        reason = GetReasonToDisableDownloads ();

        if (reason != E_MSP_DISABLE_REASON_INVALID) {

            if (currReason != reason) {

                enable = FALSE;

                stat = SetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON, &reason);

                if (stat != MSP_STATUS_OK)
                    break;

                stat = SetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED, &enable);
            }
            break;
        }

        stat = SetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON, &reason);

        if (stat != MSP_STATUS_OK)
            break;

        stat = SetProperty (E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED, &enable);


    }while (FALSE);
}

void CMediaSessionMgr::EnableTranscodeSessions ()
{
#ifdef ENABLE_SYNC_AND_GO
    BOOL enable = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason, reason = E_MSP_DISABLE_REASON_INVALID;


    do {

        GetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON, &currReason);

        reason = GetReasonToDisableTranscode ();

        if (reason != E_MSP_DISABLE_REASON_INVALID) {

            /*Do not set transcode disable reason property again if
            the reason is same as what is already set*/
            if (currReason != reason) {

                enable = FALSE;

                stat = SetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON, &reason);

                if (stat != MSP_STATUS_OK)
                    break;

                stat = SetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED, &enable);
            }
            break;
        }

        /*In case no Error set transcode disable reason property to INVALID*/
        stat = SetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON, &reason);

        if (stat != MSP_STATUS_OK)
            break;

        /*In PFR scenario inorder to sync between PLAYER and MSP we need to wait for some duration
        Due to which we are setting alarm of duration defined by projects*/
        if(m_enableAlarmForTranscodeSessionsStart)
        {
            SetAlarmToEnableTranscodeSessions ();
            m_enableAlarmForTranscodeSessionsStart = FALSE;
            m_IsTranscodeSessionsStartAlarmSet = TRUE;
            break;
        }
        /*If alarm is already set just wait for alarm to expire*/
        else if(m_IsTranscodeSessionsStartAlarmSet)
        {
            break;
        }
        else
        {
            stat = SetProperty (E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED, &enable);
        }

    }while (FALSE);
#endif
}

void CMediaSessionMgr::EnableTransferSessions ()
{
#ifdef ENABLE_SYNC_AND_GO
    BOOL enable = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_DISABLE_REASON currReason, reason = E_MSP_DISABLE_REASON_INVALID;

    CLock lock(m_sessionMgrMutex);

    do {

        GetProperty (E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON, &currReason);

        reason = GetReasonToDisableTransfer ();

        if (reason != E_MSP_DISABLE_REASON_INVALID) {

            if (currReason != reason) {

                enable = FALSE;

                stat = SetProperty (E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON, &reason);

                if (stat != MSP_STATUS_OK)
                    break;

                stat = SetProperty (E_MSP_PROP_TRANSFER_SESSIONS_ALLOWED, &enable);
            }
            break;
        }

        stat = SetProperty (E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON, &reason);

        if (stat != MSP_STATUS_OK)
            break;

        stat = SetProperty (E_MSP_PROP_TRANSFER_SESSIONS_ALLOWED, &enable);

    }while (FALSE);
#endif
}

void CMediaSessionMgr::EnableSessions (MEDIA_SESSION_TYPE sessionType)
{

    switch (sessionType) {

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_ABR_VOD_DLD_MEDIA_SESSION:
            EnableAbrVodDownloadSessions ();
            break;
#endif
        case E_CDL_MEDIA_SESSION:
            // Check for ethernet connectivity and
            // whether or not smart card is inserted...
            EnableDownloadSessions ();
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_TRANSCODE_MEDIA_SESSION:
            EnableTranscodeSessions ();
            break;

        case E_TRANSFER_MEDIA_SESSION:
            EnableTransferSessions ();
            break;
#endif /* ENABLE_SYNC_AND_GO */

        default:
            break;
    }

}

void CMediaSessionMgr::EnableAllSessions ()
{
    //Enable all sessions
    EnableDownloadSessions ();
    EnableTranscodeSessions ();
    EnableTransferSessions ();
    EnableAbrVodDownloadSessions();
}

void CMediaSessionMgr::EnableRelevantSessions (MSP_ENABLE_REASON reason)
{
    switch (reason) {

        case E_MSP_ENABLE_REASON_TIME_AVAILABLE:
            // when TIME Is available..check alarm need to be set for
             //sessions that are in scheduled state for TRANCODE items
#ifdef ENABLE_SYNC_AND_GO
            CheckItemsAreReadyForTranscoding ();
            SetCatalogUpdateTimer ();
#endif
            EnableDownloadSessions ();
            EnableAbrVodDownloadSessions ();
            EnableTranscodeSessions ();
            break;

        case E_MSP_ENABLE_REASON_SMART_CARD_READY:
            EnableAllSessions ();
            break;

        case E_MSP_ENABLE_REASON_SIDELOADING_ENTITLED:
            EnableTranscodeSessions ();
            EnableTransferSessions ();
            break;

        case E_MSP_ENABLE_REASON_IP_NW_AVAILABLE:
            EnableDownloadSessions ();
            EnableAbrVodDownloadSessions ();
            EnableTransferSessions ();
            break;

        case E_MSP_ENABLE_REASON_XTV_ENTITLED:
            EnableAllSessions ();
            break;

        default:
            break;
    }
}

MSP_STATUS CMediaSessionMgr::ReorderSession (MEDIA_SESSION_HANDLE sessionHandle,
                                             REORDER_PARAMS *pReorderParams)
{
    MSP_VIEW_HANDLE viewHandle;
    CMediaSessionView *pView;
    CMediaSession *pSession, *pSwapSession;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
    List reorderViewList = NULL;
    int i, initialPosn, swapPosn, newPosn;
    ULONG currListPosn, newListPosn, numItems;
    SCHEDULER_EVENT schEvent;
    MSP_REORDER_PAYLOAD reorderPayload = {0};
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_STATE swapSessionState = E_SESSION_STATE_UNDEF;
    CList *pInstructionList = NULL;
    BOOL isBusy = FALSE;
    E_MSP_REORDER_STATUS reorderStatus = E_MSP_REORDER_STATUS_FAILED;
    XPROGRAM_ID program_id;
    CLock lock(m_sessionMgrMutex);

    do {

        viewHandle = pReorderParams->view_handle;
        newPosn = ((int) pReorderParams->new_posn - 1); //app positions starts from 1, MSP internal
                                                  //position in list starts from 0
        reorderPayload.cookie = pReorderParams->user_data;

        pSession =  (CMediaSession *) sessionHandle;
        pSession->GetProperty(E_SESSION_PROP_TYPE, &sessionType);
        pSession->GetProperty(E_SESSION_PROP_STATE, &sessionState);
        pSession->GetProperty (E_SESSION_PROP_PROG_ID, &program_id);

        isBusy = TRUE;
        SetIsBusyStatus (sessionType, &isBusy);

        // Verify if reordering is permitted in the specified view...
        pView = (CMediaSessionView *) viewHandle;

        if (FALSE == pView->IsReOrderingAllowed()) {

            stat = MSP_STATUS_INVALID_REQUEST;
            reorderPayload.reason = E_REORDER_NOTIFY_REASON_REORDERING_NOT_ALLOWED;
            break;
        }

        // Verify if specified reordering is permitted...
        reorderViewList = List_New ();

        stat = GetSessionList (viewHandle, reorderViewList);

        if (stat) {

            Log (E_LEVEL_SEVERE, "Invalid view handle !!! Stat = %d", stat);
            stat = MSP_STATUS_INVALID_HANDLE;
            reorderPayload.reason = E_REORDER_NOTIFY_REASON_INVALID_OPERATION;
            break;
        }

        initialPosn = List_Find (reorderViewList, (void *) sessionHandle);

        numItems = List_GetNumberOfItems (reorderViewList);

        switch (pReorderParams->type) {

            case E_REORDER_TYPE_PROMOTE:

                do {

                    if (newPosn < 0) {

                        reorderPayload.reason = E_REORDER_NOTIFY_REASON_POSN_OUT_OF_RANGE;
                        stat = MSP_STATUS_INVALID_REQUEST;
                        break;
                    }

// To handle promotion of scheduled session over an active session
                    if (E_SESSION_STATE_SCHEDULED != sessionState) {
                        break;
                    }

                    pSwapSession = (CMediaSession *) List_GetDataAtIndex (reorderViewList, newPosn);
                    pSwapSession->GetProperty(E_SESSION_PROP_STATE, &swapSessionState);

                    if (E_SESSION_STATE_ACTIVE == swapSessionState) {

                        reorderPayload.reason = E_REORDER_NOTIFY_REASON_SOURCE_NOT_READY;
                        stat = MSP_STATUS_INVALID_REQUEST;
                    }

                } while(0);
                break;

            case E_REORDER_TYPE_DEMOTE:

                if (newPosn >= (int) numItems) {

                    reorderPayload.reason = E_REORDER_NOTIFY_REASON_POSN_OUT_OF_RANGE;
                    stat = MSP_STATUS_INVALID_REQUEST;
                }
                break;

            default:
                break;
        }

        if (stat) {

            break;
        }

        schEvent.data = (ULONG) pReorderParams;
        schEvent.session_handle = sessionHandle;
        schEvent.event_type = E_SCH_EVT_TYPE_REORDER_SESSION;
        schEvent.session_type = sessionType;

        stat = m_pScheduler->ProcessEvent (&schEvent,
                                           m_managedSessions,
                                           m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {

            Abort (__FILE__, __LINE__,"Unexpected error !!!");
            break;
        }

        /*To handle only suspend case because of decoder not available.
        We need to revisit this code if any other case where transcoding will go to suspend state .*/
        if(E_TRANSCODE_MEDIA_SESSION != sessionType)
        {
            if ((E_REORDER_TYPE_DEMOTE == pReorderParams->type) &&
                (E_SESSION_STATE_ACTIVE == sessionState)) {
            // when demoting an active session we need to ensure there is another session that can be
            // started. Ex1: if the queue is {I1:A, I2:S, I3:S, I4:Q} and I1 is being demoted to position 3
            // this operation should not be allowed as both I2 and I3 are not ready to be started.
            // Ex2: if the queue is {I1:A, I2:Q, I3:S, I4:Q} and I1 is
            // being demoted to position 3 - this operation can be allowed as I2 which is in queued state
            // can be started after the demote operation as I3 is not yet ready to be started

            pInstructionList = &m_schedulerInstructionList[sessionType];

            if (0 == pInstructionList->Count ()) {

                reorderPayload.reason = E_REORDER_NOTIFY_REASON_SOURCE_NOT_READY;
                stat = MSP_STATUS_INVALID_REQUEST;

                break;
                }
            }
        }

        // Peform re-order operation and then execute scheduler instructions.
        for (i = 1; i <= (int) pReorderParams->steps; i++) {

            if (E_REORDER_TYPE_PROMOTE == pReorderParams->type)
                swapPosn = initialPosn - i;
            else
                swapPosn = initialPosn + i;

            pSwapSession = (CMediaSession *) List_GetDataAtIndex (reorderViewList, swapPosn);

            pSwapSession->GetProperty (E_SESSION_PROP_LIST_POSN, &newListPosn);
            pSession->GetProperty (E_SESSION_PROP_LIST_POSN, &currListPosn);

            // Perform swap...
            pSession->SetProperty (E_SESSION_PROP_LIST_POSN, &newListPosn);
            pSwapSession->SetProperty (E_SESSION_PROP_LIST_POSN, &currListPosn);

            // Perform swap in managed sessions list as well...
            // Needed for house keeping & optimizations in view manger etc.

            currListPosn = m_managedSessions[sessionType].Find (pSession);
            newListPosn = m_managedSessions[sessionType].Find (pSwapSession);

            m_managedSessions[sessionType].Remove (pSession);
            m_managedSessions[sessionType].InsertAt (pSession, newListPosn);
            m_managedSessions[sessionType].Remove (pSwapSession);
            m_managedSessions[sessionType].InsertAt (pSwapSession, currListPosn);
        }

        isBusy = FALSE;
        SetIsBusyStatus (sessionType, &isBusy);

        reorderStatus = E_MSP_REORDER_STATUS_COMPLETED;

        /* notify reordering complete */
        reorderPayload.cookie = pReorderParams->user_data ;
        reorderPayload.reason = E_REORDER_NOTIFY_REASON_INVALID;
        (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (sessionHandle,
                                                                       E_MSP_NOTIFY_REORDERING_COMPLETED,
                                                                       (ULONG) &reorderPayload);

        stat = ExecuteSchedulerInstructions (sessionType);

        if ((stat != MSP_STATUS_OK) && (stat != MSP_STATUS_ASYNC)) {

            Log (E_LEVEL_SEVERE, "Error executing scheduler instructions !!! Stat = %d", stat);
            break;
        }

    } while(0);

    if (E_MSP_REORDER_STATUS_FAILED == reorderStatus) {

        isBusy = FALSE;
        SetIsBusyStatus (sessionType, &isBusy);

       (CMediaSessionNotificationMgr::GetInstance ())->NotifyClients (sessionHandle,
                                                                       E_MSP_NOTIFY_REORDERING_FAILED,
                                                                       (ULONG) &reorderPayload);

    }

    (CMSPHelper::GetInstance())->SetCatalogProperty( sessionHandle,
                                                    E_XCATALOG_PROP_MSP_REORDER_STATUS,
                                                   (void*)&reorderStatus);

     Log (E_LEVEL_INFO, "Reorder status: %d for sessionHandle: 0x%x", reorderStatus, sessionHandle);

    if (reorderViewList)
        List_Delete (reorderViewList);

    return stat;
}

void CMediaSessionMgr::FindReorderTypeAndSteps (int initialPosn,
                                                 int newPosn,
                                                 REORDER_PARAMS *pReorderParams)
{
    if (newPosn > initialPosn) {
        pReorderParams->type = E_REORDER_TYPE_DEMOTE;
        pReorderParams->steps = newPosn - initialPosn;
    }
    else {
        pReorderParams->type = E_REORDER_TYPE_PROMOTE;
        pReorderParams->steps = initialPosn - newPosn;
    }

    Log (E_LEVEL_INFO, "FindReorderTypeAndSteps : Reorder type = %d, \
                        num_of_steps = %u",\
                        pReorderParams->type, pReorderParams->steps);
}

MSP_STATUS CMediaSessionMgr::FindSession (MEDIA_SESSION_QUERY_INFO *pQueryInfo,
                                          MEDIA_SESSION_HANDLE *pSessionHandle)
{
    MSP_STATUS stat = MSP_STATUS_NOT_FOUND;
    CLock lock(m_sessionMgrMutex);
    CMediaSession *pSession;
    XPROGRAM_ID progId;
    XPROGHANDLE progHandle;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    do {

        session_type = GetSessionTypeFromSessionQueryType(pQueryInfo->query_type);

        *pSessionHandle = INVALID_HANDLE_VALUE;

        switch (pQueryInfo->query_type) {

            case E_QUERY_BY_ABR_VOD_XPROGRAM_ID:
            case E_QUERY_BY_XPROGRAM_ID:
            case E_QUERY_BY_TRANSCODE_XPROGRAM_ID:
            case E_QUERY_BY_TRANSFER_XPROGRAM_ID:

                for (pSession = (CMediaSession *) m_managedSessions[session_type].GetFirst (); pSession;
                     pSession = (CMediaSession *) m_managedSessions[session_type].GetNext ()) {

                    pSession->GetProperty (E_SESSION_PROP_PROG_ID, &progId);

                    if (progId == pQueryInfo->type.prog_id) {

                        *pSessionHandle = (MEDIA_SESSION_HANDLE) pSession;
                        stat = MSP_STATUS_OK;
                        break;
                    }
                }

                break;

            case E_QUERY_BY_XPROGHANDLE:
            case E_QUERY_BY_TRANSCODE_XPROGHANDLE:
            case E_QUERY_BY_TRANSFER_XPROGHANDLE:

                for (pSession = (CMediaSession *) m_managedSessions[session_type].GetFirst (); pSession;
                     pSession = (CMediaSession *) m_managedSessions[session_type].GetNext ()) {

                    pSession->GetProperty (E_SESSION_PROP_PROG_HANDLE, &progHandle);

                    if (progHandle == pQueryInfo->type.prog_handle) {

                        *pSessionHandle = (MEDIA_SESSION_HANDLE) pSession;
                        stat = MSP_STATUS_OK;
                        break;
                    }
                }

                break;

            default:
                break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionMgr::GetNumActiveSessions (ULONG *numActiveSessions)
{
    MSP_STATUS stat = MSP_STATUS_ERR;
    List activeList = NULL;
    CMediaSessionView *pView;

    do {

        *numActiveSessions = 0;

        activeList = List_New ();

        if (!activeList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_activeSessionsViewHandle;
        pView->SetSessionType (E_UNDEFINED_MEDIA_SESSION);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_activeSessionsViewHandle,
                                                                        m_managedSessions,
                                                                        activeList);
        if (stat)
            break;

        *numActiveSessions = List_GetNumberOfItems (activeList);


        Log (E_LEVEL_INFO, "Current Total Active Sessions :   %d  ", *numActiveSessions);

    } while(FALSE);

    if (activeList)
        List_Delete (activeList);

    return stat;
}

/*CR962011-STB IPPV support for Tata Sky PDL.*/
MSP_STATUS CMediaSessionMgr::StartSuspendedSessions (MSP_CLIENT_ID client_id,
                                                     MEDIA_SESSION_SUSPEND_REASON suspend_reason)
{
    MEDIA_SESSION_HANDLE sessionHandle;
    MSP_STATUS stat = MSP_STATUS_OK;
    SCHEDULER_EVENT schEvent;
    MSP_VIEW_HANDLE viewHandle;
    List sessionList = NULL;
    int numSuspendedSessions = 0;
    int i = 0;
    MSP_VIEW_CREATE_PARAMS viewParams;
    BOOL reorderAllowed;

    do {

        viewParams.client_id = client_id;
        viewParams.sess_filter = E_FILTER_CLIENT_SUSPENDED_SESSIONS;
        viewParams.sess_sort_order = E_SORT_LIST_POSN;
        viewParams.session_type = E_CDL_MEDIA_SESSION;
        viewParams.data = suspend_reason;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                            &viewHandle,
                                                            &reorderAllowed);

        if (stat != MSP_STATUS_OK)
            break;

        sessionList = List_New ();

        if (!sessionList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (viewHandle,
                                                                        m_managedSessions,
                                                                        sessionList);

        if (stat != MSP_STATUS_OK)
            break;

        numSuspendedSessions = List_GetNumberOfItems (sessionList);

        if (numSuspendedSessions == 0)
            break;

        for (i=0; i< numSuspendedSessions; i++) {

            sessionHandle = (MEDIA_SESSION_HANDLE) List_GetDataAtIndex (sessionList, i);

            // Start session with START_IN_TURN will take care of
            // moving the state from SUSPENDED to QUEUED
            stat = StartSession (sessionHandle, E_SESSION_START_IN_TURN);

            if (stat) {
                Abort (__FILE__, __LINE__, "Unexpected error stat %d for session %x!!!", stat, sessionHandle);
                break;
            }
        }

        if(stat)
            break;

        if (!m_dldSessionsAllowed)
            break;

        schEvent.data = 0;
        schEvent.session_handle = INVALID_HANDLE_VALUE;
        schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
        schEvent.session_type = E_CDL_MEDIA_SESSION;

        stat = m_pScheduler->ProcessEvent (&schEvent,
                                           m_managedSessions,
                                           m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {
            Abort (__FILE__, __LINE__, "Unexpected error !!!");
            break;
        }

        stat = ExecuteSchedulerInstructions (E_CDL_MEDIA_SESSION);

    }while (FALSE);

    if (sessionList)
        List_Delete (sessionList);

    (CMediaSessionViewMgr::GetInstance ())->DestroyView (viewHandle);

    return stat;
}

ULONG CMediaSessionMgr::GetMaxActiveSessions (MEDIA_SESSION_TYPE sessionType)
{
    ULONG maxActiveSessions = 0;

    switch (sessionType){

        case E_CDL_MEDIA_SESSION:
            maxActiveSessions = m_maxActiveDldSessions;
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_TRANSCODE_MEDIA_SESSION:
            maxActiveSessions = m_maxActiveTranscodeSessions;
            break;

        case E_TRANSFER_MEDIA_SESSION:
            maxActiveSessions = m_maxActiveTransferSessions;
            break;
#endif /* ENABLE_SYNC_AND_GO */

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_ABR_VOD_DLD_MEDIA_SESSION:
            maxActiveSessions = m_maxActiveDldSessions;
            break;
#endif
        default:
            break;
    }

    return maxActiveSessions;
}


MSP_STATUS CMediaSessionMgr::AddTranscodeSession (MEDIA_SESSION_HANDLE sessionHandle,
                                                  const SESSION_INIT_INFO *pInitParams,
                                                  SESSION_INIT_TYPE initType)
{
    MSP_STATUS status = MSP_STATUS_OK;

#ifdef ENABLE_SYNC_AND_GO
    TRANSCODE_SESSION_INIT_PARAMS transcodeSessionInitParams;
    CMediaSession *pAddSession = (CMediaSession *) sessionHandle;
    MEDIA_SESSION_STATE state;
    MEDIA_SESSION_SUSPEND_REASON suspendReason = E_SUSPEND_REASON_UNKNOWN;
    ULONG posn = 0; /* to align with m_listPosn declaration of ULONG in ctranscodesession.hpp */
    BOOL isContentReady = FALSE;
    BOOL toBeDeleted = TRUE;
    ULONG transcodeDuration = 0;
    XTRANSCODE_BOOKING_STATUS bookingStatus = E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE;


    do {

        Log (E_LEVEL_INFO, "Adding transcode session 0x%x", sessionHandle);

        memcpy (transcodeSessionInitParams.src_content_identifier,
                pInitParams->type.transcode.src_content_identifier,
                sizeof (pInitParams->type.transcode.src_content_identifier));

        memcpy (transcodeSessionInitParams.dest_content_identifier,
                pInitParams->type.transcode.dest_content_identifier,
                sizeof (pInitParams->type.transcode.dest_content_identifier));

        transcodeSessionInitParams.profile_id = pInitParams->type.transcode.profile_id;
        transcodeSessionInitParams.init_type = initType;
        transcodeSessionInitParams.config_info = pInitParams->type.transcode.config_info;
        transcodeSessionInitParams.schedule_strategy = pInitParams->type.transcode.schedule_strategy;
        transcodeSessionInitParams.start_time.time = pInitParams->type.transcode.start_time.time;
        transcodeSessionInitParams.start_time.milli = pInitParams->type.transcode.start_time.milli;

		status = pAddSession->SetProperty(E_SESSION_PROP_CLIENT_ID, (PVOID)(&(pInitParams->type.transcode.client_id)));

        if (status != MSP_STATUS_OK)
            break;

        status = pAddSession->Init ((void *) &transcodeSessionInitParams);

        if (status !=  MSP_STATUS_OK) {

            // Init has failed.. Delete session & notify others...
            // No list addition yet. No need to remove and do cleanups etc.
            delete pAddSession;
            break;
        }

        if (E_INIT_TYPE_REBOOT == initType) {

            pAddSession->GetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            // Not a likely case that position is not set in catalog.
            // Only case is that a reboot occured in b/w booking & session creation
            // Since flow is such that a session is always created following booking,
            // one item can be such as a situation if a reboot / crash occured just
            // after booking.


            // Do not proceed with session creation and delete the item
            // if position wasn't set.

            if (0 == posn) {

                pAddSession->SetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                UpdateTranscodeBookingStatus (sessionHandle);
                HandleSessionCompleted ((MEDIA_SESSION_HANDLE) pAddSession, TRUE);
                break;
            }

            // this is edge case when a queued/scheduled request was cancelled,
            // but before MSP could delete session and clean up, reboot happened

            pAddSession->GetProperty (E_SESSION_PROP_STATE, &state);
            pAddSession->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

            if (((E_SESSION_STATE_QUEUED == state) ||
                 (E_SESSION_STATE_SCHEDULED == state)) &&
                 (E_SUSPEND_REASON_ABORTED_BY_USER == suspendReason)) {

                (void)(CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                            sessionHandle,
                                                            E_XCATALOG_PROP_DURATION_REAL,
                                                            &transcodeDuration);

                if (0 == transcodeDuration) {

                    pAddSession->SetProperty (E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                }

                UpdateTranscodeBookingStatus (sessionHandle);
                status = HandleSessionCompleted (sessionHandle, TRUE);
                break;
            }

            status = AddToManagedList (sessionHandle);

            if (status != MSP_STATUS_OK)
                break;

            // Check source is marked as Failed before starting transcode..
            if (TRUE == IsSourceMarkedFailed (sessionHandle)) {
                break;
            }

            //intereseted only in scheduled ones
            if (state != E_SESSION_STATE_SCHEDULED)
                break;

            // 1. check event is ended to move the state from SCHEDULED to QUEUED  OR
            // 2. check alarm need to be set for SCHEDULED ones.
            isContentReady = IsContentReadyForTranscode (sessionHandle);
            // Check source is allowed for transcoding or not..
            if (FALSE == IsEventSideloadable (sessionHandle)) {

                status = MSP_STATUS_ERR;
                break;
            }

            if (TRUE  == isContentReady) {

                state = E_SESSION_STATE_QUEUED;
                pAddSession->SetProperty (E_SESSION_PROP_STATE, &state);
            }

        }
        else {

            posn = FindListPosition(pAddSession, pInitParams);

            pAddSession->SetProperty (E_SESSION_PROP_LIST_POSN, &posn);

            status = AddToManagedList (sessionHandle);

            if (status != MSP_STATUS_OK)
                break;

            switch (pInitParams->type.transcode.start_type) {

                case E_SESSION_START_TYPE_IMMEDIATE:

                    // IMMEDIATE is used when TRANSCODE has to be started when RECORDING starts
                    status = MSP_STATUS_ERR;
                    break;

                case E_SESSION_START_TYPE_SCHEDULED:

                   //SCHEDULED is used when RECORD/Download gets completed, Transcode should get triggered
                   // or at particular time the transcode has to be started.
                    switch(pInitParams->type.transcode.schedule_strategy) {

                        case E_SCHEDULE_STRATEGY_TIME:

                            pAddSession->SetProperty (E_SESSION_PROP_START_TIME,
                                                      (void *) &(pInitParams->type.transcode.start_time));

                            state = E_SESSION_STATE_SCHEDULED;
                            pAddSession->SetProperty (E_SESSION_PROP_STATE, &state);

                            break;

                        case E_SCHEDULE_STRATEGY_SOURCE_COMPLETION:

                             // Check source is marked as Failed before starting transode..
                            if (TRUE == IsSourceMarkedFailed (sessionHandle)) {

                                status = MSP_STATUS_ERR;
                                break;
                            }

                            isContentReady = IsContentReadyForTranscode (sessionHandle);

                            // Check source is allowed for transcoding or not..
                            if (FALSE == IsEventSideloadable (sessionHandle)) {

                                status = MSP_STATUS_ERR;
                                break;
                            }

                            if (TRUE  == isContentReady) {

                                state = E_SESSION_STATE_QUEUED;
                            }
                            else {

                                state = E_SESSION_STATE_SCHEDULED;
                            }

                            pAddSession->SetProperty (E_SESSION_PROP_STATE, &state);

                            break;

                        default:
                            break;
                    }

                   (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                                                    E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                                                    (void *) &bookingStatus);
                    break;

                case E_SESSION_START_TYPE_MANUAL:

                    state = E_SESSION_STATE_SUSPENDED;
                    pAddSession->SetProperty (E_SESSION_PROP_STATE, &state);

                    suspendReason = E_SUSPEND_REASON_STOPPED_BY_USER;
                    pAddSession->SetProperty (E_SESSION_PROP_SUSPEND_REASON,
                                              &suspendReason);
                    break;

                 default:
                    break;
            }

        }

    }while(FALSE);

    SetCatalogUpdateTimer ();

#else
    status = MSP_STATUS_INVALID_REQUEST;
#endif

    return status;
}

MSP_STATUS CMediaSessionMgr::AddTransferSession (MEDIA_SESSION_HANDLE sessionHandle,
                                                 const SESSION_INIT_INFO *pInitParams,
                                                 SESSION_INIT_TYPE initType)
{
    MSP_STATUS status = MSP_STATUS_OK;

#ifdef ENABLE_SYNC_AND_GO
    TRANSFER_SESSION_INIT_PARAMS transferSessionInitParams;
    CMediaSession *pAddSession = (CMediaSession *) sessionHandle;
    MEDIA_SESSION_STATE state;
    int posn;

    do {

        Log (E_LEVEL_INFO, "Adding transfer session 0x%x", sessionHandle);

        memcpy(transferSessionInitParams.src_content_identifier,
               pInitParams->type.transfer.src_content_identifier,
               sizeof(pInitParams->type.transfer.src_content_identifier));

        transferSessionInitParams.context_id = pInitParams->type.transfer.context_id;
        transferSessionInitParams.offset = pInitParams->type.transfer.offset;

	status = pAddSession->SetProperty(E_SESSION_PROP_CLIENT_ID, (PVOID)(&(pInitParams->type.transfer.client_id)));

        if (status != MSP_STATUS_OK)
            break;

        status = pAddSession->Init ((void *) &transferSessionInitParams);

        if (status !=  MSP_STATUS_OK) {

            // Init has failed.. Delete session & notify others...
            // No list addition yet. No need to remove and do cleanups etc.
            delete pAddSession;
            break;
        }

        posn = FindListPosition (pAddSession, pInitParams);

        pAddSession->SetProperty (E_SESSION_PROP_LIST_POSN, &posn);

        status = AddToManagedList (sessionHandle);

        if (status != MSP_STATUS_OK)
            break;

        /* Set session state to QUEUED */
        state = E_SESSION_STATE_QUEUED;
        pAddSession->SetProperty (E_SESSION_PROP_STATE, &state);

    }while(FALSE);
#else
    status = MSP_STATUS_INVALID_REQUEST;
#endif

    return status;
}

ULONG CMediaSessionMgr::FindListPosition(CMediaSession *pAddSession,
                                         const SESSION_INIT_INFO *pInitParams)
{
    XCLIENT_ID clientID;
    XULONG addPriority, sessPriority;
    ULONG posn = 0;
    ULONG i;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_QUEUE_OPTION queueOption = E_SESSION_ADD_TO_BOTTOM;
    MSP_STATUS stat = MSP_STATUS_OK;
    ULONG count = 0;

    do {

        switch(pInitParams->session_type) {

            case E_CDL_MEDIA_SESSION:
                queueOption = pInitParams->type.cdl.queue_option;
                break;

            case E_TRANSCODE_MEDIA_SESSION:
                queueOption = pInitParams->type.transcode.queue_option;
                break;

            case E_TRANSFER_MEDIA_SESSION:
                queueOption = E_SESSION_ADD_TO_BOTTOM; //default
                break;

#ifdef FEATURE_VOD_DLD_SUPPORT
            case E_ABR_VOD_DLD_MEDIA_SESSION:
                queueOption = pInitParams->type.abr_vod_dld.queue_option;
                Log (E_LEVEL_INFO, "FindListPosition queueOption : %d", queueOption);
                break;
#endif

            default:
                stat = MSP_STATUS_ERR;
                break;
        }

        if (stat) {
            break;
        }

        count = m_managedSessions[pInitParams->session_type].Count();

        Log (E_LEVEL_INFO, "FindListPosition managed session count : %d", count);

        if (E_TRANSCODE_MEDIA_SESSION == pInitParams->session_type) {

            // ULive02082665 - booking priority for series event and priority for individual event
            // is different for the same client because of which ongoing series transcoding
            // will be defered when a new individual event is booked for transcoding..
            if (E_SESSION_ADD_TO_BOTTOM == queueOption) {
                posn = count + 1;
            }
            else if (E_SESSION_ADD_TO_TOP == queueOption) {
                posn = 1;
            }
        }
        else {

            pAddSession->GetProperty (E_SESSION_PROP_CLIENT_ID, (void *) &clientID);

            XCLIENT_GetPropNumber (clientID, E_XCLIENT_PROP_BOOKING_PRIORITY, &addPriority);

            Log (E_LEVEL_INFO, "FindListPosition managed addPriority : %d", addPriority);

            for (i = 0; i < count; i++) {

                pSession = (CMediaSession *) this->m_managedSessions[pInitParams->session_type].Get (i);
                pSession->GetProperty (E_SESSION_PROP_CLIENT_ID, (void *) &clientID);
                XCLIENT_GetPropNumber (clientID, E_XCLIENT_PROP_BOOKING_PRIORITY, &sessPriority);

                if (((E_SESSION_ADD_TO_BOTTOM == queueOption) &&
                    (addPriority > sessPriority)) ||
                    ((E_SESSION_ADD_TO_TOP == queueOption) &&
                    (addPriority >= sessPriority)))
                    break;
            }

            posn = i + 1;
        }

    } while(0);

    Log (E_LEVEL_INFO, "List Position of Session Type : %d in the Queue is: %d",
                      pInitParams->session_type, posn);

    return posn;
}

void CMediaSessionMgr::GetQueryTypeFromSessionType  (MEDIA_SESSION_TYPE sessionType,
                                                     MEDIA_SESSION_QUERY_TYPE *queryType)
{

    switch (sessionType) {

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_ABR_VOD_DLD_MEDIA_SESSION:
            *queryType = E_QUERY_BY_ABR_VOD_XPROGRAM_ID;
            break;
#endif
        case E_CDL_MEDIA_SESSION:
            *queryType = E_QUERY_BY_XPROGRAM_ID;
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_TRANSCODE_MEDIA_SESSION:
            *queryType = E_QUERY_BY_TRANSCODE_XPROGRAM_ID;
            break;

        case E_TRANSFER_MEDIA_SESSION:
            *queryType = E_QUERY_BY_TRANSFER_XPROGHANDLE;
            break;
#endif /* ENABLE_SYNC_AND_GO */

        default:
            break;
    }
}

MEDIA_SESSION_TYPE CMediaSessionMgr::GetSessionTypeFromSessionQueryType(MEDIA_SESSION_QUERY_TYPE session_query_type)
{
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    switch(session_query_type) {

        case E_QUERY_BY_ABR_VOD_XPROGRAM_ID:
            session_type = E_ABR_VOD_DLD_MEDIA_SESSION; /* as these are PDL query types*/
            break;

        case E_QUERY_BY_XPROGRAM_ID:
            session_type = E_CDL_MEDIA_SESSION; /* as these are PDL query types*/
            break;

        case E_QUERY_BY_XPROGHANDLE:
            /* printf("Sabitha :Got a query by program handle :todo\n"); */
            session_type = E_CDL_MEDIA_SESSION; /* as these are PDL query types*/
            break;

#ifdef ENABLE_SYNC_AND_GO
        case E_QUERY_BY_TRANSCODE_XPROGRAM_ID:
        case E_QUERY_BY_TRANSCODE_XPROGHANDLE:
            session_type = E_TRANSCODE_MEDIA_SESSION;
            break;

        case E_QUERY_BY_TRANSFER_XPROGRAM_ID:
        case E_QUERY_BY_TRANSFER_XPROGHANDLE:
            session_type = E_TRANSFER_MEDIA_SESSION;
            break;
#endif /* ENABLE_SYNC_AND_GO */

        default:
            break;
    }

    return session_type;
}

void CMediaSessionMgr::HandleCatalogUpdateTimerMsg (void)
{
#ifdef ENABLE_SYNC_AND_GO
    int i = 0;
    MEDIA_SESSION_CATALOG_UPDATE_LIST *pUpdateInfo;
    CList catalogUpdateList;

    m_catalogUpdateTimerSet = FALSE;

    CMediaSessionEventMgr::GetInstance()->GetCatalogUpdateList (&catalogUpdateList);

    //check for catalog udpates on timer expiry
    for (i = 0; i < catalogUpdateList.Count(); i++) {

        pUpdateInfo = (MEDIA_SESSION_CATALOG_UPDATE_LIST *) catalogUpdateList.Get (i);

        HandleCatalogPropertyUpdate (pUpdateInfo);

         catalogUpdateList.RemoveCurrent ();

        free (pUpdateInfo);

        i--;
    }

    SetCatalogUpdateTimer ();
#endif

}

void CMediaSessionMgr::GetActiveToTop (CMediaSession *currentSession,
                                        MEDIA_SESSION_TYPE sessionType)
{
    ULONG newListPosn = INVALID_INDEX;
    ULONG currentPosn = 0;
    CMediaSession *pSession ;
    MEDIA_SESSION_STATE state = E_SESSION_STATE_UNDEF;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        if (FALSE == m_updateListPositionsOnStart)
            break;

        if (E_TRANSFER_MEDIA_SESSION == sessionType)
            break;

        currentSession->GetProperty(E_SESSION_PROP_LIST_POSN, &currentPosn);

        for (newListPosn = 0, pSession = (CMediaSession *) m_managedSessions[sessionType].GetFirst (); pSession;
                     pSession = (CMediaSession *) m_managedSessions[sessionType].GetNext (), newListPosn++) {

            pSession->GetProperty(E_SESSION_PROP_STATE, &state);
            if ( E_SESSION_STATE_ACTIVE != state)
                break;
        }

        // when there are multiple active sessions
        if (currentPosn < (newListPosn + 1))
            break;

        m_managedSessions[sessionType].Remove (currentSession);
        m_managedSessions[sessionType].InsertAt (currentSession, newListPosn);

        stat = UpdatePositionsInCatalog (sessionType);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Catalog updation failed !!! Stat = %d", stat);
            break;
        }

    } while(0);

}

void CMediaSessionMgr::PrintQueue (MEDIA_SESSION_TYPE type)
{
    unsigned long n = 0, i = 0;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;

    n = m_managedSessions[type].Count() ;

    Log (E_LEVEL_INFO, "Number of sessions in queue of Type : %d = %u", type, n);

    for(i=0; i<n; i++)
    {
        pSession = (CMediaSession *) m_managedSessions[type].Get (i);
        pSession->GetProperty(E_SESSION_PROP_STATE, &session_state);

        Log (E_LEVEL_INFO, "Session no : %u, Session = 0x%x, Session state = %d\n",
             i, pSession, session_state);
    }
}

void CMediaSessionMgr::DestroySessionAndRemoveEntryFromQueue (MEDIA_SESSION_HANDLE sessionHandle)
{
    CMediaSession *pSession = (CMediaSession *) sessionHandle;
    MEDIA_SESSION_TYPE session_type = E_UNDEFINED_MEDIA_SESSION;

    do {

        if (INVALID_HANDLE_VALUE == sessionHandle)
            break;

        pSession = (CMediaSession *) sessionHandle;

        pSession->GetProperty(E_SESSION_PROP_TYPE, &session_type);

        // Remove from deferred list
        RemoveFromDeferredList (sessionHandle);

        delete pSession;

        // Remove from managed list
        m_managedSessions[session_type].Remove ((void *) sessionHandle);

    }while (FALSE);

    return;
}

void CMediaSessionMgr::HandleXSetupPropertyUpdate (void)
{
#ifdef ENABLE_SYNC_AND_GO
    CMediaSession *pSession;
    ULONG i  =0;
    ULONG count = 0;
    CList *managedSession = &m_managedSessions[E_TRANSCODE_MEDIA_SESSION];
    MEDIA_SESSION_STATE sessionState;
    XPROGHANDLE srcProgHandle;
    XPROGHANDLE transformProgHandle;
    BOOL isDownloadEvent = FALSE;

    // Update Positions in Catalog
    count = managedSession->Count ();

    for (i = 0; i < count; i++) {

        pSession = (CMediaSession *) managedSession->Get (i);

        pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);

        pSession->GetProperty(E_SESSION_PROP_SRC_PROG_HANDLE, &srcProgHandle);

        (CMSPHelper::GetInstance ())->GetCatalogProperty ((MEDIA_SESSION_HANDLE)pSession,
                                                        E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                                        &isDownloadEvent);

        if ((E_SESSION_STATE_SCHEDULED == sessionState) &&
            (FALSE == isDownloadEvent)) {

            pSession->GetProperty(E_SESSION_PROP_PROG_HANDLE, &transformProgHandle);

            Log (E_LEVEL_INFO, " Handle End Guard Time Property Update for Record Events, transformProgHandle: 0x%x..!!!!", transformProgHandle);

            //Cancel the alarm if previously set for partial recordings..
            CMediaSessionAlarmMgr::GetInstance ()->CancelAlarm (transformProgHandle);

            HandlePropertyUpdateForRecordEvent (transformProgHandle);
        }
    }
#endif
}

MSP_STATUS CMediaSessionMgr::HandleTransformItemFailed (XPROGHANDLE progHandle,
                                                        TRANSCODE_ERROR_REASON reason,
                                                        BOOL runScheduler)
{
    MSP_STATUS status = MSP_STATUS_OK;
#ifdef ENABLE_SYNC_AND_GO
    MEDIA_SESSION_QUERY_INFO queryInfo;
    MEDIA_SESSION_HANDLE sessionHandle;

    BOOL isFailed = TRUE;
    XTRANSCODE_BOOKING_STATUS bookingStatus = E_XTRANSCODE_BOOKING_STATUS_ENDED;


    do {

        queryInfo.query_type = E_QUERY_BY_TRANSCODE_XPROGHANDLE;
        queryInfo.type.prog_handle = progHandle;

        FindSession (&queryInfo, &sessionHandle);

        if (INVALID_HANDLE_VALUE == sessionHandle) {

            Log (E_LEVEL_INFO, "Session not found !!!");
            break;
        }

        Log (E_LEVEL_INFO, "Transcode to be marked failed, destroy the Transcode session : 0x%x progHandle: 0x%x fail_reason: %d",
                    sessionHandle, progHandle, reason);



        (CMSPHelper::GetInstance ())->SetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_IS_FAILED,
                                                          (void *) &isFailed);

        (CMSPHelper::GetInstance ())->SetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                                          (void *) &bookingStatus);

        (CMSPHelper::GetInstance ())->SetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,
                                                          &reason);

        status = HandleSessionCompleted (sessionHandle, runScheduler);

    } while(FALSE);
#endif
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
void CMediaSessionMgr::HandleCatalogPropertyUpdate (MEDIA_SESSION_CATALOG_UPDATE_LIST *pCatalogUpdate)
{

    BOOL isDownloadEvent = FALSE;
    ULONG propertyNumber = pCatalogUpdate->data;

    ULONG notifyReason = pCatalogUpdate->notify_reason;
    ULONG trans_prog_id = pCatalogUpdate->trans_prog_id;
    MEDIA_SESSION_QUERY_INFO queryInfo;
    MEDIA_SESSION_HANDLE sessionHandle;
    CMediaSession *pSession = NULL;
    XPROGHANDLE progHandle = INVALID_PROG_HANDLE;

    do {

        queryInfo.query_type = E_QUERY_BY_TRANSCODE_XPROGRAM_ID;
        queryInfo.type.prog_id = trans_prog_id;

        FindSession (&queryInfo, &sessionHandle);
        if (INVALID_HANDLE_VALUE == sessionHandle) {
            Log (E_LEVEL_INFO, "Session not found !!!");
            break;
        }

        pSession = (CMediaSession *)sessionHandle;

        pSession->GetProperty (E_SESSION_PROP_PROG_HANDLE, &progHandle);
        if (INVALID_PROG_HANDLE == progHandle) {

            Log (E_LEVEL_INFO, "Invalid Program Handle !!!");
            continue;
        }

            switch (notifyReason) {

                case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:

                    (void) HandleTransformItemFailed (progHandle, TRANSCODE_ERR_SOURCE_FAILED, TRUE);
                    break;

                case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:

                    switch (propertyNumber) {

                    case EMD_PLANNER_PROP_XTV_EVENT_STATUS:
                    case EMD_PLANNER_PROP_IS_REVIEW_BUFFER:
                    case EMD_PLANNER_PROP_RECORD_BOOKING_STATUS:

                            //Cancel the alarm if previously set for partial recordings..
                            CMediaSessionAlarmMgr::GetInstance ()->CancelAlarm (progHandle);

                            HandlePropertyUpdateForRecordEvent (progHandle);
                            break;

                        case EMD_PLANNER_PROP_IS_CA_VIEWED:
                            (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                                            (XPROGHANDLE) pCatalogUpdate->src_handle,
                                                                            E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                                                            &isDownloadEvent);

                            if (isDownloadEvent) {
                                HandlePropertyUpdateForDownloadEvent (progHandle);
                            }
                            else {
                                HandlePropertyUpdateForRecordEvent (progHandle);
                            }

                            break;

                        case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:

                            HandlePropertyUpdateForDownloadEvent (progHandle);
                            break;

                        default:
                            break;
                    }
                    break;
            }
        }while (FALSE);
}

MSP_DISABLE_REASON CMediaSessionMgr::GetReasonToDisableTranscode (void)
{
    MSP_DISABLE_REASON disableReason = E_MSP_DISABLE_REASON_INVALID;
    CTime currTime = (CTime) CTime::GetCurrentTime ();

    do {

        if (E_MSP_DISABLE_REASON_USER_REQUEST == m_transcodeDisableReason) {

            disableReason = E_MSP_DISABLE_REASON_USER_REQUEST;
            break;
        }

        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsSideloadingEntitled ()) {

            disableReason = E_MSP_DISABLE_REASON_NOT_ENTITLED_SIDELOADING;
            break;
        }

#ifdef ENABLE_DRM_SUPPORT
        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsDRMServicePVRReady ())
        {
                (CMediaSessionCAHelper::GetInstance ())->GetDRMServicePVRStatus ();
        }
        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsDRMServicePVRReady ())
        {
            disableReason = E_MSP_DISABLE_REASON_DRM_PVR_NOT_READY;
            break;
        }
#endif /* ENABLE_DRM_SUPPORT */

        if (currTime == 0) {

            disableReason = E_MSP_DISABLE_REASON_TIME_UNAVAILABLE;
            break;
        }

        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsCardPaired ()) {

            disableReason = E_MSP_DISABLE_REASON_SMART_CARD_NOT_PAIRED;
            break;
        }

        disableReason = GetCurrentDisableReason ();

    } while (FALSE);

    Log (E_LEVEL_INFO, "GetReasonToDisableTranscode returns %d", disableReason);

    return disableReason;
}

MSP_DISABLE_REASON CMediaSessionMgr::GetReasonToDisableTransfer (void)
{
    MSP_DISABLE_REASON disableReason = E_MSP_DISABLE_REASON_INVALID;

    do {

        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsSideloadingEntitled ()) {

            disableReason = E_MSP_DISABLE_REASON_NOT_ENTITLED_SIDELOADING;
            break;
        }

        if (FALSE == (CMediaSessionNWMonitor::GetInstance ())->IsEthernetConnectionAvailable ()) {

            disableReason = E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE;
            break;
        }

#ifdef ENABLE_DRM_SUPPORT
        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsDRMServiceGWReady ())
        {
                (CMediaSessionCAHelper::GetInstance ())->GetDRMActivationAndServiceStatus ();
        }
        if (FALSE == (CMediaSessionCAHelper::GetInstance ())->IsDRMServiceGWReady ())
        {
            disableReason = E_MSP_DISABLE_REASON_DRM_NOT_READY;
            break;
        }
#endif /* ENABLE_DRM_SUPPORT */

        disableReason = GetCurrentDisableReason ();

    } while (FALSE);

    Log (E_LEVEL_INFO, "GetReasonToDisableTransfer returns %d", disableReason);

    return disableReason;
}

void CMediaSessionMgr::UpdateTranscodeBookingStatus(XPROGHANDLE progHandle)
{
    XTRANSCODE_BOOKING_STATUS bookingStatus = E_XTRANSCODE_BOOKING_STATUS_ENDED;

   (CMSPHelper::GetInstance ())->SetCatalogProperty (
                                                    progHandle,
                                                    E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                                    (void *) &bookingStatus);

}

/* sabitha:used only transcoding, not modified now */
BOOL CMediaSessionMgr::IsEventPPV (XPROGHANDLE progHandle)
{
    XBOOL isPPVEvent = XFALSE;

    (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                    progHandle,
                                                    E_XCATALOG_PROP_IPPV,
                                                    &isPPVEvent);


    Log (E_LEVEL_INFO, "Event Is IPPV  = %d progHandle: 0x%x!!!", isPPVEvent, progHandle);

    return (BOOL)isPPVEvent;
}

/* sabitha:used only transcoding, not modified now */
BOOL CMediaSessionMgr::IsSourceMarkedFailed (XPROGHANDLE srcProgHandle,
                                             XPROGHANDLE transformProgHandle)
{
    BOOL isSourceFailed = FALSE;

    // Check source is marked as Failed
    (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                            srcProgHandle,
                                            E_XCATALOG_PROP_IS_FAILED,
                                            (void *) &isSourceFailed);
    if (TRUE == isSourceFailed) {

        (void) HandleTransformItemFailed (transformProgHandle,
                                          TRANSCODE_ERR_SOURCE_FAILED,
                                          TRUE);
    }

    return isSourceFailed;
}

/* sabitha:used only transcoding, not modified now */
BOOL CMediaSessionMgr::IsEventDurationEnded (XPROGHANDLE srcProgHandle,
                                             XPROGHANDLE transformProgHandle)
{
    XSTATUS status = XSTATUS_OK;
    ULONG eventDuration = 0;
    XDURATION endGuardTime = 0;
    ULONG eventEndTime = 0;
    BOOL eventEnded = FALSE;
    ULONG delay = 0;
    ULONG currTime = 0;
    CTime time =  CTime::GetCurrentTime ();
    XTIME   startTime = XTIME_NULL;
    NDS_TIME ndsTime = {0};

    do {

        if (time == 0) {

            //Once the time event is received..checkItemsAreReadyForTranscode
            // will be called to check event is ended or timer has to be set
            Log (E_LEVEL_INFO, "Wait for Time Available Notification ");

            break;
        }

        status = XSETUP_GetEndRecordGuardTime (&endGuardTime); //milliseconds

        if (XSTATUS_OK != status)
            break;

        status = (CMSPHelper::GetInstance ())->GetCatalogProperty ( srcProgHandle,
                                                                    E_XCATALOG_PROP_START_TIME, //seconds
                                                                    &startTime.time);

        if (status != MSP_STATUS_OK)
            break;


        status = (CMSPHelper::GetInstance ())->GetCatalogProperty ( srcProgHandle,
                                                                    E_XCATALOG_PROP_DURATION, //milliseconds
                                                                    &eventDuration);

        if (status != MSP_STATUS_OK)
            break;

        eventDuration = (eventDuration/MILLI_PER_SEC);
        endGuardTime =  (endGuardTime/MILLI_PER_SEC);


        APIAnsiTimeTypeToNdsTime (&(startTime.time), &ndsTime);

        APIAddSecondsToNdsTime (&ndsTime, (eventDuration + endGuardTime));

        APIConvertUtcTimeToLocalTime (&ndsTime);

        APINdsTimeToAnsiTimeType (&ndsTime, &eventEndTime);

        currTime = time.GetSeconds();

        Log (E_LEVEL_INFO,
             "IsEventDurationEnded: eventDuration: 0x%x endGuardTime: 0x%x  secs: 0x%x evetnendtime: 0x%x",
             eventDuration, endGuardTime,  currTime, eventEndTime);

        if (currTime >=  eventEndTime) {

            eventEnded = TRUE;
            Log (E_LEVEL_INFO, "Source Event time elapsed, Transcoding can be triggered ");
            break;
        }

        delay = (eventEndTime - currTime) * MILLI_PER_SEC;

        SetAlarm ((CTime)(time + delay), transformProgHandle);

    }while(FALSE);

    return eventEnded;
}

BOOL CMediaSessionMgr::IsEventSideloadable(XPROGHANDLE srcProgHandle,
                                           XPROGHANDLE transformProgHandle)
{
    XBOOL isSideloadable = XFALSE;

#ifdef ENABLE_UCCS_SUPPORT

    (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                    srcProgHandle,
                                                    E_XCATALOG_PROP_IS_SIDELOADABLE,
                                                    &isSideloadable);
#else
    isSideloadable = XTRUE;
#endif

    if (!isSideloadable) {

        Log (E_LEVEL_INFO, " Event is not Sideloadable, Set the transcode Error Reason to Content Not Authorized ");

        (void)HandleTransformItemFailed (transformProgHandle,
                                         TRANSCODE_ERR_CONTENT_NOT_AUTHORISED,
                                         TRUE);

        isSideloadable = XFALSE;
    }
    return (BOOL)isSideloadable;
}

BOOL CMediaSessionMgr::IsRecordEventReadyForTranscode(XPROGHANDLE srcProgHandle,
                                                      XPROGHANDLE transformProgHandle)
{
    XEVENT_STATUS eventStatus = E_XEVENT_STAT_ILLEGAL;
    BOOL isContentReady = FALSE;
    BOOL isEventDurationEnded = FALSE;
    MEDIA_SESSION_SCHEDULE_REASON scheduleReason = E_SCHEDULE_REASON_INVALID;
    XBOOL isRecordInRB = XFALSE;
#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
    BOOL isPPVEvent = FALSE;
    XBOOL isViewed = XFALSE;
    ULONG config_info = 0;
#endif

#ifdef ENABLE_RB_EVENT_SYNC_AND_GO
    /*for rb event, event status is not a reliable property; this doesnot get updated always*/
    XRECORD_BOOKING_STATUS   booking_status = E_XRECORD_BOOKING_STATUS_ILLEGAL; /* the value to which we'll set*/
#endif

    do {
        //before starting the transcode check for below conditions
        // 1. Recording is completed
        // 2. content not in RB
        // 3.  If event is IPPV or OPPV, check its viewed
        // 4.  For Partial Recorded Item, check end guard time is reached (current_time  > (start_time + duration + end guard time))


        (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                        srcProgHandle,
                                                            E_XCATALOG_PROP_REVIEW_BUFFER,
                                                            &isRecordInRB);
        if(XTRUE == isRecordInRB)
        {
            Log (E_LEVEL_INFO, " RECORDING for program[%d] is COMPLETE but in RB ", srcProgHandle);

#ifndef ENABLE_RB_EVENT_SYNC_AND_GO
            scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
            break;
#else
            (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                            srcProgHandle,
                                                            E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                                                            &booking_status);

            if(E_XRECORD_BOOKING_STATUS_ENDED != booking_status)
            {
                Log (E_LEVEL_INFO, " RB RECORDING is not COMPLETED : booking sttaus[%d]", booking_status);

                scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
                break;
            }
#endif
        }
        else
        {
            (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                            srcProgHandle,
                                                            E_XCATALOG_PROP_EVENT_STATUS,
                                                            &eventStatus);

            Log (E_LEVEL_INFO, " Record Status for transProghandle: 0x%x is %d ", transformProgHandle, eventStatus);

            if((E_XEVENT_STAT_RECORDED != eventStatus)  &&
                (E_XEVENT_STAT_PARTIAL_RECORDED != eventStatus))
            {
                Log (E_LEVEL_INFO, " RECORDING is not COMPLETED ");

                scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
                break;
            }
        }

/*This is not a session based configuration. This is more of a project based config.
If this config is enabled, we are skiping the CA viewed checked before starting Transcode*/
#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
        (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                        transformProgHandle,
                                                        E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                        &config_info);

        //If TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED is not set only then check for CA_viewed
        if ((TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED & config_info) == 0) {

            isPPVEvent = IsEventPPV (srcProgHandle);

            // validate based on CA viewed property
            if(isPPVEvent) {

                (void)(CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                                srcProgHandle,
                                                                E_XCATALOG_PROP_CA_VIEWED,
                                                                &isViewed);

                if(XFALSE == isViewed)
                {
                    Log (E_LEVEL_INFO, " RECORD is COMPLETE but Awaiting for CA viewed property to be set ");
                    scheduleReason = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
                    break;
                }
            }
        }
#endif

        if((E_XEVENT_STAT_PARTIAL_RECORDED == eventStatus)
#ifdef ENABLE_RB_EVENT_SYNC_AND_GO
            || (E_XRECORD_BOOKING_STATUS_ENDED == booking_status)
#endif
            )
        {
            isEventDurationEnded = IsEventDurationEnded (srcProgHandle,
                                                         transformProgHandle);

            if (FALSE == isEventDurationEnded)
            {
                scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
                break;
            }
        }

        isContentReady = TRUE;

    }while(FALSE);

    if(FALSE == isContentReady)
    {
        (CMSPHelper::GetInstance ())->SetCatalogProperty (transformProgHandle,
                                                          E_XCATALOG_PROP_MSP_SCHEDULE_REASON,
                                                          (void *) &scheduleReason);
    }

    Log (E_LEVEL_INFO, "Is Record Content Ready for Transcoding : %s  scheduleReason %d transformProgHandle: 0x%x!!!",
                       isContentReady?"TRUE":"FALSE:", scheduleReason, transformProgHandle);

    return isContentReady;
}

BOOL CMediaSessionMgr::IsDownloadEventReadyForTranscode(XPROGHANDLE srcProgHandle,
                                                        XPROGHANDLE transformProgHandle)
{
    XULONG dldCompletionStat = XFALSE;
    BOOL isContentReady = FALSE;
#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
    BOOL isPPVEvent = FALSE;
    XBOOL isViewed = XFALSE;
    ULONG config_info = 0;
#endif
    MEDIA_SESSION_SCHEDULE_REASON scheduleReason = E_SCHEDULE_REASON_INVALID;

    do
    {
        (CMSPHelper::GetInstance ())->GetCatalogProperty (srcProgHandle,
                                                          E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                          &dldCompletionStat);

        if(dldCompletionStat != E_XDOWNLOAD_BOOKING_STATUS_ENDED) {

            Log (E_LEVEL_INFO, " DOWNLOAD  is not COMPLETE ");
            scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
            break;
        }

/*This is not a session based configuration. This is more of a project based config.
If this config is enabled, we are skiping the CA viewed checked before starting Transcode*/
#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
        // validate based on CA viewed property
        (CMSPHelper::GetInstance ())->GetCatalogProperty (transformProgHandle,
                                                          E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                          &config_info);

        // If TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED is not set only then check for CA_viewed
        if ((TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED & config_info) == 0) {

            isPPVEvent = IsEventPPV (srcProgHandle);

            // validate based on CA viewed property
            if(isPPVEvent) {

                (void)(CMSPHelper::GetInstance ())->GetCatalogProperty (srcProgHandle,
                                                                        E_XCATALOG_PROP_CA_VIEWED,
                                                                        &isViewed);

                if(XFALSE == isViewed) {

                    Log (E_LEVEL_INFO, " DOWNLOAD is COMPLETE but Awaiting for CA viewed property to be set ");
                    scheduleReason = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
                    break;
                }
            }
        }
#endif
        isContentReady = TRUE;

    }while(FALSE);

    if(FALSE == isContentReady) {

        (CMSPHelper::GetInstance ())->SetCatalogProperty (transformProgHandle,
                                                          E_XCATALOG_PROP_MSP_SCHEDULE_REASON,
                                                          (void *) &scheduleReason);
    }

    Log (E_LEVEL_INFO, "Is Download Content Ready for Transcoding : %s  scheduleReason %d transformProgHandle: 0x%x!!!",
                       isContentReady?"TRUE":"FALSE:", scheduleReason, transformProgHandle);

    return isContentReady;
}

BOOL CMediaSessionMgr::IsContentReadyForTranscode(XPROGHANDLE srcProgHandle,
                                                  XPROGHANDLE transformProgHandle)
{
    XBOOL isDownloadEvent = XFALSE;
    BOOL isContentReady = FALSE;

   (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                    srcProgHandle,
                                                    E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                                    &isDownloadEvent);

    if(isDownloadEvent) {
        isContentReady = IsDownloadEventReadyForTranscode (srcProgHandle,
                                                           transformProgHandle);
    }
    else {
        isContentReady = IsRecordEventReadyForTranscode (srcProgHandle,
                                                         transformProgHandle);
    }

    return isContentReady;
}

void CMediaSessionMgr::CheckItemsAreReadyForTranscoding (void)
{
    //on time available,.run through the transcode list to
    // 1. check event is ended to move the state from SCHEDULED to QUEUED  OR
    // 2. check alarm need to be set for SCHEDULED ones.

    CList *pSessionList = &m_managedSessions[E_TRANSCODE_MEDIA_SESSION];
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_STATE sessionState;
    BOOL isContentReady = FALSE;
    XPROGHANDLE transProgHandle = INVALID_PROG_HANDLE;
    MEDIA_SESSION_QUERY_INFO queryInfo;
    MEDIA_SESSION_HANDLE sessionHandle;
    ULONG i,nCount;

    do {

        nCount = pSessionList->Count ();
        for (i = 0; i < nCount; i++)
        {
            pSession = (CMediaSession *) pSessionList->Get (i);
            if(NULL == pSession)
            {
                Log (E_LEVEL_SEVERE, " pSession is NULL");
                break;
            }

            pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);

            //intereseted only in scheduled ones
            if (sessionState != E_SESSION_STATE_SCHEDULED)
                continue;

            pSession->GetProperty (E_SESSION_PROP_PROG_HANDLE, &transProgHandle);

            queryInfo.query_type = E_QUERY_BY_TRANSCODE_XPROGHANDLE;
            queryInfo.type.prog_handle = transProgHandle;

            FindSession (&queryInfo, &sessionHandle);

            if (INVALID_HANDLE_VALUE == sessionHandle) {

                Log (E_LEVEL_INFO, "Session not found !!!");
                break;
            }

            isContentReady = IsContentReadyForTranscode (sessionHandle);

            /* Check source is allowed for transcoding or not.. */
            if (FALSE == IsEventSideloadable (sessionHandle))
                continue;

            if (TRUE  == isContentReady) {

                sessionState = E_SESSION_STATE_QUEUED;
                pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);
            }
        }

    } while (FALSE);
}

void CMediaSessionMgr::HandleSessionAlarmEventForTranscode (XPROGHANDLE progHandle)
{
    //same as handling property update for record events
    // 1. first check recorded content is ready for transcoding
    // 2. if ready, change the state from SCHEDULED to QUEUED
    // 3. instruct the scheduler to pick the item for transcoding.

    HandlePropertyUpdateForRecordEvent (progHandle);
}

void CMediaSessionMgr::HandlePropertyUpdateForRecordEvent (XPROGHANDLE progHandle)
{
    MEDIA_SESSION_HANDLE sessionHandle = INVALID_HANDLE_VALUE;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_QUERY_INFO queryInfo;
    SCHEDULER_EVENT schEvent;
    MEDIA_SESSION_TYPE sessionType = E_TRANSCODE_MEDIA_SESSION;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_SCHEDULE_REASON schedule_reason = E_SCHEDULE_REASON_INVALID;
    XPROGHANDLE srcProgHandle = INVALID_HANDLE_VALUE;

    do {

        //Rules to follow..
        // 1. first check recorded content is ready for transcoding
        // 2. if ready, update the state from SCHEDULED to QUEUED
        // 3. instruct the scheduler to pick the item for transcoding.

        queryInfo.query_type = E_QUERY_BY_TRANSCODE_XPROGHANDLE;
        queryInfo.type.prog_handle = progHandle;

        (void) FindSession (&queryInfo, &sessionHandle);

        if (INVALID_HANDLE_VALUE == sessionHandle) {
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        pSession->GetProperty(E_SESSION_PROP_SRC_PROG_HANDLE, &srcProgHandle);

        pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);

        //interested only if state is scheduled..
        if ( sessionState != E_SESSION_STATE_SCHEDULED) {

            Log (E_LEVEL_INFO, "Ignore the Record item catalog property update as Item is not in SCHEDULED State ");
            break;
        }

        if (FALSE == IsRecordEventReadyForTranscode (sessionHandle)) {

            // content is not yet ready for transcoding ... so break here.
            break;
        }

        // reset schedule_reason set earlier
        (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                                          E_XCATALOG_PROP_MSP_SCHEDULE_REASON,
                                                          (void *) &schedule_reason);
         // Check source is allowed for transcoding or not..
         if (FALSE == IsEventSideloadable (sessionHandle)) {

             break;
         }

        //content is ready for transcoding, move the state to QUEUED.
        sessionState = E_SESSION_STATE_QUEUED;
        pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

        //incase of single item in Queue, instruct the scheduler to pick this item for Transcoding.
        schEvent.data = (ULONG) NULL;
        schEvent.session_handle = sessionHandle;
        schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
        schEvent.session_type = sessionType;

        stat = m_pScheduler->ProcessEvent (&schEvent,
                                           m_managedSessions,
                                           m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {

            Abort (__FILE__, __LINE__, "Unexpected error !!!");
            break;
        }

        stat = ExecuteSchedulerInstructions (sessionType);

    } while (FALSE);

}

void CMediaSessionMgr::HandlePropertyUpdateForDownloadEvent (XPROGHANDLE progHandle)
{
    MEDIA_SESSION_HANDLE sessionHandle = INVALID_HANDLE_VALUE;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_QUERY_INFO queryInfo;
    SCHEDULER_EVENT schEvent;
    MEDIA_SESSION_TYPE sessionType = E_TRANSCODE_MEDIA_SESSION;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_SCHEDULE_REASON schedule_reason = E_SCHEDULE_REASON_INVALID;
    XPROGHANDLE srcProgHandle = INVALID_HANDLE_VALUE;

    do {

        //Rules to follow..
        // 1. first check download content is ready for transcoding
        // 2. if ready, change the state from SCHEDULED to QUEUED
        // 3. instructs the scheduler to pick the item for transcoding.

        queryInfo.query_type = E_QUERY_BY_TRANSCODE_XPROGHANDLE;
        queryInfo.type.prog_handle = progHandle;

        (void) FindSession (&queryInfo, &sessionHandle);

        if (INVALID_HANDLE_VALUE == sessionHandle) {
            break;
        }

        pSession = (CMediaSession *) sessionHandle;

        pSession->GetProperty(E_SESSION_PROP_SRC_PROG_HANDLE, &srcProgHandle);

        pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);

        //interested only if state is scheduled..
        if ( sessionState != E_SESSION_STATE_SCHEDULED) {

            Log (E_LEVEL_INFO, "Ignore the download item catalog property update as Item is not in SCHEDULED State ");
            break;
        }

        if (FALSE == IsDownloadEventReadyForTranscode (sessionHandle)) {

            //content is not ready for transcoding ..so break..
            break;
        }

        // reset schedule_reason set earlier
        (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                                          E_XCATALOG_PROP_MSP_SCHEDULE_REASON,
                                                          (void *) &schedule_reason);

         // Check source is allowed for transcoding or not..
         if (FALSE == IsEventSideloadable (sessionHandle)) {
             break;
         }

         //content is ready for transcoding, move the state to QUEUED.
        sessionState = E_SESSION_STATE_QUEUED;
        pSession->SetProperty (E_SESSION_PROP_STATE, &sessionState);

        //incase of single item in Queue, instruct the scheduler to pick this item for Transcoding.
        schEvent.data = (ULONG) NULL;
        schEvent.session_handle = sessionHandle;
        schEvent.event_type = E_SCH_EVT_TYPE_MODE_CHANGE;
        schEvent.session_type = sessionType;

        stat = m_pScheduler->ProcessEvent (&schEvent,
                                            m_managedSessions,
                                            m_schedulerInstructionList);

        if (stat != MSP_STATUS_OK) {

            Abort (__FILE__, __LINE__, "Unexpected error !!!");
            break;
        }

        stat = ExecuteSchedulerInstructions (sessionType);

    }while (FALSE);
}

void CMediaSessionMgr::SetAlarm (CTime time, XPROGHANDLE transformProgHandle)
{
    MEDIA_SESSION_ALARM_EVENT *alarmEvent = NULL;
    MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;

    do {
        alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

        if (NULL == alarmEvent) {
            Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Event Failed !!!");;
            break;
        }

        alarmEvent->event = E_MSP_TASK_TRANSCODE_SESSION_TIMER_MSG;
        alarmEvent->data = transformProgHandle;
        alarmEvent->session_handle = INVALID_HANDLE_VALUE;

        Log (E_LEVEL_INFO, "Set Alaram for progHandle %d", transformProgHandle);

        (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm ((CTime)(time + 0),
                                                                alarmEvent,
                                                                &alarmHandle);
    }while (FALSE);

}

MSP_STATUS CMediaSessionMgr::GetNumScheduledSessions (ULONG *numScheduledSessions,
                                                      MEDIA_SESSION_TYPE sessionType)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    MSP_VIEW_HANDLE viewHandle;
    List sessionList = NULL;
    MSP_VIEW_CREATE_PARAMS viewParams;
    BOOL reorderAllowed;

    do {

        viewParams.client_id = XCLIENT_ILLEGAL_ID;
        viewParams.sess_filter = E_FILTER_SCHEDULED_SESSIONS;
        viewParams.sess_sort_order = E_SORT_LIST_POSN;
        viewParams.session_type = sessionType;
        viewParams.data = 0;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &viewHandle,
                                                                   &reorderAllowed);

        if (stat != MSP_STATUS_OK)
            break;

        sessionList = List_New ();

        if (!sessionList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (viewHandle,
                                                                        m_managedSessions,
                                                                        sessionList);

        if (stat != MSP_STATUS_OK)
            break;

        *numScheduledSessions = List_GetNumberOfItems (sessionList);

        Log (E_LEVEL_INFO, " Num of scheduled transcode sessions: %d", *numScheduledSessions);

    }while (FALSE);

    if (sessionList)
        List_Delete (sessionList);

    (CMediaSessionViewMgr::GetInstance ())->DestroyView (viewHandle);

    return stat;
}

void CMediaSessionMgr::SetCatalogUpdateTimer (void)
{
    MEDIA_SESSION_ALARM_EVENT *alarmEvent = NULL;
    MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;
    ULONG nCount = 0;
    CList *managedSession = &m_managedSessions[E_TRANSCODE_MEDIA_SESSION];
    CTime time =  CTime::GetCurrentTime ();
    ULONG numScheduledSessions = 0;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        if (time == 0)
            break;

        if (m_catalogUpdateTimerSet)
            break;

        nCount = managedSession->Count ();

        if (nCount == 0)
            break;

        stat = GetNumScheduledSessions (&numScheduledSessions, E_TRANSCODE_MEDIA_SESSION);

        if ((0 == numScheduledSessions) || (stat != MSP_STATUS_OK))
            break;

        alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

        if (NULL == alarmEvent) {
            Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Event Failed !!!");
            break;
        }

        alarmEvent->event = E_MSP_TASK_CATALOG_UPDATE_TIMER_MSG;
        alarmEvent->data = 0;
        alarmEvent->session_handle = INVALID_HANDLE_VALUE;


        (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (((CTime) (CTime::GetCurrentTime ()) + (XDURATION) m_catalogUpdateTimerInterval),
                                                                alarmEvent,
                                                                &alarmHandle);

        m_catalogUpdateTimerSet = TRUE;

    }while (FALSE);
}


void CMediaSessionMgr::SetAlarmToEnableTranscodeSessions (void)
{
    MEDIA_SESSION_ALARM_EVENT *alarmEvent = NULL;
    MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;
    CTime time =  CTime::GetCurrentTime ();

    do {

        if (time == 0) {

            Log (E_LEVEL_INFO, "Wait for Time Available Notification ");

            break;
        }

        alarmEvent = (MEDIA_SESSION_ALARM_EVENT*) malloc (sizeof (MEDIA_SESSION_ALARM_EVENT));

        if (NULL == alarmEvent) {
            Abort (__FILE__, __LINE__, "Memory Allocation for Alarm Event Failed !!!");;
            break;
        }
        alarmEvent->event = E_MSP_TASK_TRANSCODE_START_TIMER_MSG;
        alarmEvent->data = 0;
        alarmEvent->session_handle = INVALID_HANDLE_VALUE;
        (CMediaSessionAlarmMgr::GetInstance ())->RegisterAlarm (((CTime) (CTime::GetCurrentTime ()) + (XDURATION) m_transcodeResumeDelay),
                                                                alarmEvent,
                                                                &alarmHandle);


    }while (FALSE);
}
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_DRM_SUPPORT
void CMediaSessionMgr::ConvertSacStatusToDisableReason (SAC_STATUS status,
                                                        MSP_DISABLE_REASON *reason)
{
    switch (status) {

        case SAC_STATUS_INVALID_CREDENTIALS_ERROR:
        case SAC_STATUS_USER_CREDENTIALS_ERROR:
            *reason = E_MSP_DISABLE_REASON_DRM_INVALID_CREDENTIALS;
        break;

        case SAC_STATUS_SERVER_ERROR:
            *reason = E_MSP_DISABLE_REASON_DRM_SERVER_ERROR;
        break;

        case SAC_STATUS_COMMUNICATION_ERROR:
            *reason = E_MSP_DISABLE_REASON_DRM_SERVER_COMMUNICATION_FAILED;
        break;

        case SAC_STATUS_SECURITY_DEVICE_ERROR:
            *reason = E_MSP_DISABLE_REASON_DRM_SECURITY_DEVICE_ERROR;
        break;

        case SAC_STATUS_SERVER_TIMEOUT_ERROR:
            *reason = E_MSP_DISABLE_REASON_DRM_SERVER_TIMEDOUT;
            break;

        default:
            *reason = E_MSP_DISABLE_REASON_DRM_NOT_READY;
            break;
    }
}
#endif /* ENABLE_DRM_SUPPORT */

#ifdef ENABLE_EMD
MSP_STATUS CMediaSessionMgr::CreateTranscodeSession (XPROGRAM_ID transId)
{
#ifdef ENABLE_SYNC_AND_GO
    MEDIA_SESSION_HANDLE sessionHandle;
    SESSION_INIT_INFO initInfo;
    MSP_STATUS stat = MSP_STATUS_OK;
    XPROGRAM_ID srcProgId;

    do {

        memset (&initInfo, 0, sizeof (initInfo));

        initInfo.session_type = E_TRANSCODE_MEDIA_SESSION;

        (CMSPHelper::GetInstance ())->GetDPProperty (transId,
                                                      E_XCATALOG_PROP_SOURCE_PROG_ID,
                                                      &srcProgId);

        stat= (CMSPHelper::GetInstance ())->CreateContentIdentifier (
                                    srcProgId,
                                    initInfo.type.transcode.src_content_identifier,
                                    sizeof(initInfo.type.transcode.src_content_identifier));
        if (OK != stat) {

            Log (E_LEVEL_INFO, "Content Identifier creation failed for progId : %d ", srcProgId);
            break;
        }

        stat = (CMSPHelper::GetInstance ())->CreateContentIdentifier (
                                    transId,
                                    initInfo.type.transcode.dest_content_identifier,
                                    sizeof(initInfo.type.transcode.dest_content_identifier));
        if (OK != stat) {

            Log (E_LEVEL_INFO, "Content Identifier creation failed for progId : %d ", transId);
            break;
        }


        (CMSPHelper::GetInstance ())->GetDPProperty (transId,
                                                      E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,
                                                      &initInfo.type.transcode.profile_id);

        stat =  CMediaSessionFactory::CreateSession (E_TRANSCODE_MEDIA_SESSION, &sessionHandle);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in creating session !!!", stat);
            break;
        }

        stat =  AddTranscodeSession (sessionHandle, &initInfo, E_INIT_TYPE_REBOOT);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "Unexpected err %d in adding session !!!", stat);
        }

    }while (FALSE);

    return stat;
#else
    return MSP_STATUS_ERR;
#endif
}

MSP_STATUS CMediaSessionMgr::HandleTransformItemFailed (
                                                MEDIA_SESSION_HANDLE sessionHandle,
                                                TRANSCODE_ERROR_REASON reason,
                                                BOOL runScheduler)
{
    MSP_STATUS status = MSP_STATUS_OK;
#ifdef ENABLE_SYNC_AND_GO
    BOOL isFailed = TRUE;
    XTRANSCODE_BOOKING_STATUS bookingStatus = E_XTRANSCODE_BOOKING_STATUS_ENDED;
    CMediaSession *pSession;
    XPROGRAM_ID srcPrgId;

    do {

        if (INVALID_HANDLE_VALUE == sessionHandle) {

            Log (E_LEVEL_INFO, "Not a valid session handle !!!");
            break;
        }

        Log (E_LEVEL_INFO, "Transcode to be marked failed, destroy the Transcode session : 0x%x fail_reason: %d",
                    sessionHandle, reason);

        pSession = (CMediaSession *) sessionHandle;
        pSession->GetProperty (E_SESSION_PROP_SRC_PROG_ID, &srcPrgId);

        (CMSPHelper::GetInstance ())->SetDPProperty (srcPrgId,
                                                     E_XCATALOG_PROP_IS_FAILED,
                                                     (void *) &isFailed);

        (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                                          E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                                          (void *) &bookingStatus);

        (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                                          E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,
                                                          &reason);

        status = HandleSessionCompleted (sessionHandle, runScheduler);

    } while(FALSE);
#endif
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
void CMediaSessionMgr::UpdateTranscodeBookingStatus(MEDIA_SESSION_HANDLE sessionHandle)
{
    XTRANSCODE_BOOKING_STATUS bookingStatus = E_XTRANSCODE_BOOKING_STATUS_ENDED;
#ifdef ENABLE_SYNC_AND_GO
   (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                                    E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                                    (void *) &bookingStatus);
#endif
}

BOOL CMediaSessionMgr::IsEventPPV (XPROGRAM_ID srcPrgId)
{
    XBOOL isPPVEvent = XFALSE;

    (CMSPHelper::GetInstance ())->GetDPProperty (srcPrgId,
                                                 E_XCATALOG_PROP_IPPV,
                                                 &isPPVEvent);


    Log (E_LEVEL_INFO, "Event Is IPPV  = %d srcPrgId: %d!!!", isPPVEvent, srcPrgId);

    return (BOOL)isPPVEvent;
}

BOOL CMediaSessionMgr::IsSourceMarkedFailed (MEDIA_SESSION_HANDLE sessionHandle)
{
    BOOL isSourceFailed = FALSE;
    CMediaSession *pSession;
    XPROGRAM_ID srcPrgId;

    pSession = (CMediaSession *) sessionHandle;
    pSession->GetProperty (E_SESSION_PROP_SRC_PROG_ID, &srcPrgId);

    // Check source is marked as Failed
    (CMSPHelper::GetInstance ())->GetDPProperty ( srcPrgId,
                                            E_XCATALOG_PROP_IS_FAILED,
                                            (void *) &isSourceFailed);
    if (TRUE == isSourceFailed) {

        (void) HandleTransformItemFailed (sessionHandle,
                                          TRANSCODE_ERR_SOURCE_FAILED,
                                          TRUE);
    }

    return isSourceFailed;
}

BOOL CMediaSessionMgr::IsEventDurationEnded (MEDIA_SESSION_HANDLE sessionHandle)
{
    XSTATUS status = XSTATUS_OK;
    ULONG eventDuration = 0;
    XDURATION endGuardTime = 0;
    ULONG eventEndTime = 0;
    BOOL eventEnded = FALSE;
    ULONG delay = 0;
    ULONG currTime = 0;
    CTime time =  CTime::GetCurrentTime ();
    XTIME   startTime = XTIME_NULL;
    NDS_TIME ndsTime = {0};
    XPROGRAM_ID srcPrgId;
    CMediaSession *pSession;
    XPROGHANDLE transformProgHandle;

    do {

        if (time == 0) {

            //Once the time event is received..checkItemsAreReadyForTranscode
            // will be called to check event is ended or timer has to be set
            Log (E_LEVEL_INFO, "Wait for Time Available Notification ");

            break;
        }

        pSession = (CMediaSession *) sessionHandle;
        pSession->GetProperty (E_SESSION_PROP_SRC_PROG_ID, &srcPrgId);

        status = XSETUP_GetEndRecordGuardTime (&endGuardTime); //milliseconds

        if (XSTATUS_OK != status)
            break;

        status = (CMSPHelper::GetInstance ())->GetDPProperty ( srcPrgId,
                                                                E_XCATALOG_PROP_START_TIME, //seconds
                                                                &startTime.time);

        if (status != MSP_STATUS_OK)
            break;


        status = (CMSPHelper::GetInstance ())->GetDPProperty ( srcPrgId,
                                                                E_XCATALOG_PROP_DURATION, //milliseconds
                                                                &eventDuration);

        if (status != MSP_STATUS_OK)
            break;

        eventDuration = (eventDuration/MILLI_PER_SEC);
        endGuardTime =  (endGuardTime/MILLI_PER_SEC);


        APIAnsiTimeTypeToNdsTime (&(startTime.time), &ndsTime);

        APIAddSecondsToNdsTime (&ndsTime, (eventDuration + endGuardTime));

        APIConvertUtcTimeToLocalTime (&ndsTime);

        APINdsTimeToAnsiTimeType (&ndsTime, &eventEndTime);

        currTime = time.GetSeconds();

        Log (E_LEVEL_INFO,
             "IsEventDurationEnded: eventDuration: 0x%x endGuardTime: 0x%x  secs: 0x%x evetnendtime: 0x%x",
             eventDuration, endGuardTime,  currTime, eventEndTime);

        if (currTime >=  eventEndTime) {

            eventEnded = TRUE;
            Log (E_LEVEL_INFO, "Source Event time elapsed, Transcoding can be triggered ");
            break;
        }

        delay = (eventEndTime - currTime) * MILLI_PER_SEC;
        pSession->GetProperty (E_SESSION_PROP_PROG_HANDLE, &transformProgHandle);
        SetAlarm ((CTime)(time + delay), transformProgHandle);

    }while(FALSE);

    return eventEnded;
}

BOOL CMediaSessionMgr::IsEventSideloadable(MEDIA_SESSION_HANDLE sessionHandle)
{
    XBOOL isSideloadable = XFALSE;

#ifdef ENABLE_UCCS_SUPPORT

    (CMSPHelper::GetInstance ())->GetCatalogProperty (
                                                    sessionHandle,
                                                    E_XCATALOG_PROP_IS_SIDELOADABLE,
                                                    &isSideloadable);
#else
    isSideloadable = XTRUE;
#endif

    if (!isSideloadable) {

        Log (E_LEVEL_INFO, " Event is not Sideloadable, Set the transcode Error Reason to Content Not Authorized ");
        //trans prop
        (void)HandleTransformItemFailed (sessionHandle,
                                         TRANSCODE_ERR_CONTENT_NOT_AUTHORISED,
                                         TRUE);

        isSideloadable = XFALSE;
    }
    return (BOOL)isSideloadable;
}

BOOL CMediaSessionMgr::IsRecordEventReadyForTranscode(
                                            MEDIA_SESSION_HANDLE sessionHandle)
{
    XEVENT_STATUS eventStatus = E_XEVENT_STAT_ILLEGAL;
    BOOL isContentReady = FALSE;
    BOOL isEventDurationEnded = FALSE;
    MEDIA_SESSION_SCHEDULE_REASON scheduleReason = E_SCHEDULE_REASON_INVALID;
    XPROGRAM_ID srcPrgId;
    CMediaSession *pSession;
    /*
    GetDPProperty(E_XCATALOG_PROP_REVIEW_BUFFER) below uses &(isRecordInRB) as its arguement
    and internally BOOL and INTEGER type pointers are being converted and used as ULONG pointer.
    On 64bit platform, isRecordInRB was taking 4 bytes length and since its address is being accessed as ULONG,
    another 4 bytes are getting written, ends up in corrupting adjacent variables in stack
    ( eg: srcPrgId in error case). To avoid it, we are declaring isRecordInRB as ULONG.
    */
    XULONG isRecordInRB = (XULONG)XFALSE;

#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
    BOOL isPPVEvent = FALSE;
    XBOOL isViewed = XFALSE;
    ULONG config_info = 0;
#endif

#ifdef ENABLE_RB_EVENT_SYNC_AND_GO
    /*for rb event, chck the record bookign status instead of evnet status; event status
    doesnot get updtaed sometimes like when pf has not arrived*/
    XRECORD_BOOKING_STATUS   booking_status = E_XRECORD_BOOKING_STATUS_ILLEGAL;
#endif


    do {
        //before starting the transcode check for below conditions
        // 1. Recording is completed
        // 2. content not in RB
        // 3.  If event is IPPV or OPPV, check its viewed
        // 4.  For Partial Recorded Item, check end guard time is reached (current_time  > (start_time + duration + end guard time))

        pSession = (CMediaSession *) sessionHandle;
        pSession->GetProperty (E_SESSION_PROP_SRC_PROG_ID, &srcPrgId);

        (CMSPHelper::GetInstance ())->GetDPProperty (srcPrgId,
                                                    E_XCATALOG_PROP_REVIEW_BUFFER,
                                                    &isRecordInRB);

        if(XTRUE == (XBOOL)isRecordInRB)
        {
#ifndef ENABLE_RB_EVENT_SYNC_AND_GO
            (CMSPHelper::GetInstance ())->GetDPProperty (   srcPrgId,
                                                            E_XCATALOG_PROP_REVIEW_BUFFER,
                                                            &isRecordInRB);
            if(XTRUE == (XBOOL)isRecordInRB)
            {
                Log (E_LEVEL_INFO, " RECORDING is COMPLETE but in RB ");

                scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
                break;
            }
#else
            (CMSPHelper::GetInstance ())->GetDPProperty (srcPrgId,
                                                            E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                                                            &booking_status);

            Log (E_LEVEL_INFO, " Record booking Status for srcPrgId: 0x%x is %d ", srcPrgId, booking_status);

            if(E_XRECORD_BOOKING_STATUS_ENDED != booking_status)
            {
                Log (E_LEVEL_INFO, " RB RECORDING is not COMPLETED : booking sttaus[%d]", booking_status);

                scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
                break;
            }
#endif
        }
        else
        {
            (CMSPHelper::GetInstance ())->GetDPProperty (srcPrgId,
                                                            E_XCATALOG_PROP_EVENT_STATUS,
                                                            &eventStatus);

            Log (E_LEVEL_INFO, " Record Status for srcPrgId: 0x%x is %d ", srcPrgId, eventStatus);

            if((E_XEVENT_STAT_RECORDED != eventStatus)  &&
                (E_XEVENT_STAT_PARTIAL_RECORDED != eventStatus))
            {
                Log (E_LEVEL_INFO, " RECORDING is not COMPLETED ");

                scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
                break;
            }
        }

/*This is not a session based configuration. This is more of a project based config.
If this config is enabled, we are skiping the CA viewed checked before starting Transcode*/
#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
        //trans prop
        (CMSPHelper::GetInstance ())->GetCatalogProperty (sessionHandle,
                                                      E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                                      &config_info);

        //If TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED is not set only then check for CA_viewed
        if ((TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED & config_info) == 0) {

            isPPVEvent = IsEventPPV (srcPrgId);

            // validate based on CA viewed property
            if(isPPVEvent) {

                (void)(CMSPHelper::GetInstance ())->GetDPProperty (
                                                    srcPrgId,
                                                    E_XCATALOG_PROP_CA_VIEWED,
                                                    &isViewed);

                if(XFALSE == isViewed) {

                    Log (E_LEVEL_INFO, " RECORD is COMPLETE but Awaiting for CA viewed property to be set ");
                    scheduleReason = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
                    break;
                }
            }
        }
#endif

        if ((E_XEVENT_STAT_PARTIAL_RECORDED == eventStatus)
#ifdef ENABLE_RB_EVENT_SYNC_AND_GO
        || (E_XRECORD_BOOKING_STATUS_ENDED == booking_status)
#endif
        )
        {
            //trans prop
            isEventDurationEnded = IsEventDurationEnded (sessionHandle);

            if (FALSE == isEventDurationEnded)
            {
                scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
                break;
            }
        }

        isContentReady = TRUE;

    }while(FALSE);

    if(FALSE == isContentReady)
    {
        (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                                      E_XCATALOG_PROP_MSP_SCHEDULE_REASON,
                                                      (void *) &scheduleReason);
    }

    Log (E_LEVEL_INFO, "Is Record Content Ready for Transcoding : %s  scheduleReason %d srcPrgId: 0x%x!!!",
                       isContentReady?"TRUE":"FALSE:", scheduleReason, srcPrgId);

    return isContentReady;
}

BOOL CMediaSessionMgr::IsDownloadEventReadyForTranscode(
                                            MEDIA_SESSION_HANDLE sessionHandle)
{
    XULONG dldCompletionStat = XFALSE;
    BOOL isContentReady = FALSE;
    MEDIA_SESSION_SCHEDULE_REASON scheduleReason = E_SCHEDULE_REASON_INVALID;
    XPROGRAM_ID srcPrgId;
    CMediaSession *pSession;
#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
    BOOL  isPPVEvent  = FALSE;
    XBOOL isViewed    = XFALSE;
    ULONG config_info = 0;
#endif


    do
    {

        pSession = (CMediaSession *) sessionHandle;
        pSession->GetProperty (E_SESSION_PROP_SRC_PROG_ID, &srcPrgId);

        (CMSPHelper::GetInstance ())->GetDPProperty (srcPrgId,
                                                      E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                      &dldCompletionStat);

        if(dldCompletionStat != E_XDOWNLOAD_BOOKING_STATUS_ENDED) {

            Log (E_LEVEL_INFO, " DOWNLOAD  is not COMPLETE ");
            scheduleReason = E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION;
            break;
        }
/*This is not a session based configuration. This is more of a project based config.
If this config is enabled, we are skiping the CA viewed checked before starting Transcode*/
#ifndef MSP_CONFIG_IGNORE_PPV_CA_VIEWED_FOR_TRANSCODING
        // validate based on CA viewed property
        (CMSPHelper::GetInstance ())->GetCatalogProperty (sessionHandle,
                                      E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,
                                      &config_info);
        // If TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED is not set only then check for CA_viewed
        if ((TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED & config_info) == 0) {

            isPPVEvent = IsEventPPV (srcPrgId);

            // validate based on CA viewed property
            if(isPPVEvent) {

                (void)(CMSPHelper::GetInstance ())->GetDPProperty (srcPrgId,
                                                        E_XCATALOG_PROP_CA_VIEWED,
                                                        &isViewed);

                if(XFALSE == isViewed) {

                    Log (E_LEVEL_INFO, " DOWNLOAD is COMPLETE but Awaiting for CA viewed property to be set ");
                    scheduleReason = E_SCHEDULE_REASON_AWAITING_CA_VIEWED;
                    break;
                }
            }
        }
#endif

        isContentReady = TRUE;

    }while(FALSE);

    if(FALSE == isContentReady) {

        (CMSPHelper::GetInstance ())->SetCatalogProperty (sessionHandle,
                                          E_XCATALOG_PROP_MSP_SCHEDULE_REASON,
                                          (void *) &scheduleReason);
    }

    Log (E_LEVEL_INFO, "Is Download Content Ready for Transcoding : %s  scheduleReason %d sessionHandle: 0x%x !!!",
                       isContentReady?"TRUE":"FALSE:", scheduleReason, sessionHandle);

    return isContentReady;
}

BOOL CMediaSessionMgr::IsContentReadyForTranscode(
                                            MEDIA_SESSION_HANDLE sessionHandle)
{
    XBOOL isDownloadEvent = XFALSE;
    BOOL isContentReady = FALSE;
    XPROGRAM_ID srcPrgId;
    CMediaSession *pSession;

    pSession = (CMediaSession *) sessionHandle;
    pSession->GetProperty (E_SESSION_PROP_SRC_PROG_ID, &srcPrgId);
    (CMSPHelper::GetInstance ())->GetDPProperty ( srcPrgId,
                                                  E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                                  &isDownloadEvent);
    if(isDownloadEvent) {
        isContentReady = IsDownloadEventReadyForTranscode (sessionHandle);
    }
    else {
        isContentReady = IsRecordEventReadyForTranscode (sessionHandle);
    }

    return isContentReady;
}

#endif /* ENABLE_SYNC_AND_GO */
#endif  /* ENABLE_EMD */

