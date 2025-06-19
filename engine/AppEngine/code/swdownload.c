/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  swdownload.c                                        *
*  Author              :  Kalyanasundaram G                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with software download            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#include <string.h>
#include <stdio.h>

/* System common headers */
#include <time.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "pmm.h"
#include "clientdef.h"
#include "swdownload.h"

/*For Logger*/
#include "applog.h"

#if (defined _DEBUG || defined WIN32)
	#define EPGE_DBG(params) EPGE_SWDLD_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define NUM_OF_TUNE (2)
#define DEFAULT_HOME_TP_ID (0x14)
#define DT_SAT_DELIVERY_SYSTEM (0x43) /*Value should be as per DESCRIPTOR_TAGS*/
#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
ENG_HOMETP_TUNE_STATE f_hometp_tune_transition_state = HOMETP_TUNE_STATE_NONE;
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
static PL_DLD_CONFIRM_DOWNLOAD f_sw_dwld_info = {0};
static ENG_SW_DWLD_STATE f_sw_dwld_state = SW_DWLD_IDLE;
static TIMEUTIL_TIMER f_pending_action_timer = {0,NULL,NULL};
static SoftwareDownloadNotifyHandler NotifySoftwareDownloadEvent;
static SW_DWLD_BLOCK_ACTIVITY_MASK f_sw_dwld_blocking_activity = INVALID_ASYNC_ACTIVITY;
static SERVICE_REF *f_tune_srv_ref_list = NULL;

#define IS_SOFTWARE_DOWNLOAD_BLOCKED (f_sw_dwld_blocking_activity != INVALID_ASYNC_ACTIVITY)

static BOOLEAN IsProcessedEvent(void *payload);
static STATUS SoftwareDownloadStateHandler(ENG_SW_DWLD_STATE curr_state);
static void ResetSoftwareDownloadInfo(void);
static STATUS TimerProc(_in_ TIMEUTIL_TIMER *timer);
static STATUS Handle_SoftwareDownloadEvent(_in_ ULONG event, _in_ void* payload, _in_ BOOLEAN post_to_epg);
static STATUS InitiateSoftwareDownload(void);
#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
static STATUS GetHomeTsRef(TRANSPORT_REF *home_transport_ref);
static STATUS CreateHomeTPServiceList(SERVICE_REF *srv_ref_list, ULONG num_of_services);
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */

/******************************************************************************
 *  Function    : ENGAPISWDownloadSetSoftwareDownloadState
 *
 *  Description : To set the action associated for a existing software download.
 *
 *  Parameters  :   _in_ ULONG download_type - Download Type.
 *                                          (Immediate/Later/Recject)
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISWDownloadSetSoftwareDownloadState(_in_ ENG_SW_DWLD_STATE download_state)
{
    EPGE_ENTRY_DBG(("ENGAPISWDownloadInitiateSoftwareDownload"));
    SoftwareDownloadStateHandler(download_state);
    EPGE_DBG(("ENGAPISWDownloadSetSoftwareDownloadState state[%d]",
            download_state));
    EPGE_EXIT_DBG(("ENGAPISWDownloadInitiateSoftwareDownload"));

    return OK;
}

/******************************************************************************
 *  Function    : ENGAPISWDownloadGetPendingEventInfo
 *
 *  Description : To get the pending event information.
 *
 *  Parameters  : VOID
 *
 *                FALSE - If no pending action or incase of tuner is not available
 *                      for normal s/w download.
 ****************************************************************************/
STATUS ENGAPISWDownloadGetPendingEventInfo(_out_ SW_DWLD_MODE *download_type)
{
    STATUS status = OK;
    SW_DWLD_MODE sw_download_mode = 0;
    BOOLEAN dwld_window_available = FALSE;
    ENG_SW_DWLD_STATE next_state = SW_DWLD_EVT_NOTIFIED;

    EPGE_ENTRY_DBG(("ENGAPISWDownloadGetPendingEventInfo"));

    EPGE_DBG(("ENGAPISWDownloadGetPendingEventInfo @ start"));
    if (NULL == download_type)
   {
          EPGE_EXIT_DBG(("ENGAPISWDownloadGetPendingEventInfo"));
         return ERROR;
   }

    EPGE_DBG(("ENGAPISWDownloadGetPendingEventInfo: sw_download_state[%d]",
            f_sw_dwld_state));

    if (f_sw_dwld_state == SW_DWLD_ACTION_PENDING ||
        f_sw_dwld_state == SW_DWLD_EVT_BLOCKED)
    {
        sw_download_mode = f_sw_dwld_info.download_mode;
        *download_type = sw_download_mode;
        EPGE_DBG(("ENGAPISWDownloadGetPendingEventInfo: Type[%d]",
                sw_download_mode));

        if (sw_download_mode == SW_DWLD_NORMAL)
        {
            App_InDownloadWindow(&dwld_window_available);

            if (dwld_window_available == FALSE)
            {
                next_state = SW_DWLD_ACTION_PENDING;
            }
            EPGE_DBG(("ENGAPISWDownloadGetPendingEventInfo: window_status[%d] next_state[%d]",
                    dwld_window_available,
                    next_state));
        }
        status |= SoftwareDownloadStateHandler(next_state);
    }
    EPGE_DBG(("ENGAPISWDownloadGetPendingEventInfo: @ return status[%d]",
        status));
    EPGE_EXIT_DBG(("ENGAPISWDownloadGetPendingEventInfo"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPISWDownloadIsAnyPendingEventInfo
 *
 *  Description : To check whether any pending action is avaiable for software
 *                download.
 *
 *  Parameters  : VOID
 *
 *  Returns     : TRUE - If pending action is available.
 *                FALSE - If no pending action or incase of tuner is not available
 *                      for normal s/w download.
 ****************************************************************************/
BOOLEAN ENGAPISWDownloadIsAnyPendingEventInfo(void)
{
    BOOLEAN status = FALSE;
    SW_DWLD_MODE sw_download_mode = 0;
    BOOLEAN dwld_window_available = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISWDownloadIsAnyPendingEventInfo"));

    EPGE_DBG(("ENGAPISWDownloadIsAnyPendingEventInfo @ start"));

    if (f_sw_dwld_state == SW_DWLD_ACTION_PENDING ||
        f_sw_dwld_state == SW_DWLD_EVT_BLOCKED)
    {
        status = TRUE;
        sw_download_mode = f_sw_dwld_info.download_mode;
        EPGE_DBG(("ENGAPISWDownloadIsAnyPendingEventInfo: Type[%d]",
                sw_download_mode));

        if (sw_download_mode == SW_DWLD_NORMAL)
        {
            App_InDownloadWindow(&dwld_window_available);
            if (dwld_window_available == FALSE)
            {
                status = FALSE;
                SoftwareDownloadStateHandler(SW_DWLD_ACTION_PENDING);
            }
            EPGE_DBG(("ENGAPISWDownloadIsAnyPendingEventInfo: window_status[%d]",
                    dwld_window_available));
        }
    }
    EPGE_DBG(("ENGAPISWDownloadIsAnyPendingEventInfo: @ return status[%d]",
        status));
    EPGE_EXIT_DBG(("ENGAPISWDownloadIsAnyPendingEventInfo"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPISWDownloadRegisterSoftwareDownloadHandler
 *
 *  Description : To register the listener call back for software download
 *                  event notification.
 *
 *  Parameters  : Call back function pointer.
 *
 *  Returns     : VOID
 ****************************************************************************/
void ENGAPISWDownloadRegisterSoftwareDownloadHandler(_in_ SoftwareDownloadNotifyHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISystemRegisterSoftwareDownloadHandler"));
    NotifySoftwareDownloadEvent = handler;
    EPGE_DBG(("ENGAPISWDownloadRegisterSoftwareDownloadHandler fp[0x%x]",
            NotifySoftwareDownloadEvent));
    EPGE_EXIT_DBG(("ENGAPISystemRegisterSoftwareDownloadHandler"));
}

/******************************************************************************
 *  Function    : SWDOWNLOAD_EventHandler
 *
 *  Description : This handler to receive the software download event.
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                  _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS SWDOWNLOAD_EventHandler(_in_ ULONG event, _in_ void* payload)
{
	EPGE_ENTRY_DBG(("SWDOWNLOAD_EventHandler"));
	EPGE_DBG(("SWDOWNLOAD_EventHandler:Handle event = %x",event));

    if (event == EV_USER_CONFIRM_DOWNLOAD)
    {
        Handle_SoftwareDownloadEvent(event, payload, TRUE);
    }
#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
    else if (event == EV_FORCED_SOFTWARE_DOWNLOAD)
    {
        f_hometp_tune_transition_state = HOMETP_TUNE_STATE_STOP_PVR;
        SWDOWNLOAD_SoftwareDownLoadPreProcessing();
    }
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
    EPGE_EXIT_DBG(("SWDOWNLOAD_EventHandler"));
    return OK;
}

STATUS SWDOWNLOAD_PropagateEvent(_in_ ULONG event, _in_ void* payload)
{
    EPGE_ENTRY_DBG(("SWDOWNLOAD_PropagateEvent"));
    EPGE_DBG(("SWDOWNLOAD_PropagateEvent:Handle event = %x", event));
	Handle_SoftwareDownloadEvent(event, payload, FALSE);
    EPGE_EXIT_DBG(("SWDOWNLOAD_PropagateEvent"));
	return OK;
}

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD

ENG_HOMETP_TUNE_STATE SWDOWNLOAD_GetHomeTpTuneState(void)
{
    return f_hometp_tune_transition_state;
}

void SWDOWNLOAD_SoftwareDownLoadPreProcessing(void)
{
    STATUS status = OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG  diskSize    = 0;
    XPVR_ENABLED_INFO enable_info = {0};
    ULONG num_of_services = NUM_OF_TUNE;

    if (NULL == f_tune_srv_ref_list)
    {
        f_tune_srv_ref_list = (SERVICE_REF*)APIMalloc((size_t)(num_of_services * sizeof (SERVICE_REF)));

        if (NULL != f_tune_srv_ref_list)
        {
            status = CreateHomeTPServiceList(f_tune_srv_ref_list, num_of_services);
            if (OK != status)
            {
                APIFree(f_tune_srv_ref_list);
            }
        }
    }

    if ((NULL != f_tune_srv_ref_list) && (HOMETP_TUNE_STATE_STOP_PVR == f_hometp_tune_transition_state))
    {
        EPGE_DBG(("SWDOWNLOAD_SoftwareDownLoadPreProcessing STREAMSTATE_EnablePVR"));

        enable_info.enabled_type = XPVR_ENABLED_TYPE_RECORD_PLAY;
        enable_info.enable_reason = E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;

        if (XUTIL_DiskSizeInKB(&diskSize) != XSTATUS_NOT_AVAILABLE)
        {
            xstatus = STREAMSTATE_EnablePVR(XFALSE, &enable_info);
            f_hometp_tune_transition_state = HOMETP_TUNE_STATE_FIRST_TUNE;
        }
    }
    else if (HOMETP_TUNE_STATE_FIRST_TUNE == f_hometp_tune_transition_state)
    {
        status = ENGAPISystemSetMuteState(TRUE, FALSE);
        status |= ENGAPISystemEnableVideoPlane(FALSE);
        EPGE_DBG(("SWDOWNLOAD_SoftwareDownLoadPreProcessing ENGAPISystemEnableVideoPlane status = %d",status));

        xstatus = STREAMSTATE_HandleTune(&(f_tune_srv_ref_list[0]));
        f_hometp_tune_transition_state = HOMETP_TUNE_STATE_SECOND_TUNE;
    }
    else if (HOMETP_TUNE_STATE_SECOND_TUNE == f_hometp_tune_transition_state)
    {
        xstatus = STREAMSTATE_HandleTune(&(f_tune_srv_ref_list[1]));
        f_hometp_tune_transition_state = HOMETP_TUNE_STATE_NONE;

        if (NULL != f_tune_srv_ref_list)
        {
            APIFree(f_tune_srv_ref_list);
        }
    }
    EPGE_DBG(("SWDOWNLOAD_SoftwareDownLoadPreProcessing xstatus = %d",xstatus));
}
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
static STATUS Handle_SoftwareDownloadEvent(_in_ ULONG event, _in_ void* payload, _in_ BOOLEAN post_to_epg)
{

    BOOLEAN notify = TRUE;
    BOOLEAN dwld_window_available = FALSE;
    ENG_SW_DWLD_STATE next_state = SW_DWLD_EVT_NOTIFIED;
    BOOLEAN is_user_action_req = FALSE;
    SW_DWLD_MODE sw_download_mode = 0;

    EPGE_ENTRY_DBG(("Handle_SoftwareDownloadEvent"));

    EPGE_DBG(("Handle_SoftwareDownloadEvent:Handle event = %x",event));

    if (IsProcessedEvent(payload) == FALSE)
        {
        if (f_sw_dwld_state != SW_DWLD_IDLE)
        {
            EPGE_DBG(("Handle_SoftwareDownloadEvent:<Event overwrite> state[%d]",
                    f_sw_dwld_state));
            ResetSoftwareDownloadInfo();
        }

        memcpy((void*)&f_sw_dwld_info, payload,
                (size_t)sizeof(PL_DLD_CONFIRM_DOWNLOAD));
        EPGE_DBG(("Handle_SoftwareDownloadEvent: Mode[%d]",
                f_sw_dwld_info.download_mode));

        sw_download_mode = f_sw_dwld_info.download_mode;
        is_user_action_req = CLIENT_IsUserConfirmedSoftwareDownloadEnabled();
        EPGE_DBG(("Handle_SoftwareDownloadEvent: Mode[%d] is_user_action_req[%d]",
                sw_download_mode, is_user_action_req));

        if ((TRUE == is_user_action_req) && (NULL != NotifySoftwareDownloadEvent)
            && (TRUE == post_to_epg))
        {
            if (SW_DWLD_NORMAL == sw_download_mode)
            {
                App_InDownloadWindow(&dwld_window_available);
                EPGE_DBG(("Handle_SoftwareDownloadEvent:App_InDownloadWindow[%d]",
                        dwld_window_available));
                if(dwld_window_available != TRUE)
                {
                    notify = FALSE;
                    next_state = SW_DWLD_ACTION_PENDING;
                }
                EPGE_DBG(("Handle_SoftwareDownloadEvent: Tuner state[%d]",
                        dwld_window_available));
            }

            if (notify == TRUE)
            {
                NotifySoftwareDownloadEvent(sw_download_mode);
            }

        }
        else
        {
            /* A software download is available and handler not registered.
             * 1. if user confirmation is must, need to wait for user action .
             * 2. if user action not required, proceed to next state
             */

            if (is_user_action_req == TRUE)
            {
                next_state = SW_DWLD_EVT_BLOCKED;
            }
            else
            {
                if (sw_download_mode == SW_DWLD_FORCED)
                    next_state = SW_DWLD_IMMEDIATE;
                else
                    next_state = SW_DWLD_LATER;
            }
        }
        SoftwareDownloadStateHandler(next_state);
    }
    else
    {
        EPGE_DBG(("Handle_SoftwareDownloadEvent: <Alread processed Event>"));
    }

    EPGE_EXIT_DBG(("Handle_SoftwareDownloadEvent"));

    return OK;
}

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
static STATUS GetHomeTsRef(TRANSPORT_REF *home_transport_ref)
{
    USHORT default_entry_point_index;
    DELIVERY_DESC delivery_desc = {0};
    STATUS ret = NOT_OK;
    SERVICE_REF serv_ref = {0};
    BOOLEAN match_found = FALSE;

    default_entry_point_index = CLIENT_DefaultStartupEntryPointIndex();
    delivery_desc.tag = CLIENT_EntryPointType ();

    ret = CLIENT_getDefaultTuningData(default_entry_point_index, &delivery_desc);

    if(OK == ret)
    {
        delivery_desc.tag = DT_SAT_DELIVERY_SYSTEM;
        match_found = APIGetServiceRefForMatchingDeliveryDescr(&delivery_desc,&serv_ref);
        if(TRUE == match_found)
        {
            home_transport_ref->transport_stream_id = serv_ref.transport_stream_id;
            home_transport_ref->original_network_id = serv_ref.original_network_id;
            EPGE_DBG(("GetHomeTsRef Home Ts idd: %d, Default Home network id: %d from NIT",home_transport_ref->transport_stream_id,home_transport_ref->original_network_id ));
         }
         else
         {
            /* Fallback case, Use default values */
            home_transport_ref->transport_stream_id = DEFAULT_HOME_TP_ID;
            home_transport_ref->original_network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
            EPGE_DBG(("GetHomeTsRef Home Ts is not Found in NIT ACTUAL, using default values"));
         }
    }

    return ret;
}

static STATUS CreateHomeTPServiceList(SERVICE_REF *srv_ref_list, ULONG num_of_services)
{
    STATUS status = ERROR;
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};

    if ((srv_ref_list != NULL) && (num_of_services > 0))
    {
        status = GetHomeTsRef(&epg_serv_filter.match_transport_ref);
        if (OK == status)
        {
            epg_serv_filter.filter_mask = DVB_SERVICE_FILTER_MASK_HOME_TRANSPONDER_SERVICE;
            status = DVBSIM_GetServiceRefList(&epg_serv_filter, srv_ref_list, &num_of_services);
        }
    }

    EPGE_DBG(("CreateHomeTPServiceList status = %d, num_of_services = %d",status, num_of_services));
    return status;
}
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
/******************************************************************************
 *  Function    : SWDOWNLOAD_StandbyModeHanlder
 *
 *  Description : Standby mode handler.
 *
 *  Parameters  : VOID
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS SWDOWNLOAD_StandbyModeHanlder(OPERATING_MODES mode)
{
    USHORT payload = 0;

    EPGE_DBG(("SWDOWNLOAD_StandbyModeHanlder @ start"));

    if (mode == STANDBY_MODE)
    {
        if (f_sw_dwld_state == SW_DWLD_ACTION_PENDING)
        {
            TIMEUTIL_ClearTimer(&f_pending_action_timer);
            EPGE_DBG(("SWDOWNLOAD_StandbyModeHanlder <clear timer>"));
        }
    }
    else
    {
        if (f_sw_dwld_state == SW_DWLD_REJECT)
        {
            payload = 0;
            APIUpdateSoftwareDownloadInfo(SW_DWLD_CLEAR_ALL_CACHED_INFO,&payload);
            ResetSoftwareDownloadInfo();
            EPGE_DBG(("SWDOWNLOAD_StandbyModeHanlder"));
        }
    }
    return OK;
}

/******************************************************************************
 *  Function    : SWDOWNLOAD_GetSoftwareDownloadSchedule
 *
 *  Description : To get the software download schedule information.
 *
 *  Parameters  :   _in_ ULONG download_type - Download Type.
 *                                          (Immediate/Later/Recject)
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS SWDOWNLOAD_GetSoftwareDownloadScheduleInfo(_out_ ULONG *time_to_start,
        _out_ BOOLEAN *is_scheduled)
{
    BOOLEAN dwld_window_available = FALSE;
    NDS_TIME nds_time = {0};
    ULONG start_time = 0;
    ULONG ansi_time = 0;

    EPGE_DBG(("SWDOWNLOAD_GetSoftwareDownloadSchedule @ start"));
    if (NULL == is_scheduled || NULL == time_to_start)
        return ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (FALSE == CLIENT_IsSoftwareDownloadNotificationReq())
    {
        EPGE_DBG(("Call APIGetSoftwareDownloadScheduleInfo"));
        APIGetSoftwareDownloadScheduleInfo(time_to_start, is_scheduled);
    }
    else
#endif /* FEATURE_OPEN_APP_SUPPORT */
    {
        *is_scheduled = FALSE;
        *time_to_start = 0;

        if (f_sw_dwld_state == SW_DWLD_LATER)
        {
            *is_scheduled = TRUE;
            App_InDownloadWindow(&dwld_window_available);
            EPGE_DBG(("SWDOWNLOAD_GetSoftwareDownloadSchedule App_InDownloadWindow[%d]",
                dwld_window_available));

            if (dwld_window_available == FALSE)
            {
                ENGAPIAppBaseGetCurrentUTCTimeAsLong(&start_time);
                App_NextDownloadWindow(&nds_time);
                APINdsTimeToAnsiTimeType(&nds_time, &ansi_time);
                *time_to_start =(ansi_time > start_time) ? (ansi_time - start_time) : 0;
            }
        }
    }

    EPGE_DBG(("SWDOWNLOAD_GetSoftwareDownloadSchedule @ return IsSchedule[%d] seconds[%d]",
        *is_scheduled, *time_to_start));
    return OK;
}


void SWDOWNLOAD_BlockDwld(_in_ SW_DWLD_BLOCK_ACTIVITY_MASK activity_mask)
{
    f_sw_dwld_blocking_activity |= activity_mask;

    EPGE_DBG(("SWDOWNLOAD_BlockDwld:activity that blocked [0x%x]activities "
        "blocking dwld[0x%x]", activity_mask, f_sw_dwld_blocking_activity));
}

void SWDOWNLOAD_UnBlockDwld(_in_ SW_DWLD_BLOCK_ACTIVITY_MASK activity_mask)
{
    f_sw_dwld_blocking_activity &= (~activity_mask);
    EPGE_DBG(("SWDOWNLOAD_UnBlockDwld:activity that unblocked [0x%x]activities "
        "blocking dwld[0x%x]", activity_mask, f_sw_dwld_blocking_activity));

    if ((f_sw_dwld_blocking_activity == INVALID_ASYNC_ACTIVITY) &&
        (f_sw_dwld_state == SW_DWLD_IMMEDIATE))
    {
        InitiateSoftwareDownload();
    }
}

/* software download state machine */
static STATUS SoftwareDownloadStateHandler(ENG_SW_DWLD_STATE curr_state)
{
	BOOLEAN dwld_window_available = FALSE;
	STATUS status 	= OK;
	ULONG ansi_time = 0;
	ULONG cur_time 	= 0;
	LONG time_diff = 0;

	NDS_TIME nds_time = {0};

    EPGE_DBG(("SoftwareDownloadStateHandler: state[%d]",
		curr_state));

    switch (curr_state)
    {
	case SW_DWLD_IMMEDIATE:
		EPGE_DBG(("SoftwareDownloadStateHandler: SW_DWLD_IMMEDIATE"));
		f_sw_dwld_state = curr_state;
            if (!IS_SOFTWARE_DOWNLOAD_BLOCKED)
                status = InitiateSoftwareDownload();
		break;

	case SW_DWLD_ACTION_PENDING:
		EPGE_DBG(("SoftwareDownloadStateHandler:SW_DWLD_ACTION_PENDING"));
		f_sw_dwld_state = curr_state;

		if (NULL != NotifySoftwareDownloadEvent)
		{
			status = App_InDownloadWindow(&dwld_window_available);
			EPGE_DBG(("SoftwareDownloadStateHandler: App_InDownloadWindow window_status[%d]",
				dwld_window_available));

			if (dwld_window_available == FALSE)
			{
				status = App_NextDownloadWindow(&nds_time);
				APINdsTimeToAnsiTimeType(&nds_time, &ansi_time);
				EPGE_DBG(("SoftwareDownloadStateHandler: wait_dur[%d]",
					ansi_time));

				if (status == OK)
				{
					ENGAPIAppBaseGetCurrentUTCTimeAsLong(&cur_time);
					time_diff = (LONG)ansi_time - (LONG)cur_time ;
					if (time_diff >= 0)
					{
						f_pending_action_timer.delay        = (ULONG)time_diff;
						f_pending_action_timer.timer_proc   = TimerProc;
						status = TIMEUTIL_SetTimer(&f_pending_action_timer);
						EPGE_DBG(("SoftwareDownloadStateHandler: timer_status[%d]",
							status));
					}
				}
				else
				{
					status = ERROR;
					EPGE_DBG(("SoftwareDownloadStateHandler:"
						"ENGAPIXtvEimGetNextAvailableTunerSlot return ERROR"));
				}
			}
			else
			{
				EPGE_DBG(("SoftwareDownloadStateHandler: <Self Post>"));
				APISendSelfEvent(EV_USER_CONFIRM_DOWNLOAD, &f_sw_dwld_info, sizeof(PL_DLD_CONFIRM_DOWNLOAD));
				ResetSoftwareDownloadInfo();
			}
		}
		break;

	case SW_DWLD_IDLE:
	case SW_DWLD_REJECT:
	case SW_DWLD_EVT_NOTIFIED:
	case SW_DWLD_INITIATED:
	case SW_DWLD_EVT_BLOCKED:
		EPGE_DBG(("SoftwareDownloadStateHandler:SW_DWLD_INITIATED"
			"/SW_DWLD_IDLE/SW_DWLD_REJECT/SW_DWLD_EVT_NOTIFIED/SW_DWLD_EVT_BLOCKED"));
		f_sw_dwld_state = curr_state;
		break;
        case SW_DWLD_LATER:
            f_sw_dwld_state = curr_state;
            EPGE_DBG(("SoftwareDownloadStateHandler:SW_DWLD_LATER"));
            /*Incase user action is not required for s/w download, trigger checking
            * standby activities from here, where this download notification will be handled*/
            if (FALSE == CLIENT_IsUserConfirmedSoftwareDownloadEnabled())
            {
                PMM_TriggerJobCheck(JOB_ID_SW_DWLD);
            }
            break;
	default:
		status = ERROR;
		EPGE_DBG(("SoftwareDownloadStateHandler: Invalid state"));
    }
    return status;
}

/* check this payload is already processed/not */
static BOOLEAN IsProcessedEvent(void *payload)
{
    PL_DLD_CONFIRM_DOWNLOAD sw_dld_payload = {0};
    BOOLEAN flag = FALSE;

    sw_dld_payload = *((PL_DLD_CONFIRM_DOWNLOAD*)payload);

    EPGE_DBG(("IsProcessedEvent: Version[%d:%d] Type[%d:%d] Mode[%d:%d]",
            f_sw_dwld_info.new_version,
            sw_dld_payload.new_version,
            f_sw_dwld_info.download_type,
            sw_dld_payload.download_type,
            f_sw_dwld_info.download_mode,
            sw_dld_payload.download_mode));

    if (f_sw_dwld_info.new_version == sw_dld_payload.new_version &&
        f_sw_dwld_info.download_type == sw_dld_payload.download_type &&
        f_sw_dwld_info.download_mode == sw_dld_payload.download_mode)
    {
        flag = TRUE;
    }
    return flag;
}

static void ResetSoftwareDownloadInfo(void)
{
    EPGE_DBG(("ResetSoftwareDownloadInfo @ start"));
    if (f_sw_dwld_state == SW_DWLD_ACTION_PENDING)
    {
        TIMEUTIL_ClearTimer(&f_pending_action_timer);
    }
    memset((void*)&f_sw_dwld_info,0x00,(size_t)sizeof(PL_DLD_CONFIRM_DOWNLOAD));
    f_sw_dwld_state = SW_DWLD_IDLE;
}

static STATUS TimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    EPGE_DBG(("SoftwareDownloadStateHandler:TimerProc"));
    SoftwareDownloadStateHandler(f_sw_dwld_state);
    return OK;
}

void SWDOWNLOAD_TriggerLastSoftwareDownloadStatus(void)
{
    SW_DWLD_MODE sw_download_mode = 0;
    BOOLEAN dwld_window_available = FALSE;
    ENG_SW_DWLD_STATE next_state = SW_DWLD_EVT_NOTIFIED;
    BOOLEAN notify = TRUE;

    EPGE_DBG(("SWDOWNLOAD_TriggerLastSoftwareDownloadStatus"));

    if (NULL != NotifySoftwareDownloadEvent)
    {
        if (f_sw_dwld_state == SW_DWLD_ACTION_PENDING ||
            f_sw_dwld_state == SW_DWLD_EVT_BLOCKED)
        {
            sw_download_mode = f_sw_dwld_info.download_mode;
            EPGE_DBG(("SWDOWNLOAD_TriggerLastSoftwareDownloadStatus: Type[%d]",
                    sw_download_mode));

            if (sw_download_mode == SW_DWLD_NORMAL)
            {
                App_InDownloadWindow(&dwld_window_available);

                if (dwld_window_available == FALSE)
                {
                    next_state = SW_DWLD_ACTION_PENDING;
                    notify = FALSE;
                }
                EPGE_DBG(("SWDOWNLOAD_TriggerLastSoftwareDownloadStatus: window_status[%d] next_state[%d]",
                        dwld_window_available,
                        next_state));
            }

            if (TRUE == notify)
            {
                EPGE_DBG(("SoftwareDownloadStateHandler: <Notified>"));
                NotifySoftwareDownloadEvent(f_sw_dwld_info.download_mode);
            }
            SoftwareDownloadStateHandler(next_state);
        }
    }
}

/*To initiate the software download.*/
static STATUS InitiateSoftwareDownload(void)
{
    STATUS status = OK;
    SW_DWLD_TYPE dwldtype = 0;
    USHORT sw_dwld_version = 0;

    EPGE_DBG(("InitiateSoftwareDownload @ start"));
    dwldtype = f_sw_dwld_info.download_type;
    sw_dwld_version = f_sw_dwld_info.new_version;
    EPGE_DBG(("InitiateSoftwareDownload type[%d] version[%d]",
            dwldtype, sw_dwld_version));

    status = APIInitiateManualDownload(dwldtype,sw_dwld_version);
    SoftwareDownloadStateHandler(SW_DWLD_INITIATED);
    EPGE_DBG(("InitiateSoftwareDownload: APIInitiateManualDownload status[%d]",
            status));

    return status;
}


