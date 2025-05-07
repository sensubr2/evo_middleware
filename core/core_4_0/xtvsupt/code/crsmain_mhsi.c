/******************************************************************************
*  Copyright (c) 1996  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*  Project Name        : XTV
*  Task/Module Name    : CRID Resolver Database Search task
*  File Name           : crsmain_mhsi.c
*  Author              : Yvonne Mendonsa
*  Originated          : Nov 18 2010
*
*  Description         : Implementation of task entry points for
*                      : CRID Resolver database search task using MHSI
*
*
*******************************************************************************/

#ifdef ENABLE_MHSI_SUPPORT

/*lint -e19 -e612 -e49 -e601 -e652 */

/* ANSI includes */
#include <time.h>               /* Needed for gdb.h */
#include <string.h>
#include <stdlib.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "stdbool.h"

/* General includes */
#include "type.h"                 /* General types */
#include "ucos.h"                /* needed for rtc.h */
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apimhsi.h"
#include "apimhsi_search.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "tv_core.h"
#include "rtc.h"
#include "coretask.h"
#include "cmi_cmm.h"        /* Compact memory manager */
#include "crcommon.h"       /* Common CRID resolver routines */
#include "crtimes.h"             /* Common time conversion routines */
#include "crmatch.h"          /* CRID match store */
#include "xpush_types.h"     /* Needed by crievent.h ... */
#include "cridres.h"            /* ... and also needed by crievent.h, which is ... */
#include "crievent.h"           /* ... needed by cridsrs.h */
#include "cridsrs.h"             /* CRID Search store */
#include "crparser.h"          /* CRID parser */
#include "crsmain.h"           /* This module */
#include "coredbg.h"
#include "crsevent.h"

/*lint +e19 +e612 +e49 +e601 +e652 */


static BOOLEAN g_group_db_available = FALSE;           /*TRUE if group DB available. FALSE otherwise*/
static ULONG g_immediate_search_end_time =0;           /*holds end time (epoch) for immediate search i.e first segment end time
                                                  or 24 hours from the time first segment is received.*/
static ULONG g_periodic_search_end_time =0;            /*holds the end time of the last event segment received, since we search the
                                                  whole segment depth for periodic search*/
static BOOLEAN g_segment_update_received = FALSE;      /*Required for BG search.Made TRUE when ANY event segment is updated.Made FALSE after
                                                  BG search is completed.*/
static BOOLEAN g_segment_complete_notification = FALSE; /*TRUE when segment complete notification arrives.*/
static BOOLEAN g_group_db_pending = FALSE;             /*TRUE indicates that Immediate search is waiting for group db update to arrive
                                                  Made FALSE when group db update arrives or timer times out.*/


extern UNIQUE_SEARCH_HANDLE cridStore[ ];
extern CR_MATCHING_EVENT_STORE_ITEM     f_matching_event_store [];
#ifdef XPUSH_USED
extern CR_PUSHCRID_STORE_ITEM   f_pushcrid_store [];
#endif
/*******************************************************************************
    LOCAL MACROS
*******************************************************************************/

/* Default values for search cycle times (in TIMESTAMP seconds). We do
   a bg search every 30 minutes */
#define DEFAULT_BG_SEARCH_CYCLE_TIME        (30 * 60)

/* Default values for start and end times used for event searches, relative to now.
   Immediate searches cover events scheduled to be shown between now and now + 6 hrs,
   and bg searches will initially cover events to be shown between now and now + 4 days*/

/* These times are in seconds*/

#define DEFAULT_IMMEDIATE_SEARCH_END_OFFSET         (6 *60 * 60)     /*6 hours*/
#define IMM_SEARCH_SLICE_ONE_DAY_INTERVAL           (24 * 60 * 60)    /*1 day*/

/* Max number of events Per Series group in the search query.
There are projects where more number of repeat episodes are there in the schedule.
The size needs to be increased to find all the episodes of a Series Group */
#ifndef CORE_CONFIG_MAX_SEARCH_QUERY_EVENT_NUM_USED
#define SEARCH_QUERY_EVENT_NUM  (20)
#else
#define SEARCH_QUERY_EVENT_NUM  (CORE_CONFIG_MAX_SEARCH_QUERY_EVENT_NUM_USED)
#endif

#ifdef XPUSH_USED
#define SEARCH_QUERY_PUSH_NUM            (20)
#define SEARCH_QUERY_PUSH_EVENT_NUM      (1)
#endif

/*******************************************************************************
    LOCAL TYPES
*******************************************************************************/
typedef struct _SEARCH_STATE
{
    TIME_STAMP          cycle_start_time;         /* Time this search cycle started, or time next cycle
                                                                          is scheduled to start (in seconds) */
    XBOOL                   in_search_cycle;         /* Is the search cycle current */
    ULONG                   ticks_to_next_search;/* Time to next search slice or cycle
                                                                       (in RTC delay timer ticks) */
}SEARCH_STATE;

#ifdef XPUSH_USED
typedef struct _PUSH_LIST
{
    CR_PUSHCRID_ID push_id;
    ULONG push_exp_time; /*push expiration time expressed in epoch*/
}PUSH_LIST;
#endif

/*******************************************************************************
    LOCAL MODULE LEVEL DATA
 *******************************************************************************/

/* Structures to maintain search states across events */
static SEARCH_STATE    f_immediate_search_state;

static SEARCH_STATE    f_bg_search_state;

XBOOL bfirst_bg_search_done = XFALSE;

/* Number of ticks to next RTC delay timer */
static ULONG f_ticks_to_next_timeout;

static TIME_STAMP  f_bg_search_cycle_time;             /* Cycle time for bg searches */

static USHORT  f_immediate_search_end_offset;   /* Offset from now for event end
                                                                               times for immediate search */

PRVFUNC ULONG GetTicksForNextTimeout (void);

void CRIDRES_CB_ScheduleListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                MHSI_API_SCHEDULE_INFO*             schedule_info);


/*******************************************************************************
    IMPLEMENTATION OF EXTERNALLY VISIBLE FUNCTIONS
*******************************************************************************/
/******************************************************************************
 *
 * Function Name : IsGroupDBPending
 *
 * Description: The fuction returns the value of g_group_db_pending which
 *              indicates whether group db update is pending or not.
 *
 * Arguments  : None
 *
 * Returns    : g_group_db_pending
 *****************************************************************************/

BOOLEAN IsGroupDBPending(void)
{
    return g_group_db_pending;
}

/******************************************************************************
 *
 * Function Name : SetGroupDBPending
 *
 * Description: The fuction sets the value of g_group_db_pending which
 *              indicates whether group db update is pending or not.
 *
 * Arguments  : set_val : TRUE / FALSE
 *
 * Returns    : none
 *****************************************************************************/
void SetGroupDBPending(BOOLEAN set_val)
{
    g_group_db_pending = set_val;
}

/******************************************************************************
 *
 * Function Name : IsSegmentCompleteNotification
 *
 * Description: The fuction retuns the value of g_segment_complete_notification
 *              which indicates whether segment complete notification is received
 *              or not.
 *
 * Arguments  : none
 *
 * Returns    : g_segment_complete_notification
 *****************************************************************************/
BOOLEAN IsSegmentCompleteNotification(void)
{
    return g_segment_complete_notification;
}

/******************************************************************************
 *
 * Function Name : IsSegmentUpdated
 *
 * Description: The fuction retuns the value of g_segment_update_received
 *              which indicates whether any event segment update has been
 *              received.
 *
 * Arguments  : none
 *
 * Returns    : g_segment_update_received
 *****************************************************************************/
BOOLEAN IsSegmentUpdated(void)
{
    return g_segment_update_received;
}

/******************************************************************************
 *
 * Function Name : SetSegmentCompleteNotification
 *
 * Description: The fuction sets the value of g_segment_complete_notification
 *              which indicates whether segment complete notification is received
 *              or not.
 *
 * Arguments  : none
 *
 * Returns    : g_segment_complete_notification
 *****************************************************************************/
void SetSegmentCompleteNotification(BOOLEAN set_value)
{
    g_segment_complete_notification = set_value;
}

/******************************************************************************
 *
 * Function Name : SetSegmentUpdated
 *
 * Description: The fuction sets the value of g_segment_update_received
 *              which indicates whether any event segment update has been
 *              received.
 *
 * Arguments  : none
 *
 * Returns    : g_segment_update_received
 *****************************************************************************/

void SetSegmentUpdated(BOOLEAN set_value)
{
    g_segment_update_received = set_value;
}

/******************************************************************************
 *
 * Function Name : IsGroupDBAvailable
 *
 * Description: The fuction returns the if group DB is available or not
 *
 * Arguments  : none
 *
 * Returns    : g_group_db_available
 *****************************************************************************/
BOOLEAN IsGroupDBAvailable(void)
{    
    return g_group_db_available ;
}

/******************************************************************************
 *
 * Function Name : GetImmediateSearchEndTime
 *
 * Description: The fuction returns the end time for immediate search which is
 *              the end time of the first segment (if it is lesser than 24 hours
 *              from the time the first segment arrived) or 24 hours from the
 *              time the first segment arrived.
 *              It is expressed in epoch time.
 *
 * Arguments  : none
 *
 * Returns    : g_immediate_search_end_time
 *****************************************************************************/
ULONG GetImmediateSearchEndTime (void)
{
    return g_immediate_search_end_time;
}

/******************************************************************************
 *
 * Function Name : GetPeriodicSearchEndTime
 *
 * Description: The fuction returns the full event segment depth i.e the end time
 *              of the last event segement received.
 *
 * Arguments  : none
 *
 * Returns    : g_periodic_search_end_time
 *****************************************************************************/
ULONG GetPeriodicSearchEndTime (void)
{
    return g_periodic_search_end_time;
}

/******************************************************************************
 *
 * Function Name : CrsMainInitialise
 *
 * Description: This function initialises the data structures local to
 *              this module. Note that the function needs the current time
 *              to be available when it is called for the initialisation
 *              to work as expected.
 *
 * Arguments  : None
 *
 * Modifies   : ticks_to_first_search_ptr references the number of RTC delay
 *              timer ticks before the first search
 *
 * Returns    : None
 *
 *
 *****************************************************************************/

 void CrsMainInitialise(ULONG * ticks_to_first_search_ptr)
{
    TIME_STAMP      timestamp_now = GetTimeStampNow ();          /* Timestamp */

    UpdateSearchFlagInCridStore(ALL_SEARCH_MASK, MASK_RESET);

    /* Create and Initialise Matching event store. Note that the
       Matching Event store is used to store matched series CRIDs
       located by this task */
    CrCreateMatchingEventStore ();
	
#if defined XPUSH_USED || defined SKEVT_B_SCHEDULE
    CrCreatePushCridStore();
#endif 

    MHSI_API_RegisterScheduleInfoListener(CRIDRES_CB_ScheduleListener,
        (MHSI_API_SCHEDULE_INFO_TYPE_EVENT | MHSI_API_SCHEDULE_INFO_TYPE_GROUP));

    /* Cycle time for background searches (immediate searches
       are not scheduled periodically, so don't have a cycle time)
       These times are in seconds */

    f_bg_search_cycle_time = DEFAULT_BG_SEARCH_CYCLE_TIME;

    /* Slice size and intervals for all search types. These times are in
       RTC delay timer ticks (1 tick = 20ms) */

    f_immediate_search_end_offset = DEFAULT_IMMEDIATE_SEARCH_END_OFFSET;


    /* Now set initial search states */

    /* Immediate searches do nothing till triggered */
    f_immediate_search_state.cycle_start_time = (TIME_STAMP) 0;
    f_immediate_search_state.in_search_cycle = XFALSE;
    f_immediate_search_state.ticks_to_next_search = 0;

    /* Set first bg search to start after a reasonable interval */
    f_bg_search_state.cycle_start_time = timestamp_now + f_bg_search_cycle_time / 2;
    f_bg_search_state.in_search_cycle = XFALSE;
    f_bg_search_state.ticks_to_next_search = (f_bg_search_cycle_time / 2)  * TIMER_TICKS_PER_SEC;

    /* Determine how many RTC delay timer ticks are needed before the first
       periodic search is scheduled, and save it for use after the timeout */
    f_ticks_to_next_timeout = GetTicksForNextTimeout ();

    /* Return number of RTC delay timer ticks until first search */
    * ticks_to_first_search_ptr = f_ticks_to_next_timeout;
}

/******************************************************************************
 *
 * Function Name : SetQuickSearchInterval
 *
 * Description:
 * Arguments  :
 * Modifies   :
 * Returns    : STATUS

 *****************************************************************************/

STATUS SetQuickSearchInterval(ULONG search_interval)
{
	f_bg_search_cycle_time=search_interval;
    PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetQuickSearchInterval", "f_bg_search_cycle_time=%d mins",
            f_bg_search_cycle_time/60));
	return OK;
}
/******************************************************************************
 *
 * Function Name : SetJITWindow
 *
 * Description:
 * Arguments  :
 * Modifies   :
 * Returns    : STATUS

 *****************************************************************************/

STATUS SetJITWindow(ULONG jit_search_window)
{
    f_immediate_search_end_offset=(USHORT)jit_search_window;

    PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetJITWindow", "f_immediate_search_end_offset=%d mins",
        f_immediate_search_end_offset/(60)));

    return OK;
}

/******************************************************************************
 * Function Name : CrsActionImmediateSearch
 *
 * Description: This function triggers the immediate search.
 *
 * Returns    : STATUS

 *****************************************************************************/
STATUS CrsActionImmediateSearch (CR_SEARCH_ID search_id)
{

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "In Immediate Search"));

    DoImmediateSearchSlice(search_id);

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsActionImmediateSearch", "BG Ticks to next search:%d",
        f_bg_search_state.ticks_to_next_search));

    return OK;
}

#ifdef XPUSH_USED
STATUS GetPushCridList(PUSH_LIST *push_list, USHORT *num_crids)
{
    STATUS status = OK;
    MHSI_API_STATUS mhsi_status;
    USHORT result_idx = 0;
    USHORT push_idx = 0;

    /*Query MHSI for events*/
    MHSI_API_GROUP_INPUT_CRITERIA input_criteria;
    MHSI_API_INPUT_GRP_LIST_FOR_GRP_TYPE group_type_loc;

    MHSI_API_GROUP_OUTPUT output ;
    MHSI_API_GROUP_INFO list_of_grps[SEARCH_QUERY_PUSH_NUM];


    /*Get List of push crids from MHSI*/

    /*input*/
    group_type_loc.group_type = MHSI_API_GROUP_TYPE_PUSH;
    group_type_loc.num_of_groups = SEARCH_QUERY_PUSH_NUM;
    group_type_loc.start_index = 0;
    input_criteria.criteria.group_type = &group_type_loc;
    input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_LIST_OF_GRPS_FOR_GRP_TYPE;

    /*output*/
    output.elem.list_of_grps = list_of_grps;
    output.num_of_results = 0;

    do
    {
        mhsi_status = MHSI_API_GetGroupInformation(&input_criteria,&output);

        for (result_idx =0; result_idx < output.num_of_results; result_idx++)
        {
            push_idx = group_type_loc.start_index + result_idx;
            push_list[push_idx].push_id = list_of_grps[result_idx].group_id;
            push_list[push_idx].push_exp_time = (ULONG)list_of_grps[result_idx].group_expiration_time;
        }
        group_type_loc.start_index += output.num_of_results;

    } while ((output.num_of_results == SEARCH_QUERY_PUSH_NUM) || (push_idx == (MAX_PUSHCRIDS -1)));

    *num_crids = group_type_loc.start_index;

    return (status);
}

STATUS GetFirstPushEventFromPushID(CR_PUSHCRID_ID push_id)
{
    STATUS status = OK;
    NDS_TIME nds_time;
    ULONG curr_time;
    MHSI_API_STATUS mhsi_status;

    /*Query MHSI for events*/
    MHSI_API_GROUP_INPUT_CRITERIA input_criteria;
    MHSI_API_INPUT_GROUP_INFO_BY_CRID info_by_crid_loc;
    MHSI_API_CRID_REQ_BY_GRP_ID req_by_grp_id;

    MHSI_API_GROUP_OUTPUT output ;
    MHSI_API_CRID_AND_EVENT_INFO by_crid_info;

    /*store result*/
    CR_PUSH_EVENT_DATA event_data;
    CR_STORE_UPDATE_TYPE  action;

    SRS_REQUEST_ITEM requestItem;

    /*search for the particular id*/
    /*fill input criteria for MHSI API to get matching events*/
    input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_EVENT_INFO_BY_CRID;
    info_by_crid_loc.selection = MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_ID;
    info_by_crid_loc.num_of_events = SEARCH_QUERY_PUSH_EVENT_NUM; /*get only 1 event*/

    GetUtcNdsCurrentTime(&nds_time);
    curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

    info_by_crid_loc.start_time = curr_time;
    info_by_crid_loc.end_time = GetPeriodicSearchEndTime(); /*search till the acquird segment depth for the first event*/
    info_by_crid_loc.start_index =0;
    info_by_crid_loc.event_filter = MHSI_API_FILTER_WINDOW_EVENTS_NO_FILTER;

    req_by_grp_id.group_id = push_id;
    info_by_crid_loc.element.req_by_grp_id = &req_by_grp_id;
    input_criteria.criteria.info_by_crid = &info_by_crid_loc;

    output.elem.by_crid_info = &by_crid_info;

    /*Get the first event matching the crid id from MHSI*/
    mhsi_status = MHSI_API_GetGroupInformation(&input_criteria,&output);

    if (output.num_of_results > 0)
    {
        /*fill result into f_push_store*/
        event_data.event_id = by_crid_info.event_id;
        event_data.service_id = by_crid_info.serv_ref.service_id;
        event_data.transport_stream_id = by_crid_info.serv_ref.ts_id;
        event_data.original_network_id = by_crid_info.serv_ref.network_id;
        event_data.ucrid = by_crid_info.program_id;
        event_data.start_time.time = by_crid_info.start_date_time;
        event_data.start_time.milli = 0;
        event_data.duration = by_crid_info.duration;

        event_data.push_id = push_id;
        event_data.exp_time.time =  by_crid_info.group_expiration_time;
        event_data.exp_time.milli = 0;

        /*add event to f_push_crid_store*/
        CrAddPushCrid(event_data,&action);

       /*post f_push_crid_store to Application*/
        CriPushCRID(f_pushcrid_store,CRS_TASK);
    }

    return(status);
}
#endif /*XPUSH_USED*/

/*************************************************************************************
 * Function Name : GetEventInfoFromCridSearchId
 *
 * Description: This is called for Immediate search, Periodic search and Push search.
 *              Given a search id (series or push), it retrieves the corresponding crid
 *              id from cridStore and asks the MHSI query controller for all the events
 *              that belong to the crid id.
 *              The list of events retrieved are stored in f_matching_event_store and
 *              which is then posted to XTV.
 *              If the input search id is invalid, then the fuction searches in cridStore
 *              for the next crid id for the given search mask.
 *
 * Parameters: search_id : index of the cridStore array that corresponds to the required
 *                         crid id. If the search id is invalid, the cridStore is searched
 *                         for the next crid using the search mask.
 *              end_time : time depth to which the MHSI QC API should search for events for
 *                         the given search id.
 *              search_mask : This indicate what search this function has been called for.
 *                            immediate, periodic or push:
 *                            IMM_SEARCH_MASK (0x01)
 *                            BACK_SEARCH_MASK (0x02)
 *                            PUSH_SEARCH_MASK (0x03)
 *
 * Returns    : STATUS

 **************************************************************************************/
STATUS GetEventInfoFromCridSearchId(CR_SEARCH_ID search_id, ULONG end_time, ULONG search_mask)
{

    STATUS status = OK;
    NDS_TIME nds_time;
    ULONG curr_time;
    MHSI_API_STATUS mhsi_status;

    /*Query MHSI for events*/
    MHSI_API_GROUP_INPUT_CRITERIA input_criteria;
    MHSI_API_INPUT_GROUP_INFO_BY_CRID info_by_crid_loc;
    MHSI_API_CRID_REQ_BY_GRP_ID req_by_grp_id;

    MHSI_API_GROUP_OUTPUT output ;
    MHSI_API_CRID_AND_EVENT_INFO by_crid_info[SEARCH_QUERY_EVENT_NUM];
    USHORT match_idx = 0;

    /*store result*/
    CR_EVENT_DATA event_data;
    CR_STORE_UPDATE_TYPE  action;

    SRS_REQUEST_ITEM requestItem;

    if (INVALID_SEARCH_TAG == search_id)
    {
        /*search from next tag*/
        status = CridSRSgetNextForSearchType(&requestItem,search_mask);
        search_id = requestItem.searchId;
    }

    /* ULive01753696
       If CridSRSgetNextForSearchType fails, requestItem.searchId has junk
       values which lead to out-of-bounds array access.
    */
    if (OK == status)
    {
        /*search for the particular id*/
        /*fill input criteria for MHSI API to get matching events*/
        input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_EVENT_INFO_BY_CRID;
        info_by_crid_loc.selection = MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_ID;
        info_by_crid_loc.num_of_events = SEARCH_QUERY_EVENT_NUM; /*search for 20 events each time*/

        GetUtcNdsCurrentTime(&nds_time);
        curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

        info_by_crid_loc.start_time = curr_time;
        info_by_crid_loc.end_time = end_time;
        info_by_crid_loc.start_index =0;
        info_by_crid_loc.event_filter = MHSI_API_FILTER_WINDOW_EVENTS_NO_FILTER;

        req_by_grp_id.group_id = (uint32_t)cridStore[search_id].crid_id;
        info_by_crid_loc.element.req_by_grp_id = &req_by_grp_id;
        input_criteria.criteria.info_by_crid = &info_by_crid_loc;

        output.elem.by_crid_info = by_crid_info;

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEventInfoFromCridSearchId: Input to MHSI", "search_id=%d, group_id=%d curr_time=%d ,end_time=%d",
                                                      search_id,req_by_grp_id.group_id,
                                                      curr_time,end_time));

        /*Get events matching the crid id from MHSI*/
        do
        {
            mhsi_status = MHSI_API_GetGroupInformation(&input_criteria,&output);

            if (MHSI_API_STATUS_OK == mhsi_status)
            {
                info_by_crid_loc.start_index += output.num_of_results;

                for (match_idx =0; match_idx < output.num_of_results; match_idx++)
                {
                    event_data.event_id = by_crid_info[match_idx].event_id;
                    event_data.service_id = by_crid_info[match_idx].serv_ref.service_id;
                    event_data.transport_stream_id = by_crid_info[match_idx].serv_ref.ts_id;
                    event_data.original_network_id = by_crid_info[match_idx].serv_ref.network_id;
                    event_data.series_id = (XUSHORT)by_crid_info[match_idx].group_id;
                    event_data.exp_time.time = by_crid_info[match_idx].group_expiration_time;
                    event_data.exp_time.milli = 0;
                    event_data.ucrid = by_crid_info[match_idx].program_id;
                    event_data.upid_exp_time.time  = by_crid_info[match_idx].program_expiration_time;
                    event_data.upid_exp_time.milli = 0;
                    event_data.start_time.time = by_crid_info[match_idx].start_date_time;
                    event_data.start_time.milli = 0;
                    event_data.duration = by_crid_info[match_idx].duration;

                    event_data.bdl_ce_position_in_te =0;
                    event_data.bdl_content_last_transmission_time=0;
                    event_data.bdl_content_size_lsword =0;
                    event_data.bdl_content_size_msword =0;
                    event_data.is_bdl = FALSE;
                    event_data.push_id = INVALID_CRID;

                    /*Store retrieved events in f_matching_event_store*/
                    CrAddMatchingEvent(&event_data, search_id, &action);

                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEventInfoFromCridSearchId", "Found matching event [%d %d %d %d]",
                                                      event_data.event_id,event_data.service_id,
                                                      event_data.transport_stream_id,event_data.original_network_id));
                }
            }
            else
            {
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEventInfoFromCridSearchId", "MHSI API error: 0x%X",
                                                      mhsi_status));
            }

        } while ((output.num_of_results == SEARCH_QUERY_EVENT_NUM) && (MHSI_API_STATUS_OK == mhsi_status));

        /*Reset the search mask flag for the searched crid in cridStore so that this crid is not searched again
         till the flag is set.*/
        UpdateSearchFlagForCridInCridStore(search_id, search_mask, MASK_RESET);

        /*Post whole list of events including the newly added ones to XTV*/
        CriMatchingEvent(f_matching_event_store, CRS_TASK);
    }

    /*Update the search state for Immediate, Periodic or Push if search is finished.
      If CridSRSgetNextForSearchType fails, then update the search state as there
      are no items to be searched.
     */
    UpdateSearchState(search_mask);
    return(status);
}

/******************************************************************************
 * Function Name : DoImmediateSearchSlice
 *
 * Description: This function performs immediate search for a given search id.
 *              The search window is from the current time to the end time for
 *              immediate search (ref g_immediate_search_end_time).
 *              The searched events are informed to XTV.
 *              After the search is complete, ResumeSearch is called to continue,
 *              to the next immediate search crid or resume periodic/push searches
 *              if they were pending.
 *
 * Parameters : search_id : index of cridStore array that corresponds to the crid id
 *                          that needs to be immediately searched.
 *
 * Returns    : STATUS

 *****************************************************************************/
STATUS DoImmediateSearchSlice( CR_SEARCH_ID search_id)
{

   STATUS status = OK;
   NDS_TIME nds_time;
   ULONG curr_time;
   ULONG imm_search_end_time;

   GetUtcNdsCurrentTime(&nds_time);
   curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

   imm_search_end_time = GetImmediateSearchEndTime();

   if (curr_time > GetImmediateSearchEndTime())
   {
        /*In the rare case that after the event segments were collected, the signal was lost so subsequent
        first segment updates are never received. Now if an immediate search is triggered (by addition of crid by XTV),
        it is possible that the current time would fall out of first segment range. So atleast perform immediate search
        with the end time set to the end of first segment + 24 hours*/

       imm_search_end_time = GetImmediateSearchEndTime() + IMM_SEARCH_SLICE_ONE_DAY_INTERVAL;

   }

   status = GetEventInfoFromCridSearchId(search_id,imm_search_end_time,IMM_SEARCH_MASK);

   /*set timer for next search*/
   ResumeSearch();

   return(status);
}

/******************************************************************************
 * Function Name : DoPeriodicSearchSlice
 *
 * Description: This function performs periodic search for the next search id.
 *              (By passing an INVALID_SEARCH_TAG to the search function, the
 *              next crid to be searched for periodic search is taken)
 *              The search window is from the current time to the end time for
 *              periodic search (ref g_periodic_search_end_time).
 *              The searched events are informed to XTV.
 *              After the search is complete, ResumeSearch() is called to continue,
 *              to the next periodic/push searches if they were pending.
 *
 * Parameters : none
 *
 * Returns    : STATUS

 *****************************************************************************/
STATUS DoPeriodicSearchSlice (void)
{

    STATUS status = OK;

    status = GetEventInfoFromCridSearchId(INVALID_SEARCH_TAG,GetPeriodicSearchEndTime(),BACK_SEARCH_MASK);

    ResumeSearch();

    return(status);
}

#ifdef XPUSH_USED
STATUS DoPushEventSearch (void)
{

    STATUS status = OK;

    status = GetEventInfoFromCridSearchId(INVALID_SEARCH_TAG,GetPeriodicSearchEndTime(),PUSH_SEARCH_MASK);

    ResumeSearch();

    return(status);
}

STATUS DoRetrievePushCrids(void)
{

    STATUS status = OK;
    PUSH_LIST push_list[MAX_PUSHCRIDS];
    USHORT push_idx = 0;
    USHORT num_crids;

    status = GetPushCridList(push_list,&num_crids);

    /*For each push crid in the push list get the first event and
     fill this  event info along with push crid in f_push_store. Then
     post it to Application*/

    for (push_idx =0 ; push_idx < num_crids ; push_idx++)
    {
        GetFirstPushEventFromPushID(push_list[push_idx].push_id);
    }

    SetPushCridSearchState(CRS_SEARCH_STATE_COMPLETED);
    ResumeSearch();

    return(status);
}
#endif

void CrsActionPeriodicSearch(void)
{
    DoPeriodicSearchSlice();
}

/******************************************************************************
 *
 * Function Name : CrsActionRemoveSearch
 *
 * Description: This function removes all references to the supplied search
 *              from the matching events store
 *
 * Arguments  : search_id      ID of search to remove
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
PUBFUNC STATUS CrsActionRemoveSearch (CR_SEARCH_ID search_id)
{
    STATUS status = OK;


    /* Remove all matching events in the store which refer to this search */
    status = CrRemoveAllMatchingEvents(search_id);

    UpdateSearchFlagForCridInCridStore(search_id, IMM_SEARCH_MASK, MASK_RESET);
    UpdateSearchFlagForCridInCridStore(search_id, BACK_SEARCH_MASK, MASK_RESET);

    return (status);

}

/******************************************************************************
 *
 * Function Name : CrsNotify_EIT_SC_Subtable_Complete
 *
 * Description: This function is called when a EIT-SC update is received
 *
 * Arguments  : None
 *
 * Modifies   : None
 *
 * Returns    : None
 *
 *
 *****************************************************************************/
PUBFUNC void CrsNotify_EIT_SC_Subtable_Complete(void)
{
#ifndef ENABLE_MHSI_SUPPORT
    /*Start Immediate Search only if the Cris Store is not empty*/
    if((CridSRSsize() > 0) && (XTRUE == bfirst_bg_search_done))
    {
         CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CrsNotify_EIT_SC_Subtable_Complete", "  "));
          /*Start Immediate search*/
         CrsDoImmediateSearch(INVALID_SEARCH_TAG, THIS_TASK);
    }
#endif
}

/******************************************************************************
 *
 * Function Name : GetTicksForNextTimeout
 *
 * Description: This function inspects the current search state data, determines
 *              the closest next_search_time and converts it to RTC ticks
 *
 * Arguments  : None.
 *
 * Modifies   : none
 *
 * Returns    : time to next RTC delay timer timeout in rtc ticks
 *
 *
 *****************************************************************************/
PRVFUNC ULONG GetTicksForNextTimeout (void)
{
    ULONG  soonest_timeout_ticks;       /* closest time, as we look for it */

    /* initialise to something way out */
    soonest_timeout_ticks = 10 * f_bg_search_cycle_time * TIMER_TICKS_PER_SEC;

    /* Now look for search/search slice which is soonest from now ... */
    /* Only interested in immediate searches if we are actually in one at present */
    if ((XTRUE == f_immediate_search_state.in_search_cycle) &&
        (f_immediate_search_state.ticks_to_next_search < soonest_timeout_ticks))
    {
        soonest_timeout_ticks = f_immediate_search_state.ticks_to_next_search;
    }

    if (f_bg_search_state.ticks_to_next_search < soonest_timeout_ticks)
    {
        soonest_timeout_ticks = f_bg_search_state.ticks_to_next_search;
    }

    /* The value we have just derived should never be zero, but in case it is,
       set it to something safe */
    if (0 == soonest_timeout_ticks)
    {
        soonest_timeout_ticks = 1;
    }

    return soonest_timeout_ticks;
}

/*************************************************************************************************************
 *
 * Function Name : CRIDRES_CB_ScheduleListener
 *
 * Description: This function is registered as a listener to MHSI and is called whenever there is
 *              an update to any segment, group DB or if complete notification is received.
 *              This function currently only acts upon Event DB segment update, Group DB segment update/delete
 *              and when Complete notification is received.
 *
 *          1)  First Segment Update: When first event segment update is received the following is done:
 *              a) segment update flag is set. segment complete notification flag is reset.
 *              b) end time for immediate search is calculated.
 *              c) if there are any crids in cridStore, trigger start of immediate search in CRS task
 *
 *          2)  Other Segment Update : When other event segment (other than first segment) update is
 *              received the following is done:
 *              a) segment update flag is set. segment complete notification flag is reset. (BG search
 *                 will commence only if any segment is updated. This is indicated by the segment update
 *                 flag).
 *
 *          3)  Group DB Update: When this update is received the following is done:
 *              a) group DB available flag is set.segment update flag is set.segment complete notification
 *                 flag is reset.
 *              b) if Immediate or BG search was in progress, trigger them again to that even the searched
 *                 crids are re-searched (cyclic search).
 *              c) trigger search for push crids.
 *              d) if group DB was previously deleted, resume search (either immediate/BG/periodic) if any
 *                 of them were in progress.
 *
 *          4)  Complete notification: When this is received, the following is done:
 *              a) segment complete notification flag is reset.
 *              b) if BG/Push search were in progess, then reset complete ntfn timer because it may have been
 *                 waiting for it to begin BG/Push search and resume search.
 *
 *          5)  Group DB delete notification : When this is received the following is done:
 *              a) group DB available flag is reset.
 *
 *
 * Arguments  : schedule_info_notification : type notification received (ref MHSI_API_SCHEDULE_INFO_NOTIFICATION)
 *              schedule_info              : information for the segment/notificaton of given
 *                                           type (ref MHSI_API_SCHEDULE_INFO)
 *
 * Returns    : none
 *
 *
 *************************************************************************************************************/
void CRIDRES_CB_ScheduleListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
        MHSI_API_SCHEDULE_INFO * schedule_info)
{
    NDS_TIME nds_time;
    ULONG curr_time;

    if ((MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED == schedule_info_notification))
    {
        if((MHSI_API_SCHEDULE_INFO_TYPE_EVENT & schedule_info->schedule_info_type)
            && (MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC & schedule_info->schedule_info.evt_segment_info->event_type))
        {

            /*check only for first segment update for immediate search*/
            GetUtcNdsCurrentTime(&nds_time);
            curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

             /*remember the end time of the latest segment received. For periodic search we will search till this depth
             if no other segments are received*/
             if (g_periodic_search_end_time < schedule_info->schedule_info.evt_segment_info->epoch_end_date_time)
             {
                g_periodic_search_end_time  = schedule_info->schedule_info.evt_segment_info->epoch_end_date_time;
             }

             g_segment_update_received = TRUE;
             g_segment_complete_notification = FALSE; /*everytime update is received,set complete flag false becasuse
                                                            complete notification should follow update notification*/
            /* Group DB is not present in IBSI. So proceed as it is available*/
#ifdef ENABLE_IBSI_SUPPORT
           g_group_db_available = TRUE;
#endif

            /*If current time falls in the start and end time we got the First Segment!
              So Trigger immediate search if there is any crid in store*/
            if ( (curr_time >= schedule_info->schedule_info.evt_segment_info->epoch_start_date_time)
                && (curr_time <= schedule_info->schedule_info.evt_segment_info->epoch_end_date_time))
            {

                /*FIRST SEGMENT UPDATE*/

                if ( (curr_time + IMM_SEARCH_SLICE_ONE_DAY_INTERVAL) > schedule_info->schedule_info.evt_segment_info->epoch_end_date_time)
                {
                    /*If the duration of the first segment exceeds now + 24 hours, search within 24 hours only*/
                    g_immediate_search_end_time = schedule_info->schedule_info.evt_segment_info->epoch_end_date_time;
                }
                else
                {
                    g_immediate_search_end_time = curr_time + IMM_SEARCH_SLICE_ONE_DAY_INTERVAL;
                }

                if (CridSRSsize() > 0)
                {
                    /* trigger immediate search */
                    CrsDoImmediateSearch(INVALID_SEARCH_TAG,CRS_TASK);
                }

                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "First Segment update"));
            }
            else
            {
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "Other Segment update"));
            }
        }
        else if (MHSI_API_SCHEDULE_INFO_TYPE_GROUP & schedule_info->schedule_info_type)
        {
            /*GROUP DB UPDATE*/

            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "Group DB update"));
            g_segment_update_received = TRUE;
            g_segment_complete_notification = FALSE;

            if (IsGroupDBPending())
            {
                SetGroupDBPending(FALSE);
            }

            /*when group db update comes, do cyclic search (by triggering it again)for immediate or bg searches
              if they were in progress*/
            if (CRS_SEARCH_STATE_PROGRESS == GetImmediateSearchState())
            {
                ClearSearchTimer(SEARCH_TIMER_IMM);
                CrsDoImmediateSearch(INVALID_SEARCH_TAG,CRS_TASK);
            }
            if (CRS_SEARCH_STATE_PROGRESS == GetBackgroundSearchState())
            {
                CrsDoPeriodicSearch(CRS_TASK);
            }

            /*Immediate or Periodic searches were in progress and group DB got deleted. So we stopped them.
              Now that group DB has come we should resume the search*/
            if (FALSE == g_group_db_available)
            {
                ResumeSearch();
            }

            g_group_db_available = TRUE;
#ifdef XPUSH_USED
            /* Trigger PUSH event search whenever group DB comes*/
            CrsGetPushCrids(CRS_TASK);
#endif
        }
    }
    else if ((MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == schedule_info_notification))
    {

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "Complete Notification"));
        /*COMPLETE NOTIFICATION*/
        g_segment_complete_notification = TRUE;

        /*BG or Push search may have been waiting for complete notification to begin. So if they were in progres,
          clear timer and resume search.*/
#ifdef XPUSH_USED
        if (CRS_SEARCH_STATE_PROGRESS == GetPushCridSearchState())
        {
            ClearSearchTimer(SEARCH_TIMER_COMPLETE_NTFN);
            CrsNotifyPushPendingSearch(CRS_TASK);
        }
        else
#endif
        if (CRS_SEARCH_STATE_PROGRESS == GetBackgroundSearchState())
        {
                ClearSearchTimer(SEARCH_TIMER_COMPLETE_NTFN);
                ResumeSearch();
        }
    }
    else if ((MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED == schedule_info_notification))
    {
    /* Group DB is not present in IBSI. So proceed as it is available*/
#ifdef ENABLE_IBSI_SUPPORT
       if((MHSI_API_SCHEDULE_INFO_TYPE_EVENT & schedule_info->schedule_info_type)
                   && (MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC & schedule_info->schedule_info.evt_segment_info->event_type))
       {
            g_group_db_available = FALSE;
       }
#endif
        if ((MHSI_API_SCHEDULE_INFO_TYPE_GROUP & schedule_info->schedule_info_type))
        {
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_CB_ScheduleListener", "Group DB delete notification"));
            /*GROUP DB DELETED NOTIFICATION*/
            /*By setting this flag FALSE, all searches Immediate/BG/Push will be stopped till the group DB
              update is received again*/
            g_group_db_available = FALSE;

        }
    }
}

#endif /*#ifdef ENABLE_MHSI_SUPPORT*/

