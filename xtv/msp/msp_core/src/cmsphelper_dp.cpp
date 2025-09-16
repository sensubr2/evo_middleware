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
*  File Name            :   cmsphelper.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Implementation of class CMSPHelper.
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

#include "cmsphelper.hpp"
#include "cmediasessioneventmgr.hpp"

#define MSP_CLIENT_NAME         "MSP"
#define MSP_SESSION_CAT         "MSP_CAT"
#define MSP_RCM_CLIENT_NAME     "MSP_RCM"
#define MSP_DELETE_CONFIRM_CB   "MSP_DEL_CB"
#define MSP_TRANSPROGRAM_ID_OFFSET (0xC0000000)
#define MAX_DOWNLOAD_ID_LEN (64)

extern "C" SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle);

CMSPHelper::CMSPHelper ()
          : CLoggedObject ("HLP")
{
    m_mspClientId = 0;
    m_catHandle = INVALID_HANDLE_VALUE;
    m_rcmClientHandle = INVALID_HANDLE_VALUE;
    m_processHandle = INVALID_HANDLE_VALUE;
    m_delCBHandle = INVALID_HANDLE_VALUE;
    m_devmanClientHandle  = INVALID_HANDLE_VALUE;
#ifdef ENABLE_SYNC_AND_GO
    m_playerClientHandle = PLAYER_INVALID_SESSION_HANDLE;
#endif /* ENABLE_SYNC_AND_GO */
}

CMSPHelper* CMSPHelper::GetInstance ()
{
    static CMSPHelper mspHelper;

    return &mspHelper;
}

int CMSPHelper::CreateProcess (char *processName,
                               X_NDS_OS_MAIN_FUNCTION *taskFunc,
                               int priority,
                               unsigned long sizeStack,
                               unsigned long queueSize,
                               int queueItemSize)
{
    int stat;

#ifdef MW_OTV
    stat = X_NDS_OS_CreateOTVProcess (processName,
                                       taskFunc,
                                       priority,
                                       sizeStack,
                                       queueSize,
                                       queueItemSize,
                                       &m_processHandle);
#else
    stat = X_NDS_OS_CreateProcess (processName,
                                   taskFunc,
                                   priority,
                                   sizeStack,
                                   queueSize,
                                   queueItemSize,
                                   &m_processHandle);
#endif

    return stat;
}

#ifdef MW_CORE
void CMSPHelper::CORENotifyTimeAvailable (const NDS_TIME *pCurrentTime)
{
    MEDIA_SESSION_EVENT event = {0};

    // Addressed to session mamager
    event.sess_handle = INVALID_HANDLE_VALUE;
    event.event = E_MSP_EVENT_TIME_AVAILABLE;

    (CMSPHelper::GetInstance ())->PostMSPEvent (&event);
}
#endif

#ifdef MW_OTV
XSTATUS CMSPHelper::OTVNotifyTimeAvailable (XINIT_EVENT initEvent, XULONG userData)
{
    MEDIA_SESSION_EVENT event = {0};

    if (E_XINIT_EVENT_TIME_AVAILABLE == initEvent) {

        // Addressed to session mamager
        event.sess_handle = INVALID_HANDLE_VALUE;
        event.event = E_MSP_EVENT_TIME_AVAILABLE;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&event);
    }

}
#endif /*MW_OTV*/

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
XULONG CMSPHelper::GetXinitCurrentMode(void)
{
    XINIT_MODE_BITMASK currentMode;

    XINIT_GetCurrentMode(&currentMode);

    return (currentMode);
}

XULONG CMSPHelper::GetXinitUserHandle(void)
{
    return(m_xinitUserHandle);
}

XSTATUS CMSPHelper::XINITCommandFunction (XINIT_MODE_BITMASK mode, XULONG userData)
{
    MEDIA_SESSION_EVENT event = {0};

    // Addressed to session mamager
    event.sess_handle = INVALID_HANDLE_VALUE;
    event.event = E_MSP_EVENT_XINIT_MODE_CHANGE;
    event.data = mode;

    (CMSPHelper::GetInstance ())->PostMSPEvent (&event);
    return (XSTATUS_ASYNCHRONOUS);
}

XSTATUS CMSPHelper::XINITStopDevFunction (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPhyDevice,
                                          XINIT_STOP_DEVICE_REASON reason,
                                          XULONG userData)
{
    MEDIA_SESSION_EVENT event = {0};

    event.sess_handle = INVALID_HANDLE_VALUE;
    event.event = E_MSP_EVENT_STOP_DEVICE_ACTIVITY;
    event.data = reason;
    event.xtra_data = hPhyDevice;

    (CMSPHelper::GetInstance ())->PostMSPEvent (&event);
    return (XSTATUS_ASYNCHRONOUS);
}

MSP_STATUS CMSPHelper::XtvClose ()
{
    MSP_STATUS stat = MSP_STATUS_ERR;
    XSTATUS status = XSTATUS_ERROR;

    do {

        if (INVALID_HANDLE_VALUE == m_catHandle)
        {
            stat = MSP_STATUS_OK;
            break;
        }

        status = XCATALOG_Close(m_catHandle);

        if (status != XSTATUS_OK)
            break;

        status = XCLIENT_Close(m_mspClientId);

        if (status != XSTATUS_OK)
            break;

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (status != XSTATUS_OK)
        Log (E_LEVEL_SEVERE, "XtvClose fails with status %d!!!", status);

    return stat;
}
#endif

MSP_STATUS CMSPHelper::XtvInit ()
{
    MSP_STATUS stat = MSP_STATUS_OK;
    do {

        stat = InitXClient ();

        if (stat != MSP_STATUS_OK)
            break;

        /* Register Hard Disk power save mode for PDL  */
        stat = XDEVICEMAN_RegisterClient((XCHAR *)MSP_CLIENT_NAME,
                                          m_mspClientId,
                                          E_DEVICEMAN_DEVICE_ALL,
                                          &m_devmanClientHandle);


        if (stat != MSP_STATUS_OK)
            break;

        stat = InitPSCCatalog ();

        if (stat != MSP_STATUS_OK)
            break;

        stat = InitRCM ();

        if (stat != MSP_STATUS_OK)
            break;

    } while (FALSE);
    return stat;
}

XSTATUS CMSPHelper::GetCurrentHDDState ()
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUCHAR data[XUTIL_MAX_FATAL_ERROR_STATUS] = {0};
    XDATA fatal_error  = {0};
    XSTATUS error_status = XSTATUS_OK;

    fatal_error.data = data;
    fatal_error.length = XUTIL_MAX_FATAL_ERROR_STATUS;

    xstatus = XUTIL_GetFatalErrorStatus(&fatal_error);

    memcpy(&error_status, fatal_error.data, sizeof(XSTATUS));

    if((XSTATUS_OK != xstatus) || (XSTATUS_DISK_FAIL == error_status)) {
        xstatus = XSTATUS_DISK_FAIL;
    }

    return xstatus;
}

MSP_STATUS CMSPHelper::Init ()
{
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL digiMode = FALSE;
    DBC_CLIENT_INFO client_info = {{0}};

    digiMode = IsBoxInDigiMode ();

    if (FALSE == digiMode)
        stat = XtvInit ();
    else
        stat = MSP_STATUS_DISK_FAIL;

#ifdef MW_CORE
    CORE_RegisterNotifyTimeAvailable (&(CMSPHelper::CORENotifyTimeAvailable));
#endif

#ifdef MW_OTV
    XINIT_RegisterEventNotifyFunc (&(CMSPHelper::OTVNotifyTimeAvailable), 0);
#endif /* MW_OTV */

#ifdef ENABLE_SYNC_AND_GO
    stat = InitUnifiedPlayer();
#endif /* ENABLE_SYNC_AND_GO */
    client_info.callback = (DBC_CallbackFunction)CMediaSessionEventMgr::PVRDBNotifyClBk;
    client_info.db_mask = DBC_DB_PLANNER_MASK;
    strcpy((char *)client_info.name,(const char*)MSP_CLIENT_NAME);
    if (DP_API_STATUS_OK == DBC_RegisterClient(&client_info, &f_msp_pvr_db_client_handle))
    {
        DBP_RegisterClientHandle(f_msp_pvr_db_client_handle);
    }
    return stat;
}

BOOL CMSPHelper::IsBoxInDigiMode ()
{
    BOOL status = FALSE;
#ifdef ENABLE_DIGIBOX_MODE_SUPP
    XINIT_STATE systemState;
#endif /* ENABLE_DIGIBOX_MODE_SUPP */

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
    XINIT_COMMAND_FUNCS xinitCommandFuncs = {(&(CMSPHelper::XINITCommandFunction)), (&(CMSPHelper::XINITStopDevFunction))};

    /* check box is in PVR or NON_PVR mode */
    if (XINIT_MODE_FULL_PVR != GetXinitCurrentMode())
        status = TRUE;

    /* Register for XTV state change notification */
    XINIT_RegisterCommandFuncs((XCHAR *)MSP_CLIENT_NAME, xinitCommandFuncs, NULL, &m_xinitUserHandle);
    return status;
#endif /* ENABLE_TWO_STEP_INIT */

#ifdef ENABLE_DIGIBOX_MODE_SUPP
    /* check box is in PVR or NON_PVR mode */
    if (XSTATUS_OK == XINIT_GetState(&systemState)) {
        if (E_XINIT_STATE_NON_PVR_MODE == systemState) {
            status = TRUE;
        }
    }
    return status;
#else /* !ENABLE_DIGIBOX_MODE_SUPP */
    if (XSTATUS_DISK_FAIL == GetCurrentHDDState ())
        status = TRUE;
    return status;
#endif /* ENABLE_DIGIBOX_MODE_SUPP */

}

MSP_STATUS CMSPHelper::InitXClient ()
{
    MSP_STATUS stat = MSP_STATUS_ERR;
    XSTATUS status;

    do {

        status = XCLIENT_Add ((XUCHAR *)MSP_CLIENT_NAME, &m_mspClientId);

        if (status != XSTATUS_OK)
            break;

        status = XCLIENT_Open (m_mspClientId,
                               E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                               &(CMediaSessionEventMgr::PSCNotifyFunc));

        if (status != XSTATUS_OK)
            break;

        status = XCLIENT_SetPropNumber (m_mspClientId,
                                        E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,
                                       (XULONG)F_XCLIENT_MSG_GROUP_XSETUP_EVENTS);


        // Setting of min., max & booking priorities are N.A. and are skipped.

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (status != XSTATUS_OK)
        Log (E_LEVEL_SEVERE, "XCLIENT init fails with status %d!!!", status);

    return stat;
}

MSP_STATUS CMSPHelper::InitPSCCatalog ()
{
    BOOL isCatLocked = FALSE;
    MSP_STATUS stat = MSP_STATUS_ERR;
    XSTATUS status = XSTATUS_OK;

    do {

        status = XCATALOG_Lock (XCATHANDLE_ILLEGAL);

        if (status != XSTATUS_OK)
            break;

        isCatLocked = TRUE;

        status = XCATALOG_Open (&m_catHandle, (XUCHAR *) MSP_SESSION_CAT);

        if (status != XSTATUS_OK)
            break;

        status = XCATALOG_SetClient (m_catHandle, m_mspClientId);

        if (status != XSTATUS_OK)
            break;

        status = XCATALOG_FilterSortType (m_catHandle, E_XFILTER_NONE, E_XSORT_TIME);

        if (status != XSTATUS_OK)
            break;

        status = XCATALOG_RegisterConfirmDeletion (&(CMSPHelper::CatalogConfirmDelete),
                                                   (XUCHAR *) MSP_DELETE_CONFIRM_CB,
                                                   &m_delCBHandle);

        if (status != XSTATUS_OK)
            break;

        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (isCatLocked)
        status = XCATALOG_Unlock (XCATHANDLE_ILLEGAL);

    if (status != XSTATUS_OK)
        Log (E_LEVEL_SEVERE, "PSC CATALOG init fails with status %d!!!", status);

    return stat;
}

MSP_STATUS CMSPHelper::InitRCM ()
{
    MSP_STATUS stat = MSP_STATUS_ERR;
    RCM_CLIENT rcmClientData;
    XSTATUS status = XSTATUS_OK;

    do {

        strcpy (rcmClientData.name, MSP_RCM_CLIENT_NAME);
        rcmClientData.retry_assignment = &(CMediaSessionEventMgr::RCMRetryFunc);
        rcmClientData.perform_instructions = &(CMediaSessionEventMgr::RCMPerformInstructionFunc);

        status = RCM_AddClient (&rcmClientData, &m_rcmClientHandle);

        if (status != XSTATUS_OK)
            break;


        stat = MSP_STATUS_OK;

    } while (FALSE);

    if (status != XSTATUS_OK)
        Log (E_LEVEL_SEVERE, "RCM init fails with status %d!!!", status);

    return stat;
}

ULONG CMSPHelper::GetProcessHandle ()
{
    return m_processHandle;
}

XCLIENT_ID CMSPHelper::GetXClientId ()
{
    return m_mspClientId;
}

XCATHANDLE CMSPHelper::GetCatalogHandle ()
{
    return m_catHandle;
}

RCM_CLIENT_HANDLE CMSPHelper::GetRCMClientHandle ()
{
    return m_rcmClientHandle;
}

MSP_STATUS CMSPHelper::GetProgHandleFromProgId (XPROGRAM_ID programId,
                                                XPROGHANDLE *pProgHandle)
{
	XSTATUS status;
	XPROGHANDLE progHandle;
	MSP_STATUS stat = MSP_STATUS_OK;
	BOOL isCatLocked = FALSE;
	XCATHANDLE cat_handle = INVALID_HANDLE_VALUE;

	do {

		cat_handle = GetCatalogHandle();

		status = XCATALOG_Lock (cat_handle);

		if (status != XSTATUS_OK) {

			stat = MSP_STATUS_ERR;
			Abort (__FILE__, __LINE__, "XCATALOG_Lock fails with err %d for %d", status, m_catHandle);
			break;
		}

		isCatLocked = TRUE;

		status = XCATALOG_FindById (cat_handle, &progHandle, programId);

		if (status != XSTATUS_OK) {

			stat = MSP_STATUS_ERR;
			Abort (__FILE__, __LINE__, "XCATALOG_FindById fails with err %d for %d", status, programId);
			break;
		}

		*pProgHandle = progHandle;

	} while (FALSE);

	if (isCatLocked)
		status = XCATALOG_Unlock (cat_handle);

	return stat;
}

MSP_STATUS CMSPHelper::GetCatalogProperty (MEDIA_SESSION_HANDLE sessHandle,
                                           XCATALOG_PROP prop,
                                           PVOID value)
{
    CMediaSession *pSession;
    /* XPROGHANDLE progHandle; */
#ifdef ENABLE_EMD
    XPROGRAM_ID progid;
#endif
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        if (INVALID_HANDLE_VALUE == sessHandle) {

            stat = MSP_STATUS_INVALID_HANDLE;
            Abort (__FILE__, __LINE__, "Invalid session handle 0x%x", sessHandle);
            break;
        }

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
        if (GetXinitCurrentMode() != XINIT_MODE_FULL_PVR)
        {
            break;
        }
#endif

        pSession = (CMediaSession *) sessHandle;


        pSession->GetProperty (E_SESSION_PROP_PROG_ID, &progid);
		stat=GetDPProperty(progid,prop,value);

        if (stat != MSP_STATUS_OK)
            break;

    } while (FALSE);

    return stat;
}

MSP_STATUS CMSPHelper::GetCatalogProperty (XPROGHANDLE progHandle,
                                           XCATALOG_PROP prop,
                                           PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS status;
    UBYTE byVal;
    BOOL isCatLocked = FALSE;

    do {

        if (INVALID_PROG_HANDLE == progHandle) {

            stat = MSP_STATUS_INVALID_HANDLE;
            Abort (__FILE__, __LINE__, "Invalid prog handle %d", progHandle);
            break;
        }

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
        if (GetXinitCurrentMode() != XINIT_MODE_FULL_PVR)
        {
            break;
        }
#endif
        //prathima ..hardcoded to transcode...need to change to take as input
        status = XCATALOG_Lock (m_catHandle);

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "XCATALOG_Lock fails with err %d for %d", status, m_catHandle);
            break;
        }

        isCatLocked = TRUE;

        switch (prop) {

            // Case of XULONG's
            case E_XCATALOG_PROP_PROGRAM_ID:
            case E_XCATALOG_PROP_START_TIME:
            case E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS:
            case E_XCATALOG_PROP_MSP_LIST_POSITION:
            case E_XCATALOG_PROP_BOOKING_CLIENT_ID:
            case E_XCATALOG_PROP_RECORD_REASON:
            case E_XCATALOG_PROP_PROGRAM_SIZE_KB:
            case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:
            case E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER:
            case E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON:
            case E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR:
            case E_XCATALOG_PROP_END_TIME:
            case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
            case E_XCATALOG_PROP_EVENT_STATUS:
            case E_XCATALOG_PROP_SOURCE_PROG_ID:
            case E_XCATALOG_PROP_DURATION:
            case E_XCATALOG_PROP_MSP_REORDER_STATUS:
#ifdef ENABLE_SYNC_AND_GO
            case E_XCATALOG_PROP_TRANSCODE_PROFILE_ID:
            case E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS:
            case E_XCATALOG_PROP_DURATION_REAL:
            case E_XCATALOG_PROP_BOOKING_TYPE:
#endif /* ENABLE_SYNC_AND_GO */
                status = XCATALOG_GetPropNumber (m_catHandle, progHandle, prop, (XULONG *) value);
                break;

            // Case of XUCHAR's (We use an enum (int) for these properties)
            case E_XCATALOG_PROP_MSP_SESSION_STATE:
            case E_XCATALOG_PROP_MSP_SESSION_TYPE:
            case E_XCATALOG_PROP_MSP_SCHEDULE_REASON:
#ifdef ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP
            case E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT:
#endif /* ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP */
                status = XCATALOG_GetPropNumber (m_catHandle, progHandle, prop, (XULONG *) &byVal);
                *((int *) value) = (int) byVal;
                break;

            // Case of BOOL's
            case E_XCATALOG_PROP_STRATEGY_CIMP:
            case E_XCATALOG_PROP_IS_QUOTA_RESERVED:
            case E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED:
            case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:
            case E_XCATALOG_PROP_CA_VIEWED:
            case E_XCATALOG_PROP_IPPV:
            case E_XCATALOG_PROP_OPPV:
            case E_XCATALOG_PROP_REVIEW_BUFFER:
            case E_XCATALOG_PROP_IS_FAILED:

#ifndef EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS
            case E_XCATALOG_PROP_IS_MARKETING_VIDEO:
            case E_XCATALOG_PROP_IS_TRAILER:
            case E_XCATALOG_PROP_HELP_VIDEO:
#endif /* EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS */

#ifdef ENABLE_REPG_SUPPORT
        /* CQ1490410 */
        case E_XCATALOG_PROP_IS_REPG_BOOKED_FOR_VIEWING:
        case E_XCATALOG_PROP_READY_FOR_PLAYBACK:
        case E_XCATALOG_PROP_READY_FOR_PLAYBACK_NOTIFIED:
#endif /* ENABLE_REPG_SUPPORT */

#ifdef ENABLE_SYNC_AND_GO
            case E_XCATALOG_PROP_STRATEGY_TRANSCODE:
            case E_XCATALOG_PROP_IS_SIDELOADABLE:
#endif /* ENABLE_SYNC_AND_GO */
                status = XCATALOG_GetPropBool (m_catHandle, progHandle, prop, (XBOOL *) value);
                break;

            //Case of string's
            case E_XCATALOG_PROP_CONTENT_SRC_URL:

#ifdef ENABLE_OECM_DLD_SUPP
            case E_XCATALOG_PROP_CONTENT_OECM_URL:
#endif /*ENABLE_OECM_DLD_SUPP */

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
            case E_XCATALOG_PROP_DISK_LABEL:
#endif
                status = XCATALOG_GetPropString (m_catHandle, progHandle, prop, (XUCHAR *) value);
                break;

            default:
                stat = MSP_STATUS_ERR;
                Abort (__FILE__, __LINE__, "Unknown property %d", prop);
                break;
        }

        if (status != XSTATUS_OK) {

            Abort (__FILE__, __LINE__, "GetCatalogProperty failed for Property %d with error %d for %d",
                     prop, status, progHandle);
            stat =  MSP_STATUS_ERR;
            break;
        }

    } while (FALSE);

    if (isCatLocked)
        status = XCATALOG_Unlock (m_catHandle);

    return stat;
}

MSP_STATUS CMSPHelper::SetCatalogProperty (MEDIA_SESSION_HANDLE sessHandle,
                                           XCATALOG_PROP prop,
                                           PVOID value)
{
    CMediaSession *pSession;
    MSP_STATUS stat = MSP_STATUS_OK;

    XPROGRAM_ID progid;
    do {

        if (INVALID_HANDLE_VALUE == sessHandle) {

            stat = MSP_STATUS_INVALID_HANDLE;
            Abort (__FILE__, __LINE__, "Invalid prog handle 0x%x", sessHandle);
            break;
        }

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
        if (GetXinitCurrentMode() != XINIT_MODE_FULL_PVR)
        {
            break;
        }
#endif

        pSession = (CMediaSession *) sessHandle;


		/* Get the program id */
        pSession->GetProperty (E_SESSION_PROP_PROG_ID, &progid);
		stat=SetDPProperty(progid,prop,value);

        if (stat != MSP_STATUS_OK)
            break;

    } while (FALSE);

    return stat;
}

#ifdef ENABLE_EMD

MSP_STATUS CMSPHelper::GetDPProperty(_in_ ULONG program_id,
                                           XCATALOG_PROP prop,
                                           PVOID value)
{

	PVRDB_SQL_DATATYPE dp_data_type;
	MSP_STATUS stat                                    = MSP_STATUS_OK;
	SYSTEM_STATUS               status                 = DP_API_STATUS_NOT_OK;
        DBP_DB_TYPE                 db_type                = PVRDB_DB_TYPE_MAX;

	DBP_CONTENT_REQUEST         content_request        = INITIALIZE_DBP_CONTENT_REQUEST;
	DBP_CONTENT_RESULT          content_result         = INITIALIZE_DBP_CONTENT_RESULT;
	ULONG                       pvr_prop_id[1]         = INITIALIZE_EMD_PLANNER_PROP;
	DBP_CONTENT_PROPERTY        filter_property[1]     = {INITIALIZE_DBP_CONTENT_PROPERTY};
	DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1]    = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

	Log (E_LEVEL_INFO, "Get DPProoperty  program id %d, propertyid = %d ", program_id , prop);
    ULONG dp_prop;

    if (program_id < MSP_TRANSPROGRAM_ID_OFFSET)
    {
        db_type = PVRDB_DB_TYPE_PLANNER;
    }
    else
    {
        db_type = PVRDB_DB_TYPE_TRANSCODE;
    }

    dp_prop = DP_DB_GetPropertyID(db_type, prop);
    Log (E_LEVEL_INFO, "Get DPProoperty  prop id %d, emd prop = %d ", prop , dp_prop);

	/* Initialize the request properties */
    pvr_prop_id[0] =dp_prop;
	content_request.content_req_prop.num_props = 1;
	content_request.content_req_prop.prop_id_list = &pvr_prop_id[0];

    if (db_type == PVRDB_DB_TYPE_PLANNER)
    {
    DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_PROGRAMID,
        program_id, content_request.filter_content.num_of_properties);
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_TRANSCODE_PROP_TRANSCODEID,
            program_id, content_request.filter_content.num_of_properties);
    }
#endif
    content_request.filter_content.content_property = &filter_property[0];

	/* Number of results requested is 1 */
	content_request.num_of_req_results = 1;

    dp_data_type = DP_DB_GetSQLDataType(db_type, dp_prop) ;

	/* Depending on the type of the property , the return pointer needs to be assigned */
	if (( dp_data_type     == SQL_DATATYPE_INT  )||
			( dp_data_type == SQL_DATATYPE_INTEGER )||
			(dp_data_type  == SQL_DATATYPE_BOOLEAN))
	{
		/* code */
		ppvr_result_prop[0].integer_value = (ULONG*)value;
	}
	else
	{
		if ( dp_data_type == SQL_DATATYPE_VARCHAR)
		{
			/* code */
#ifdef ENABLE_OECM_DLD_SUPP
			if ((prop == E_XCATALOG_PROP_CONTENT_OECM_URL) || (prop == E_XCATALOG_PROP_CONTENT_SRC_URL))
#else
			if (prop == E_XCATALOG_PROP_CONTENT_SRC_URL)
#endif
			{
				ppvr_result_prop[0].char_value.char_value  = (UBYTE*)value;
				ppvr_result_prop[0].char_value.length  = IP_DEFS_MAX_HTTP_URL_LEN;
			}
			else
			{
				/* ppvr_result_prop[0].char_value.char_value  = (UBYTE*)value; */
				/* ppvr_result_prop[0].char_value.length  = strlen(( const char*)value); */
				Abort (__FILE__, __LINE__, "Unhandled property :todo%d\n", prop);

			}
		}
	}
	content_result.content_res_props = &ppvr_result_prop[0];
	/* Find the property value by providing program id and property name */
    status = DP_DB_GetContent(db_type, &content_request, &content_result);

    Log (E_LEVEL_INFO, " DP_DB_GetContent STATUS[%X] ",  status);
	if (prop == E_XCATALOG_PROP_CONTENT_OECM_URL)
		Log (E_LEVEL_INFO, " DBP_GetContent:length of property returned from DP %d ",  ppvr_result_prop[0].char_value.length);

	/* To update in PPVR - end */
	if (status != DP_API_STATUS_OK) {
		stat =  MSP_STATUS_ERR;
		Abort (__FILE__, __LINE__, "GetDPProperty failed for property %d with error %d ", prop, status);
	}

	return stat;
}

MSP_STATUS CMSPHelper::GetDPProperty(ULONG program_id,
                                     EMD_PLANNER_PROP dp_prop,
                                     PVOID value)
{

    PVRDB_SQL_DATATYPE dp_data_type;
    MSP_STATUS stat                                    = MSP_STATUS_OK;
    SYSTEM_STATUS               status                 = DP_API_STATUS_NOT_OK;
    DBP_DB_TYPE                 db_type                = PVRDB_DB_TYPE_MAX;

    DBP_CONTENT_REQUEST         content_request        = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result         = INITIALIZE_DBP_CONTENT_RESULT;
    ULONG                       pvr_prop_id[1]         = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        filter_property[1]     = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1]    = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    Log (E_LEVEL_INFO, "Get DPProoperty  program id %d, propertyid = %d ", program_id , dp_prop);

    if (program_id < MSP_TRANSPROGRAM_ID_OFFSET)
    {
        db_type = PVRDB_DB_TYPE_PLANNER;
    }
    else
    {
        db_type = PVRDB_DB_TYPE_TRANSCODE;
    }

    /* Initialize the request properties */
    pvr_prop_id[0] = dp_prop;
    content_request.content_req_prop.num_props = 1;
    content_request.content_req_prop.prop_id_list = &pvr_prop_id[0];

    if (db_type == PVRDB_DB_TYPE_PLANNER)
    {
        DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_PROGRAMID,
            program_id, content_request.filter_content.num_of_properties);
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_TRANSCODE_PROP_TRANSCODEID,
            program_id, content_request.filter_content.num_of_properties);
    }
#endif
    content_request.filter_content.content_property = &filter_property[0];

    /* Number of results requested is 1 */
    content_request.num_of_req_results = 1;

    dp_data_type = DP_DB_GetSQLDataType(db_type, dp_prop) ;

    /* Depending on the type of the property , the return pointer needs to be assigned */
    if (( dp_data_type == SQL_DATATYPE_INT  )||
         ( dp_data_type == SQL_DATATYPE_INTEGER )||
         (dp_data_type == SQL_DATATYPE_BOOLEAN))
    {
        /* code */
        ppvr_result_prop[0].integer_value = (ULONG*)value;
    }
    else
    {
        if ( dp_data_type == SQL_DATATYPE_VARCHAR)
        {
            if (dp_prop == EMD_PLANNER_PROP_DOWNLOAD_ID)
            {
                ppvr_result_prop[0].char_value.char_value  = (UBYTE*)value;
                ppvr_result_prop[0].char_value.length  = MAX_DOWNLOAD_ID_LEN;
            }
            else
            {
                Log (E_LEVEL_SEVERE, " GetDPProperty() called for unsupported planner property");
                stat =  MSP_STATUS_ERR;
                return (stat);
            }
         }
     }

     content_result.content_res_props = &ppvr_result_prop[0];

     /* Find the property value by providing program id and property name */
     status = DP_DB_GetContent(db_type, &content_request, &content_result);

     Log (E_LEVEL_INFO, " DP_DB_GetContent STATUS[%X] ",  status);

     /* To update in PPVR - end */
     if (status != DP_API_STATUS_OK) {
         stat =  MSP_STATUS_ERR;
     }

     return stat;
}

MSP_STATUS CMSPHelper::SetDPProperty(_in_ ULONG program_id, EMD_PLANNER_PROP property_id, _in_ PVOID val)
{

    SYSTEM_STATUS   status                         = DP_API_STATUS_NOT_OK;
    MSP_STATUS      stat                           = MSP_STATUS_OK;
    ULONG           prop_index                     = 0;
    DBP_DB_TYPE     db_type                        = PVRDB_DB_TYPE_MAX;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_property[1]     = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG                   dp_prop                = (ULONG)property_id;
    PVRDB_SQL_DATATYPE      dp_data_type           = SQL_DATATYPE_NONE;
    DBP_CONTENT_PROPERTY    update_prop[1]         = {INITIALIZE_DBP_CONTENT_PROPERTY};

    Log (E_LEVEL_INFO, "Set DPProoperty  program id %d, planner propertyid = %d ", program_id , property_id);
    /* Fill Filter properties */

    if (program_id < MSP_TRANSPROGRAM_ID_OFFSET)
    {
        db_type = PVRDB_DB_TYPE_PLANNER;
    }
    else
    {
        db_type = PVRDB_DB_TYPE_TRANSCODE;
    }

    if (db_type == PVRDB_DB_TYPE_PLANNER)
    {

    DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_PROGRAMID,
        program_id, filter_content_element.num_of_properties);
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_TRANSCODE_PROP_TRANSCODEID,
                program_id, filter_content_element.num_of_properties);
    }
#endif
    filter_content_element.content_property = &filter_property[0];

    /* Link the properties */
    update_content_element.num_of_properties = 1;
    update_content_element.content_property  = &update_prop[0];

    dp_data_type = DP_DB_GetSQLDataType(db_type, dp_prop);

    /* Depending on the type of the property , the return pointer needs to be assigned */
    if (( dp_data_type     == SQL_DATATYPE_INT  )||
            ( dp_data_type == SQL_DATATYPE_INTEGER )||
            (dp_data_type  == SQL_DATATYPE_BOOLEAN))
    {
        /* code */

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, dp_prop, *((XULONG *) val), prop_index);
    }
    else
    {
        if ( dp_data_type == SQL_DATATYPE_VARCHAR)
        {
            /* code */
            /* Assumption:The strings will be null terminated? */
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, dp_prop, val, strlen((char*)val), prop_index);
            /* Abort (__FILE__, __LINE__, "Set for an unhandled property %d", property_id); */
        }
    }

    /* Update the content with the list of properties */
    status = DP_DB_UpdateContent(db_type, &filter_content_element, &update_content_element, 1);

    Log (E_LEVEL_INFO, "Set DP_DB_UpdateContent  status = %x ", status );
    /* To update in PPVR - end */
    if (status != DP_API_STATUS_OK) {
        stat =  MSP_STATUS_ERR;
        Abort (__FILE__, __LINE__, "SetCatalogProperty failed for property %d with error %d ", property_id, status);
    }
    Log (E_LEVEL_INFO, "Set DP_DB_UpdateContent  stat = %x ", stat );
    return stat;
}


MSP_STATUS CMSPHelper::SetDPProperty(_in_ ULONG program_id,XCATALOG_PROP property_id, _in_ PVOID val)
{

	SYSTEM_STATUS   status                         = DP_API_STATUS_NOT_OK;
	MSP_STATUS      stat                           = MSP_STATUS_OK;
	ULONG           prop_index                     = 0;
        DBP_DB_TYPE     db_type                        = PVRDB_DB_TYPE_MAX;
	DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
	DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
	DBP_CONTENT_PROPERTY    filter_property[1]     = {INITIALIZE_DBP_CONTENT_PROPERTY};
        ULONG                   dp_prop                = INVALID_EMD_PLANNER_PROP_MAX;
	PVRDB_SQL_DATATYPE      dp_data_type           = SQL_DATATYPE_NONE;
	DBP_CONTENT_PROPERTY    update_prop[1]         = {INITIALIZE_DBP_CONTENT_PROPERTY};

    Log (E_LEVEL_INFO, "Set DPProoperty  program id %d, propertyid = %d ", program_id , property_id);
    /* Fill Filter properties */

    if (program_id < MSP_TRANSPROGRAM_ID_OFFSET)
    {
        db_type = PVRDB_DB_TYPE_PLANNER;
    }
    else
    {
        db_type = PVRDB_DB_TYPE_TRANSCODE;
    }

    if (db_type == PVRDB_DB_TYPE_PLANNER)
    {

    DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_PROGRAMID,
        program_id, filter_content_element.num_of_properties);
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_TRANSCODE_PROP_TRANSCODEID,
                program_id, filter_content_element.num_of_properties);
    }
#endif
    filter_content_element.content_property = &filter_property[0];

    /* Link the properties */
    update_content_element.num_of_properties = 1;
    update_content_element.content_property  = &update_prop[0];

    dp_prop = DP_DB_GetPropertyID(db_type, property_id);
    dp_data_type = DP_DB_GetSQLDataType(db_type, dp_prop) ;

    /* printf("dp_planner_prop =%d, dp_data_type =%d \n",dp_planner_prop,dp_data_type); */
    /* Depending on the type of the property , the return pointer needs to be assigned */
    if (( dp_data_type     == SQL_DATATYPE_INT  )||
            ( dp_data_type == SQL_DATATYPE_INTEGER )||
            (dp_data_type  == SQL_DATATYPE_BOOLEAN))
    {
        /* code */

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, dp_prop, *((XULONG *) val), prop_index);
    }
    else
    {
        if ( dp_data_type == SQL_DATATYPE_VARCHAR)
        {
            /* code */
            /* Assumption:The strings will be null terminated? */
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, dp_prop, val, strlen((char*)val), prop_index);
            /* Abort (__FILE__, __LINE__, "Set for an unhandled property %d", property_id); */
        }
    }

    /* Update the content with the list of properties */
    status = DP_DB_UpdateContent(db_type, &filter_content_element, &update_content_element, 1);

    Log (E_LEVEL_INFO, "Set DP_DB_UpdateContent  status = %x ", status );
    /* To update in PPVR - end */
    if (status != DP_API_STATUS_OK) {
        stat =  MSP_STATUS_ERR;
        Abort (__FILE__, __LINE__, "SetCatalogProperty failed for property %d with error %d ", property_id, status);
    }
    Log (E_LEVEL_INFO, "Set DP_DB_UpdateContent  stat = %x ", stat );
    return stat;
}
#endif

MSP_STATUS CMSPHelper::SetCatalogProperty (XPROGHANDLE progHandle,
                                           XCATALOG_PROP prop,
                                           PVOID value)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    XSTATUS status;
    UBYTE byVal;
    BOOL isCatLocked = FALSE;

	Log (E_LEVEL_INFO, "sabitha SetCatalogProperty %d,prop %d ",progHandle,prop);
	/* Sabitha : need to set the property first in the sqlite database */
    do {

        if (INVALID_PROG_HANDLE == progHandle) {

            stat = MSP_STATUS_INVALID_HANDLE;
            Abort (__FILE__, __LINE__, "Invalid prog handle %d", progHandle);
            break;
        }

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
        if (GetXinitCurrentMode() != XINIT_MODE_FULL_PVR)
        {
            break;
        }
#endif

        status = XCATALOG_Lock (m_catHandle);

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "XCATALOG_Lock fails with err %d for %d", status, m_catHandle);
            break;
        }

        isCatLocked = TRUE;

        switch (prop) {

            // Case of XULONG's
            case E_XCATALOG_PROP_PROGRAM_ID:
            case E_XCATALOG_PROP_START_TIME:
            case E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS:
            case E_XCATALOG_PROP_MSP_LIST_POSITION:
            case E_XCATALOG_PROP_BOOKING_CLIENT_ID:
            case E_XCATALOG_PROP_RECORD_REASON:
            case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:
            case E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER:
            case E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON:
            case E_XCATALOG_PROP_PROGRAM_SIZE_KB:
            case E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR:
            case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
            case E_XCATALOG_PROP_MSP_REORDER_STATUS:
#ifdef ENABLE_SYNC_AND_GO
            case E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS:
            case E_XCATALOG_PROP_TRANSCODE_ERROR_REASON:
#endif /* ENABLE_SYNC_AND_GO */
                status = XCATALOG_SetPropNumber (m_catHandle, progHandle, prop, *((XULONG *) value));
                break;

            // Case of XUCHAR's (We use an enum (int) for these properties)
            case E_XCATALOG_PROP_MSP_SESSION_STATE:
            case E_XCATALOG_PROP_MSP_SESSION_TYPE:
            case E_XCATALOG_PROP_MSP_SCHEDULE_REASON:
#ifdef ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP
            case E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT:
#endif /* ENABLE_PERSISTENT_RETRY_ATTEMPT_SUPP */

                byVal = *((int *) value);
                status = XCATALOG_SetPropNumber (m_catHandle, progHandle, prop, byVal);
                break;

            // Case of BOOL's
            case E_XCATALOG_PROP_STRATEGY_CIMP:
            case E_XCATALOG_PROP_IS_QUOTA_RESERVED:
            case E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED:
            case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:
            case E_XCATALOG_PROP_IS_FAILED:
            case E_XCATALOG_PROP_READY_FOR_PLAYBACK:

#ifdef ENABLE_REPG_SUPPORT
        /* CQ1490410 */
        case E_XCATALOG_PROP_IS_REPG_BOOKED_FOR_VIEWING:
        case E_XCATALOG_PROP_READY_FOR_PLAYBACK_NOTIFIED:
#endif /* ENABLE_REPG_SUPPORT */

                status = XCATALOG_SetPropBool (m_catHandle, progHandle, prop, *((XBOOL *) value));
                break;

            //Case of string's
            case E_XCATALOG_PROP_CONTENT_SRC_URL:

#ifdef ENABLE_OECM_DLD_SUPP
            case E_XCATALOG_PROP_CONTENT_OECM_URL:
#endif /*ENABLE_OECM_DLD_SUPP */

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
            case E_XCATALOG_PROP_DISK_LABEL:
#endif
                status = XCATALOG_SetPropString (m_catHandle, progHandle, prop, (XUCHAR *) value);
                break;

            default:
                stat = MSP_STATUS_ERR;
                Abort (__FILE__, __LINE__, "Unknown property %d", prop);
                break;
        }

        if (status != XSTATUS_OK) {

            stat =  MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "SetCatalogProperty failed for property %d with error %d for %d",
                   prop, status, progHandle);
            break;
        }

    } while (FALSE);

    if (isCatLocked)
        status = XCATALOG_Unlock (m_catHandle);

    return stat;
}


MSP_STATUS CMSPHelper::PostMSPEvent (MEDIA_SESSION_EVENT *pEvent,
                                          BOOL allocatePayloadMemory )
{
    char *pBuff;
    XSTATUS status;
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        if (pEvent->payload && (allocatePayloadMemory == TRUE)) {

            // Allocate the payload & perform memcpy
            pBuff = (char *) malloc (pEvent->payload_size);

            if (!pBuff) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            memcpy (pBuff, pEvent->payload, pEvent->payload_size);
            pEvent->payload = pBuff;
        }

        status = X_NDS_OS_Send_MessageEx (m_processHandle,
                                          (void *) pEvent,
                                          sizeof (MEDIA_SESSION_EVENT));

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_MESSAGING_ERROR;
            break;
        }


    } while (FALSE);

    return stat;
}

MSP_STATUS CMSPHelper::GetMSPEvent (MEDIA_SESSION_EVENT *pEvent)
{
    XSTATUS status;
    MSP_STATUS stat =  MSP_STATUS_OK;

    do {

        status = X_NDS_OS_Get_MessageEx (m_processHandle,
                                         (void *) pEvent,
                                         sizeof (MEDIA_SESSION_EVENT));

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_MESSAGING_ERROR;
            break;
        }

    } while (FALSE);

    return stat;
}

MSP_STATUS CMSPHelper::SetDiskPowerNeed (BOOL isPowerNeeded)
{
    MSP_STATUS status = MSP_STATUS_ERR;
    XBOOL power_stat;
    XSTATUS stat = XSTATUS_OK;

    do {

        stat = XDEVICEMAN_GetClientPowerNeed (m_devmanClientHandle,
                                              E_DEVICEMAN_DEVICE_ALL,
                                              &power_stat);

        if (stat != XSTATUS_OK)
            break;

        if (isPowerNeeded == (BOOL) power_stat) {

            status = MSP_STATUS_OK;
            break;
        }

        stat = XDEVICEMAN_SetClientPowerNeed (m_devmanClientHandle,
                                              E_DEVICEMAN_DEVICE_ALL,
                                              (XBOOL)isPowerNeeded);

        Log (E_LEVEL_INFO, "XDEVICEMAN_SetClientPowerNeed power %s with status %d ", (isPowerNeeded)?("ON"):("OFF"),status);

        if(stat != XSTATUS_OK)
            break;

        status = MSP_STATUS_OK;

    }while(FALSE);

    return status;
}

XCATALOG_CONFIRM_DELETION_STATUS CMSPHelper::CatalogConfirmDelete (XPROGRAM_ID progId)
{
    MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_EVENT mspEvent = {0};
    XCATALOG_CONFIRM_DELETION_STATUS stat = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
    MSP_STATUS retStat;

    do {
        /*
         * With EMD On, retrieve the property from the sqlite database
         */
        sessionType = (CMSPHelper::GetInstance ())->GetMediaSessionType(progId);
        if (sessionType == E_UNDEFINED_MEDIA_SESSION){
            stat = E_XCATALOG_CONFIRM_DELETION_STATUS_DONT_CARE;
            break;
        }
        retStat = (CMSPHelper::GetInstance ())->GetDPProperty (progId, E_XCATALOG_PROP_MSP_SESSION_STATE,
                                                                                     (void *) &sessionState);

        if (retStat){
            (CMSPHelper::GetInstance ())->Log (E_LEVEL_INFO, "Read EMD property failed: %d",retStat);
            break;
        }
        /*
         * In some cases (conflict scenarios), the session state may be undefined.
         * Booking not completed and consequently  session not created.
         */
        if ((E_SESSION_STATE_COMPLETED == sessionState) ||
            (E_SESSION_STATE_UNDEF == sessionState)) {
            stat = E_XCATALOG_CONFIRM_DELETION_STATUS_ALLOW;
            break;
        }

        mspEvent.event = E_MSP_EVENT_DELETE_CATALOG_ITEM;
        mspEvent.data = progId;
        mspEvent.payload = &sessionType;
        mspEvent.payload_size = sizeof (sessionType);

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
        stat = E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT;

        (CMSPHelper::GetInstance ())->Log (E_LEVEL_INFO, "CatalogConfirmDelete return_status: %d",stat);

    } while (FALSE);

    return stat;
}

#ifdef ENABLE_EMD

MEDIA_SESSION_TYPE CMSPHelper::GetMediaSessionType( XPROGRAM_ID prog_id)
{
    BOOL isDownloadEvent = FALSE;
    ULONG ip_event_type = 0;
    MSP_STATUS stat;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
#ifdef ENABLE_SYNC_AND_GO
    F_XBOOKING_TYPE bookingType = F_XBOOKING_TYPE_UNDEF;
#endif

    do {
        /* (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle, E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, (void *) (&isDownloadEvent )); */
        stat=GetDPProperty(prog_id, E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,(void*)(&isDownloadEvent));

        if ( (stat == MSP_STATUS_OK) && ( isDownloadEvent ) ) {

#ifdef FEATURE_VOD_DLD_SUPPORT
            stat = GetDPProperty(prog_id, E_XCATALOG_PROP_IP_EVT_TYPE, (void*)(&ip_event_type));
#endif
            if (ip_event_type != MSP_IP_EVENT_TYPE_ABR_VOD)
            {
                sessionType = E_CDL_MEDIA_SESSION;
            }
            else
            {
                 sessionType = E_ABR_VOD_DLD_MEDIA_SESSION;
             }
             break;
        }

#ifdef ENABLE_SYNC_AND_GO
        stat=GetDPProperty(prog_id,E_XCATALOG_PROP_BOOKING_TYPE,(void*)(&bookingType));

        if ( (stat == MSP_STATUS_OK) && (F_XBOOKING_TYPE_TRANSCODE & bookingType) ) {

            sessionType = E_TRANSCODE_MEDIA_SESSION;
            break;
        }
#endif /* ENABLE_SYNC_AND_GO */

    }while(FALSE);
    return sessionType;
}
#endif

MEDIA_SESSION_TYPE CMSPHelper::GetMediaSessionType(XPROGHANDLE progHandle)
{
    BOOL isDownloadEvent = FALSE;
    MEDIA_SESSION_TYPE sessionType = E_UNDEFINED_MEDIA_SESSION;
#ifdef ENABLE_SYNC_AND_GO
    F_XBOOKING_TYPE bookingType = F_XBOOKING_TYPE_UNDEF;
#endif

    do {
        (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                                          (void *) (&isDownloadEvent ));

        if(isDownloadEvent ) {

            sessionType = E_CDL_MEDIA_SESSION;
            break;
        }

#ifdef ENABLE_SYNC_AND_GO

        (CMSPHelper::GetInstance ())->GetCatalogProperty (progHandle,
                                                          E_XCATALOG_PROP_BOOKING_TYPE,
                                                          (void *) &bookingType);

        if(F_XBOOKING_TYPE_TRANSCODE & bookingType) {

            sessionType = E_TRANSCODE_MEDIA_SESSION;
            break;
        }
#endif /* ENABLE_SYNC_AND_GO */

    }while(FALSE);

    return sessionType;
}

#ifdef ENABLE_SYNC_AND_GO
MSP_STATUS CMSPHelper::InitUnifiedPlayer()
{
    STATUS player_status ;
    MSP_STATUS stat = MSP_STATUS_ERR;

    player_status = PLAYER_RegisterClient((UBYTE *)MSP_CLIENT_NAME,
                                          &(CMediaSessionEventMgr::PlayerNotifyFunc),
                                          0,
                                          (PLAYER_NOTIFY_EVENT_MASK)(PLAYER_NOTIFY_EVENT_STYPE_SIDELOAD | PLAYER_NOTIFY_EVENT_STYPE_FILE_TRANSFER),
                                          &m_playerClientHandle);

    if(PLAYER_STATUS_OK == player_status) {
        stat = MSP_STATUS_OK;
    }

    Log (E_LEVEL_INFO, "InitUnifiedPlayer status %d, player_client_handle = %x ", player_status, m_playerClientHandle);

    return stat;
}

MSP_STATUS CMSPHelper::CreateContentIdentifier (XPROGRAM_ID progId,
                                                UBYTE *contentIdentifier,
                                                ULONG contentIdentifierLen)
{

    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS status = OK;

    status = CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                         CU_CONTENT_TYPE_PVR,
                                         (void*)&progId,
                                         contentIdentifier,
                                         contentIdentifierLen);
    if (OK != status) {

        stat = MSP_STATUS_ERR;
        Log (E_LEVEL_INFO, "Content Identifier creation failed for progId : %d ", progId);
    }

    return stat;
}

MSP_STATUS CMSPHelper::GetProgId (XPROGRAM_ID *progId,
                                  UBYTE *contentIdentifier)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    STATUS status = ERROR;

    status = CU_GetContentReference (contentIdentifier,
                                     CU_GET_REF_TYPE_PROGRAM_ID,
                                     (void*)progId,
                                     sizeof (XPROGRAM_ID));

    if (OK != status) {

        stat  = MSP_STATUS_ERR;
        Log (E_LEVEL_INFO, "Get content reference failed for content_identifier %s", contentIdentifier);
    }

    return stat;
}

MSP_STATUS CMSPHelper::GetProgramSizeInKB (XPROGHANDLE progHandle,
                                           ULONG *programSize)
{
    XSTATUS status = XSTATUS_OK;
    MSP_STATUS stat = MSP_STATUS_OK;
    BOOL isCatLocked = FALSE;
    XCATHANDLE catHandle = INVALID_HANDLE_VALUE;

    do {

        catHandle = GetCatalogHandle();

        status = XCATALOG_Lock (catHandle);

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "XCATALOG_Lock fails with err %d for %d", status, m_catHandle);
            break;
        }

        isCatLocked = TRUE;

        status = XCATALOG_GetProgramSize (catHandle, progHandle, programSize);

        if (status != XSTATUS_OK) {

            stat = MSP_STATUS_ERR;
            Log (E_LEVEL_INFO,  " Get program size query failed !!!");
            break;
        }

        Log (E_LEVEL_INFO,  " GetProgramSizeInKB - programSize 0x%x !!!", *programSize);

    }while (FALSE);

    if (isCatLocked)
        status = XCATALOG_Unlock (catHandle);

    return stat;

}
#endif /* ENABLE_SYNC_AND_GO */

BOOL CMSPHelper::IsSessionComplete (XPROGRAM_ID program_id,
                                    MEDIA_SESSION_TYPE session_type)
{
	XDOWNLOAD_BOOKING_STATUS downloadStatus = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
	BOOL isSessionComplete = FALSE;
#ifdef ENABLE_SYNC_AND_GO
	XTRANSCODE_BOOKING_STATUS transcodeStatus = E_XTRANSCODE_BOOKING_STATUS_ILLEGAL;
#endif

	switch (session_type) {

		case E_UNDEFINED_MEDIA_SESSION:
			break;

                case E_ABR_VOD_DLD_MEDIA_SESSION:
		case E_CDL_MEDIA_SESSION:

			/* (CMSPHelper::GetInstance ())->GetCatalogProperty (prog_handle, */
			/*                                                   E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, */
			/*                                                   (void *) &downloadStatus); */

			(CMSPHelper::GetInstance ())->GetDPProperty (program_id,
					E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
					(void *) &downloadStatus);

			Log (E_LEVEL_INFO, "Download Booking Status %d", downloadStatus);

			if (E_XDOWNLOAD_BOOKING_STATUS_ENDED == downloadStatus) {

				sessionState = E_SESSION_STATE_COMPLETED;

				/* (CMSPHelper::GetInstance ())->SetCatalogProperty (prog_handle, */
				/* 		E_XCATALOG_PROP_MSP_SESSION_STATE, */
				/* 		(void *) &sessionState); */
				(CMSPHelper::GetInstance ())->SetDPProperty (program_id , E_XCATALOG_PROP_MSP_SESSION_STATE,
						(void *) &sessionState);
				isSessionComplete = TRUE;
			}
			break;

		case E_TRANSCODE_MEDIA_SESSION:

#ifdef ENABLE_SYNC_AND_GO
			(CMSPHelper::GetInstance ())->GetDPProperty (program_id,
					E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
					(void *) &transcodeStatus);

			Log (E_LEVEL_INFO, "Transcode Booking Status %d", transcodeStatus);

			if (E_XTRANSCODE_BOOKING_STATUS_ENDED == transcodeStatus) {

				sessionState = E_SESSION_STATE_COMPLETED;

				(CMSPHelper::GetInstance ())->SetDPProperty (program_id , E_XCATALOG_PROP_MSP_SESSION_STATE,
						(void *) &sessionState);

				isSessionComplete = TRUE;
			}
#endif /* ENABLE_SYNC_AND_GO */

			break;

		default:
			break;
	}

	return isSessionComplete;
}

BOOL CMSPHelper::IsSessionComplete (XPROGHANDLE prog_handle,
                                    MEDIA_SESSION_TYPE session_type)
{
    XDOWNLOAD_BOOKING_STATUS downloadStatus = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
    MEDIA_SESSION_STATE sessionState = E_SESSION_STATE_UNDEF;
    BOOL isSessionComplete = FALSE;
#ifdef ENABLE_SYNC_AND_GO
    XTRANSCODE_BOOKING_STATUS transcodeStatus = E_XTRANSCODE_BOOKING_STATUS_ILLEGAL;
#endif

    switch (session_type) {

        case E_UNDEFINED_MEDIA_SESSION:
            break;

        case E_CDL_MEDIA_SESSION:

            (CMSPHelper::GetInstance ())->GetCatalogProperty (prog_handle,
                                                              E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                              (void *) &downloadStatus);

            Log (E_LEVEL_INFO, "Download Booking Status %d", downloadStatus);

            if (E_XDOWNLOAD_BOOKING_STATUS_ENDED == downloadStatus) {

                sessionState = E_SESSION_STATE_COMPLETED;

                (CMSPHelper::GetInstance ())->SetCatalogProperty (prog_handle,
                                                                  E_XCATALOG_PROP_MSP_SESSION_STATE,
                                                                  (void *) &sessionState);
                isSessionComplete = TRUE;
            }
            break;

        case E_TRANSCODE_MEDIA_SESSION:
#ifdef ENABLE_SYNC_AND_GO
            (CMSPHelper::GetInstance ())->GetCatalogProperty (prog_handle,
                                                              E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                                              (void *) &transcodeStatus);

            Log (E_LEVEL_INFO, "Transcode Booking Status %d", transcodeStatus);

            if (E_XTRANSCODE_BOOKING_STATUS_ENDED == transcodeStatus) {

                sessionState = E_SESSION_STATE_COMPLETED;

                (CMSPHelper::GetInstance ())->SetCatalogProperty (prog_handle,
                                                                  E_XCATALOG_PROP_MSP_SESSION_STATE,
                                                                  (void *) &sessionState);

                isSessionComplete = TRUE;
            }
#endif /* ENABLE_SYNC_AND_GO */
            break;

        default:
            break;
    }

    return isSessionComplete;
}
