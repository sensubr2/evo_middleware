/****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm_cat_cbs_dp.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the definitions of the callbacks registered
*                      with UMS used for CAT interface
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include "ucos.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "type.h"
#include "apitype.h"
#include "xtvtypes.h"       /*path to be included in makefile - xtv/include */
#include "xtv1_037.h"       /*path to be included in makefile - xtv/xtvser/Inc */
#include "xsignup.h"        /*path to be included in makefile - xtv/xtvser/Inc */
#include "tv_core.h"

#include "apievent.h"
#include "api_upnp.h"
#include "descutils.h"

#include "api_srs.h"
#include "locator.h"
#include "apirtc.h"
#include "rtc.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "upnp_mgr.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_cds_callbacks.h"

#include "ums_srs_dm_cbs_dp.h"
#include "ums_srs.h"
#include "ums_srs_dm_dp.h"

/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"

/* semaphore used by UMR_SRS_DM to pend on PCDB search notification(BookingList/BookingInfo) */
extern OS_EVENT* f_ums_srs_dm_pcdb_sync_sem;
/* semaphore used by UMR_SRS_DM to pend on Engine's reply for Signup info related requests */
extern OS_EVENT* f_ums_srs_dm_engine_sync_sem;

/* ULive01277862-Changes in UMS SRS DM to align with latest PCDB Baseline
    Two filters used now to get all USER and REMOTE bookings */
/*Defines used for Get Booking List*/
#define GET_BOOKING_LIST_NUM_SEARCH_PARAMS (2u)

#define ENGINE_SYNC_TIMEOUT_DURATION (500)   /*500 ticks = 5secs*/

#define MAX_RECORD_DEST_MEDIA_STRING_LENGTH (25)

/* event locator string size */
#define MAX_EVENT_SYSTEMLOCATOR_STRING_LENGTH   (25)    /*"on_id.ts_id.serv_id.event_id"*/
/* channel locator string size */
#define MAX_CH_SYSTEMLOCATOR_STRING_LENGTH  (25) /*"on_id.ts_id.serv_id"*/

#define MAX_DB_QUERY_LENGTH         (512)

/* program code sys locator string size */
#define MAX_PROGRAMCODE_SYSTEMLOCATOR_STRING_LENGTH (25)

#define DEFAULT_PROPS    \
            "((ShwItm=1 AND Deletd=0) AND ("
#define DEFAULT_PROPS_END   \
            "))"
#define SRS_DERIVE_BOOKING_SOURCE \
            "(CASE WHEN (BType&1=1) THEN 1 WHEN (BType&128=128) THEN 2 WHEN (BType&2048=2048) THEN 3 WHEN (BType&4=4) THEN 4 WHEN (BType&256=256) THEN 5 WHEN (BType&2=2)AND(ManRec=1) THEN 6 WHEN (BType&4096=4096) THEN 7 END)"
#define SRS_DERIVE_BOOKING_INFO\
            "WHERE program_id"


/* Record Destination type and media type strings */
static char *Recording_Dstn = "Hard Disk Drive";
static char *Recording_Media_Type = "HDD";
static char *Reminder_Dstn = "REMINDER";
static char *Reminder_Media_Type = "REMINDER";

/* ULive01277862-Changes in UMS SRS DM to align with latest PCDB Baseline */
/* Define the bit values representing the properties of the different SRS states*/
#define REC              UMS_CAT_SET_LST(UMS_CAT_LST_RECORDING, UMS_CAT_LST_NB_ON)
#define SB_REC           UMS_CAT_SET_LST(UMS_CAT_LST_SOME_BITS_REC, UMS_CAT_LST_NB_ON)
#define SB_REC_ANY       UMS_CAT_SET_LST(UMS_CAT_LST_SOME_BITS_REC, UMS_CAT_LST_NB_ANY)
#define SB_MISSING       UMS_CAT_SET_LST(UMS_CAT_LST_SOME_BITS_MISSING, UMS_CAT_LST_NB_ON)
#define SB_MISSING_ANY   UMS_CAT_SET_LST(UMS_CAT_LST_SOME_BITS_MISSING, UMS_CAT_LST_NB_ANY)
#define FATAL_ERR        UMS_CAT_SET_LST(UMS_CAT_LST_FATAL_ERROR, UMS_CAT_LST_NB_ON)
#define START_DT_MET     UMS_CAT_SET_LST(UMS_CAT_LST_START_DATE_TIME_MET, UMS_CAT_LST_NB_ON)
#define START_DT_MET_ANY UMS_CAT_SET_LST(UMS_CAT_LST_START_DATE_TIME_MET, UMS_CAT_LST_NB_ANY)
#define END_DT_MET       UMS_CAT_SET_LST(UMS_CAT_LST_END_DATE_TIME_MET, UMS_CAT_LST_NB_ON)
#define END_DT_MET_ANY   UMS_CAT_SET_LST(UMS_CAT_LST_END_DATE_TIME_MET, UMS_CAT_LST_NB_ANY)
#define FB_REC           UMS_CAT_SET_LST(UMS_CAT_LST_FIRST_BITS_REC, UMS_CAT_LST_NB_ON)
#define FB_REC_ANY       UMS_CAT_SET_LST(UMS_CAT_LST_FIRST_BITS_REC, UMS_CAT_LST_NB_ANY)
#define LB_REC           UMS_CAT_SET_LST(UMS_CAT_LST_LAST_BITS_REC, UMS_CAT_LST_NB_ON)
#define LB_REC_ANY       UMS_CAT_SET_LST(UMS_CAT_LST_LAST_BITS_REC, UMS_CAT_LST_NB_ANY)

/* The bit values of each low level bits */
#define TRANS_FROMRESTART_BVAL  (SB_REC_ANY | SB_MISSING | START_DT_MET | FB_REC_ANY)
#define REC_FRSTART_BVAL        (REC | SB_REC | START_DT_MET | FB_REC)
#define REC_RESTART_BVAL        (REC | SB_REC | SB_MISSING | START_DT_MET | FB_REC_ANY)
#define REC_RESTART_ATRISK_BVAL (REC | SB_REC | SB_MISSING | START_DT_MET | FB_REC_ANY)
#define ACTIVE_NOTREC_BVAL      (SB_REC_ANY | SB_MISSING | START_DT_MET | FB_REC_ANY)
#define FULL_BVAL               (SB_REC | START_DT_MET | END_DT_MET | FB_REC | LB_REC)
#define PARTIAL_ENDED_BVAL      (SB_REC | SB_MISSING | START_DT_MET | END_DT_MET | FB_REC_ANY | LB_REC_ANY)
#define PARTIAL_FAILED_BVAL     (SB_REC | SB_MISSING | FATAL_ERR | START_DT_MET_ANY | FB_REC_ANY | LB_REC_ANY)
#define EMPTY_ENDED_BVAL        (SB_MISSING | START_DT_MET_ANY | END_DT_MET)
#define EMPTY_FAILED_BVAL       (SB_MISSING | FATAL_ERR | START_DT_MET_ANY)

/* data structure used to convert XTV/PCDB booking/download state to SRS state */
struct state_mapping {
    DBP_BOOKING_STATUS booking_status;
    DBP_CONTENT_STATUS content_status;
    enum UMS_CAT_State srs_state;
    uint32_t srs_bit_arr;
};

/* data structure used to convert XTV/PCDB reminder state to SRS state */
struct rem_state_mapping
{
    XEVENT_STATUS rem_status;
    enum UMS_CAT_State srs_state;
};

static const struct state_mapping f_record_state_mapping[] = {
                        /* record_status                content_status              SRS STATE  SRS_BIT_ARR      BIT_MASK */
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_ILLEGAL, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_IDLE_READY, 0},

    {(uint32_t)DBP_BOOKING_STATUS_STARTING, DBP_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_ACT_TRANS_FROMST, START_DT_MET},
    {(uint32_t)DBP_BOOKING_STATUS_STARTING, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_TRANS_RESTRT, TRANS_FROMRESTART_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_STARTING, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},

    {(uint32_t)DBP_BOOKING_STATUS_IN_PROGRESS, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_REC_FROMST_OK, REC_FRSTART_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_IN_PROGRESS, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_REC_RESTRT_OK, REC_RESTART_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_IN_PROGRESS, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},

    {(uint32_t)DBP_BOOKING_STATUS_ENDING, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDING, DBP_CONTENT_STATUS_PARTIAL , UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDING, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},

    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_ENDED_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_ALL , UMS_CAT_ST_DONE_FULL, FULL_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},

    {(uint32_t)DBP_BOOKING_STATUS_SUSPENDED, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},

    {(uint32_t)DBP_BOOKING_STATUS_ILLEGAL, DBP_CONTENT_STATUS_ILLEGAL, UMS_CAT_ST_IDLE_READY, 0u}
#if 0
    {(uint32_t)E_PCDB_RECORD_STATUS_FAILED, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_FAILED_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_FAILED, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_FAILED_BVAL}
#endif
};

static const struct state_mapping f_download_state_mapping[] = {
    /* download status                content_status              SRS STATE  SRS_BIT_ARR      BIT_MASK */
        /* download status: STARTING_DOWNLOAD*/
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_ILLEGAL, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_IDLE_READY, 0},
    {(uint32_t)DBP_BOOKING_STATUS_BOOKED, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_IDLE_READY, 0},
        /* download status: STARTING_DOWNLOAD*/
    {(uint32_t)DBP_BOOKING_STATUS_STARTING, DBP_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_ACT_TRANS_FROMST, START_DT_MET},
    {(uint32_t)DBP_BOOKING_STATUS_STARTING, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_TRANS_FROMST, START_DT_MET},
    {(uint32_t)DBP_BOOKING_STATUS_STARTING, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_TRANS_RESTRT, TRANS_FROMRESTART_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_STARTING, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},
        /* download status: STATUS_DOWNLOADING*/
    {(uint32_t)DBP_BOOKING_STATUS_IN_PROGRESS, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_REC_FROMST_OK, REC_FRSTART_BVAL},
    /*  UMS_CAT_ST_ACT_REC_FROMST_OK is set for PARTIAL content status,
    it is because XTV sets the content status as partial for downloaded items.*/
    {(uint32_t)DBP_BOOKING_STATUS_IN_PROGRESS, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_REC_FROMST_OK, REC_FRSTART_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_IN_PROGRESS, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},
        /* download status: ENDING_DOWNLOAD*/
    {(uint32_t)DBP_BOOKING_STATUS_ENDING, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDING, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDING, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
        /* download status: ENDED*/
    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_ENDED_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_ALL, UMS_CAT_ST_DONE_FULL, FULL_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_ENDED, DBP_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},
        /* download status: SUSPENDED*/
    {(uint32_t)DBP_BOOKING_STATUS_SUSPENDED, DBP_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)DBP_BOOKING_STATUS_SUSPENDED, DBP_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
        /* download status: ILLEGAL*/
    {(uint32_t)DBP_BOOKING_STATUS_ILLEGAL, DBP_CONTENT_STATUS_ILLEGAL, UMS_CAT_ST_IDLE_READY, 0u},
#if 0
        /* download status: FAILED */
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_FAILED, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_FAILED_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_FAILED, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_FAILED_BVAL}
#endif
};

/* reminder states */
static const struct rem_state_mapping f_rem_state_mapping[] = {
    /*  reminder status                    SRS State */
    {E_XEVENT_STAT_ILLEGAL, UMS_CAT_ST_IDLE_READY},
    {E_XEVENT_STAT_REMIND, UMS_CAT_ST_IDLE_READY},
    {E_XEVENT_STAT_REMINDED, UMS_CAT_ST_DONE_FULL},
    {E_XEVENT_REMIND_STAT_FAILED, UMS_CAT_ST_DONE_EMPTY}
};

#define DB_BOOKING_SOURCE_USER              1
#define DB_BOOKING_SOURCE_REMOTE            2

static void InitialiseBookingInfo(struct UMS_CAT_Booking_Info *booking);
static STATUS FreeBookingInfo(struct UMS_CAT_Booking_Info *booking);
static STATUS FreeCdsEpgBookingInfo(SYSTEMLOCATOR_Handle event_loc_handle);
static STATUS FreeCdsNonEpgBookingInfo(SYSTEMLOCATOR_Handle rb_loc_handle);
static STATUS FreeProgramCodeBookingInfo(UBYTE *program_code);
static BOOLEAN CompareEventCurrentEndTime(struct UMS_CAT_Booking_Info *booking);


/*******************************************************************************
                        UMS DM CALLBACKS
*******************************************************************************/

/****************************************************************************
 *  Function Name : UMS_DM_CAT_StartSession
 *  Description   :
 *  Parameters    :
 *
 *  Changes       : None
 *  Returns       : UMS_BM_STATUS_FAILED => Failed
 *                  UMS_BM_STATUS_OK => success
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_StartSession(void)
{
    return UMS_CAT_STATUS_OK;
}

/****************************************************************************
 *  Function Name : UMS_DM_CAT_StopSession
 *  Description   :
 *  Parameters    :
 *
 *  Changes       : None
 *  Returns       : UMS_BM_STATUS_FAILED => Failed
 *                  UMS_BM_STATUS_OK => success
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_StopSession(void)
{
    return UMS_CAT_STATUS_OK;
}

/***********************************************************************************
 *  Function Name : CompareEventCurrentEndTime
 *  Description   : compares system current and booking end time to find the SRS
                    record state while record status RECORD/DOWNLOAD ENDED with
                    content status PARTIAL
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *  Changes       :
 *  Returns       : TRUE => if (current_time < booking_end_time)
 *                  FALSE => if (current_time >= booking_end_time)
 ************************************************************************************/
static BOOLEAN CompareEventCurrentEndTime(struct UMS_CAT_Booking_Info *booking)
{
    STATUS status = ERROR;
    SYSTEMTIME_TIMEDATE booking_end_time;
    ULONG current_time = 0u;
    NDS_TIME nds_time = {0};
    BOOLEAN is_stopped = FALSE;

    booking_end_time = booking->time + booking->duration;

    /* get system current time */
    status = GetUtcNdsCurrentTime(&nds_time);

    if(OK == status)
    {
        current_time = ConvertNdsTimeToTimeStamp(&nds_time);

        /* if the system current time is less then event end time,
        then we decide that event has not been expired, but it is suspended
        from recording/downloading by the user */
        if(current_time < booking_end_time)
        {
            is_stopped = TRUE;
        }
        /* ELSE: the recording has been ended with event expiry time */
    }

    return (is_stopped);
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetBookingsList
 *  Description   : Callback to fetch the list of bookings from PCDB
 *  Parameters    : [in]  filter => filter to indicate if all bookings are required
 *                                  or all bookings except bookings in signup.
 *                  [out] list => List containing the found program ids
 *                  [out] n_bookings => Number of booking ids found.
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Results fetched successfully
 *                  UMS_CAT_STATUS_FAILED => Failure
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid parameter for search
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetBookingsList(enum UMS_CAT_BookingsFilter filter,UMS_CAT_LIST_HANDLE *list,uint32_t *n_bookings)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    EMD_PLANNER_PROP        req_prop_list[1] = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RESULT      content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    UBYTE sql_query[MAX_DB_QUERY_LENGTH] = "";
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = NULL;
    ULONG indx = 0;

    uint32_t    query_length=0;

    UMS_SRS_DM_FUNC_ENTRY();

    /*Check for valid parameter*/
    if(((filter != UMS_CAT_BF_ALL_BOOKINGS)&&(filter != UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP))||(list == NULL)||(n_bookings == NULL))
    {
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /*Check whether PPVRDB is ready or not*/
        if(UMS_SRS_DM_isPlannerDBReady() == XFALSE)
        {
            sys_status = UMS_CAT_STATUS_FAILED;
        }
    }
    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        UMS_SRS_DM_FUNC_EXIT(sys_status);
        return sys_status;
    }

    content_request.content_req_prop.num_props = 1;
    content_request.content_req_prop.prop_id_list = &req_prop_list[0];

    /* Default criteria to get valid record */
    query_length += sprintf((char *)sql_query+query_length,
                "%s",
                DEFAULT_PROPS
                );

    if(UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP == filter)
    {
        query_length = sprintf((char *)sql_query+query_length,
                        "( %s %s %u",
                        SRS_DERIVE_BOOKING_SOURCE,
                        SQL_EQUALS,
                        DB_BOOKING_SOURCE_REMOTE
                        );
        query_length += sprintf((char *)sql_query+query_length,
                        "OR %s %s %u)",
                        SRS_DERIVE_BOOKING_SOURCE,
                        SQL_EQUALS,
                        DB_BOOKING_SOURCE_USER
                        );
    }
    else
    {
        query_length = sprintf((char *)sql_query,
                        " %s %s %u",
                        PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID),
                        SQL_NOT_EQUALS,
                        0
                        );
    }

    /* End Default criteria's brace "))" */
    query_length += sprintf((char *)sql_query+query_length,
                "%s",
                DEFAULT_PROPS_END
                );

    content_request.filter_str = sql_query;

    /*Get a LIST for this session*/
    sys_status = DBP_GetContentCountByFilter(&sql_query[0],&content_request.num_of_req_results);
    if (sys_status != DP_API_STATUS_OK)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           __FUNCTION__,
                           "DBP_GetContentCountByFilter FAILED "));

        *n_bookings = 0;
        *list = UMS_CDS_NULL_LIST_HANDLE;

        sys_status = UMS_CAT_STATUS_FAILED;

        UMS_SRS_DM_FUNC_EXIT(sys_status);
        return sys_status;
    }
    else if(content_request.num_of_req_results == 0)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          __FUNCTION__,
                           "No objects matching the criteria found"));

        /* If there are no objects matching the criteria then we should return
                        Ok with num of items as 0 */
        *n_bookings = 0;
        *list = UMS_CDS_NULL_LIST_HANDLE;

        sys_status = UMS_CAT_STATUS_OK;

        UMS_SRS_DM_FUNC_EXIT(sys_status);
        return sys_status;
    }

    if (UMS_SRS_DM_GetFreeListHandle(&list_handle) == OK)
    {
        list_handle->total_num_of_results = content_request.num_of_req_results;

        /* Alloc - memory resource for content */
        content_result.content_res_props =
            UPNP_MGR_MemoryAllocate(sizeof(DBP_CONTENT_RES_PROP_VALUE) *    \
                content_request.num_of_req_results *                        \
                    content_request.content_req_prop.num_props);

        if (NULL == content_result.content_res_props)
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Alloc Failed Size[%d]",
                (sizeof(DBP_CONTENT_RES_PROP_VALUE) * content_request.content_req_prop.num_props * content_request.num_of_req_results)));
            sys_status = UMS_CAT_STATUS_FAILED;
        }
        else
        {
            list_handle->object_ids = (ULONG *)UPNP_MGR_MemoryAllocate(list_handle->total_num_of_results * sizeof(ULONG));
            if(list_handle->object_ids != NULL)
            {
                /*Assign the integer allocated memory individually to the content*/
                for (indx = 0; indx < content_request.num_of_req_results; indx++)
                {
                    content_result.content_res_props[indx].integer_value = (list_handle->object_ids) + indx;
                }
            }
            else
            {
                UPNP_MGR_MemoryFree(content_result.content_res_props);
                content_result.content_res_props = NULL;
                /*Making the session handle to invalid, so that the list handle can be reused*/
                list_handle->pcdb_session_handle = DB_INVALID_SESSION_HANDLE;

                UMS_SRS_DM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                   __FUNCTION__,
                                   "Cannot allocate memory to store results "));
                sys_status = UMS_CAT_STATUS_FAILED;
            }
        }
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          __FUNCTION__,
                           "GetFreeListHandle failed"));
        sys_status = UMS_CAT_STATUS_FAILED;
    }


    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        *n_bookings = 0;
        *list = UMS_CAT_NULL_LIST_HANDLE;
        /*Making the session handle to invalid, so that the list handle can be reused*/
        list_handle->pcdb_session_handle = DB_INVALID_SESSION_HANDLE;

        UMS_SRS_DM_FUNC_EXIT(sys_status);
        return sys_status;
    }

    sys_status = DBP_GetContent(&content_request, &content_result);
    if(sys_status == DP_API_STATUS_OK)
    {
        if(content_result.total_available_results <= 0)
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              __FUNCTION__,
                               "No objects matching the criteria found"));

            /* If there are no objects matching the criteria then we should return
                            Ok with num of items as 0 */
            *n_bookings = 0;
            *list = UMS_CAT_NULL_LIST_HANDLE;

            UPNP_MGR_MemoryFree(content_result.content_res_props);
            content_result.content_res_props = NULL;
            UPNP_MGR_MemoryFree(list_handle->object_ids);
            list_handle->object_ids = NULL;
            /*Making the session handle to invalid, so that the list handle can be reused*/
            list_handle->pcdb_session_handle = DB_INVALID_SESSION_HANDLE;

            sys_status = UMS_CAT_STATUS_OK;
        }
        else
        {
            *n_bookings = content_result.total_available_results;
            *list = (UMS_CAT_LIST_HANDLE)list_handle;

            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              __FUNCTION__,
                               "Successful *list = 0x%x *total_num_items = %lu",
                               *list, *n_bookings));

            sys_status = UMS_CAT_STATUS_OK;
        }
    }
    else
    {
        /* Free resources either the callback failed or no matching objects were found */
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          __FUNCTION__,
                          " Callback operation failed "));

        UPNP_MGR_MemoryFree(content_result.content_res_props);
        content_result.content_res_props = NULL;
        UPNP_MGR_MemoryFree(list_handle->object_ids);
        list_handle->object_ids = NULL;
        /*Making the session handle to invalid, so that the list handle can be reused*/
        list_handle->pcdb_session_handle = DB_INVALID_SESSION_HANDLE;
        sys_status = UMS_CAT_STATUS_FAILED;
    }
    /* success case free "result props"; "object ids" will be released in freeList call*/
    if (content_result.content_res_props)
    {
        UPNP_MGR_MemoryFree(content_result.content_res_props);
        content_result.content_res_props = NULL;
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetBookingId
 *  Description   : Callback to fetch from 'list', the booking id of the booking
 *                  indicated by 'booking_index'
 *  Parameters    : [in]  list => List containing the booking ids
 *                  [in] booking_index => The index of the booking from the booking list
 *                                         whose booking id is enquired
 *                  [out] booking_id => Booking id of the booking
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_FAILED => Failure
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid parameter
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetBookingId(UMS_CAT_LIST_HANDLE list,uint32_t booking_index,uint32_t *booking_id)
{
    SYSTEM_STATUS status = UMS_CAT_STATUS_INVALID_PARAMETER;
    STATUS is_list_valid = NOT_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *search_list = NULL;

    UMS_SRS_DM_FUNC_ENTRY();

    /* check whether this list handle is valid */
    is_list_valid = UMS_SRS_DM_IsValidListHandle((UMS_SRS_DM_SEARCH_LIST_HANDLE *)list);

    if((is_list_valid == OK)&&(booking_id != NULL))
    {
        status = UMS_CAT_STATUS_FAILED;
        search_list = (UMS_SRS_DM_SEARCH_LIST_HANDLE *)list;
        if(booking_index < search_list->total_num_of_results)
        {
            *booking_id = search_list->object_ids[booking_index];
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Booking ID fetched: %d",*booking_id));
            status = UMS_CAT_STATUS_OK;
        }
    }
    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetBookingInfo
 *  Description   : Fetches the booking info of the booking ID from PCDB
 *  Parameters    : [in] list_handle, PCDB search list handle
                    [in]  booking_id => Booking ID of the booking
 *                  [out] *booking => Structure holding the booking info
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_FAILED => Failure
 *                  UMS_CAT_STATUS_BOOKING_NOT_FOUND => Booking ID passed is invalid
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetBookingInfo(UMS_CAT_LIST_HANDLE list_handle, uint32_t booking_id,struct UMS_CAT_Booking_Info *booking)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;
    BOOLEAN is_reminder = FALSE;
    BOOLEAN is_record = TRUE;
    XBOOL   is_manual       = XFALSE;
    XBOOL   is_download     = XFALSE;
    XBOOL   is_auto_tune    = XFALSE;
    USHORT client_bits = 0;
    DBP_BOOKING_TYPE      booking_type = F_XBOOKING_TYPE_UNDEF;
    DVB_EVENT_REF event_ref = {0};
    USHORT series_id = 0;
    UBYTE event_syslocator_string[MAX_EVENT_SYSTEMLOCATOR_STRING_LENGTH + 1] = {0};
    UBYTE ch_locator_string[MAX_CH_SYSTEMLOCATOR_STRING_LENGTH + 1] = {0};
    DBP_BOOKING_STATUS booking_status = DBP_BOOKING_STATUS_ILLEGAL;
    ULONG rem_booking_status = 0;
    DBP_STREAM_DEFINITION_TYPE stream_definition = DBP_STREAM_DEFINITION_TYPE_UNDEF;
    DBP_CONTENT_STATUS content_status = DBP_CONTENT_STATUS_ILLEGAL;
    uint32_t indx = 0u;
    BOOLEAN is_temp_record = FALSE;
    DBP_BOOKING_DETAILS  booking_details;
    ULONG rec_booking_status = 0;
    BOOLEAN is_stopped = FALSE;
    ULONG signup_id = 0;
    USHORT  dvbstrlen =0;
    UBYTE   title_str[MAX_DVB_TITLE + 1] = {0};

    DBP_CONTENT_PROPERTY ppvr_res_content[] =   {
                                                    {EMD_PLANNER_PROP_CLIENT_BITS}, /*0*/
                                                    {EMD_PLANNER_PROP_BOOKING_TYPE}, /*1*/
                                                    {EMD_PLANNER_PROP_EVENT_START_TIME}, /*2*/
                                                    {EMD_PLANNER_PROP_DURATION}, /*3*/
                                                    {EMD_PLANNER_PROP_STRATEGY_RECORD}, /*4*/
                                                    {EMD_PLANNER_PROP_STRATEGY_REMIND}, /*5*/
                                                    {EMD_PLANNER_PROP_EVENT_REF}, /*6*/
                                                    {EMD_PLANNER_PROP_SERIES_ID}, /*7*/
                                                    {EMD_PLANNER_PROP_TITLE}, /*8*/
                                                    {EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS}, /*9*/
                                                    {EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE}, /*10*/
                                                    {EMD_PLANNER_PROP_CONTENT_STATUS}, /*11*/
                                                    {EMD_PLANNER_PROP_TEMP_BOOKED}, /*12*/
                                                    {EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT}, /*13*/
                                                    {EMD_PLANNER_PROP_IS_MANUAL_RECORD}, /*14*/
                                                    {EMD_PLANNER_PROP_IS_AUTO_TUNE},/*15*/
                                                    {EMD_PLANNER_PROP_XTV_EVENT_STATUS},/*16*/
                                                    {EMD_PLANNER_PROP_RECORD_BOOKING_STATUS},/*17*/
                                                    {EMD_PLANNER_PROP_SIGNUP_HDL_ID}/*18*/
                                                };

    UMS_SRS_DM_FUNC_ENTRY();

    /*Check for valid parameter*/
    if(booking == NULL)
    {
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /*Check whether PPVRDB is ready or not*/
        if(UMS_SRS_DM_isPlannerDBReady() == XFALSE)
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PlannerDB not ready !!"));
            sys_status = UMS_CAT_STATUS_FAILED;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        do
        {
            /* Initialising structure members to default values */
            InitialiseBookingInfo(booking);

            result.num_of_properties = sizeof(ppvr_res_content)/sizeof(DBP_CONTENT_PROPERTY);
            result.content_property =  &ppvr_res_content[0];

            /* Initialize the result properties */
            ppvr_res_content[6].property_value.priv_value.priv_value = (void *)&event_ref;
            ppvr_res_content[6].property_value.priv_value.size = sizeof (DVB_EVENT_REF);
            /* Allocate memory to hold booking title */
            booking->title = (UBYTE *)UPNP_MGR_MemoryAllocate(MAX_DVB_TITLE+1);
            if(NULL != booking->title)
            {
                ppvr_res_content[8].property_value.char_value.char_value = (UBYTE *)booking->title;
                ppvr_res_content[8].property_value.char_value.length = MAX_DVB_TITLE+1;
            }
            else
            {
                sys_status = UMS_CAT_STATUS_FAILED;
                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !!"));
                break;
            }

            sys_status = DBP_GetContentProperties (booking_id, &result);

            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                client_bits = ppvr_res_content[0].property_value.integer_value;
                booking_type = ppvr_res_content[1].property_value.integer_value;
                booking->time = ppvr_res_content[2].property_value.integer_value;
                booking->duration = ppvr_res_content[3].property_value.integer_value;
                is_record = ppvr_res_content[4].property_value.integer_value;
                is_reminder = ppvr_res_content[5].property_value.integer_value;
                series_id = ppvr_res_content[7].property_value.integer_value;
                booking_status = ppvr_res_content[9].property_value.integer_value;
                stream_definition = ppvr_res_content[10].property_value.integer_value;
                content_status = ppvr_res_content[11].property_value.integer_value;
                is_temp_record = ppvr_res_content[12].property_value.integer_value;
                is_download = ppvr_res_content[13].property_value.integer_value;
                is_manual = ppvr_res_content[14].property_value.integer_value;
                is_auto_tune = ppvr_res_content[15].property_value.integer_value;
                rem_booking_status = ppvr_res_content[16].property_value.integer_value;
                rec_booking_status = ppvr_res_content[17].property_value.integer_value;
                signup_id = ppvr_res_content[18].property_value.integer_value;

                sys_status = PVRQUERY_Util_PopulateBookingDetails(is_reminder,is_record,is_manual,is_download,is_auto_tune,booking_type,&booking_details);

                if (sys_status != OK)
                {
                    UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                           "UMS_DM_CAT_GetBookingInfo",
                           " PVRQUERY_Util_PopulateBookingDetails fails "));
                    sys_status = UMS_CAT_STATUS_FAILED;
                    break;
                }
                else
                {
                    sys_status = UMS_CAT_STATUS_OK;
                }
                memcpy(title_str, (UBYTE *)booking->title, MAX_DVB_TITLE);
                DvbStringLength((const UBYTE *)title_str, &dvbstrlen);
                memset(booking->title,0,MAX_DVB_TITLE+1);
                if(UMS_DM_MW_ConvertEncTypeDVBToUTF8(booking->title,(UBYTE *) title_str,dvbstrlen,MAX_DVB_TITLE+1)!= OK)
                {
                    memcpy(booking->title, title_str,MAX_DVB_TITLE);
                }
                switch (booking_details.booking_source)
                {
                    case DBP_BOOKING_SOURCE_TIME_BASED_SIGNUP:
                        booking->srs_class = UMS_CAT_SRS_CLASS_CDSNONEPG;
                        break;

                    case DBP_BOOKING_SOURCE_PUSH_SIGNUP:
                        booking->srs_class = UMS_CAT_SRS_CLASS_CONTENTID;
                        break;

                    case DBP_BOOKING_SOURCE_SERIES_SIGNUP:
                        booking->srs_class = UMS_CAT_SRS_CLASS_CONTENTID;
                        break;

                    default:
                        if(DBP_BOOKING_BASE_TYPE_DOWNLOAD == booking_details.base_type)
                        {
                            booking->srs_class = UMS_CAT_SRS_CLASS_PROGRAMCODE;
                        }
                        else if(DBP_BOOKING_BASE_TYPE_EPG == booking_details.base_type)
                        {
                            booking->srs_class = UMS_CAT_SRS_CLASS_CDSEPG;
                        }
                        else if(DBP_BOOKING_BASE_TYPE_TIMER == booking_details.base_type)
                        {
                            booking->srs_class = UMS_CAT_SRS_CLASS_CDSNONEPG;
                        }
                        else
                        {
                            booking->srs_class = UMS_CAT_SRS_CLASS_UNDEF;
                            sys_status = UMS_CAT_STATUS_FAILED;
                            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid SRS class !!"));
                            break;
                        }
                        break;
                }

                /* Allocating memory for strings, this will be freed in the FreeBookingInfo */
                booking->recording_storage_unit = (UMS_String)UPNP_MGR_MemoryAllocate(MAX_RECORD_DEST_MEDIA_STRING_LENGTH + 1);
                booking->recording_media_type = (UMS_String)UPNP_MGR_MemoryAllocate(MAX_RECORD_DEST_MEDIA_STRING_LENGTH + 1);

                if((NULL != booking->recording_storage_unit) &&
                                    (NULL != booking->recording_media_type))
                {
                    if((is_record) || (DBP_BOOKING_BASE_TYPE_DOWNLOAD == booking_details.base_type))
                    {
                        strcpy((char *)booking->recording_storage_unit, (char *)Recording_Dstn);
                        strcpy((char *)booking->recording_media_type, (char *)Recording_Media_Type);
                    }
                    else if(is_reminder)
                    {
                        strcpy((char *)booking->recording_storage_unit, (char *)Reminder_Dstn);
                        strcpy((char *)booking->recording_media_type, (char *)Reminder_Media_Type);
                    }
                    else
                    {
                        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Booking type is undefined for destination  !!"));
                        sys_status = UMS_CAT_STATUS_FAILED;
                        break;
                    }
                }
                else
                {
                    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !!"));
                    sys_status =  UMS_CAT_STATUS_FAILED;
                    break;
                }

                /* Update class specific info */
                switch(booking->srs_class)
                {
                    case UMS_CAT_SRS_CLASS_CDSEPG:
                    {
                        /* creating system locator string */
                        snprintf((char *)event_syslocator_string,MAX_EVENT_SYSTEMLOCATOR_STRING_LENGTH,"%hu.%hu.%hu.%hu",
                                 event_ref.original_network_id, event_ref.transport_stream_id, event_ref.service_id, event_ref.event_id);
                        /* system locator creation for event locator */
                        sys_status = SYSTEMLOCATOR_Create((uint8_t *)event_syslocator_string, &(booking->u.cds_epg.event));

                        if(!SYSTEM_STATUS_IS_OK(sys_status))
                        {
                            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"LOCATOR creation Failed !!"));
                            sys_status = UMS_CAT_STATUS_FAILED;
                            break;
                        }
                        else
                        {
                            sys_status = UMS_CAT_STATUS_OK;
                        }
                    }
                    break;

                    case UMS_CAT_SRS_CLASS_CDSNONEPG:
                    {
                        /* TBR and Review Buffer Booking Info */
                        /* how do we differentiate TBR and RB ? */
                        booking->u.cds_non_epg.signup_id = signup_id;
                        if(UMS_CAT_UNDEFINED_SIGNUP_ID == signup_id)
                        {
                            /* RB booking */
                            /* Once REVIEWBUFFER container is defined */
                            booking->u.cds_non_epg.review_buff_loc = SYSTEMLOCATOR_NULL_HANDLE;
                        }
                        else
                        {
                            /* manual booking(TBR) */
                            /* Once TUNER container is defined */
                        }
                    }
                    break;

                    case UMS_CAT_SRS_CLASS_CONTENTID:
                    {
                        /* SERIES and PUSH Bookings Info */
                        if (DBP_BOOKING_SOURCE_SERIES_SIGNUP == booking_details.booking_source)
                        {
                            booking->u.content_id.id = series_id;
                            booking->u.content_id.type = UMS_CAT_CT_SERIES;
                            booking->u.content_id.signup_id = signup_id;
                        }
                        else if (DBP_BOOKING_SOURCE_PUSH_SIGNUP == booking_details.booking_source)
                        {
                            booking->u.content_id.id = series_id;
                            booking->u.content_id.type = UMS_CAT_CT_PUSH;
                            booking->u.content_id.signup_id = signup_id;
                        }
                        else
                        {
                            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"UMS_CAT_SRS_CLASS_CONTENTID Failed !!"));
                            sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                            break;
                        }
                    }
                    break;

                    case UMS_CAT_SRS_CLASS_PROGRAMCODE:
                    {
                        /* SIGNUP ID is not applicable for PDL content */
                        booking->u.program_code.signup_id = UMS_CAT_UNDEFINED_SIGNUP_ID;

                        /* Allocating memory for program_code string*/
                        booking->u.program_code.code = (UMS_String)UPNP_MGR_MemoryAllocate(MAX_PROGRAMCODE_SYSTEMLOCATOR_STRING_LENGTH + 1);
                        if(NULL != booking->u.program_code.code)
                        {
                            /* Here need to get the asset-id once PDL/VOD defined */
                            strcpy((char *)booking->u.program_code.code, (char *)"Not Supported");
                        }
                        else
                        {
                            sys_status = UMS_CAT_STATUS_FAILED;
                            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Mem Allocation Failed !!"));
                            break;
                        }
                    }
                    break;

                    default:
                    {
                        sys_status = UMS_CAT_STATUS_FAILED;
                        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Undefined class Failed!!"));
                        break;
                    }
                    break;
                }

                /* creating sys locator string */
                snprintf((char *)ch_locator_string,MAX_CH_SYSTEMLOCATOR_STRING_LENGTH,"%hu.%hu.%hu",
                                            event_ref.original_network_id, event_ref.transport_stream_id, event_ref.service_id);

                /* system locator creation for locator string */
                if(!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)ch_locator_string, &(booking->channel))))
                {
                    sys_status = UMS_CAT_STATUS_FAILED;
                    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"SYSTEMLOCATOR_Create Failed !!"));
                    break;
                }

                /* Updating HD status*/
                booking->is_hd = (stream_definition == DBP_STREAM_DEFINITION_TYPE_VIDEO_HD)? true: false;

                /* Booking state update */
                if(booking_details.booking_type == DBP_BOOKING_PRI_TYPE_REMINDER)
                {
                    for (indx = 0u; indx < ARRAY_SIZE(f_rem_state_mapping); indx++)
                    {
                        if ((uint32_t)f_rem_state_mapping[indx].rem_status == rem_booking_status)
                        {
                            booking->booking_state.state = f_rem_state_mapping[indx].srs_state;
                            /* Low level bits is not needed for reminder as UPNP SPEC doesn't specify REMINDERS */
                            booking->booking_state.low_level_state_bit_arr = 0u;
                            break;
                        }
                    }
                }
                else if(booking_details.booking_type == DBP_BOOKING_PRI_TYPE_DOWNLOAD)
                {
                    if (is_temp_record)
                    {
                        booking->booking_state.state = UMS_CAT_ST_IDLE_ATRISK;
                        booking->booking_state.task_err = UMS_CAT_TASK_ERR_UNDEF;
                        booking->booking_state.low_level_state_bit_arr = 0u;
                        if ((CLIENT_BIT_MASK)client_bits & CLIENT_BIT_MASK_PURCHASE_REQUIRED)
                        {
                            booking->booking_state.task_err = UMS_CAT_TASK_ERR_PPV;
                            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,
                                "Purchase needed"));
                        }
                    }
                    else
                    {
                        for (indx = 0u; indx < ARRAY_SIZE(f_download_state_mapping); indx++)
                        {
                            if (f_download_state_mapping[indx].booking_status == booking_status)
                            {
                                if(f_download_state_mapping[indx].content_status == content_status)
                                {
                                    /* srs state */
                                    booking->booking_state.state = f_download_state_mapping[indx].srs_state;
                                    /* low level bits */
                                    booking->booking_state.low_level_state_bit_arr = f_download_state_mapping[indx].srs_bit_arr;
                                    /* found the entry, break from the loop */
                                    break;
                                }
                            }
                        }
                    }
                }
                else if(booking_details.booking_type == DBP_BOOKING_PRI_TYPE_RECORD)
                {
                    /* If the Recording is stopped because of some errors or user stopped
                                        it, can be restarted for recording by enabling the Record Task again.
                                        Enabling will only succeed if the booking is in the ACTIVE state
                                        (state >= UMS_CAT_ST_ACT_TRANS_FROMST) && (state < UMS_CAT_ST_DONE_FULL)
                                        */
                    if(((uint32_t)DBP_BOOKING_STATUS_ENDED == rec_booking_status) &&
                        (E_XCONTENT_STATUS_PARTIAL == content_status))
                    {
                        is_stopped = CompareEventCurrentEndTime(booking);

                        if(TRUE == is_stopped)
                        {
                            booking->booking_state.state = UMS_CAT_ST_ACT_NOTRECORDING;
                            booking->booking_state.low_level_state_bit_arr = ACTIVE_NOTREC_BVAL;
                        }
                    }

                    /* if record status of the booking is not ENDED, map a proper SRS state from the Table */
                    if(FALSE == is_stopped)
                    {
                        for (indx = 0u; indx < ARRAY_SIZE(f_record_state_mapping); indx++)
                        {
                            if (f_record_state_mapping[indx].booking_status == rec_booking_status)
                            {
                                if(f_record_state_mapping[indx].content_status == content_status)
                                {
                                    /* srs state */
                                    booking->booking_state.state = f_record_state_mapping[indx].srs_state;
                                    /* low level bits */
                                    booking->booking_state.low_level_state_bit_arr = f_record_state_mapping[indx].srs_bit_arr;
                                    /* found the entry, break from the loop */
                                    break;
                                }
                            }
                        }
                    }
                }
                else
                {
                    /* PCDB_BOOK_TYPE_SW_DOWNLOAD, PCDB_BOOK_TYPE_LAST */
                    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid booking type !!"));
                    sys_status = UMS_CAT_STATUS_FAILED;
                    break;
                }
            }
            else
            {
                sys_status = UMS_CAT_STATUS_FAILED;
                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"DBP_GetContentProperties Failed !!"));
            }
        }while (0);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking info fetching failed"));
            /* Freeing booking info already filled */
            (void)FreeBookingInfo(booking);
        }

    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);

    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_FreeBookingInfo
 *  Description   : Frees any resources used during fetching Booking info, called by UMS
 *  Parameters    : [in] booking => Booking info to be freed
 *
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid input
 *                  UMS_CAT_STATUS_FAILED if failed
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_FreeBookingInfo(struct UMS_CAT_Booking_Info *booking)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;
    UMS_SRS_DM_FUNC_ENTRY();

    if(NULL != booking)
    {
        /* Free booking info */
        if(OK != FreeBookingInfo(booking))
        {
            sys_status = UMS_CAT_STATUS_FAILED;
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking Info freeing failed !!"));
        }
    }
    else
    {
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetSignupsList
 *  Description   : Callback to fetch the list of signups to UMS
 *  Parameters    : [out] *list => Passed to UMS holding the list handle
 *                  [out] *n_signups => Number of signups passed to UMS
 *
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_INVALID_PARAMETER => The parameters passed are invalid
 *                  UMS_CAT_STATUS_FAILED => Failed to get the signups list
 *                  UMS_CAT_STATUS_OK => Successfully got the signups list
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetSignupsList(UMS_CAT_LIST_HANDLE *list,uint32_t *n_signups)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    STATUS status = NOT_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = NULL;
    PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
    USHORT desc_bytes_added = 0;
    UBYTE desc_len = 0;
    UBYTE sem_err = 0;

    UMS_SRS_DM_FUNC_ENTRY();

    if((list != NULL)&&(n_signups != NULL))
    {
        sys_status = UMS_CAT_STATUS_FAILED;

        /*Create the private data to be passed, this will be required to store the signup ids*/
        status = UMS_SRS_DM_GetFreeListHandle(&list_handle);

        if(status == OK)
        {
            desc_len = GET_SIGNUP_IDS_DESC_LENGTH;
            descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);

            if(descriptor.desc_buffer != NULL)
            {
                UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Memory allocated for descriptor"));
                /*Initialize the descriptor creation*/
                memset(descriptor.desc_buffer,0x0,desc_len);

                /*Add tag to descriptor,length => 2 bytes*/
                AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_GET_SIGNUP_IDS,&desc_bytes_added);

                /*Add descriptor length,length => 2 bytes*/
                AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

                /*Add private data. This is the list handle where the signup list will be stored*/
                AddLongToDescriptor(descriptor.desc_buffer,(ULONG)list_handle,&desc_bytes_added);
                UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"List handle passed to Engine: %#X",list_handle));

                /*Add signup type, length => 1 byte*/
                AddByteToDescriptor(descriptor.desc_buffer,(UBYTE)SIGNUP_TYPE_ALL,&desc_bytes_added);

                /* store private data to validate reply from Engine */
                StorePrivateData((uint32_t *)list_handle);

                /*Post the descriptor to Engine*/
                if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
                {
                    /* waiting(5 sec) on sem to recieve reply from Engine */
                    UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Event posted to Engine. Waiting on Semaphore"));
                    OSSemPend(f_ums_srs_dm_engine_sync_sem,ENGINE_SYNC_TIMEOUT_DURATION,&sem_err);

                    if(sem_err == OS_NO_ERR)
                    {
                        sys_status = UMS_CAT_STATUS_OK;

                        /* search status is updated by Engine in the reply */
                        if(list_handle->signup_search_status == SRS_STATUS_OK)
                        {
                            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Valid Signups received"));
                            *list = (UMS_CAT_LIST_HANDLE)list_handle;
                            *n_signups = list_handle->total_num_of_results;
                        }
                        else
                        {
                            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"No Signups received"));
                            *n_signups = 0u;

                            /*Free the list handle allocated*/
                            UMS_DM_CAT_FreeList((UMS_CAT_LIST_HANDLE)list_handle);
                        }
                    }
                    else
                    {
                        /* CLEARING PRIV DATA */
                        ClearPrivateData();
                        /*Free the list handle allocated*/
                        UMS_DM_CAT_FreeList((UMS_CAT_LIST_HANDLE)list_handle);
                        *n_signups = 0u;
                        /* request TIMEOUT */
                        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"No reply received from Engine. Semaphore Timed out"));
                        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Returning Failed"));
                    }
                }
                else
                {  /* Freeing descriptor memory */
                    UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
                }
            }
        }
    }
    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}


/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetSignupId
 *  Description   : Callback to fetch from 'list', the sigunp id of the signup
 *                  indicated by 'sigunp_index'
 *  Parameters    : [in]  list => List containing the signup ids
 *                  [out] signup_index => The index of the signup from the signup list
 *                                         whose signup id is enquired
 *                  [out] signup_id => signup id of the signup
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_FAILED => Failure
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid parameter
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetSignupId(UMS_CAT_LIST_HANDLE list,uint32_t signup_index,uint32_t *signup_id)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *search_list = NULL;
    STATUS is_list_valid = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    is_list_valid = UMS_SRS_DM_IsValidListHandle((UMS_SRS_DM_SEARCH_LIST_HANDLE *)list);

    if((OK == is_list_valid) && (NULL != signup_id))
    {
        sys_status = UMS_CAT_STATUS_FAILED;
        search_list = (UMS_SRS_DM_SEARCH_LIST_HANDLE *)list;

        if(signup_index < search_list->total_num_of_results)
        {
            *signup_id = search_list->object_ids[signup_index];
            sys_status = UMS_CAT_STATUS_OK;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}


/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetBookingsInSignup
 *  Description   : Callback to fetch the booking in a signup
 *  Parameters    : [in]  signup_id => The signup id to fetch the bookings from
 *                  [out] *signup => The structure holding the booking ids and
 *                                   number of booking present in signup
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_FAILED => Failure
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid parameter
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetBookingsInSignup(uint32_t signup_id,struct UMS_CAT_Signup_Bookings *signup)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    UMS_SRS_DM_GET_SIGNUP_BOOKINGS_PRIV_DATA priv_data;
    PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
    USHORT desc_bytes_added = 0;
    UBYTE desc_len = 0;
    UBYTE sem_err = 0;

    UMS_SRS_DM_FUNC_ENTRY();

    if(NULL != signup)
    {
        sys_status = UMS_CAT_STATUS_FAILED;
        desc_len = GET_BOOKINGS_IN_SIGNUP_DESC_LENGTH;
        descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
        if(descriptor.desc_buffer != NULL)
        {
            /*Initialize the descriptor creation*/
            memset(descriptor.desc_buffer,0x0,desc_len);

            /*Add tag to descriptor,length => 2 bytes*/
            AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_GET_BOOKINGS_IN_SIGNUP,&desc_bytes_added);

            /*Add descriptor length,length => 2 bytes*/
            AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

            priv_data.signup_id = signup_id;
            priv_data.signup = signup;
            priv_data.signup_search_status = SRS_STATUS_OK;
            /*Add private data. This is the list handle where the signup list will be stored*/
            AddLongToDescriptor(descriptor.desc_buffer,(ULONG)&priv_data,&desc_bytes_added);

            /*Add signup ID, length => 4 bytes*/
            AddLongToDescriptor(descriptor.desc_buffer,signup_id,&desc_bytes_added);

            StorePrivateData((uint32_t *)&priv_data);

            /*Post the descriptor to Engine*/
            if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
            {
                OSSemPend(f_ums_srs_dm_engine_sync_sem,ENGINE_SYNC_TIMEOUT_DURATION,&sem_err);
                if(sem_err == OS_NO_ERR)
                {
                    switch(priv_data.signup_search_status)
                    {
                        case SRS_ERR_CODE_NO_BOOKINGS_IN_SIGNUP:
                            signup->n_bookings = 0u;
                            /*fall-through*/
                        case SRS_STATUS_OK:
                            sys_status = UMS_CAT_STATUS_OK;
                            break;
                        case SRS_ERR_CODE_NO_SUCH_SIGNUP:
                            sys_status = UMS_CAT_STATUS_SIGNUP_NOT_FOUND;
                            break;
                        default:
                            break;
                    }
                }
                else
                {
                    /* clearing private data */
                    ClearPrivateData();
                }
            }
            else
            {  /* Freeing descriptor memory */
                UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
            }
        }
    }
    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_FreeBookingsInSignup
 *  Description   : Free the resources used during fetching bookings in signup
 *  Parameters    : [in] *signup => The signup structure
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid parameter
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_FreeBookingsInSignup(struct UMS_CAT_Signup_Bookings *signup)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;

    UMS_SRS_DM_FUNC_ENTRY();

    if(signup != NULL)
    {
        /*Free the memory allocated for creating booking list*/
        UPNP_MGR_MemoryFree(signup->booking_ids);
        sys_status = UMS_CAT_STATUS_OK;
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetSignupInfo
 *  Description   : Fetches the signup info of the signup ID
 *  Parameters    : [in] list_handle, PCDB search list_handle,
                    [in]  signup_id => Signup ID
 *                  [out] *signup => Structure holding the signup info
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_FAILED => Failure
 *                  UMS_CAT_STATUS_SIGNUP_NOT_FOUND => Signup ID passed is invalid
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetSignupInfo(UMS_CAT_LIST_HANDLE list_handle, uint32_t signup_id,struct UMS_CAT_Signup_Info *signup)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
    USHORT desc_bytes_added = 0;
    UMS_SRS_DM_GET_SIGNUP_INFO_PRIV_DATA priv_data;
    UBYTE desc_len = 0;
    UBYTE sem_err = 0;

    UMS_SRS_DM_FUNC_ENTRY();

    if(signup != NULL)
    {
        sys_status = UMS_CAT_STATUS_FAILED;
        desc_len = GET_SIGNUP_DETAILS_DESC_LENGTH;
        descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
        if(descriptor.desc_buffer != NULL)
        {
            /*Initialize the descriptor creation*/
            memset(descriptor.desc_buffer,0x0,desc_len);

            /*Add tag to descriptor,length => 2 bytes*/
            AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_GET_SIGNUP_DETAILS,&desc_bytes_added);

            /*Add descriptor length,length => 2 bytes*/
            AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

            priv_data.signup_info = signup;
            priv_data.signup_search_status = SRS_STATUS_OK;
            priv_data.signup_id = signup_id;
            /*Add private data. This is the list handle where the signup list will be stored*/
            AddLongToDescriptor(descriptor.desc_buffer,(ULONG)&priv_data,&desc_bytes_added);

            /*Add signup ID, length => 4 bytes*/
            AddLongToDescriptor(descriptor.desc_buffer,signup_id,&desc_bytes_added);

            /* storing priv data to validate Engine reply */
            StorePrivateData((uint32_t *)&priv_data);

            /*Post the descriptor to Engine*/
            if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
            {
                OSSemPend(f_ums_srs_dm_engine_sync_sem,ENGINE_SYNC_TIMEOUT_DURATION,&sem_err);
                if(sem_err == OS_NO_ERR)
                {
                    /* search status is updated by Engine in the reply */
                    if(priv_data.signup_search_status == SRS_STATUS_OK)
                    {
                        sys_status = UMS_CAT_STATUS_OK;
                    }
                    else
                    {
                        sys_status = UMS_CAT_STATUS_SIGNUP_NOT_FOUND;
                    }
                }
                else
                {
                    /* clear private data */
                    ClearPrivateData();
                }
            }
            else
            {  /* Freeing descriptor memory */
                UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
            }
        }
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_FreeSignupInfo
 *  Description   : Frees any resources used during fetching signup info
 *  Parameters    : [in] signup => signup info to be freed
 *
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid input
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_FreeSignupInfo(struct UMS_CAT_Signup_Info *signup)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    if(NULL != signup->title)
    {
        UPNP_MGR_MemoryFree((void *)signup->title);
    }

    /* system locator deletion created for channel: SRS CLASS
    UMS_CAT_SRS_CLASS_CDSNONEPG, TBR RECCURRING */
    if(SYSTEMLOCATOR_NULL_HANDLE != signup->u.cds_non_epg.channel)
    {
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(signup->u.cds_non_epg.channel))
        {
            sys_status = UMS_CAT_STATUS_FAILED;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetBookingType
 *  Description   : Fetched the booking type of a booking
 *  Parameters    : [in] list => List containing the booking
 *                  [in] booking_index => Booking index indicating the booking
 *                  [out] *booking_type => Booking type
 *
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid input
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetBookingType(UMS_CAT_LIST_HANDLE list,uint32_t booking_index,enum UMS_CAT_BookingType *booking_type)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_BOOKING_TYPE event_booking_type = DBP_BOOKING_TYPE_UNDEF;

    DBP_CONTENT_PROPERTY ppvr_res_content[] =   {
                                                    {EMD_PLANNER_PROP_BOOKING_TYPE}
                                                };
    UMS_SRS_DM_SEARCH_LIST_HANDLE *search_list = NULL;


    UMS_SRS_DM_FUNC_ENTRY();

    /*Check for valid parameter*/
    if(booking_type == NULL)
    {
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /*Check whether PPVRDB is ready or not*/
        if(UMS_SRS_DM_isPlannerDBReady() == XFALSE)
        {
            sys_status = UMS_CAT_STATUS_FAILED;
        }
    }
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        search_list = (UMS_SRS_DM_SEARCH_LIST_HANDLE *)list;
        result.num_of_properties = sizeof(ppvr_res_content)/sizeof(DBP_CONTENT_PROPERTY);
        result.content_property =  &ppvr_res_content[0];

        if(booking_index < search_list->total_num_of_results)
        {
            sys_status = DBP_GetContentProperties (search_list->object_ids[booking_index], &result);
        }
        else
        {
            sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        }

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            event_booking_type = ppvr_res_content[0].property_value.integer_value;

            if (event_booking_type == DBP_BOOKING_TYPE_SERIES)
            {
                *booking_type = UMS_CAT_BT_PART_OF_SIGNUP;
            }
            else
            {
                *booking_type = UMS_CAT_BT_SINGLE_BOOKING;
            }
            sys_status = UMS_CAT_STATUS_OK;
        }
    }
    UMS_SRS_DM_FUNC_EXIT(sys_status);

    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_FreeList
 *  Description   : Frees the list passed to UMS. This is called by UMS when UMS is
 *                  done with the list
 *  Parameters    : [in] list => List passed to UMS
 *
 *  Changes       :
 *  Returns       : UMS_CAT_STATUS_OK => Success
 *                  UMS_CAT_STATUS_INVALID_PARAMETER => Invalid input
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_FreeList(UMS_CAT_LIST_HANDLE list)
{

    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = (UMS_SRS_DM_SEARCH_LIST_HANDLE *)list;
    STATUS is_list_valid = NOT_OK;
    UMS_SRS_DM_FUNC_ENTRY();

    /* check whether this list handle is valid */
    if (list_handle != NULL)
    {
        is_list_valid = UMS_SRS_DM_IsValidListHandle(list_handle);

        if (is_list_valid == OK)
        {
            /*Check if the list containes any list of program ids, signup list or booking list*/
            if (list_handle->object_ids != NULL)
            {
                UPNP_MGR_MemoryFree(list_handle->object_ids);
                list_handle->object_ids = NULL;
            }
            /*Resetting the session handle to invalid, this will enable the list handle to be reused*/
            list_handle->pcdb_session_handle = DB_INVALID_SESSION_HANDLE;
            list_handle->total_num_of_results = 0u;
            list_handle->signup_search_status = SRS_STATUS_OK;
        }
        else
        {
            /* invalid list */
            sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_GetUpdatableSchProps
 *  Description   : Frees the list of SRS properties that are supported to be updated for
 *                  a schedule to be exposed in X_NDS_GetUpdatablePropertyList which was queried using
 *                  UMS_CAT_GetUpdatableSchProps
 *  Parameters    : [in] properties_array => array of srs properties
 *                : [in] num_of_properties => Number of updatable properties
 *  Changes       :
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_GetUpdatableSchProps(enum ums_srs_property **properties_array,
                                                               uint32_t *num_of_properties)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO

    ULONG updatePropLen = ARRAY_SIZE(f_srs_updatableProps);

    UMS_SRS_DM_FUNC_ENTRY();

    if(NULL != properties_array)
    {
        *num_of_properties = updatePropLen;
        *properties_array = (enum ums_srs_property*)&f_srs_updatableProps;
        sys_status = UMS_CAT_STATUS_OK;
    }
    else
    {
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"NULL SRS Properties Array List"));
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
#endif /* ENABLE_SYNC_AND_GO */
    return sys_status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_CAT_UpdatableSchedule
 *  Description   : Updates the properties of a particular schedule
 *  @param[in]    : sch_id - The schedule ID to be updated
 *                  upd_list - List having the details of the properties to be updated
 *                  upd_list_size - Size of the \p upd_list
 *                  ums_priv - UMS private data to be passed back in UMS_CAT_UpdateScheduleResponse().
 *
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER

 ************************************************************************************/
SYSTEM_STATUS UMS_DM_CAT_UpdateSchedule(const struct UMS_CAT_RecSchID *sch_id,
                                                           const struct UMS_CAT_Sch_Update *upd_list,
                                                           uint32_t upd_list_size,
                                                           void *ums_priv)
{
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    STATUS ret_status = OK;
    ULONG i;
    PL_UMS_SRS_ACTION_REQUEST desc = {NULL};
    USHORT bytes_added = 0;
    USHORT propDescListSizeIndex = 0;
    USHORT property_desc_len_indx = 0;
    UBYTE propLen=0;
    ULONG upnp_error;

    UMS_SRS_DM_FUNC_ENTRY();

    if(NULL != sch_id || NULL != upd_list)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"upd_list_size:%d, sch_id: %d",upd_list_size,*sch_id));

        desc.desc_buffer= (UBYTE *)UPNP_MGR_MemoryAllocate(UPDATE_SCHEDULE_DESC_LENGTH);
        if(NULL != desc.desc_buffer)
        {
            memset(desc.desc_buffer,0x0,UPDATE_SCHEDULE_DESC_LENGTH);

            /*Add tag to descriptor,length => 2 Bytes */
            AddShortToDescriptor(desc.desc_buffer,SRS_ACTION_UPDATE_SCHEDULE,&bytes_added);

            property_desc_len_indx = bytes_added;
            bytes_added+=2; /* Length of Descriptor is added */

            /*Add Private data, length => 4 bytes*/
            AddLongToDescriptor(desc.desc_buffer,(ULONG)ums_priv,&bytes_added);

            /*Add Sched ID to descriptor, length => 4 bytes*/
            AddLongToDescriptor(desc.desc_buffer,sch_id->sch_id,&bytes_added);

            /* Add Is_Signup to descriptor => 1Byte */
            AddByteToDescriptor(desc.desc_buffer,sch_id->is_signup,&bytes_added);

            /* Current List Size Index to be added after loop Length=> 1Byte */
            propDescListSizeIndex = bytes_added;
            bytes_added++;
            propLen = 0;
            for(i=0;(i<upd_list_size && (ret_status == OK));i++)
            {
                if(UMS_PROP_SRS_UNDEF != upd_list[i].curr_tv.ums_srs_prop_id)
                {
                    ret_status = AddPropertyIDsToScheduleDesc(&upd_list[i].curr_tv,
                                                              &bytes_added,desc.desc_buffer);
                    propLen++;
                }
            }

            if(OK == ret_status)
            {
                /* Add Current_Value_List_size to descriptor => 1Byte */
                AddByteToDescriptor(desc.desc_buffer,propLen,&propDescListSizeIndex);
            }
            else
            {
                /* Send response to UMS if Invalid property ID/Invalid Property ID Value received */
                if(NOT_OK != ret_status)
                {
                    upnp_error = (ret_status == INVALID_TAG)?((ULONG)UPNP_ERROR_CODE_READ_ONLY_PROPERTY):
                                                           ((ULONG)UPNP_ERROR_CODE_INVALID_CUR_VALUE);
                    UMS_CAT_UpdateScheduleResponse(upnp_error,(void *)ums_priv);
                    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid Proprety ID/Value Found  !"));
                }
            }

            /* New List Size Index to be added after loop Length=> 1Byte */
            propDescListSizeIndex = bytes_added;
            bytes_added++;
            propLen = 0;
            for(i=0;(i<upd_list_size && (ret_status == OK));i++)
            {
                if(UMS_PROP_SRS_UNDEF != upd_list[i].new_tv.ums_srs_prop_id)
                {
                    ret_status = AddPropertyIDsToScheduleDesc(&upd_list[i].new_tv,
                                                              &bytes_added,desc.desc_buffer);
                    propLen++;
                }
            }

            if(OK == ret_status)
            {
                /* Add New_Value_List_size to descriptor => 1Byte */
                AddByteToDescriptor(desc.desc_buffer,propLen,&propDescListSizeIndex);

                /* Add Descriptor Length, Length => 2 Bytes */
                AddShortToDescriptor(desc.desc_buffer,(bytes_added-DESC_HEADER_LENGTH),&property_desc_len_indx);

                /* Post Update Schedule descriptor to engine */
                if(UMS_SRS_DM_PostEvent(&desc,sizeof(desc),EV_UMS_SRS_ACTION_REQUEST) == OK)
                {
                    sys_status = UMS_CAT_STATUS_OK;
                }
                else
                {  /* Freeing descriptor memory */
                    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Decriptor Posting Failed to Engine !"));
                    ret_status = NOT_OK;
                }
            }
            else
            {
                /* Send response to UMS if Invalid property ID/Invalid Property ID Value received */
                if(NOT_OK != ret_status)
                {
                    upnp_error = (ret_status == INVALID_TAG)?((ULONG)UPNP_ERROR_CODE_READ_ONLY_PROPERTY):
                                                           ((ULONG)UPNP_ERROR_CODE_INVALID_NEW_VALUE);
                    UMS_CAT_UpdateScheduleResponse(upnp_error,(void *)ums_priv);
                    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid Proprety ID/Value Found  !"));
                }
            }

            /* Free Descriptor Memory if invalid params/Invalid Property ID/ Posting to engine failed */
            if(OK != ret_status)
            {
                UPNP_MGR_MemoryFree((void *)desc.desc_buffer);
            }
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
        }
    }
    else
    {
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid Parameters !"));
    }
    UMS_SRS_DM_FUNC_EXIT(sys_status);
#endif /* ENABLE_SYNC_AND_GO*/
    return sys_status;
}

/***********************************************************************************
 *  Function Name : InitialiseBookingInfo
 *  Description   : The function initialises booking info members to default values
 *  Parameters    : [in] *booking => Structure holding the booking info
 *  Changes       :
 *  Returns       : None
 ************************************************************************************/
static void InitialiseBookingInfo(struct UMS_CAT_Booking_Info *booking)
{
    /* initialising structure members */
    booking->channel = SYSTEMLOCATOR_NULL_HANDLE;
    booking->u.cds_epg.event = SYSTEMLOCATOR_NULL_HANDLE;
    booking->u.cds_non_epg.review_buff_loc = SYSTEMLOCATOR_NULL_HANDLE;
    booking->recording_media_type = NULL;
    booking->recording_storage_unit = NULL;
    booking->u.program_code.code = NULL;
    booking->title = NULL;
    booking->is_hd = false;
}

/***********************************************************************************
 *  Function Name : FreeBookingInfo
 *  Description   : Frees any resources used during fetching Booking info
 *  Parameters    : [in] *booking => Booking info to be freed
 *
 *  Changes       :
 *  Returns       : OK => Success
                    NOT_OK => Failed
 ************************************************************************************/
static STATUS FreeBookingInfo(struct UMS_CAT_Booking_Info *booking)
{
    STATUS status = OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Attributes common for all classes deleted here */

    /* title created as part of Booking info */
    if(NULL != booking->title)
    {
        status |= UPNP_MGR_MemoryFree(booking->title);
    }

    /* channel, system locator deletion */
    if(SYSTEMLOCATOR_NULL_HANDLE != booking->channel)
    {
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(booking->channel))
        {
            status = NOT_OK;
        }
    }

    /* free destination type memory */
    if(NULL != booking->recording_storage_unit)
    {
        status |= UPNP_MGR_MemoryFree(booking->recording_storage_unit);
    }

    /* free destination media type memory */
    if(NULL != booking->recording_media_type)
    {
        status |= UPNP_MGR_MemoryFree(booking->recording_media_type);
    }

    /* Free class specific memory allocated */
    switch(booking->srs_class)
    {
        case UMS_CAT_SRS_CLASS_CDSEPG:
        {
            /*Free Event/Schedule booking specific info */
            status |= FreeCdsEpgBookingInfo(booking->u.cds_epg.event);
            break;
        }
        case UMS_CAT_SRS_CLASS_CDSNONEPG:
        {
            /*Free TBR and Review Buffer booking specific info */
            status |= FreeCdsNonEpgBookingInfo(booking->u.cds_non_epg.review_buff_loc);
            break;
        }
        case UMS_CAT_SRS_CLASS_CONTENTID:
        {
            /* Nothing to be freed here, as there are no allocations for this class */
            break;
        }
        case UMS_CAT_SRS_CLASS_PROGRAMCODE:
        {
            /*Free Series and Push booking specific info */
            status |= FreeProgramCodeBookingInfo((UBYTE *)booking->u.program_code.code);
            break;
        }
        default:
            /* ERROR: Undefined type */
            status = NOT_OK;
        break;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : FreeCdsEpgBookingInfo
 *  Description   : Frees memory used for CDSEPG class booking info
 *  Parameters    : [in] event_loc_handle => system locator handle
 *
 *  Changes       :
 *  Returns       : OK => Success
                    NOT_OK => Failed
 *******************************************************************************/
static STATUS FreeCdsEpgBookingInfo(SYSTEMLOCATOR_Handle event_loc_handle)
{
    STATUS status = OK;

    /* event, system locator deletion */
    if(SYSTEMLOCATOR_NULL_HANDLE != event_loc_handle)
    {
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(event_loc_handle))
        {
            status = NOT_OK;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : FreeCdsNonEpgBookingInfo
 *  Description   : Frees memory used for CDSNONEPG class booking info
 *  Parameters    : [in] rb_loc_handle => system locator handle
 *
 *  Changes       :
 *  Returns       : OK => Success
                    NOT_OK => Failed
 *******************************************************************************/
static STATUS FreeCdsNonEpgBookingInfo(SYSTEMLOCATOR_Handle rb_loc_handle)
{
    STATUS status = OK;

    /* RB, system locator deletion */
    if(SYSTEMLOCATOR_NULL_HANDLE != rb_loc_handle)
    {
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(rb_loc_handle))
        {
            status = NOT_OK;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : FreeProgramCodeBookingInfo
 *  Description   : Frees memory used for PROGRAMCODE class booking info
 *  Parameters    : [in] *booking => Booking info to be freed
 *
 *  Changes       :
 *  Returns       : OK => Success
                    NOT_OK => Failed
********************************************************************************/
static STATUS FreeProgramCodeBookingInfo(UBYTE *program_code)
{
    STATUS status = OK;

    /* Freeing the memory allocated for Program code locator */
    if(NULL != program_code)
    {
        status = UPNP_MGR_MemoryFree((void*)program_code);
    }

    return status;
}


