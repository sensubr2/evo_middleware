/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  CRID Resolver Database Search task
*  File Name           :  crstask.c
*  Author              :  Marjorie Jones
*  Originated          :  22/03/40
*
*  Description         :  Main entry point for CRID Resolver database search task
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:15:00  $
*
******************************************************************************/

#if !defined (ENABLE_MHSI_SUPPORT)

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "rtc.h"
#include "tv_core.h"
#include "xpush_types.h"
#include "coretask.h"
#include "cmi_cmm.h"        /* Compact memory manager */
#include "coredbg.h"
#include "enqutils.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"

/* Intramodule includes */
#include "crcommon.h"
#include "crsevent.h"
#include "crsmain.h"
#include "crievent.h"
#include "cridsrs.h"

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
#include <string.h>
#include "device.h"
#include "apisvm.h"
#include "cal_sienq.h"
#include "mem_obj.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "cal_common.h"
#endif
#include "sems.h"

/*******************************************************************************
    LOCAL MACROS
*******************************************************************************/
#define THIS_TASK                       (CRS_TASK)  /* This task id */

/* Some useful numbers in case I can't set am application timer */
#define MAX_ATTEMPTS_TO_SET_TIMER      (100)
/* Time to sleep after each failed attempt to set timer. Units are
   OSTimeDly units (1 unit = 10ms) */
#define TIMER_RETRY_SLEEP_TIME  (100)   /* wait 1 second before trying again */

/* Below define added for IPPVR Series Link */
#ifndef MAX_OOB_SERIES_GROUP_MEMBERS
#define MAX_OOB_SERIES_GROUP_MEMBERS               (40)
#endif

/*******************************************************************************
    LOCAL DATA
*******************************************************************************/
OS_EVENT *             CRS_EV_QUEUE;                      /* Event queue for this task */

static ULONG            startup_timer = 0;                 /* Initialisation completed timer */
static ULONG            search_timer = 0;                  /* Periodic search timer */

/*******************************************************************************
    LOCAL FUNCTION PROTOTYPES
*******************************************************************************/
PRVFUNC void InitSearchTask(void);
PRVFUNC STATUS SetStartupTimer (ULONG delay);
PRVFUNC STATUS SetSearchTimer (ULONG delay);
PRVFUNC ULONG GetSearchTimer (void);
PRVFUNC STATUS ClearSearchTimer (void);

#ifndef ENABLE_EMD_SUPPORT
#ifdef ENABLE_OOB_SUPPORT
static STATUS FrameOOBGroupMembersRequest(CR_SEARCH_ID search_tag, OOB_INFO_REQ *p_oob_info_req);
static STATUS SendOIGSIGroupMembersRequest(CR_SEARCH_ID search_tag);
#endif

#ifdef IP_CMDC_SI_CLIENT
static STATUS SendCMDCGroupMemberRequest (CR_SEARCH_ID search_tag);
static STATUS ProceedGroupMemberRequest(MEMORY_OBJECT *memory_object, SRS_REQUEST_ITEM  *request_item, CR_SEARCH_ID search_tag );
static void UpdateCrEventdata(CR_EVENT_DATA *cr_event_data, CAL_CR_EVENT_DATA *cal_cr_event_data);
static  void ReportEventMatches(BOOLEAN report_match);
#endif
#endif

/*******************************************************************************
    EXTERNALLY VISIBLE FUNCTIONS
*******************************************************************************/

/******************************************************************************
 *
 *  Function Name : EventCRSearchTask
 *  Description   : CRID Resolver Search Task.
 *
 *  Parameters    : data
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/

PUBFUNC void EventCRSearchTask(void *data)
{
    OSMsg           *msg;
    UBYTE            err;
    ULONG           event;
    void *            payload;
    NDS_TIME      dont_care_time;
    ULONG           ticks_to_next_search;
#if (defined (ENABLE_OOB_SUPPORT) || defined (IP_CMDC_SI_CLIENT)) && !defined (ENABLE_EMD_SUPPORT)
    STATUS         status = NOT_OK;
#endif

    /* Wait for the task synchronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    /* Initialise CRID Resolver Search task */
    InitSearchTask();

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    /* Enter an endless loop */
    for (;;)
    {

        /* Wait to extract an event from the queue */
        /* Wait indefinitely if required */
        msg = OSQPend(CRS_EV_QUEUE, OS_NO_TIMEOUT, &err);

        /* Ignore any failures */
     if( err != OS_NO_ERR ) continue;

        /* Read event and payload */
        event = msg->msg_ev;
        payload = msg->msg_pl;

        /* Look for event handler for this event */
        switch (event)
        {

        case CR_S_EV_CHECK_STARTUP:

            /* Check whether we can start yet. As well as fast boot, we are waiting on
               (i) the persistant finds task to start, (ii) the time object
               to arrive so we can query the current time successfully. These
               should have happened by now, but check anyway. */
            if (GetUtcNdsCurrentTime (&dont_care_time) == OK)
            {
                /* Initialise the service routines (this initialisation needs
                   to be able to get the current time accurately, so it can't be
                   done until we know we have got the time) */
                CrsMainInitialise (&ticks_to_next_search);

                /* Let CRID resolver interface task know we are ready to start now */
                CriSearchInitialised (CRS_TASK);

                /* Set Timer to start periodic searches */
                SetSearchTimer (ticks_to_next_search);
            }
            else
            {
                /* Not ready yet, so wait and try again later */
                SetStartupTimer (STARTUP_CHECK_DELAY);
            }

            break;

        case CR_S_EV_IMMEDIATE_SEARCH:
#ifndef ENABLE_EMD_SUPPORT
#ifdef ENABLE_OOB_SUPPORT
            if(INVALID_SEARCH_TAG != ((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id)
            {
                status = SendOIGSIGroupMembersRequest(((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id);
            }
            else
            {
                status = NOT_OK;
            }
            /*if OIG Send request fails,or if this event is posted internally by core
            when there is EIT update then fall back to CrsActionImmediateSearch –
            to find the near schedule events*/

            if(status != OK)
#elif defined(IP_CMDC_SI_CLIENT)
            /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
            if(INVALID_SEARCH_TAG != ((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id)
            {
                status = SendCMDCGroupMemberRequest(((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id);
            }
            else
            {
                status = NOT_OK;
            }

            if (status != OK)
#endif
#endif
            {

                /* Do immediate search for search id specified in payload */
                /* Note that for performance reasons, the implementation of the
                   immediate search hijacks the next quick seach, carrying out as
                   many searches as it can in a search slice, then schedules
                   another (quick) search slice if necessary */

                ticks_to_next_search = GetSearchTimer ();
                CrsActionImmediateSearch (((CR_S_PL_IMMEDIATE_SEARCH *)payload)->search_id,
                                       &ticks_to_next_search);

                if (0 != ticks_to_next_search)
                {
                    /* Didn't manage to complete immediate search in timeframe available,
                       so use periodic search mechanism to schedule next slice at
                       time requested by action routine. Firstly, we need to stop
                       the timer which is presently running */
                    ClearSearchTimer ();
                    SetSearchTimer (ticks_to_next_search);
                }
            }

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CR_S_EV_IMMEDIATE_SEARCH","Posting to CRI TASK"));
            if (OS_NO_ERR != OSQEasyPost(NULL,
                                            0,
                                            CRI_EV_QUEUE,
                                            OSGetTaskID(),
                                            CRI_TASK,
                                            CRI_EV_NEXT_EVENT))
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "EventCRSearchTask","OSQ Easy Post Failed"));
            }
#endif

            break;

        case CR_S_EV_REMOVE_SEARCH:

            /* Remove all references to search for search id specified in payload */
            CrsActionRemoveSearch (((CR_S_PL_REMOVE_SEARCH *)payload)->search_id);

            break;

        case CR_S_EV_PERIODIC_SEARCH:
#ifndef XPUSH_USED /*Periodic Search for Push Should hapen even if the Size is zero*/
         if(CridSRSsize() > 0)
#endif
             /* Action periodic search */
             CrsActionPeriodicSearch (&ticks_to_next_search);

            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "Timer %d Set for:%d ticks", search_timer,ticks_to_next_search));

            /* Set timer for next search/search slice according to the value requested by
               the action routine. If ticks_to_next_search is zero, then this periodic
               search has failed (because the database is unavailable) and another message
               to try again will have already been posted, so don't set the timer. */
            if (0 != ticks_to_next_search)
            {
                /* Due to context switch Old timer may still be running, so clear it before we set new one */
                ClearSearchTimer();

                SetSearchTimer (ticks_to_next_search);
            }

            break;

#ifdef DBMAN_SEMS_DECOUPLE
        case CR_S_EV_SEMS_EITSC_COMPLETE:
            SEMS_Notify_EIT_SC_Subtable_Complete((TID_EXTENSIONS*)payload);
            break;
#endif /* DBMAN_SEMS_DECOUPLE */


        case CR_S_EV_SEMS_EITSC_TIMEOUT:
        {
            /* this event is not expected here */
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EventCRSearchTask", "WARNING!!! check if MH.SI is to be enabled"));
        }
        break;

        default:

            /* This is not what we expect! */
            break;
        }

        /* Free the messagebuffer if there is a message */
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }
}

#ifdef ENABLE_OOB_SUPPORT

/********************************************************************************
 *
 *  Function Name : FrameOOBGroupMembersRequest
 *
 *  Description   : This function finds the crid id and crid type based on
 *                  search_tag and prepares the oig group member request structure
 *                  to send group/series request to OIG server
 *
 *  Parameters    : i/p - CR_SEARCH_ID search_tag
 *                  i/o - OOB_INFO_REQ *p_oob_info_req
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 ********************************************************************************/

STATUS FrameOOBGroupMembersRequest(CR_SEARCH_ID search_tag, OOB_INFO_REQ *p_oob_info_req)
{
    SRS_REQUEST_ITEM  request_item;
    STATUS status = NOT_OK;

    status = CridSRSfind(search_tag, &request_item);

    if(OK == status)
    {
        p_oob_info_req->synch = TRUE;
        p_oob_info_req->oob_server_type = OOB_SERVER_TYPE_OIG;
        p_oob_info_req->info_req.oig_info_req.oig_version = OIG2;
        p_oob_info_req->oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

        p_oob_info_req->info_req.oig_info_req.oig_api = OIG_SI_API_GET_GROUP_MEMBERS;

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.flags = OOB_EI_NO_LOCATOR_FLAG | OOB_EI_SORT_BY_ORDER_NUM |
                                                                                    (UBYTE)(OOB_EI_GL_INCLUDE_CURRENT << SHIFT_2BITS) | LOWER_3_BITS;
        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.count = MAX_OOB_SERIES_GROUP_MEMBERS;
        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.skip_count = 0; /* Dont Skip */

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.language.lang[0] =
                                (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.language.lang[1] =
                                (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.language.lang[2] =
                                (UBYTE) (g_preferred_storage.language & 0x000000FF);

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.group_id = (ULONG)request_item.crid_id;
        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.group_type = (UBYTE)request_item.type;

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.filter_bouquet_id = DBM_GetBouquetId();

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.loc_program_id = 0; /*Not reqd*/

        GetUtcNdsCurrentTime(&p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.start_date_time);

        /*Service Reference passed as 0 (invalid) , so that we get events from all the services*/
        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.service_ref.original_network_id = 0; /* '0' means any Network */
        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.service_ref.transport_stream_id = 0; /* '0' means any TS */
        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.service_ref.service_id = 0; /* '0' means any Service */

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.currency_id = 0; /* Default Value*/

        p_oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.private_data_length = 0;
    }
    return status;
}

/********************************************************************************
 *
 *  Function Name : SendOIGSIGroupMembersRequest
 *
 *  Description   : This function acts as a wrapper to OOB module to send
 *                  group/series request to OIG server and get the response
 *
 *  Parameters    : CR_SEARCH_ID search_tag
 *
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 ********************************************************************************/

static STATUS SendOIGSIGroupMembersRequest(CR_SEARCH_ID search_tag)
{
    OOB_INFO_REQ oob_info_req;
    ULONG response_size =0;
    MEMORY_TAG group_member_resp_tag = NULL;
    OIG_SI_GET_GROUP_MEMBERS_RES *group_member_res = NULL;
    GROUP_EVENT *oig_si_group_one_ev_info = NULL;
    USHORT event_index = 0;
    STATUS status = NOT_OK;
    CR_EVENT_DATA event_data;     /* Information about program event */
    BOOLEAN report_match = FALSE;
    SRS_REQUEST_ITEM  request_item;

    status = CridSRSfind(search_tag, &request_item);

    status = FrameOOBGroupMembersRequest(search_tag, &oob_info_req);

    if(OK == status)
    {
        do{
            response_size =  sizeof(OIG_SI_GET_GROUP_MEMBERS_RES);

            if((status = CMIMemoryRequest(&group_member_resp_tag, NO_DISCARD, response_size)) != OK)
            {
                CRID_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                "CMIMemoryRequest Failed!!! with status = %d\n",status));
                break;
            }
            if((status = CMIMemoryLock(group_member_resp_tag, (void **)&group_member_res)) != OK)
            {
                CRID_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                "CMIMemoryLock Failed!!! with status = %d\n",status));
                CMIMemoryRelease(&group_member_resp_tag);
                break;
            }
            response_size = (oob_info_req.info_req.oig_info_req.oig_req.get_group_members_req.count) * (sizeof(GROUP_EVENT));

            if((status = (CMIMemoryRequest(&group_member_res->group_list_tag,
                                                      NO_DISCARD, response_size))) != OK)
            {
                CRID_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                "CMIMemoryRequest Failed!!! with status = %d\n",status));

                CMIMemoryRelease(&group_member_resp_tag);
                break;
            }

            /* CQ1490837: Request identifier was not generated and garbage request id
               is passed to OOB and it is same as request id of PSC task(thru SEMS). This
               is leading to hang as only request will be processed and other request will
               be held forever leading to STB hang. */
            GetSIRequestIdentifier(&oob_info_req.oob_req_id);

            if(OK != (STATUS)OOB_InfoRequest(&oob_info_req ,group_member_resp_tag))
            {
                CRID_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                "OOB_InfoRequest Failed!!! with status = %d\n",status));
                CMIMemoryRelease(&group_member_res->group_list_tag);

                CMIMemoryRelease(&group_member_resp_tag);

                break;
            }
            if((  status = CMIMemoryLock(group_member_resp_tag, (void **)&group_member_res)) != OK)
            {
                CRID_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                "CMIMemoryLock Failed!!! with status = %d\n",status));

                CMIMemoryRelease(&group_member_res->group_list_tag);

                CMIMemoryRelease(&group_member_resp_tag);

                break;
            }

            if((status = CMIMemoryLock(group_member_res->group_list_tag,
                                       (void **)&oig_si_group_one_ev_info)) != OK)
            {
                CRID_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                "CMIMemoryLock Failed!!! with status = %d\n",status));

                CMIMemoryRelease(&group_member_res->group_list_tag);
                CMIMemoryRelease(&group_member_resp_tag);
                break;
            }
            while((event_index < oob_info_req.info_req.oig_info_req.oig_req.get_group_members_req.count)
                       && (event_index < group_member_res->num_members))
            {
                event_data.event_id = oig_si_group_one_ev_info->event_id;
                event_data.service_id = oig_si_group_one_ev_info->service_ref.service_id;
                event_data.ucrid= oig_si_group_one_ev_info->crid_info.upid;
                event_data.original_network_id= oig_si_group_one_ev_info->service_ref.original_network_id;
                event_data.start_time.time = ConvertNdsTimeToTimeStamp(&oig_si_group_one_ev_info->start_date_time);
                event_data.start_time.milli = 0;
                event_data.duration = oig_si_group_one_ev_info->event_duration;
                event_data.transport_stream_id = oig_si_group_one_ev_info->service_ref.transport_stream_id;
                event_data.upid_exp_time.time = (TIME_STAMP)oig_si_group_one_ev_info->crid_info.upid_exp_date;
                event_data.upid_exp_time.milli = 0;

                event_data.exp_time.time = (TIME_STAMP)oig_si_group_one_ev_info->crid_info.series_exp_date;
                event_data.exp_time.milli = 0;

                event_data.series_id = request_item.crid_id;


                if((status = AddOOBEventToStoreAndList(&event_data, search_tag)) == OK)
                {
                    report_match = TRUE;
                }
                event_index++;
                oig_si_group_one_ev_info++;
            }
            if(TRUE == report_match)
            {
                ReportOOBEventMatches();
            }
            CMIMemoryUnlock(group_member_res->group_list_tag);
            CMIMemoryRelease(&group_member_res->group_list_tag);

            CMIMemoryUnlock(group_member_resp_tag);
            CMIMemoryRelease(&group_member_resp_tag);

        }while(FALSE);/* To Stop for the first time itself */
    }

    return status;
}

#endif

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
/****************************************************************************
*
*  Function Name    :   SendCMDCGroupMemberRequest
*  Description      :   Sends Group Member Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS SendCMDCGroupMemberRequest (CR_SEARCH_ID search_tag)
{
	SRS_REQUEST_ITEM  request_item = {0};
	STATUS status = NOT_OK;
	MEMORY_OBJECT memory_object = {0};

	status = CridSRSfind(search_tag, &request_item);

	CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SendCMDCGroupMemberRequest", "ENTRY CridSRSfind status is [%d]", status));
	if (OK == status)
	{
		memory_object.size = (CMDC_MAX_NUM_GROUP_EVENTS * sizeof (CAL_CR_EVENT_DATA));

		status = RequestMemory(&memory_object);

		if (OK == status)
		{
			status = ProceedGroupMemberRequest(&memory_object, &request_item, search_tag);

			ReleaseMemory(&memory_object);
		}
	}
	CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SendCMDCGroupMemberRequest", "Exit status [%d]", status));
	return status;
}

/****************************************************************************
*
*  Function Name    :   ProceedGroupMemberRequest
*  Description      :   Gets the data from oob and Adds to the matching Event Store
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS ProceedGroupMemberRequest(MEMORY_OBJECT *memory_object, SRS_REQUEST_ITEM  *request_item, CR_SEARCH_ID search_tag )
{
	CMDC_SI_GET_GROUP_MEMBER_REQ si_group_member_req = {0};
	BOOLEAN report_match = FALSE;
	ULONG count  = 0;
	CAL_CR_EVENT_DATA *cal_cr_event_data = NULL;
	CR_EVENT_DATA cr_event_data = {0};
	STATUS status = NOT_OK;

	memset(memory_object->ptr, 0, memory_object->size);

	status = CalRequestGroupMembers(memory_object, request_item, &si_group_member_req);

	if (OK == status)
	{
		cal_cr_event_data = memory_object->ptr;

		while (count < (si_group_member_req.num_members))
		{
 			 UpdateCrEventdata(&cr_event_data, cal_cr_event_data);

			 if(AddOOBEventToStoreAndList(&cr_event_data, search_tag) == OK)
	               {
	                    report_match = TRUE;
	               }
			 count++;
			 cal_cr_event_data ++ ;
		}

		ReportEventMatches(report_match);
	}
	return status;
}

/****************************************************************************
*
*  Function Name    :   ReportEventMatches
*  Description      :   Reports event Matches
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static  void ReportEventMatches(BOOLEAN report_match)
{
	if (TRUE == report_match)
	{
		ReportOOBEventMatches();
	}
}

/****************************************************************************
*
*  Function Name    :   UpdateCrEventdata
*  Description      :   Updates Cr data
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void UpdateCrEventdata(CR_EVENT_DATA *cr_event_data, CAL_CR_EVENT_DATA *cal_cr_event_data)
{
	cr_event_data->event_id = cal_cr_event_data->event_id;
	cr_event_data->service_id = cal_cr_event_data->service_id;
	cr_event_data->transport_stream_id = cal_cr_event_data->transport_stream_id;
	cr_event_data->original_network_id = cal_cr_event_data->original_network_id;

	cr_event_data->start_time.time = cal_cr_event_data->start_time.time;
	cr_event_data->start_time.milli = cal_cr_event_data->start_time.milli;

	cr_event_data->duration = cal_cr_event_data->duration;

	cr_event_data->ucrid = cal_cr_event_data->ucrid;
	cr_event_data->upid_exp_time.time = cal_cr_event_data->upid_exp_time.time;
	cr_event_data->upid_exp_time.milli = cal_cr_event_data->upid_exp_time.milli;

	cr_event_data->series_id = cal_cr_event_data->series_id;
	cr_event_data->push_id = cal_cr_event_data->push_id;

	if (cal_cr_event_data->push_exp_time.time != 0)
	{
		cr_event_data->exp_time.time = cal_cr_event_data->push_exp_time.time;
		cr_event_data->exp_time.milli = cal_cr_event_data->push_exp_time.milli;
	}
	else
	{
		cr_event_data->exp_time.time = cal_cr_event_data->series_exp_time.time;
		cr_event_data->exp_time.milli = cal_cr_event_data->series_exp_time.milli;
	}
}
#endif

/******************************************************************************
 *
 *  Function Name : CrsDoImmediateSearch
 *  Description   : Externally visible callback into CRID Resolver search task
 *                  from CR Interface task to pass a new search request.
 *
 * Arguments      : search_id         id of search to perform
 *
 * Modifies       : None
 *
 * Returns        : void
 *
 *******************************************************************************/

PUBFUNC STATUS CrsDoImmediateSearch(CR_SEARCH_ID search_id, UBYTE source_task)
{
    STATUS                   status = OK;
    USHORT                   number_of_retries;  /* number of times to try to post */
    CR_S_PL_IMMEDIATE_SEARCH payload;            /* Payload for message */

    /* Load payload */
    payload.search_id = search_id;

    /* Check the originating task */
    if (THIS_TASK != source_task)
    {
        /* Request is of external origin. Try to post message a reasonable
           number of times before giving up */
        number_of_retries = 20;
    }
    else
    {
        /* This has originated from crstask, so it is probably a retry.
           Only try to post once, as if it fails due to a full queue, repeated
           attempts will deadlock. */
        number_of_retries = 1;
    }

    /* Post Immediate Search message to CRID Resolver Search task */
    status = OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       CRS_EV_QUEUE,
                       source_task,
                       CRS_TASK,
                       CR_S_EV_IMMEDIATE_SEARCH, 1, number_of_retries);


    /* Return status for the caller to worry about */
    return status;
}

/******************************************************************************
 *
 *  Function Name : CrsDoPeriodicSearch
 *  Description   : Externally visible callback into CRID Resolver search task
 *                  to start a new periodic search (or slice). This interface is only
 *                  called from within crstask itself, and then only to retry a
 *                  pervious periodic search if the database was unavailable
 *                  at that time. (Periodic searches are normally initiated from
 *                  a timer) Note that if this post fails then it is almost certainly
 *                  because the event queue is full. So don't keep trying to post!
 *
 * Arguments      : source_task        task of origin
 *
 * Modifies       : None
 *
 * Returns        : OK if post was successful, NOT_OK otherwise
 *
 *******************************************************************************/

PUBFUNC STATUS CrsDoPeriodicSearch(UBYTE source_task)
{
    STATUS                   status = NOT_OK;

    /* Do a sanity check on the originating task ... */
    if (THIS_TASK != source_task)
    {
        /* This is unexpected and must be rejected */
        status = NOT_OK;
    }
    else
    {
        /* Post periodic search message to CRID Resolver search task. Only
           try to post the once, as if it fails due to a full queue, repeated
           attempts will deadlock */
        status = OSQEasyPostDlyLoop(NULL, 0, CRS_EV_QUEUE, source_task,
                                    THIS_TASK, CR_S_EV_PERIODIC_SEARCH, 1, 1);
    }

    /* Return status for the caller to worry about */
    return status;
}

/******************************************************************************
 *
 *  Function Name : CrsRemoveSearch
 *  Description   : Externally visible callback into CRID Resolver search task
 *                  from CR Interface task to request removal of all references
 *                  to deleted search request.
 *
 * Arguments      : search_id         id of search to remove
 *
 * Modifies       : None
 *
 * Returns        : void
 *
 *******************************************************************************/

PUBFUNC STATUS CrsRemoveSearch(CR_SEARCH_ID search_id, UBYTE source_task)
{
    STATUS status = OK;
    CR_S_PL_REMOVE_SEARCH payload;       /* Payload for message */

    /* Load payload */
    payload.search_id = search_id;

    /* Post Remove Search message to CRID Resolver Search task
       Try 100 times or give up, to avoid deadlock */
    status = OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       CRS_EV_QUEUE,
                       source_task,
                       CRS_TASK,
                       CR_S_EV_REMOVE_SEARCH, 1, 100);
    return status;
}

/*******************************************************************************
    LOCAL FUNCTIONS
*******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : InitSearchTask
 *  Description   : Initialise CRID Resolver search task
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

PRVFUNC void InitSearchTask(void)

{
#ifdef SERIES_LINK
    /*Initialise Search Task related variables here*/
    SetStartupTimer (STARTUP_CHECK_DELAY);
#endif
}

/*******************************************************************************
 *
 *  Function Name : SetStartUpTimer
 *  Description   : Sets timer to check whether boot objects are loaded yet.
 *                  We are actually interested in whether the time object has
 *                  been received and hence set the RTC clock.
 *
 *  Modifies      : startup_timer
 *
 *  Returns       : STATUS - OK if successful, TIMER_NOT_SET otherwise
 *
 ******************************************************************************/
PRVFUNC STATUS SetStartupTimer (ULONG delay)
{
    STATUS timer_status;

    timer_status = TimerSetTimerEx(&startup_timer, delay,
                                 CRS_EV_QUEUE, CRS_TASK,
                                 CRS_TASK, CR_S_EV_CHECK_STARTUP);

    if (OK != timer_status)
    {
        /* Can't get timer. */
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetStartupTimer", "Timer not available"));

    }

    return (timer_status);
}
/*******************************************************************************
 *
 *  Function Name : SetSearchTimer
 *  Description   : Sets timer for next periodic search task
 *
 *  Parameters    : delay   delay period (in RTC clock ticks) to set
 *
 *  Modifies      : search_timer
 *
 *  Returns       : STATUS - OK if successful, NOT_OK otherwise
 *
 ******************************************************************************/
PRVFUNC STATUS SetSearchTimer (ULONG delay)
{
    USHORT  tries = 0;
    STATUS timer_status ;

    /* Try to set search timer. We do expect this to succeed, but if it doesn't,
       try MAX_ATTEMPTS_TO_SET_TIMER times */
    while ((OK != TimerSetTimerEx(&search_timer, delay,
                                CRS_EV_QUEUE, CRS_TASK,
                                CRS_TASK, CR_S_EV_PERIODIC_SEARCH)) &&
           (MAX_ATTEMPTS_TO_SET_TIMER > tries))

    {
        /* Have a snooze */
        OSTimeDly (TIMER_RETRY_SLEEP_TIME);
        tries ++;
    }

    if (MAX_ATTEMPTS_TO_SET_TIMER == tries)
    {
        /* Can't get timer despite trying our best. If the system as a whole isn't
           about to die, then we will wake up again when and if another immediate
           search request is received. Otherwise, it seems best to stop trying now */
        timer_status = NOT_OK;
    }
    else
    {
        timer_status = OK;
    }

    return (timer_status);
}

/*******************************************************************************
 *
 *  Function Name : GetSearchTimer
 *  Description   : Interrogates the search timer to discover how long is
 *                  outstanding on it at present
 *  Arguments     : None.
 *
 *  Modifies      : None
 *
 *  Returns       : number of RTC delay timer ticks outstanding on search timer,
 *
 ******************************************************************************/
PRVFUNC ULONG GetSearchTimer (void)
{
    STATUS timer_status;

    ULONG time_left;

    timer_status = TimerRequestTimeLeft(CRS_TASK, search_timer, &time_left);

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSearchTimer", "Timer Id:%d Time Left:%d", search_timer, time_left));

    if (OK != timer_status)
    {
        /* Can't interrogate timer, not the end of the world here,
           so set something innocuous to return. */
        time_left = 0;
    }

    return (time_left);
}

/*******************************************************************************
 *
 *  Function Name : ClearSearchTimer
 *  Description   : Clears timer for periodic search task
 *
 *  Modifies      : search_timer
 *
 *  Returns       : STATUS - OK if successful, TIMER_NOT_SET otherwise
 *
 ******************************************************************************/
PRVFUNC STATUS ClearSearchTimer (void)
{
    STATUS timer_status;

    timer_status = TimerClearTimerEx(CRS_TASK, search_timer);

    return (timer_status);
}

#endif /*#ifndef ENABLE_MHSI_SUPPORT*/

