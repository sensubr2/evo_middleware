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
*  File Name         : ums_srs_dm_cat_cbs.c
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
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607 -e602*/
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include "ucos.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_srs_dm_cbs.h"
#include "ums_srs.h"
#include "ums_srs_dm.h"
#include "apievent.h"
#include "api_upnp.h"
#include "descutils.h"

#include "api_srs.h"
#include "locator.h"
#include "apirtc.h"
#include "rtc.h"
#include "upnp_mgr.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_cds_callbacks.h"
/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607 +e602*/

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

/* ULive01277862-Changes in UMS SRS DM to align with latest PCDB Baseline
    Two filters used now to get all USER and REMOTE bookings */
/*Defines used for Get Booking List*/
#define GET_BOOKING_LIST_NUM_SEARCH_PARAMS (2u)

#define PCDB_SYNC_TIMEOUT_DURATION   (500)   /*500 ticks = 5secs*/
#define ENGINE_SYNC_TIMEOUT_DURATION (500)   /*500 ticks = 5secs*/

#define MAX_RECORD_DEST_MEDIA_STRING_LENGTH (25)

/* event locator string size */
#define MAX_EVENT_SYSTEMLOCATOR_STRING_LENGTH   (25)    /*"on_id.ts_id.serv_id.event_id"*/
/* channel locator string size */
#define MAX_CH_SYSTEMLOCATOR_STRING_LENGTH  (25) /*"on_id.ts_id.serv_id"*/

/* program code sys locator string size */
#define MAX_PROGRAMCODE_SYSTEMLOCATOR_STRING_LENGTH (25)

/* This search handle used while only perform search in BookingInfo */
#define UMS_SRS_MAX_PCDB_SEARCH_HANDLES          (1)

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

#define LIST_DESC_HEADER_LENGTH                   2
/* data structure to populate booking status and content
status from PCDB before mapping to SRS state */
struct srs_fsn_state {
    uint32_t booking_status;
    PCDB_CONTENT_STATUS ctnt_status;
};

/* data structure used to convert XTV/PCDB booking/download state to SRS state */
struct state_mapping {
    uint32_t booking_status;
    PCDB_CONTENT_STATUS content_status;
    enum UMS_CAT_State srs_state;
    uint32_t srs_bit_arr;
};

/* data structure used to convert XTV/PCDB reminder state to SRS state */
struct rem_state_mapping
{
    PCDB_REMINDER_STATUS rem_status;
    enum UMS_CAT_State srs_state;
};
typedef struct updateBookOption
{
    UMS_String prop_val;
    UBYTE value;
}UPDATE_BOOKSAVE_OPTION;

#ifdef ENABLE_SYNC_AND_GO
static UPDATE_BOOKSAVE_OPTION f_bookSaveOption[]=
{
    {(UBYTE*)"RETAIN",(UBYTE)0},
    {(UBYTE*)"DELETE",(UBYTE)1}
};

static enum ums_srs_property f_srs_updatableProps[]=
{
    UMS_PROP_SRS_DES_QUALITY,
    UMS_PROP_SRS_BOOKING_SAVE_OPTION

};
#endif /* ENABLE_SYNC_AND_GO*/

static const struct state_mapping f_record_state_mapping[] = {
        /* record_status                content_status              SRS STATE  SRS_BIT_ARR      BIT_MASK */
        /* E_PCDB_RECORD_STATUS_TO_RECORD is not handled here becuase it is handled
        in MapStateToSrsState initially */
        /* record status: STARTING_RECORD */
    {(uint32_t)E_PCDB_RECORD_STATUS_STARTING_RECORD, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_ACT_TRANS_FROMST, START_DT_MET},
    {(uint32_t)E_PCDB_RECORD_STATUS_STARTING_RECORD, PCDB_CONTENT_STATUS_PARTIAL , UMS_CAT_ST_ACT_TRANS_RESTRT, TRANS_FROMRESTART_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_STARTING_RECORD, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},
        /* record status: RECORDING */
    {(uint32_t)E_PCDB_RECORD_STATUS_RECORDING, PCDB_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_REC_FROMST_OK, REC_FRSTART_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_RECORDING, PCDB_CONTENT_STATUS_PARTIAL , UMS_CAT_ST_ACT_REC_RESTRT_OK, REC_RESTART_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_RECORDING, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},
        /* record status: ENDING_RECORD */
    {(uint32_t)E_PCDB_RECORD_STATUS_ENDING_RECORD, PCDB_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_ENDING_RECORD, PCDB_CONTENT_STATUS_PARTIAL , UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_ENDING_RECORD, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
            /* record status: ENDED */
    {(uint32_t)E_PCDB_RECORD_STATUS_ENDED, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_ENDED_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_ENDED, PCDB_CONTENT_STATUS_ALL , UMS_CAT_ST_DONE_FULL, FULL_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_ENDED, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_ENDED, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},
        /* record status: SUSPENDED */
    {(uint32_t)E_PCDB_RECORD_STATUS_SUSPENDED, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
        /* record status: ILLEGAL */
    {(uint32_t)E_PCDB_RECORD_STATUS_ILLEGAL, PCDB_CONTENT_STATUS_ILLEGAL, UMS_CAT_ST_IDLE_READY, 0u},
    /* record status: FAILED */
    {(uint32_t)E_PCDB_RECORD_STATUS_FAILED, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_FAILED_BVAL},
    {(uint32_t)E_PCDB_RECORD_STATUS_FAILED, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_FAILED_BVAL}
};

static const struct state_mapping f_download_state_mapping[] = {
    /* download status                content_status              SRS STATE  SRS_BIT_ARR      BIT_MASK */
    /* E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD is not handled here becuase it is handled
    in MapStateToSrsState initially */
        /* download status: STARTING_DOWNLOAD*/
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_ACT_TRANS_FROMST, START_DT_MET},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD, PCDB_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_TRANS_FROMST, START_DT_MET},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_TRANS_RESTRT, TRANS_FROMRESTART_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},
        /* download status: STATUS_DOWNLOADING*/
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_DOWNLOADING, PCDB_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_REC_FROMST_OK, REC_FRSTART_BVAL},
    /*  UMS_CAT_ST_ACT_REC_FROMST_OK is set for PARTIAL content status,
    it is because XTV sets the content status as partial for downloaded items.*/
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_DOWNLOADING, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_REC_FROMST_OK, REC_FRSTART_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_DOWNLOADING, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_REC_RESTRT_ATRSK, REC_RESTART_ATRISK_BVAL},
        /* download status: ENDING_DOWNLOAD*/
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD, PCDB_CONTENT_STATUS_ALL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
        /* download status: ENDED*/
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ENDED, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_ENDED_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ENDED, PCDB_CONTENT_STATUS_ALL, UMS_CAT_ST_DONE_FULL, FULL_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ENDED, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ENDED, PCDB_CONTENT_STATUS_CORRUPTED, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_ENDED_BVAL},
        /* download status: SUSPENDED*/
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_SUSPENDED, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_SUSPENDED, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_ACT_NOTRECORDING, ACTIVE_NOTREC_BVAL},
        /* download status: ILLEGAL*/
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_ILLEGAL, PCDB_CONTENT_STATUS_ILLEGAL, UMS_CAT_ST_IDLE_READY, 0u},
        /* download status: FAILED */
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_FAILED, PCDB_CONTENT_STATUS_PARTIAL, UMS_CAT_ST_DONE_PARTIAL, PARTIAL_FAILED_BVAL},
    {(uint32_t)E_PCDB_DOWNLOAD_STATUS_FAILED, PCDB_CONTENT_STATUS_NO_CONTENT, UMS_CAT_ST_DONE_EMPTY, EMPTY_FAILED_BVAL}
};

/* reminder states */
static const struct rem_state_mapping f_rem_state_mapping[] = {
    /*  reminder status                    SRS State */
    {E_PCDB_REMINDER_STATUS_ILLEGAL, UMS_CAT_ST_IDLE_READY},
    {E_PCDB_REMINDER_STATUS_TO_REMIND, UMS_CAT_ST_IDLE_READY},
    {E_PCDB_REMINDER_STATUS_REMINDED, UMS_CAT_ST_DONE_FULL},
    {E_PCDB_REMINDER_STATUS_FAILED, UMS_CAT_ST_DONE_EMPTY}
};

/* Number of elements in each catagory(record, download, reminder) */
#define RECORD_STATE_ARR_SIZE       (sizeof(f_record_state_mapping) / sizeof(f_record_state_mapping[0]))
#define DOWNLOAD_STATE_ARR_SIZE     (sizeof(f_download_state_mapping) / sizeof(f_download_state_mapping[0]))
#define REM_STATE_ARR_SIZE          (sizeof(f_rem_state_mapping) / sizeof(f_rem_state_mapping[0]))
#define BOOKING_OPTION_ARR_SIZE       (sizeof(f_bookSaveOption) / sizeof(f_bookSaveOption[0]))

/* semaphore used by UMR_SRS_DM to pend on PCDB search notification(BookingList/BookingInfo) */
extern OS_EVENT* f_ums_srs_dm_pcdb_sync_sem;
/* semaphore used by UMR_SRS_DM to pend on Engine's reply for Signup info related requests */
extern OS_EVENT* f_ums_srs_dm_engine_sync_sem;

/*PCDB client handle for SRS*/
extern PCDB_CLIENT_HANDLE f_srs_dm_pcdb_client_hndl;

/* Free booking information */
static STATUS FreeBookingInfo(struct UMS_CAT_Booking_Info *booking);

static STATUS FillClassSpecificPropValues(enum UMS_CAT_SRS_Class class_type,uint32_t booking_id,struct UMS_CAT_Booking_Info *booking,PCDB_SESSION_HANDLE pcdb_session_handle);
static STATUS GetRecordBookingState(uint32_t booking_id,struct UMS_CAT_Booking_Info *booking,PCDB_SESSION_HANDLE pcdb_session_handle);
static STATUS GetRecordDestinationType(uint32_t booking_id, struct UMS_CAT_Booking_Info *booking,PCDB_SESSION_HANDLE pcdb_session_handle);
static STATUS GetSRSBookingClass(uint32_t booking_id, enum UMS_CAT_SRS_Class *srs_class,PCDB_SESSION_HANDLE pcdb_session_handle);
static STATUS CreateChannelLocator(enum UMS_CAT_SRS_Class srs_class, uint32_t booking_id, SYSTEMLOCATOR_Handle *handle,PCDB_SESSION_HANDLE pcdb_session_handle);
static STATUS GetBookingStartTimeAndDuration(uint32_t booking_id,struct UMS_CAT_Booking_Info *booking,PCDB_SESSION_HANDLE pcdb_session_handle);
static STATUS GetBookingTitle(uint32_t booking_id, UBYTE **booking_title,PCDB_SESSION_HANDLE pcdb_session_handle);
static STATUS GetStreamDefinitionType(uint32_t booking_id, bool *is_hd, PCDB_SESSION_HANDLE pcdb_session_handle);
static void MapStatusToUMSStatus(USHORT status_val, ULONG *sys_status);
#ifdef ENABLE_SYNC_AND_GO
static STATUS AddPropertyIDsToScheduleDesc(const struct UMS_CAT_Obj_Tag_Value *update_prop,
                                           USHORT *bytes_added,
                                           UBYTE *desc_buffer);
static STATUS ConvertBookingOptionStringToValue(UMS_String prop_val,UBYTE *value);
static STATUS GetNumOfTransProfilesAndIDs(UMS_String string,
                                                      USHORT *numProfiles,
                                                      ULONG *profile_id,
                                                      USHORT max_num_profiles);
#endif /* ENABLE_SYNC_AND_GO */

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

/*******************************************************************************
 *  Function Name : CheckIfResultsFound
 *  Description   : check whether number of results is more then zero
 *  Parameters    : [out] num_results => number of search results
 *  Changes       :
 *  Returns       : TRUE => if (num_results > 0u)
 *                  FALSE => if (num_results == 0u)
 ******************************************************************************/
static BOOLEAN CheckIfResultsFound(ULONG num_results)
{
    return ((num_results) ? TRUE : FALSE);
}

/*******************************************************************************
 *  Function Name : GetPCDBSearchResults
 *  Description   : Get the search results from PCDB. This is called from
 *                  'UMS_DM_CAT_GetBookingsList' after trigerring the search.
 *                  This function will wait on a semaphore until search status
 *                  is notified by PCDB or timeout of 5 secs after which it will
 *                  execute and return error
 *  Parameters    : [out] list => List containing the found program ids
 *                  [out] n_bookings => Number of booking ids found.
 *                  [in]  search_info => Search info updated by PCDB from the
 *                        search status callback
 *  Changes       :
 *  Returns       : OK => Results fetched successfully
 *                  NOT_OK => Failure
 ******************************************************************************/
static STATUS GetPCDBSearchResults(UMS_CAT_LIST_HANDLE *list,uint32_t *n_bookings,UMS_SRS_DM_PCDB_SEARCH_INFO *search_info)
{
    STATUS status = NOT_OK;
    STATUS ret_status = NOT_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = NULL;
    XSTATUS pcdb_status = XSTATUS_ERROR;
    XULONG retrieval_index = 0u;
    XULONG actual_num_of_results_found = MAX_ULONG_VALUE;
    UBYTE sem_err = OS_NO_ERR;
    BOOLEAN results_found = FALSE;

    UMS_SRS_DM_FUNC_ENTRY();

    /* initialise list handle to UMS_CAT_NULL_LIST_HANDLE */
    *list = UMS_CAT_NULL_LIST_HANDLE;

    /*Pend on the semaaphore, untill the search callback is called by PCDB notifying the search status*/
    OSSemPend(f_ums_srs_dm_pcdb_sync_sem,PCDB_SYNC_TIMEOUT_DURATION,&sem_err);
    if(sem_err == OS_NO_ERR)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Search Status: %d",search_info->search_status));
        if((search_info->search_status == PCDB_SEARCH_STATUS_COMPLETED)||(search_info->search_status == PCDB_SEARCH_STATUS_PARTIAL))
        {
            /*Search is succesful, but may be partial which is also considered as successful*/
            /* ULive01274856: If number of results found are 0 also, we proceed and say 0 number of results found */
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Search Results: %d",search_info->actual_num_results));

            /* validate the results are more then zero */
            results_found = CheckIfResultsFound((ULONG)search_info->actual_num_results);

            if(TRUE == results_found)
            {
                /*Get a free list to get the program ids*/
                status = UMS_SRS_DM_GetFreeListHandle(&list_handle);

                if(status == OK)
                {
                    /*Allocating memory for storing booking list*/
                    list_handle->object_ids = (ULONG *)UPNP_MGR_MemoryAllocate(search_info->actual_num_results * sizeof(ULONG));
                    if(list_handle->object_ids != NULL)
                    {
                        list_handle->pcdb_session_handle = search_info->search_handle;
                        /*Fetch the program ids from PCDB*/
                        pcdb_status = PCDB_GetResultProgramIds(search_info->search_handle,retrieval_index,&actual_num_of_results_found,
                                                               list_handle->object_ids,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                        if(pcdb_status == XSTATUS_OK)
                        {
                            list_handle->total_num_of_results = actual_num_of_results_found;
                            /*Update the number of search results found to UMS*/
                            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Actual results returned: %d",
                                                                                            actual_num_of_results_found));
                            *n_bookings = actual_num_of_results_found;
                            *list = (UMS_CAT_LIST_HANDLE)list_handle;
                            ret_status = OK;
                        }
                        else
                        {
                            /*Error in fetching the program ids from PCDB*/
                            /*Release the memory acquired for list*/
                            UPNP_MGR_MemoryFree(list_handle->object_ids);
                            list_handle->object_ids = NULL;
                            /*Making the session handle to invalid, so that the list handle can be reused*/
                            list_handle->pcdb_session_handle = PCDB_INVALID_SESSION_HANDLE;
                        }
                    }
                    else
                    {
                        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !!"));
                    }
                }
            }
            else
            {
                /* number of search results is zero */
                *n_bookings = 0u;
                *list = UMS_CAT_NULL_LIST_HANDLE;
                ret_status = OK;
            }
        }
    }

    UMS_SRS_DM_FUNC_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetDefaultLangEncodingStrings
 *  Description   : Get default language and encoding string values
 *  Parameters    : [out] *p_searchparam - Search param bag pointer
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void GetDefaultLangEncodingStrings(PCDB_SEARCH_PARAM *p_searchparam)
{
    /*Default language and encoding for result strings */
    p_searchparam->resultEncoding = SYSTEMSTRING_ENCODING_UTF8;/*ULive01479441*/
    p_searchparam->resultLang = SYSTEMLANG_ANY;
    p_searchparam->max_results_req = MAX_ULONG_VALUE;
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
 *  Function Name : RetrieveBookingInfo
 *  Description   : Fetches the booking info from PCDB
 *  Parameters    : [in]  booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *booking => Structure holding the booking info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS RetrieveBookingInfo(ULONG booking_id, struct UMS_CAT_Booking_Info *booking,PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    /* Find SRS class */
    if(OK != GetSRSBookingClass(booking_id, &booking->srs_class, pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"GetSRSBookingClass Failed !"));
    }
    else if(OK != GetRecordDestinationType(booking_id, booking, pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"GetRecordDestinationType Failed !"));
    }
    else if(OK != FillClassSpecificPropValues(booking->srs_class,booking_id,booking, pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"FillClassSpecificPropValues Failed !"));
    }
    else if(OK != CreateChannelLocator(booking->srs_class,booking_id,&booking->channel,pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"CreateChannelLocator Failed !!"));
    }
    else if(OK != GetBookingStartTimeAndDuration(booking_id, booking, pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"GetBookingStartTimeAndDuration Failed !!"));
    }
    else if(OK != GetBookingTitle(booking_id, (UBYTE **)&booking->title, pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"GetBookingTitle Failed !!"));
    }
    else if(OK != GetStreamDefinitionType(booking_id, (bool *)&booking->is_hd, pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"GetStreamDefinitionType Failed !!"));
    }
    else if(OK != GetRecordBookingState(booking_id, booking, pcdb_session_handle))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"GetRecordBookingState Failed !!"));
    }
    else
    {
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : GetBookingInfo
 *  Description   : Fetch booking info
 *  Parameters    : [in]  booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *booking => Structure holding the booking info
 *
 *  Changes       :
 *  Returns       : OK => SUCCESS
                    NOT_OK => FAILED
 ******************************************************************************/
static STATUS GetBookingInfo(ULONG booking_id, struct UMS_CAT_Booking_Info *booking,PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;
    XSTATUS pcdb_status = XSTATUS_ERROR;

    UMS_SRS_DM_FUNC_ENTRY();

    /* CQ: ULive01291613, introduced this function to achieve modularity  */

    /*Inform PCDB to fetch the details of the program indicated by 'booking_id'*/
    pcdb_status = PCDB_StartRetriveResultForProgId(pcdb_session_handle, booking_id,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

    if(XSTATUS_OK == pcdb_status)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Result retrieval started"));

        /* Initialising structure members to default values */
        InitialiseBookingInfo(booking);

        /* retrieve booking info from pcdb */
        if(OK != RetrieveBookingInfo(booking_id, booking, pcdb_session_handle))
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking info fetching failed"));

            /* Freeing booking info already filled */
            (void)FreeBookingInfo(booking);
        }
        else
        {
            status = OK;
        }

        /* stop retrieving results from PCDB */
        PCDB_StopRetriveResultForProgId(pcdb_session_handle,booking_id,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    }
    else if (XSTATUS_PCDB_EVENT_NOT_FOUND == pcdb_status)
    {
        /* PCDB results retrieval start failed as booking ID not found*/
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"PCDB start results retrieval Failed as booking ID not found"));
        status = ERROR;
    }
    else
    {
        /* PCDB results retrieval start failed */
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"PCDB start results retrieval Failed" " pcdb_status = %u",pcdb_status));
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : GetBookingFromPCDB
 *  Description   : Get the search results from PCDB. This is called from
 *                  'UMS_DM_CAT_GetBookingsInfo' for trigerring the search.
 *  Parameters    : [in] booking_id program id on whcih we do search status callback
                    [out] *booking => Structure holding the booking info
 *  Changes       :
 *  Returns       : OK => Results fetched successfully
 *                  NOT_OK => Failure
*                   ERROR => if booking not found
 ******************************************************************************/
static STATUS GetBookingFromPCDB(ULONG booking_id, struct UMS_CAT_Booking_Info *booking)
{
    STATUS status = NOT_OK;
    XSTATUS pcdb_status = XSTATUS_ERROR;
    XBOOL is_pcdb_ready = XFALSE;
    PCDB_CLIENT_HANDLE pcdb_client_retrieve_hndl = PCDB_INVALID_SESSION_HANDLE;
    PCDB_SESSION_DATA session_data = {0};

    UMS_SRS_DM_FUNC_ENTRY();

    /* check whether DB is ready */
    PCDB_IsDBReady(&is_pcdb_ready);

    if(XTRUE == is_pcdb_ready)
    {
        session_data.session_type = PCDB_SESSION_TYPE_RETRIEVE;

        pcdb_status = PCDB_CreateSessionEx(f_srs_dm_pcdb_client_hndl,session_data,
                        &pcdb_client_retrieve_hndl);

        if(pcdb_status == XSTATUS_OK)
        {
            status = GetBookingInfo(booking_id, booking, pcdb_client_retrieve_hndl);

            (void)PCDB_ReleaseSession(pcdb_client_retrieve_hndl);
        }
        else
        {
            /* Creation of PCDB Retrieve Session failed */
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Creation of PCDB Retrieve Session failed!"));
        }
    }
    else
    {
        /* PCDB is not READY */
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"DB not READY !"));
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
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
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;
    XSTATUS pcdb_status= XSTATUS_ERROR;
    XBOOL is_pcdb_ready = XFALSE;
    PCDB_SEARCH_PARAM pSearchParam;
    UMS_SRS_DM_SEARCH_FILTER search_filter;
    UMS_SRS_DM_PCDB_SEARCH_INFO pcdb_search_info;
    ULONG memory_req_size = 0u;
    PCDB_CLIENT_HANDLE pcdb_client_search_hndl = PCDB_INVALID_SESSION_HANDLE;
    PCDB_SESSION_DATA session_data = {0};


    UMS_SRS_DM_FUNC_ENTRY();

    /*Check for valid parameter*/
    if(((filter != UMS_CAT_BF_ALL_BOOKINGS)&&(filter != UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP))||(list == NULL)||(n_bookings == NULL))
    {
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /*Check whether PCDB is ready or not*/
        PCDB_IsDBReady(&is_pcdb_ready);
        if(is_pcdb_ready == XFALSE)
        {
            sys_status = UMS_CAT_STATUS_FAILED;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        /*Initialize the search parameter*/
        memset(&pSearchParam,0x0,sizeof(pSearchParam));

        if(UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP == filter)
        {
            /* Create the search criteria. This will depend on the 'filter' param.
                Based on this the event type needs to be specified for search */
            search_filter.num_of_params = GET_BOOKING_LIST_NUM_SEARCH_PARAMS;
            memory_req_size = search_filter.num_of_params * sizeof(PCDB_PARAMETER_BAG_PARAMETER);
            search_filter.sch_param_bag = (PCDB_PARAMETER_BAG_PARAMETER *)UPNP_MGR_MemoryAllocate(memory_req_size);

            if(search_filter.sch_param_bag != NULL)
            {
                memset(search_filter.sch_param_bag,0x0,memory_req_size);
                /* First param bag preparation */
                /* ULive01277862-Changes in UMS SRS DM to align with latest PCDB Baseline */
                search_filter.sch_param_bag[0].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                search_filter.sch_param_bag[0].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                search_filter.sch_param_bag[0].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;

                /*set filer to get USER bookings*/
                search_filter.sch_param_bag[0].data.int_value = (XULONG)PCDB_BOOKING_SOURCE_USER;

                /* Second param bag preparation */
                search_filter.sch_param_bag[1].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                search_filter.sch_param_bag[1].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                search_filter.sch_param_bag[1].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

                /*set filer to get REMOTE bookings*/
                search_filter.sch_param_bag[1].data.int_value = (XULONG)PCDB_BOOKING_SOURCE_REMOTE;

                status = OK;
            }
        }
        else
        {
            /* Default search param number is 1 */
            /* Applying a default filter to get all Bookings */
            status = CreateParambagForDefaultFilter(&search_filter);
        }

        if(OK == status)
        {
            /*Update the search criteria in PCDB search param*/
            pSearchParam.num_of_params = search_filter.num_of_params;
            pSearchParam.pParam_bag = search_filter.sch_param_bag;

            /*Assuming the search will fail. It will be made OK if the search is successful*/
            sys_status = UMS_CAT_STATUS_FAILED;
            pcdb_status = PCDB_ValidateParam(&pSearchParam);

            if(pcdb_status == XSTATUS_OK)
            {
                /* Default Language and Encoding Strings */
                GetDefaultLangEncodingStrings(&pSearchParam);

                session_data.session_type = PCDB_SESSION_TYPE_SEARCH;

                pcdb_status = PCDB_CreateSessionEx(f_srs_dm_pcdb_client_hndl,session_data,
                                    &pcdb_client_search_hndl);

                if(pcdb_status == XSTATUS_OK)
                {
                    /*Perform the search*/
                    pcdb_search_info.search_handle = pcdb_client_search_hndl;
                    pcdb_search_info.search_status = PCDB_SEARCH_STATUS_UNDEF;
                    pcdb_search_info.actual_num_results = 0u;

                    pcdb_status = PCDB_StartSearch(pcdb_client_search_hndl,&pSearchParam,(PCDB_CLIENT_USER_DATA)&pcdb_search_info);

                    if(pcdb_status == XSTATUS_OK)
                    {
                        /*If search is succesful, wait for search response from PCDB and fetch the results*/
                        if(OK == GetPCDBSearchResults(list,n_bookings,&pcdb_search_info))
                        {
                            sys_status = UMS_CAT_STATUS_OK;
                        }

                        if((NULL != list) && (UMS_CAT_NULL_LIST_HANDLE == *list))
                        {
                            /*Unable to fetch the results from PCDB search. Close the search session if it is not already closed*/
                            PCDB_CloseSearch(pcdb_client_search_hndl);

                            (void)PCDB_ReleaseSession(pcdb_client_search_hndl);
                        }
                    }
                    else
                    {
                        (void)PCDB_ReleaseSession(pcdb_client_search_hndl);
                    }
                }
                else
                {
                    /* Creation of PCDB Search Session failed */
                    UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Creation of PCDB Search Session failed!"));
                }
            }
            /*Search is over. So free up the memory used for search query independent of search status*/
            UPNP_MGR_MemoryFree(search_filter.sch_param_bag);
        }
        else
        {
            /* parambag creation failed */
            sys_status = UMS_CAT_STATUS_FAILED;
        }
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
 *  Function Name : GetRecordDestinationType
 *  Description   : The function copies proper destination type and destination media type
 *  Parameters    : [in]  booking_id => booking id of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *booking => Structure holding the booking info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetRecordDestinationType(uint32_t booking_id, struct UMS_CAT_Booking_Info *booking, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;
    PCDB_BOOKING_TYPE booking_type = PCDB_BOOK_TYPE_UNDEF;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Get booking type of event booked */
    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_BOOKING_TYPE, (XULONG *)&booking_type))
    {
        /* Allocating memory for strings, this will be freed in the FreeBookingInfo */
        booking->recording_storage_unit = (UMS_String)UPNP_MGR_MemoryAllocate(MAX_RECORD_DEST_MEDIA_STRING_LENGTH + 1);
        booking->recording_media_type = (UMS_String)UPNP_MGR_MemoryAllocate(MAX_RECORD_DEST_MEDIA_STRING_LENGTH + 1);

        if((NULL != booking->recording_storage_unit) &&
                            (NULL != booking->recording_media_type))
        {
            status = OK;

            if((PCDB_BOOK_TYPE_RECORDING == booking_type) || (PCDB_BOOK_TYPE_DOWNLOAD == booking_type))
            {
                strcpy((char *)booking->recording_storage_unit, (char *)Recording_Dstn);
                strcpy((char *)booking->recording_media_type, (char *)Recording_Media_Type);
            }
            else if(PCDB_BOOK_TYPE_REMINDER == booking_type)
            {
                strcpy((char *)booking->recording_storage_unit, (char *)Reminder_Dstn);
                strcpy((char *)booking->recording_media_type, (char *)Reminder_Media_Type);
            }
            else
            {
                status = NOT_OK;
            }
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !!"));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetSRSBookingClass
 *  Description   : The function fetches all information from PCDB which is needed
                    to decide the Booking(SRS) class
 *  Parameters    : [in] booking_id => booking id for which fetching info
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *srs_class => SRS class type
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetSRSBookingClass(uint32_t booking_id, enum UMS_CAT_SRS_Class *srs_class, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = OK;
    PCDB_BOOKING_SOURCE booking_source = PCDB_BOOKING_SOURCE_UNDEF;
    PCDB_BASE_BOOKING_TYPE base_booking_type = PCDB_BASE_BOOKING_TYPE_UNDEF;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Get the booking source */
    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_BOOKING_SOURCE, (XULONG *)&booking_source))
    {
        if(PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP == booking_source)
        {
            /* RECURRING TBR Booking */
            *srs_class = UMS_CAT_SRS_CLASS_CDSNONEPG;
        }
        else if(PCDB_BOOKING_SOURCE_PUSH_SIGNUP == booking_source)
        {
            /* PUSH Booking */
            *srs_class = UMS_CAT_SRS_CLASS_CONTENTID;
        }
        else if(PCDB_BOOKING_SOURCE_SERIES_SIGNUP == booking_source)
        {
            /* SERIES Booking */
            *srs_class = UMS_CAT_SRS_CLASS_CONTENTID;
        }
        else if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_BASE_BOOKING_TYPE, (XULONG *)&base_booking_type))
        {
            if(PCDB_BASE_BOOKING_TYPE_DOWNLOAD == base_booking_type)
            {
                /* PDL/PULL booking */
                *srs_class = UMS_CAT_SRS_CLASS_PROGRAMCODE;
            }
            else if(PCDB_BASE_BOOKING_TYPE_EPG == base_booking_type)
            {
                /* EPG, SCHEDULE Booking */
                *srs_class = UMS_CAT_SRS_CLASS_CDSEPG;
            }
            else if(PCDB_BASE_BOOKING_TYPE_TIMER == base_booking_type)
            {
                /* SINGLE TBR  Booking */
                *srs_class = UMS_CAT_SRS_CLASS_CDSNONEPG;
            }
            else
            {
                /* PCDB_BASE_BOOKING_TYPE_UNDEF*/
                status = NOT_OK;
            }
        }
        else
        {
            status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
    }

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Booking class: %d", *srs_class));

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}


/***********************************************************************************
 *  Function Name : CreateEventLocator
 *  Description   : Creates system locator for event locator
 *  Parameters    : [in] *p_string => event locator string
 *                  [out] *handle => system locator handle
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS CreateEventLocator(UBYTE *p_string, SYSTEMLOCATOR_Handle *handle)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS status = NOT_OK;
    USHORT ori_net_id = 0u;
    USHORT ts_id = 0u;
    USHORT service_id = 0u;
    USHORT event_id = 0u;
    UBYTE event_syslocator_string[MAX_EVENT_SYSTEMLOCATOR_STRING_LENGTH + 1] = {0};

    UMS_SRS_DM_FUNC_ENTRY();

    sscanf((const char *)p_string, "%hu,%hu,%hu,%hu", &ori_net_id,&ts_id, &service_id, &event_id);

    /* creating system locator string */
    snprintf((char *)event_syslocator_string,MAX_EVENT_SYSTEMLOCATOR_STRING_LENGTH,"%hu.%hu.%hu.%hu",
                                    ori_net_id, ts_id, service_id, event_id);

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"event_syslocator_string:\t%s", event_syslocator_string));

    /* system locator creation for event locator */
    sys_status = SYSTEMLOCATOR_Create((uint8_t *)event_syslocator_string, handle);

    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"LOCATOR creation Failed !!"));
    }
    else
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetPcdbStringData
 *  Description   : Collects String Data from PCDB accord to the PCDB property
 *  Parameters    : [in] booking_id => Booking ID of the booking
                    [in] prop=> PCDB property
                    [in] prop_length=> property string length
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] **string => pcdb string corresponds to property
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetPcdbStringData(uint32_t booking_id, ULONG prop, ULONG prop_length, UBYTE **string, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = OK;
    PCDB_STRING_DATA string_data = {PCDB_STRING_TYPE_UNDEF};

    /* member data populating */
    string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
    string_data.string.plain_string.pString = (XUCHAR *)*string;
    string_data.string.plain_string.string_len = (XULONG)prop_length;

    if(XSTATUS_OK != PCDB_GetPropString(pcdb_session_handle,booking_id, (PCDB_PROP)prop, &string_data))
    {
        status = NOT_OK;
    }

    return status;
}

/***********************************************************************************
 *  Function Name : FillCdsEpgBookingInfo
 *  Description   : Properties of booking specific to a CDSEPG class will be filled
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *p_cds_epg => Structure holding the cds epg info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS FillCdsEpgBookingInfo(uint32_t booking_id, struct UMS_CAT_BookingCdsEpg *p_cds_epg, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;
    UBYTE *locator_string = NULL;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Allocate memory to hold locator */
    locator_string = (UBYTE *)UPNP_MGR_MemoryAllocate(PCDB_MAX_LOC_EVENT_LENGTH + 1);

    if(NULL != locator_string)
    {
        /* Get the locator string */
        if(OK == GetPcdbStringData(booking_id, (ULONG)E_PCDB_PROP_LOCATOR_EVENT,
                                        (ULONG)PCDB_MAX_LOC_EVENT_LENGTH, (UBYTE **)&locator_string, pcdb_session_handle))
        {
            /* system locator creation for event locator */
            status = CreateEventLocator((UBYTE *)locator_string, &p_cds_epg->event);

            if(OK != status)
            {
                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"LOCATOR creation Failed !!"));
            }
        }

        /* Free momory */
        UPNP_MGR_MemoryFree((void*)locator_string);
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : FillCdsNonEpgBookingInfo
 *  Description   : Properties of booking specific to a CDSNONEPG class will be filled
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *p_cds_non_epg => Structure holding the cds non epg info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS FillCdsNonEpgBookingInfo(uint32_t booking_id, struct UMS_CAT_BookingCdsNonEpg *p_cds_non_epg, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    p_cds_non_epg->signup_id = UMS_CAT_UNDEFINED_SIGNUP_ID;

    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle,booking_id, E_PCDB_PROP_SIGNUP_ID, (XULONG *)&p_cds_non_epg->signup_id))
    {
        status = OK;
        /* how do we differentiate TBR and RB ? */
        if(UMS_CAT_UNDEFINED_SIGNUP_ID == p_cds_non_epg->signup_id)
        {
            /* RB booking */
            /* Once REVIEWBUFFER container is defined */
            p_cds_non_epg->review_buff_loc = SYSTEMLOCATOR_NULL_HANDLE;
        }
        else
        {
            /* manual booking(TBR) */
            /* Once TUNER container is defined */
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : FillContentIdBookingInfo
 *  Description   : Properties of booking specific to a CONTENTID class will be filled
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *p_content_id => Structure holding the content id info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS FillContentIdBookingInfo(uint32_t booking_id, struct UMS_CAT_BookingContentId *p_content_id, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;
    PCDB_BOOKING_SOURCE booking_source = PCDB_BOOKING_SOURCE_UNDEF;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Get signup id */
    if(XSTATUS_OK != PCDB_GetPropLong(pcdb_session_handle,booking_id, E_PCDB_PROP_SIGNUP_ID, (XULONG *)&p_content_id->signup_id))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"SIGNUP ID Fetching Failed !!"));
    }/* Get series id */
    else if(XSTATUS_OK != PCDB_GetPropLong(pcdb_session_handle,booking_id, E_PCDB_PROP_SERIES_ID, (XULONG *)&p_content_id->id))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"SERIES ID Fetching Failed !!"));
    }/* Get the booking source */
    else if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_BOOKING_SOURCE, (XULONG *)&booking_source))
    {
        status = OK;
        if(booking_source == PCDB_BOOKING_SOURCE_SERIES_SIGNUP)
        {
            /* SERIES Bookings */
            p_content_id->type = UMS_CAT_CT_SERIES;
        }
        else if(booking_source == PCDB_BOOKING_SOURCE_PUSH_SIGNUP)
        {
            /* PUSH Bookings */
            p_content_id->type = UMS_CAT_CT_PUSH;
        }
        else
        {
            status = NOT_OK;
        }
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"content_id_type = %d", p_content_id->type));
    }
    else
    {
        /* MISRA */
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : FillProgramCodeBookingInfo
 *  Description   : Properties of booking specific to a PROGRAMCODE class will be filled
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                  [out] *p_prog_code => Structure holding the program code info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS FillProgramCodeBookingInfo(uint32_t booking_id, struct UMS_CAT_BookingProgCode *p_prog_code)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* SIGNUP ID is not applicable for PDL content */
    p_prog_code->signup_id = UMS_CAT_UNDEFINED_SIGNUP_ID;

    /* Allocating memory for program_code string*/
    p_prog_code->code = (UMS_String)UPNP_MGR_MemoryAllocate(MAX_PROGRAMCODE_SYSTEMLOCATOR_STRING_LENGTH + 1);
    if(NULL != p_prog_code->code)
    {
        /* Here need to get the asset-id once PDL/VOD defined */
        strcpy((char *)p_prog_code->code, (char *)"Not Supported");
        status = OK;
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Mem Allocation Failed !!"));
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : FillClassSpecificPropValues
 *  Description   : Properties of booking specific to a class will be filled
 *  Parameters    : [in] class_type => Class Type of the booking
 *                  [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *booking => Structure holding the booking info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS FillClassSpecificPropValues(enum UMS_CAT_SRS_Class class_type,
                                            uint32_t booking_id,
                                            struct UMS_CAT_Booking_Info *booking,
                                            PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    switch(class_type)
    {
        case UMS_CAT_SRS_CLASS_CDSEPG:
        {
            /* Event Booking Info */
            status = FillCdsEpgBookingInfo(booking_id, &(booking->u.cds_epg), pcdb_session_handle);
            break;
        }
        case UMS_CAT_SRS_CLASS_CDSNONEPG:
        {
            /* TBR and Review Buffer Booking Info */
            status = FillCdsNonEpgBookingInfo(booking_id, &(booking->u.cds_non_epg), pcdb_session_handle);
            break;
        }
        case UMS_CAT_SRS_CLASS_CONTENTID:
        {
            /* SERIES and PUSH Bookings Info */
            status = FillContentIdBookingInfo(booking_id, &(booking->u.content_id), pcdb_session_handle);
            break;
        }
        case UMS_CAT_SRS_CLASS_PROGRAMCODE:
        {
            /* PDL/VOD Booking Info */
            status = FillProgramCodeBookingInfo(booking_id, &(booking->u.program_code));
            break;
        }
        default:
            /* Error: Undefined class */
            break;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetRecordStatus
 *  Description   : Get the record status of the booking
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *record_status => record status of the booking
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetRecordStatus(uint32_t booking_id, uint32_t *record_status, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* fetching record status from PCDB */
    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_RECORD_STATUS, (XULONG *)record_status))
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetDownloadStatus
 *  Description   : Get the download status of the pdl booking
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *download_status => download status of the booking
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetDownloadStatus(uint32_t booking_id, uint32_t *download_status, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* fetching record status from PCDB */
    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_PDL_DOWNLOAD_STATUS, (XULONG *)download_status))
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetReminderStatus
 *  Description   : Get the reminder status of the reminder booking
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *rem_status => reminder status of the booking
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetReminderStatus(uint32_t booking_id, uint32_t *rem_status, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* fetching record status from PCDB */
    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_REMINDER_STATUS, (XULONG *)rem_status))
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetContentStatus
 *  Description   : Get the content status of the booking
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *content_status => content status of the booking
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetContentStatus(uint32_t booking_id, PCDB_CONTENT_STATUS *content_status, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* fetching content status from PCDB */
    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_CONTENT_STATUS, (XULONG *)content_status))
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : IsTemporaryBooking
 *  Description   : Quueries E_PCDB_PROP_IS_TEMP property from PCDB and returns
 *                  whether the booking is permanant or temporary
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *is_temp_booking => TRUE if it is a temporary booking. FALSE otherwise.
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS IsTemporaryBooking(uint32_t booking_id, BOOLEAN *is_temp_booking, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* fetching if booking is temporary from PCDB */
    if(XSTATUS_OK == PCDB_GetPropBool(pcdb_session_handle, booking_id, E_PCDB_PROP_IS_TEMP, (XBOOL*)is_temp_booking))
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetTemporaryBookingReason
 *  Description   : Queries the temporary booking reason from PCDB.
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *temp_booking_reason => temporary booking reason.
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetTemporaryBookingReason(uint32_t booking_id, uint16_t *temp_booking_reason, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    if(XSTATUS_OK == PCDB_GetPropShort(pcdb_session_handle, booking_id, E_PCDB_PROP_XCAT_CLIENT_BITS, (XUSHORT *)temp_booking_reason))
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}
/***********************************************************************************
 *  Function Name : MapStateToSrsState
 *  Description   : Maps PCDB Booking state to SRS record/booking State
 *  Parameters    : [in] *p_state_map =>static global array holds all states mapping
                    [in] arr_size =>size of the array
                    [in] *fsn_state =>Structure holding the booking status info
 *                  [out] *booking => Structure holding the CAT booking info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS MapStateToSrsState(struct state_mapping *p_state_map, uint32_t arr_size, struct srs_fsn_state *fsn_state, struct UMS_CAT_Booking_Info *booking)
{
    STATUS status = NOT_OK;
    uint32_t indx = 0u;

    UMS_SRS_DM_FUNC_ENTRY();

    /* if the booking is in TO_RECORD/TO_DOWNLOAD state */
    if(((uint32_t)E_PCDB_RECORD_STATUS_TO_RECORD == fsn_state->booking_status) ||
            ((uint32_t)E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD == fsn_state->booking_status))
    {
        /* srs state */
        booking->booking_state.state = UMS_CAT_ST_IDLE_READY;
        /* low level bits, for IDLE_READY, no low level bits set */
        booking->booking_state.low_level_state_bit_arr = 0u;
        status = OK;
    }
    else
    {
        for (indx = 0u; indx < arr_size; indx++)
        {
            if (p_state_map[indx].booking_status == fsn_state->booking_status)
            {
                if(p_state_map[indx].content_status == fsn_state->ctnt_status)
                {
                    /* srs state */
                    booking->booking_state.state = p_state_map[indx].srs_state;
                    /* low level bits */
                    booking->booking_state.low_level_state_bit_arr = p_state_map[indx].srs_bit_arr;
                    status = OK;
                    /* found the entry, break from the loop */
                    break;
                }
            }
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;

}

/***********************************************************************************
 *  Function Name : MapReminderStToSrs
 *  Description   : Maps PCDB Booking state to SRS record/booking State
 *  Parameters    : [in] rem_status =>reminder status of the booking
 *                  [out] *booking => Structure holding the CAT booking info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS MapReminderStToSrs(uint32_t rem_status, struct UMS_CAT_Booking_Info *booking)
{
    STATUS status = NOT_OK;
    uint32_t indx = 0u;

    UMS_SRS_DM_FUNC_ENTRY();

    for (indx = 0u; indx < REM_STATE_ARR_SIZE; indx++)
    {
        if ((uint32_t)f_rem_state_mapping[indx].rem_status == rem_status)
        {
            booking->booking_state.state = f_rem_state_mapping[indx].srs_state;
            /* Low level bits is not needed for reminder as UPNP SPEC doesn't specify REMINDERS */
            booking->booking_state.low_level_state_bit_arr = 0u;
            status = OK;
            break;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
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
static BOOLEAN CompareEventCurrentEndTime(uint32_t booking_id, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = ERROR;
    SYSTEMTIME_TIMEDATE booking_end_time;
    ULONG current_time = 0u;
    NDS_TIME nds_time = {0};
    BOOLEAN is_stopped = FALSE;

    if(XSTATUS_OK  == PCDB_GetPropLong(pcdb_session_handle,booking_id,E_PCDB_PROP_END_TIME,(XULONG *)&booking_end_time))
    {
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
    }

    return (is_stopped);
}

/***********************************************************************************
 *  Function Name : GetRecordBookingState
 *  Description   : Get the recording/booking state of the booking
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *booking => Structure holding the booking info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetRecordBookingState(uint32_t booking_id,struct UMS_CAT_Booking_Info *booking, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = OK;
    XSTATUS pcdb_status = XSTATUS_OK;
    PCDB_BOOKING_TYPE booking_type = PCDB_BOOK_TYPE_UNDEF;
    struct srs_fsn_state l_srs_fsn_state = {0u, PCDB_CONTENT_STATUS_ILLEGAL};
    BOOLEAN is_stopped = FALSE;
    BOOLEAN is_temorary_booking =FALSE;
    uint16_t temp_booking_reason=0;

    UMS_SRS_DM_FUNC_ENTRY();

    /* ULive01277862-Changes in UMS SRS DM to align with latest PCDB Baseline
    This function and all it's sub-functions has been modified as part of this CQ */

    /* Get booking type */
    pcdb_status = PCDB_GetPropLong(pcdb_session_handle, booking_id, E_PCDB_PROP_BOOKING_TYPE, (XULONG *)&booking_type);

    if(XSTATUS_OK == pcdb_status)
    {
        if(PCDB_BOOK_TYPE_RECORDING == booking_type)
        {
            /* Get record status of the booking */
            status = GetRecordStatus(booking_id, &l_srs_fsn_state.booking_status, pcdb_session_handle);

            /* Get content status of the booking */
            status |= GetContentStatus(booking_id, &l_srs_fsn_state.ctnt_status, pcdb_session_handle);

            /* If the Recording is stopped because of some errors or user stopped
            it, can be restarted for recording by enabling the Record Task again.
            Enabling will only succeed if the booking is in the ACTIVE state
            (state >= UMS_CAT_ST_ACT_TRANS_FROMST) && (state < UMS_CAT_ST_DONE_FULL)
            */
            if(OK == status)
            {
                if(((uint32_t)E_PCDB_RECORD_STATUS_ENDED == l_srs_fsn_state.booking_status) &&
                    (PCDB_CONTENT_STATUS_PARTIAL == l_srs_fsn_state.ctnt_status))
                {
                    is_stopped = CompareEventCurrentEndTime(booking_id, pcdb_session_handle);

                    if(TRUE == is_stopped)
                    {
                        booking->booking_state.state = UMS_CAT_ST_ACT_NOTRECORDING;
                        booking->booking_state.low_level_state_bit_arr = ACTIVE_NOTREC_BVAL;
                    }
                }

                /* if record status of the booking is not ENDED, map a proper SRS state from the Table */
                if(FALSE == is_stopped)
                {
                    status |= MapStateToSrsState((struct state_mapping *)f_record_state_mapping, RECORD_STATE_ARR_SIZE, &l_srs_fsn_state, booking);
                }
            }
        }
        else if(PCDB_BOOK_TYPE_DOWNLOAD == booking_type)
        {
            /* Get download status of the booking */
            status = GetDownloadStatus(booking_id, &l_srs_fsn_state.booking_status, pcdb_session_handle);

            /* Get content status of the pdl booking */
            status |= GetContentStatus(booking_id, &l_srs_fsn_state.ctnt_status, pcdb_session_handle);

            /* Query if temporary booking */
            status |= IsTemporaryBooking(booking_id, &is_temorary_booking, pcdb_session_handle);

            /* If the Downloading is stopped because of some errors or user stopped
            it, can be restarted for downloading by enabling the Record Task again.
            Enabling will only succeed if the booking is in the ACTIVE state
            (state >= UMS_CAT_ST_ACT_TRANS_FROMST) && (state < UMS_CAT_ST_DONE_FULL)
            */
            if(OK == status)
            {

                /*CQ1744146*/
                if (TRUE == is_temorary_booking)
                {
                    booking->booking_state.state = UMS_CAT_ST_IDLE_ATRISK;
                    booking->booking_state.task_err = UMS_CAT_TASK_ERR_UNDEF;
                    booking->booking_state.low_level_state_bit_arr = 0u;

                    status |=GetTemporaryBookingReason(booking_id,&temp_booking_reason,pcdb_session_handle);
                    if(OK == status)
                    {
                        if ((CLIENT_BIT_MASK)temp_booking_reason & CLIENT_BIT_MASK_PURCHASE_REQUIRED)
                        {
                            booking->booking_state.task_err = UMS_CAT_TASK_ERR_PPV;
                        }
                    }
                }
                else
                {
                    /* ULive01739150:[Viasat CD UPNP] DisableRecordTask/EnableRecordTask doesn't
                    Pause/Resume PDL asset download */
                    /* if download status of the booking is not ENDED, map a proper SRS state from the Table */
                    status |= MapStateToSrsState((struct state_mapping *)f_download_state_mapping, DOWNLOAD_STATE_ARR_SIZE, &l_srs_fsn_state, booking);
                }
            }
        }
        else if(PCDB_BOOK_TYPE_REMINDER == booking_type)
        {
            status= GetReminderStatus(booking_id, &l_srs_fsn_state.booking_status, pcdb_session_handle);

            if(OK == status)
            {
                status |= MapReminderStToSrs(l_srs_fsn_state.booking_status, booking);
            }
        }
        else
        {
             /* PCDB_BOOK_TYPE_SW_DOWNLOAD, PCDB_BOOK_TYPE_LAST */
             status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}


/***********************************************************************************
 *  Function Name : CreateChannelLocator
 *  Description   : Creates system locator for locator string
 *  Parameters    : [in] srs_class => SRS class type
                    [in] booking_id, booking id of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *handle => system locator handle
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS CreateChannelLocator(enum UMS_CAT_SRS_Class srs_class, uint32_t booking_id, SYSTEMLOCATOR_Handle *handle, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;
    USHORT ori_net_id = 0u;
    USHORT ts_id = 0u;
    USHORT service_id = 0u;
    USHORT event_id = 0u;
    UBYTE *locator_string = NULL;
    UBYTE ch_locator_string[MAX_CH_SYSTEMLOCATOR_STRING_LENGTH + 1] = {0};

    UMS_SRS_DM_FUNC_ENTRY();

    /* ULive01277862-Changes in UMS SRS DM to align with latest PCDB Baseline */
    if(srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
    {
        /* In Evolution PDL/VOD will not have channel reference so using NULL string */
        strcpy((char *)ch_locator_string, (char *)"NULL");
        status = OK;
    }
    else
    {
        /* Allocate memory to hold locator */
        locator_string = (UBYTE *)UPNP_MGR_MemoryAllocate(PCDB_MAX_LOC_EVENT_LENGTH + 1);

        if(NULL != locator_string)
        {
            /* Get the locator string */
            if(OK == GetPcdbStringData(booking_id, (ULONG)E_PCDB_PROP_LOCATOR_EVENT,
                                    (ULONG)PCDB_MAX_LOC_EVENT_LENGTH, (UBYTE **)&locator_string, pcdb_session_handle))
            {
                sscanf((const char *)locator_string, "%hu,%hu,%hu,%hu", &ori_net_id, &ts_id, &service_id, &event_id);

                /* creating sys locator string*/
                snprintf((char *)ch_locator_string,MAX_CH_SYSTEMLOCATOR_STRING_LENGTH,"%hu.%hu.%hu",
                                            ori_net_id, ts_id, service_id);
                status = OK;
            }

            /* Free momory */
            UPNP_MGR_MemoryFree((void*)locator_string);
        }
    }

    if(OK == status)
    {
        /* system locator creation for locator string */
        if(!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)ch_locator_string, handle)))
        {
            status = NOT_OK;
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"SYSTEMLOCATOR_Create Failed !!"));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}


/***********************************************************************************
 *  Function Name : GetBookingStartTimeAndDuration
 *  Description   : Get start time and duration of the booking
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *booking => structure holds booking info
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetBookingStartTimeAndDuration(uint32_t booking_id,struct UMS_CAT_Booking_Info *booking, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();
    /*Get the Task start date and time */
    if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle,booking_id,E_PCDB_PROP_START_TIME,(XULONG *)&booking->time))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking start time: %d",booking->time));

        /*Get the booking duration*/
        if(XSTATUS_OK == PCDB_GetPropLong(pcdb_session_handle,booking_id,E_PCDB_PROP_DURATION,(XULONG *)&booking->duration))
        {
            status = OK;
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking duration : %d",booking->duration));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetBookingTitle
 *  Description   : Get Booking Title
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] **booking_title => title string holder
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetBookingTitle(uint32_t booking_id, UBYTE **booking_title, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Allocate memory to hold booking title */
    *booking_title = (UBYTE *)UPNP_MGR_MemoryAllocate(PCDB_MAX_EVENT_NAME_LENGTH + 1);

    if(NULL != *booking_title)
    {
        /* Get the booking title */
        if(OK == GetPcdbStringData(booking_id, (ULONG)E_PCDB_PROP_EVENT_NAME,
                                        (ULONG)PCDB_MAX_EVENT_NAME_LENGTH, (UBYTE **)booking_title, pcdb_session_handle))
        {
            status = OK;
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking title: %s", *booking_title));
        }
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !!"));
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : GetStreamDefinitionType
 *  Description   : Get stream definition type associated with this booking
 *  Parameters    : [in] booking_id => Booking ID of the booking
 *                : [in]  pcdb_session_handle => Session handle to PCDB created
 *                        through PCDB_CreateSessionEx()
 *                  [out] *is_hd => definition type
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ************************************************************************************/
static STATUS GetStreamDefinitionType(uint32_t booking_id, bool *is_hd, PCDB_SESSION_HANDLE pcdb_session_handle)
{
    STATUS status = NOT_OK;
    XUCHAR hd_val = (XUCHAR)XSTREAM_DEFINITION_TYPE_UNDEF;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Get the definition of the program's/booking's primary stream */
    if(XSTATUS_OK == PCDB_GetPropChar(pcdb_session_handle,booking_id,E_PCDB_PROP_STREAM_DEFINITION_TYPE,
                                   (XUCHAR *)&hd_val))
    {
        status = OK;
        if((XUCHAR)XSTREAM_DEFINITION_TYPE_VIDEO_HD == hd_val)
        {
            /* program's definition type is HD */
            *is_hd = true;
        }
    }

    UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking Is HD: %d", *is_hd));

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : MapStatusToUMSStatus
 *  Description   : mapping STATUS value to UMS CAT status value
 *  Parameters    : [in]  status_val => Status value
 *                  [out] *sys_status => UMS CAT status value
 *  Changes       :
 *  Returns       : None
 ************************************************************************************/
static void MapStatusToUMSStatus(USHORT status_val, ULONG *sys_status)
{
    switch(status_val)
    {
        case OK:
            *sys_status = UMS_CAT_STATUS_OK;
        break;

        case NOT_OK:
            *sys_status = UMS_CAT_STATUS_FAILED;
        break;

        case ERROR:
            /* booking not found in the pcdb datbase */
            *sys_status = UMS_CAT_STATUS_BOOKING_NOT_FOUND;
        break;

        default:
            /* no value */
        break;
    }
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
    STATUS status = NOT_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *search_list_handle = (UMS_SRS_DM_SEARCH_LIST_HANDLE *)list_handle;

    UMS_SRS_DM_FUNC_ENTRY();

    /* CQ: ULive01291613, Refactored this function to achieve modularity  */
    /* Parameter validation */
    if(NULL != booking)
    {
        if(UMS_CDS_NULL_LIST_HANDLE == list_handle)
        {
            /* PCDB Search is not yet done */
            status = GetBookingFromPCDB(booking_id, booking);
        }
        else
        {
            /* already UMS has bookings list */
            status = GetBookingInfo((ULONG)booking_id, booking, search_list_handle->pcdb_session_handle);
        }

        /* map STATUS code to UMS CAT error code */
        MapStatusToUMSStatus(status, (ULONG *)&sys_status);
    }
    else
    {
        /* booking info pointer invalid */
        UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"booking info pointer invalid"));
        sys_status = UMS_STATUS_INVALID_PARAMETER;
    }

    UMS_SRS_DM_FUNC_EXIT(sys_status);
    return sys_status;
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

#ifdef ENABLE_SYNC_AND_GO
/***********************************************************************************
 *  Function Name : GetNumOfTransProfilesAndIDs
 *  Description   : Function to convert profile string to Profile ID
                    and number of profiles in the string
 *  @param[in]    : string - String value passed by app which has command separated profile names
 *                  max_num_profiles - Max number of profiles supported
 *                  numProfiles - Max number of profiles sent in a string
 *                  profile_id - profile IDs in an array
 *
 *  @retval #OK
 *  @retval #NOT_OK
 ************************************************************************************/

static STATUS GetNumOfTransProfilesAndIDs(UMS_String string,
                                          USHORT *numProfiles,
                                          ULONG *profile_id,
                                          USHORT max_num_profiles)
{
    UMS_String temp_ptr=NULL;
    char *urlPtr = NULL;
    USHORT num_trans_profiles = 0;
    STATUS status = OK;
    char *savePtr;
    USHORT str_len = 0;
    UMS_SRS_DM_FUNC_ENTRY();

    str_len = strlen((char*)string);
    urlPtr = (char*)UPNP_MGR_MemoryAllocate(str_len + sizeof(char));

    if (NULL != urlPtr)
    {
        strncpy((char *)urlPtr,(char *)string, str_len);
        urlPtr[str_len] = '\0'; /* Including the terminating null byte*/

        temp_ptr = (UMS_String)strtok_r(urlPtr,",",&savePtr);

        while (temp_ptr != NULL && (num_trans_profiles < max_num_profiles))
        {
            profile_id[num_trans_profiles] = ConvertProfileStringToID(temp_ptr);

            if (INVALID_PROFILE_ID == profile_id[num_trans_profiles] )
            {
                status = NOT_OK;
                break;
            }
            num_trans_profiles++;
            temp_ptr = (UBYTE*)strtok_r(NULL,",",&savePtr);
        }
        if (OK == status)
        {
            *numProfiles = num_trans_profiles;
        }
        UPNP_MGR_MemoryFree(urlPtr);
    }
    else
    {
        status = NOT_OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : ConvertBookingOptionStringToValue
 *  Description   : Function to convert booking option string to value
 *  @param[in]    : prop_val - String Value
 *                  value - Converted value to decimal
 *
 *  @retval #OK
 *  @retval #NOT_OK
 ************************************************************************************/
static STATUS ConvertBookingOptionStringToValue(UMS_String prop_val,UBYTE *value)
{
    ULONG i;
    STATUS status = NOT_OK;
    UMS_SRS_DM_FUNC_ENTRY();

    for(i=0;i<BOOKING_OPTION_ARR_SIZE;i++)
    {
        if(strcmp((char*)f_bookSaveOption[i].prop_val,(char*)prop_val) == 0)
        {
            *value = f_bookSaveOption[i].value;
            status = OK;
            break;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : AddPropertyIDsToScheduleDesc
 *  Description   : Function to add property descriptors to descriptors buffer
 *  @param[in]    : update_prop - Structure which has property ID and it Value
 *  @param[out]     bytes_added - This variable holds the count of bytes added
 *                  desc_buffer - Buffer to hold the descriptor data
 *
 *  @retval #OK
 *  @retval #NOT_OK
 ************************************************************************************/

static STATUS AddPropertyIDsToScheduleDesc(const struct UMS_CAT_Obj_Tag_Value *update_prop,
                                           USHORT *bytes_added,
                                           UBYTE *desc_buffer)
{
    STATUS status = OK;
    ULONG *profile_ids=NULL;
    USHORT property_desc_len_indx = 0;
    UMS_DM_TRANSCODER_CONFIG *transcoder_config;
    USHORT num_trans_profiles = 0;
    USHORT j;
    UBYTE value=0;

    UMS_SRS_DM_FUNC_ENTRY();

    transcoder_config = UMS_DM_GetTranscoderConfig();

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"prop_tv->ums_srs_prop_id: %d bytes_added:%d",
                                                                    update_prop->ums_srs_prop_id,*bytes_added));

    switch(update_prop->ums_srs_prop_id)
    {
        case UMS_PROP_SRS_DES_QUALITY:
        {
            profile_ids = (ULONG*)UPNP_MGR_MemoryAllocate(sizeof(ULONG) * transcoder_config->num_profiles);
            if(NULL == profile_ids)
            {
                status = NOT_OK;
                break;
            }
            /*Add tag to descriptor,length => 2 Bytes */
            AddShortToDescriptor(desc_buffer,SRS_PROP_TRANSCODE_PROFILE_ID_LIST,bytes_added);

            /* Transcode Profile ID List descriptor Length Added Later, But now incremented by 2 Bytes */
            property_desc_len_indx = *bytes_added;
            *bytes_added+=2;

            if(OK == GetNumOfTransProfilesAndIDs(update_prop->val,&num_trans_profiles,profile_ids,transcoder_config->num_profiles))
            {
                /* Add Num of Profiles to descriptor => 1Byte*/
                AddByteToDescriptor(desc_buffer,num_trans_profiles,bytes_added);
            }
            else
            {
                /* Invalid Profile name received */
                UPNP_MGR_MemoryFree(profile_ids);
                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid Profile Name !"));
                status = ILLEGAL_PARAMETER;
                break;
            }

            /* Add Transcode profile ID's to descriptor => 4 Bytes Each*/
            for(j=0;j<num_trans_profiles;j++)
            {
                AddLongToDescriptor(desc_buffer,profile_ids[j],bytes_added);
            }

            /* Add Transcode Profile ID List descriptor Length, Length => 2 Bytes */
            AddShortToDescriptor(desc_buffer,(*bytes_added-property_desc_len_indx-LIST_DESC_HEADER_LENGTH),&property_desc_len_indx);

            UPNP_MGR_MemoryFree(profile_ids);
        }
        break;
        case UMS_PROP_SRS_BOOKING_SAVE_OPTION:
        {
            /*Add tag to descriptor,length => 2 Bytes */
            AddShortToDescriptor(desc_buffer,SRS_PROP_BOOKING_SAVE_OPTION,bytes_added);

            /* Add Booking Save Option descriptor Length  => 1Byte*/
            AddShortToDescriptor(desc_buffer,0x01,bytes_added);

            if(OK == ConvertBookingOptionStringToValue(update_prop->val,&value))
            {
                /* Add Booking save option to descriptor => 1Byte*/
                AddByteToDescriptor(desc_buffer,value,bytes_added);
            }
            else
            {
                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid Booking Option !"));
                status = ILLEGAL_PARAMETER;
                break;
            }
        }
        break;
        default:
        {
            /* Invalid/undefined properties will be ignored */
            status = INVALID_TAG;
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid/Undefined Descriptor  !"));
        }
        break;
    }
    if(OK != status)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Descriptor formation Failed  !"));
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return (status);
}

#endif /*ENABLE_SYNC_AND_GO*/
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
    UBYTE desc_len;
    UBYTE sem_err;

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
    UBYTE desc_len;
    UBYTE sem_err;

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
    UBYTE desc_len;
    UBYTE sem_err;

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
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = (UMS_SRS_DM_SEARCH_LIST_HANDLE *)list;
    STATUS is_list_valid = NOT_OK;
    XBOOL is_series_booking;
    XSTATUS pcdb_status;

    UMS_SRS_DM_FUNC_ENTRY();

    /* check whether this list handle is valid */
    is_list_valid = UMS_SRS_DM_IsValidListHandle(list_handle);
    if((is_list_valid == OK)&&(booking_type != NULL))
    {
        if(list_handle->list_type != PCDB_DELETED_EVENT_LIST)
        {
            sys_status = UMS_CAT_STATUS_FAILED;
            if(booking_index < list_handle->total_num_of_results)
            {
                /* start retrieving the results on Monitor session */
                pcdb_status = PCDB_StartRetriveResultForProgId(list_handle->pcdb_session_handle,list_handle->object_ids[booking_index],
                                                               PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                if(pcdb_status == XSTATUS_OK)
                {
                    pcdb_status = PCDB_GetPropBool(list_handle->pcdb_session_handle,list_handle->object_ids[booking_index],
                                                   E_PCDB_PROP_STRATEGY_SERIES,&is_series_booking);
                    if(pcdb_status == XSTATUS_OK)
                    {
                        *booking_type = (is_series_booking == XFALSE)?UMS_CAT_BT_SINGLE_BOOKING:UMS_CAT_BT_PART_OF_SIGNUP;
                        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Booking Type: %d",*booking_type));
                        sys_status = UMS_CAT_STATUS_OK;
                    }

                    PCDB_StopRetriveResultForProgId(list_handle->pcdb_session_handle,list_handle->object_ids[booking_index],
                                                    PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                }
            }
        }
        else
        {
            /* This is a special case. The SRS plug-in no longer fetch
            the information of the booking as it is deleted
             */
            *booking_type = UMS_CAT_BT_UNDEF;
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
    is_list_valid = UMS_SRS_DM_IsValidListHandle(list_handle);

    if(is_list_valid == OK)
    {
        /*Check if the list containes any list of program ids, signup list or booking list*/
        if(list_handle->object_ids != NULL)
        {
            UPNP_MGR_MemoryFree(list_handle->object_ids);
            list_handle->object_ids = NULL;
        }

        /*Check if the list is associated with a PCDB session*/
        if(list_handle->list_from_pcdb_notification != (BOOLEAN)TRUE)
        {
            /* check if list has a valid pcdb session handle */
            if(list_handle->pcdb_session_handle != PCDB_INVALID_SESSION_HANDLE)
            {
                /* close the pcdb search session */
                PCDB_CloseSearch(list_handle->pcdb_session_handle);

                (void)PCDB_ReleaseSession(list_handle->pcdb_session_handle);
            }
        }

        /*Resetting the session handle to invalid, this will enable the list handle to be reused*/
        list_handle->list_from_pcdb_notification = (BOOLEAN)FALSE;
        list_handle->pcdb_session_handle = PCDB_INVALID_SESSION_HANDLE;
        list_handle->list_type = PCDB_INVALID_EVENT_LIST;
        list_handle->total_num_of_results = 0u;
        list_handle->signup_search_status = SRS_STATUS_OK;
    }
    else
    {
        /* invalid list */
        sys_status = UMS_CAT_STATUS_INVALID_PARAMETER;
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
