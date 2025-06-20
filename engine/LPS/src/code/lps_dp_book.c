/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_book.c
 *  \brief event booking in LPS.
 *
 *  This module is responsible for booking the events for recording or reminder
 *
 *  \see lpsapi_book.h
 *  \see lps_book.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <time.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"
#include "content_util.h"

/* Nvram */
/*lint -e322 -e7 */
#include "memcfg.h"
/*lint +e322 +e7 */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_FOLDER_SUPPORT
#include "xwrap_tag.h"
#include "dvr_tag.h"
#endif

#ifdef FEATURE_GROUP_PROP_IN_HDD
#include "systemstring.h"
#include <nds/xstd.h>
#include "systemtime.h"
#include "dp_mdm.h"
#endif

/* cmcf includes */
#include "system_common.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_query.h"
#include "dp_db_planner.h"
#include "pvr_db.h"
#include "pvr_prepared_query.h"
#include "db_util.h"
#include "service_db_cfg.h"

#include "lpsapi_corestubs.h"
#include "lpsapi_common.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_book.h"
#include "lpsapi_series.h"
#include "lpsapi_rcm.h"
#include "lpsapi_event.h"
#include "lpsapi_init.h"
#include "lpsapi_util.h"

#include "lps_init.h"
#include "lps_util.h"
#include "lps_dp_xctlgser.h"
#include "lps_debug.h"
#include "lps_signup.h"
#include "lps_series.h"
#include "lps_manrec.h"
#include "lps_event.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_xsetup.h"
#include "lps_list.h"
#include "lps_book.h"
#include "lps_service.h"
#include "lps_dp_book.h"
#include "lps_dp.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define NUM_OF_CONTENTS_01 (01)

/* 5th bit in XTV record replay descriptor(size 8bits) is catch up bit */
#define CATCH_UP_BIT_MASK  0x10

/* 7th bit in XTV record replay descriptor(size 8bits) is restart bit */
#define RESTART_BIT_MASK  0x40

/* Max media size for media object */
#define MAX_MEDIA_SIZE  (1024)

/*Macro to calculate num of bytes required to allocate to credit_buffer*/
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
#define CALCULATE_LIST_SIZE(member_ptr,item_size,str_len)\
{\
str_len = (NULL != member_ptr) ? (str_len + item_size) : (str_len + 1);\
}
#endif

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/
/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
/* These static variables are moved to file level from the function level, as
* these values should be reset while changing the box language. By resetting the
* locator, This will avoid the junk value cache after the box language change.
*/

static LOCATOR f_group_locator_in_cancel = {0};

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static XSTATUS CheckForEventExpired(_in_ NDS_TIME *event_start_time, _in_ ULONG duration,
                                    _in_ XTV_BOOKING_TYPE booking_type, _out_ BOOLEAN *expired_time);

XSTATUS
    CheckForBookedXTVEventExpired(_in_ ULONG program_id, _out_ XBOOL *isExpired);

static XBOOL CheckConflictAndCommitStatus(_in_ LOCATOR *booked_xtv_event_loc,
                                          _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option);

static XSTATUS
    ResetTheBookedEventFromPPVHistory(XPROGHANDLE program_handle);

static
    XSTATUS ResetTheCardPPVData(XPROGHANDLE program_handle);

static XSTATUS
    InitializeCardSlotPPVDataToDefault(NVRAM_CARD_SLOT_PPVDATA* card_slot_data);

static XSTATUS RollBackChanges(_in_ ULONG program_id,
                               _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
                               _in_ XTV_BOOKING_TYPE original_booking_type);

static void
    CheckAndFinishRBPropertyChange(_in_ LOCATOR *event_locator);

static XBOOL IsBookingtypeSeriesOrPush(_in_ F_XBOOKING_TYPE xbooking_type);

static XSTATUS
    getSchedulerEventInfo(_in_ LOCATOR *evt_loc, _out_ LPS_BOOKABLE_EVENT_INFO *evt_info);

static STATUS UpdateNvramPPVSlotDataOnCallback(
        _in_ CA_IPPV_ACCOUNT_SLOT_DATA *data,
        _in_ CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID *extra_data,
        _in_ UBYTE card_slot_ref );

static STATUS FindNvramIndexFromPurchaseSlotReferance(_in_ UBYTE card_slot_ref,
                    _out_ USHORT *nvram_slot_index,_in_ ULONG purchase_date);

static BOOLEAN IsPurchaseDateValid(ULONG purchase_date);

static void
    ClearNVRAMBookedProgramHistoryAndCardPPVData(USHORT nvram_slot_number);

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
static XSTATUS InitializeBookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program);

static SYSTEM_STATUS ClearNVRAMBookedProgramBySlotIndex(USHORT nvram_slot_number);
#endif

static BOOLEAN CompareHistoryInfo(_in_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
        _in_ NVRAM_CARD_SLOT_PPVDATA *card_data);

static STATUS FindFreeNvramPPVSlot(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
                                   _in_ LOCATOR *loc,
                                   _in_out_ BOOLEAN *is_duplicate);

static STATUS
    BookAndStoreHistoryInNVRAM(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
                                        _in_ UBYTE* event_name ,
                                        _in_ UBYTE content_type ,
                                        _in_ LOCATOR *loc,
                                        _in_ USHORT catalog_id);

static XSTATUS getXtvLocatorFromDvbLocator(_in_ LOCATOR *locator,
    _in_ ULONG xtv_filter_type, _out_ LOCATOR *xtv_event_locator);

static XSTATUS SetChangeStrategy(_in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
                                 _in_ XTV_BOOKING_STATUS booking_status,
                                 _in_ XTV_BOOKING_TYPE new_booking_type,
                                 _in_ ULONG existing_prog_id);

#ifdef PPVR_SERIES_SUPPORTED
static STATUS getBookingSeriesCridInfo(CRID_INFO *crid_info,_in_ LOCATOR *event_loc);
#endif

static XSTATUS getContentInstanceIDFromEventLoc(_in_ LOCATOR *event_loc, UBYTE *identifier, USHORT *len);

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
static XSTATUS setBookingMediaInfoProperty(_in_ LOCATOR *event_loc,
        _in_ XTV_BOOKABLE_EVENT *event_info,  _out_ DBP_CONTENT_ELEMENT *update_content);
#endif

static XSTATUS
    setBookingEventInfoProperties(_in_ LOCATOR *event_loc,
        _in_ LPS_BOOKABLE_EVENT_INFO *event_info,  _in_ DBP_CONTENT_ELEMENT *update_content);

#ifndef ENABLE_IBSI_SUPPORT
static XSTATUS DoEventBooking(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                              _in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _in_out_ XTV_BOOKING_STATUS *booking_state,
                              _in_ ULONG program_id);

#else
static XSTATUS DoIBSIEventBooking(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                              _in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _in_out_ XTV_BOOKING_STATUS *booking_state,
                              _in_ ULONG program_id);
#endif
/* PDL - Booking impl */
static XSTATUS GetCurrentSystemStatus(_out_ XTV_BOOKING_STATUS *booking_state);

/* PDL - Booking impl - END */

static XSTATUS
    InitializeBookedProgramHistoryDataToDefault(NVRAM_BOOKED_PROGRAM_HISTORY* booked_program_history);

static XSTATUS GetScheduleEventBookedState(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                           _in_ XTV_BOOKING_TYPE new_booking_type,
                                           _out_ XTV_BOOKING_STATUS *booking_state,
                                           _in_ XTV_BOOKING_TYPE *old_booking_type,
                                           _out_ ULONG *program_id);

static XSTATUS DoPreCheckForBookEvent ( _in_  XTV_BOOKABLE_EVENT *bookable_event,
                                        _in_  XTV_EVENT_BOOKING_OPTION *booking_option,
                                        _out_ XTV_BOOKING_STATUS *booking_state,
                                        _out_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                        _out_  XTV_BOOKING_TYPE *old_booking_type,
                                        _out_ ULONG *program_id);

static BOOLEAN IsCurrentTunedEvent(_in_ XTV_BOOKABLE_EVENT *bookable_event);

#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
static
    XSTATUS ResetNvramUnifiedContentIdentifier(_in_ UBYTE slot_index);
#endif

#ifdef FEATURE_ENABLE_SUBSCRIPTION_HISTORY
static STATUS FindFreeNvramSubscriptionSlot(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
    _in_ LOCATOR *loc, _in_out_ BOOLEAN *is_duplicate);
#endif

static void
    UpdateProgramAndCatalogId(_out_ NVRAM_BOOKED_PROGRAM_HISTORY *nvram_ppv_history,
            _in_ LOCATOR *loc, _in_ USHORT catalog_id);

#ifdef FEATURE_ENABLE_GROUP_HISTORY
static STATUS StoreContentIdentifierInNVRAM(_in_ LOCATOR *loc, _in_ UBYTE nvram_slot_number);
#endif

static void ExtractXpushEventNameFromTitle(_in_ XCATHANDLE catalog_handle,
                                           _in_ XPROGHANDLE program_handle);

static EMD_PLANNER_PROP GetXTVEventStringPlannerProp(_in_ DP_XTV_EVENT_STRING_TYPE type);

static XSTATUS GetCurrentSystemStatus(_out_ XTV_BOOKING_STATUS *booking_state);

static XSTATUS GetDiskInfo(_in_ ULONG prog_id, _out_ XTV_EVENT_DISK_INFO* disk_info);

static XSTATUS GetXTVEventStatusInfo(_in_ ULONG xtv_prog_id, _out_ XTV_EVENT_STATUS_INFO *event_status_info);

static XSTATUS GetXTVEventString(_in_ ULONG xtv_prog_id,
    _in_ DP_XTV_EVENT_STRING_TYPE type,
    _in_ BOOLEAN is_parsing_required,
    _in_out_ USHORT *size,
    _out_ UBYTE *event_string);

static XSTATUS DeletePDLGroup(_in_ LOCATOR *group_locator, XTV_EVENT_CANCEL_OPTION cancel_option);

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static ULONG CaluclateSizeOfCreditList( _in_ DP_RMD_CREDIT_LIST* dp_credit_list);

static void PopulateCreditDataToBuffer(  _in_ DP_RMD_CREDIT_LIST* dp_credit_list, _out_ XUCHAR* credit_data );

static ULONG CaluclateSizeOfMediaList( _in_ DP_RMD_MEDIA* dp_media);

static void PopulateMediaDataToMediaBuffer(  _in_ DP_RMD_MEDIA* dp_media, _out_ XUCHAR* media_data);

static void FreeCreditListResource(_in_ DP_RMD_CREDIT_LIST *dp_credit_list, USHORT num_of_dataset);
#endif /*FEATURE_RICH_METADATA_STORAGE_IN_DISK*/

#ifdef FEATURE_HEP_BILL_ON_VIEW
static XSTATUS GetXTVEventGroupOfferInfo(_in_ LOCATOR *event_locator, _out_ UBYTE *group_id, _out_ UBYTE *offer_type);
#ifdef FEATURE_ENABLE_GROUP_HISTORY
static STATUS UpdateRentalExpiryInNVRAM(_in_ LOCATOR *event_locator, _in_ XULONG rental_expiry_date);
#endif
#endif
#ifdef FEATURE_SYNC_AND_GO
static XSTATUS BookTranscodeEventEx(
                        _in_ LPS_TRANSCODE_BOOKING_OPTIONS *booking_options,
                        _out_ ULONG *xtv_transcode_event);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static XSTATUS BookTranscodeSeriesEx(
                        _in_ LPS_TRANSCODE_BOOKING_OPTIONS *booking_options,
                        _out_ ULONG *trans_signup_id);

static void GetSeriesTranscodeSignupAction(_in_ XTV_SERIES_TRANSCODE_BOOK_OPTION option,
                                               _out_ E_XSIGNUP_ADD_ACTION *action);

static XSTATUS CreateQueryToCheckDuplicateTranscodeSignup( _in_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_event_prop,
                                _out_ UBYTE *sql_query);

static XSTATUS CheckIfSeriesTranscodePermitted( _in_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_event_prop,
                                                _out_ ULONG *trans_signup_id);

static XSTATUS CheckForDuplicateTranscodeSignup( _in_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_event_prop,
                                                 _out_ ULONG *trans_signup_id);

static XSTATUS FindNumberOfActiveTranscodeSignupsPerSignup(ULONG source_signup_id, ULONG *count);

static void AppendActiveTranscodeSignupCheck( _in_out_ UBYTE *sql_query ,_in_out_ ULONG *query_len);

extern SYSTEM_STATUS DBP_AddSeriesTranscodeProgram(
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ E_XSIGNUP_ADD_ACTION action,
                                _in_out_ ULONG *trans_prog_id);
#endif
#endif

static XSTATUS FillCancelOptionInfo(_in_out_ LOCATOR *locator,
                                    _out_    XTV_CANCEL_OPTION_INFO *cancel_option_info);

#if defined (FEATURE_GLOBAL_SEARCH) || defined (FEATURE_VOD_DLD_SUPPORT)
extern STATUS LPS_API_UTIL_GetContentInstanceReference(_in_ LOCATOR* locator,
                                                _in_ CU_GET_CONTENT_REF_TYPE content_ref_type,
                                                _in_ ULONG buffer_length, _out_ UBYTE* content_ref);
#endif

/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
XSTATUS LPS_API_CommitBookedEvent( _in_ XTV_BOOKING_TYPE xtv_booking_type,
                                   _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
                                   _in_ LOCATOR *booked_xtv_event_loc,
                                   _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option,
                                   _out_ XBOOL *is_commit_done,
                                   _in_ XTV_BOOKING_TYPE original_booking_type)
{
    SYSTEM_STATUS sys_status    = DP_API_STATUS_NOT_OK;
    XSTATUS     xstatus         = XSTATUS_ERROR;
    XBOOL       commit_status   = XFALSE;
    XBOOL       expired         = XFALSE;

    if((booked_xtv_event_loc == NULL) || (NULL == is_commit_done))
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_CommitBookedEvent", "Entry"));
    LPS_MUTEX_LOCK;

    xstatus = CheckForBookedXTVEventExpired(booked_xtv_event_loc->loc.xtv_prog_id, &expired);
    if(xstatus == XSTATUS_OK)
    {
        if (expired == XTRUE)
        {
            booking_commit_option = XTV_EVENT_BOOKING_COMMIT_OPTION_DISCARD_BOOKING;
        }

        commit_status = CheckConflictAndCommitStatus(booked_xtv_event_loc, booking_commit_option);
        *is_commit_done = commit_status;
        if(commit_status == XFALSE)
        {
             /* CQ245865 & CQ56512: Revert back the changes of Change strategy/Resume recording
             if any while commiting the event booking with FASLE */
            RollBackChanges(booked_xtv_event_loc->loc.xtv_prog_id, xtv_booking_strategy, original_booking_type);
        }
        else if (xtv_booking_strategy == XTV_BOOKING_STATUS_CHANGE_STRATEGY)
        {
             /* ULive00872392 : clearing / updating the reminder when there
             is a change strategy */
            if ((xtv_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                (xtv_booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND))
            {
                /* There won't be any catalog program added notifcation if the
                    reminder is set during the reminder notification period, so doing
                    the same in Engine */
                LPSDP_CheckForReminderNotification(booked_xtv_event_loc->loc.xtv_prog_id, booked_xtv_event_loc);
            }
            else
            {
                LPSDP_ClearReminderInformation(booked_xtv_event_loc->loc.xtv_prog_id);
                LPSDP_ClearAutoTuneInformation(booked_xtv_event_loc->loc.xtv_prog_id);
                UpdateNextReminderEvent();
                LPSXCTLGSER_UpdateReminders();
            }
        }

        sys_status = DBP_FinishChangeProcess(booked_xtv_event_loc->loc.xtv_prog_id, commit_status);

        UpdateNextReminderEvent();
        xstatus = SYSTEM_STATUS_TO_XSTATUS(sys_status);
    }

    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CommitBookedEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_CancelXTVEvent(_in_ LOCATOR *event_locator,
                               _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS                 xstatus = XSTATUS_ERROR;
    XBOOL                   commit = XFALSE;
    XBOOL                   finish_process = XTRUE;
    XTV_BOOKING_TYPE        booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XBOOL                   is_rb_recording = XFALSE;
    XSIGNUP_ID              signup_id = 0;
    XTV_CANCEL_OPTION_INFO cancel_option_info = {};

    DBP_CONTENT_ELEMENT filter_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DP_DEL_CONTENT delete_program_sync;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    BOOLEAN             is_series_booked    = FALSE;
    XTV_COLLECTION_INFO xtv_collection_info = {0};
    XULONG l_booking_type = 0;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CancelXTVEvent: ",
        "Start Status = %d \t Commit = %d", xstatus, commit));

    if (event_locator == NULL)
    {
        return xstatus;
    }

    filter_element.content_property = &update_prop[0];

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_CancelXTVEvent", "Entry"));
    LPS_MUTEX_LOCK;

    switch(cancel_option)
    {
        case XTV_EVENT_CANCEL_OPTION_DELETE:
        case XTV_EVENT_CANCEL_OPTION_CONFLICT_DELETE:
        case XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_ITEM_WITHOUT_SUPPRESSION:
            LPSDP_GetXTVEventBookingType(event_locator->loc.xtv_prog_id, &l_booking_type);
            booking_type = (XTV_BOOKING_TYPE)l_booking_type;
            if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
                (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
            {
                LPSDP_ClearAutoTuneInformation(event_locator->loc.xtv_prog_id);
                LPSDP_ClearReminderInformation(event_locator->loc.xtv_prog_id);
            }

            is_series_booked = LPS_API_XSignupIsEventPartOfCollection(event_locator, &xtv_collection_info);
            if(is_series_booked && (XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_ITEM_WITHOUT_SUPPRESSION != cancel_option))
            {
                LPSXSERIES_SuppressEvent(event_locator);
            }
            LPSEVENT_ResetDeleteNotifiedToEPGFlag();
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CancelXTVEvent: ",
                "LPSEVENT_ResetDeleteNotifiedToEPGFlag() as not notified"));

            /*ULive00482482- RB event booking type needs to be changed as NONE */
            /* Also Need to handle the use case of Deletion of episode which belongs to RB and which was booked via series booking.  */
            if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) || (booking_type == XTV_BOOKING_TYPE_SERIES))
            {
                CheckAndFinishRBPropertyChange(event_locator);
                /* PPVR will deleted without changing booking type */
            }

            /* Initialize the filter properties */
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_PROGRAMID,
                                        event_locator->loc.xtv_prog_id, filter_element.num_of_properties);

            /*
             *  If it is Review Buffer event, delete entry only from xcatalog and not from ppvr.
             */
            LPSDP_GetXTVEventReviewBufferInfoByProgId(event_locator->loc.xtv_prog_id, &is_rb_recording);

            if(XFALSE == is_rb_recording)
            {
                sys_status = DBP_DeleteContent(event_locator->loc.xtv_prog_id);
            }
            else
            {
                /*
                 *  If it is Review Buffer event, delete entry only from xcatalog and not from ppvr.
                 */
                delete_program_sync.content.prog_id = event_locator->loc.xtv_prog_id;
                delete_program_sync.db_type = PVRDB_DB_TYPE_PLANNER;

                sys_status = DBP_DeleteLocalCatalog(&delete_program_sync, 1);
            }
            UpdateNextReminderEvent();
            LPSXCTLGSER_UpdateReminders();
            xstatus = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sys_status);
            if(xstatus == XSTATUS_OK)
            {
                finish_process = XFALSE;
            }
            break;

        case XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER:
        case XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_CONFLICT:
            xstatus = LPSDP_StopXTVEventRecording(event_locator, (ULONG)cancel_option);
            commit = XTRUE;
            break;

        case XTV_EVENT_CANCEL_OPTION_HISTORY:
        case XTV_EVENT_CANCEL_OPTION_CONFLICT_HISTORY:
            xstatus = LPSDP_CancelXTVEvent(event_locator, (ULONG)cancel_option);
            commit = XTRUE;
            break;

        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE:
            xstatus = LPS_API_XSignupGetSignupIdFromXtvLocator(event_locator, &signup_id);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPS_API_XSeriesDeleteSeries(signup_id, cancel_option);
                finish_process = XFALSE;
            }
            break;
        case XTV_EVENT_CANCEL_OPTION_DELETE_RECORDINGS_RETAIN_EPISODES:
            if (XSTATUS_OK == (xstatus = FillCancelOptionInfo(event_locator, &cancel_option_info)))
            {
              xstatus = LPS_API_XSeriesDeleteSeriesEx(event_locator, &cancel_option_info);
              finish_process = XFALSE;
            }
            break;
        default:
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelXTVEvent: ",
                "Unknown cancel_option = %ul\n", cancel_option));
            break;
    } /* End Switch */

    if(xstatus != XSTATUS_OK)
    {
        commit = XFALSE;
    }

    if(finish_process == XTRUE)
    {
        sys_status = DBP_FinishChangeProcess(event_locator->loc.xtv_prog_id, commit);
        /*
        If we download PDL asset and delete immediately then above api "DBP_FinishChangeProcess" is returning
        DP_API_STATUS_RESOURCE_DOES_NOT_EXIST because above DBP_DeleteContent api invoke XCATALOG_CommitDeleteItem which will
        return XSTATUS_ASYNCHRONOUS. XCATALOG_CommitDeleteItem is register with MSP and MSP will take care of removing asset.
        Previous xstatus is XSTATUS_ASYNCHRONOUS but asset is removed successfully by MSP. So we should return xstatus is XSTATUS_OK.
        */
        if ((DP_API_STATUS_RESOURCE_DOES_NOT_EXIST == sys_status) && (xstatus == XSTATUS_ASYNCHRONOUS))
        {
            xstatus = XSTATUS_OK;
        }
        else
        {
            xstatus = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sys_status);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CancelXTVEvent: ",
        "DBP_FinishChangeProcess finish_process[%d] xstatus[%d] Commit[%d]", finish_process, xstatus, commit));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CancelXTVEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventName(_in_ LOCATOR *event_locator,
                                _in_ XBOOL is_parsing_required,
                                _out_ UBYTE *name,
                                _in_out_ USHORT *length)
{
    return GetXTVEventString(event_locator->loc.xtv_prog_id,
                DP_XTV_EVENT_STRING_TYPE_EVENT_NAME,
                is_parsing_required, length, name);
}

XSTATUS LPS_API_GetXTVEventDescription(_in_ LOCATOR *event_locator, _out_ UBYTE *description, _in_out_ USHORT *length)
{
    return GetXTVEventString(event_locator->loc.xtv_prog_id, DP_XTV_EVENT_STRING_TYPE_EVENT_DESCR, FALSE, length, description);
}

#ifdef FEATURE_EXT_EVENT_INFO
XSTATUS LPS_API_GetXTVExtendedEventDescription(_in_ LOCATOR *event_locator, _out_ UBYTE *description, _in_out_ USHORT *length)
{
    return GetXTVEventString(event_locator->loc.xtv_prog_id, DP_XTV_EVENT_STRING_TYPE_EXT_EVENT_DESCR, FALSE, length, description);
}
#endif /* FEATURE_EXT_EVENT_INFO */

XSTATUS LPS_API_GetParsedXTVEventName(_in_ UBYTE *event_name, _out_ UBYTE *parsed_event_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetParsedXTVEventName", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != event_name) && (NULL != parsed_event_name))
    {
        xstatus = LPSSIGNUP_ExtractEventName(event_name, (XUCHAR *)parsed_event_name);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetParsedXTVEventName: ",
                                  "LPSSIGNUP_ExtractEventName parsed evtname [%s] status[%d]",
                                                                    parsed_event_name, xstatus));
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetParsedXTVEventName", "Exit"));
    return xstatus;
}



/* Gets the Episode name from event name. For recurrence events the event name is transmitted in this
format <Language prefix>0x8C<series name>0x8D<chapter number>0x8E<episode name> */
XSTATUS LPS_API_GetXTVEventChapterNumber(_in_ LOCATOR *xtv_evt_locator,
                                         _out_ UBYTE *chapter_number,
                                         _in_out_ USHORT *length)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle          = XPROGHANDLE_ILLEGAL;
    F_XBOOKING_TYPE xbooking_type           = F_XBOOKING_TYPE_UNDEF;
    XUCHAR          event_name[MAX_SERIES_EVENT_NAME] = {0};
    XUSHORT         event_name_length   = MAX_SERIES_EVENT_NAME;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventChapterNumber", "Entry"));
    LPS_MUTEX_LOCK;

    if((xtv_evt_locator != NULL) && (chapter_number != NULL) && (length != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_evt_locator, &program_handle);
        xstatus |= LPSXCTLGSER_GetXTVEventBookingTypeProperty(catalog_handle, program_handle, &xbooking_type);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventChapterNumber: ",
            "Booking_type = %d",xbooking_type));

        if(xstatus == XSTATUS_OK)
        {
            if ( ((xbooking_type &  F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING) &&
                ( ((xbooking_type & F_XBOOKING_TYPE_PUSH ) == F_XBOOKING_TYPE_PUSH)  ||
                ((xbooking_type & F_XBOOKING_TYPE_SERIES) ==  F_XBOOKING_TYPE_SERIES)) )
            {
                xstatus = LPSXCTLGSER_GetXTVEventName(catalog_handle, program_handle,event_name, &event_name_length);
                if( (xstatus == XSTATUS_OK) && (*length >= event_name_length))
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventChapterNumber: ",
                        "Booking_type is Push or Series calling LPSSIGNUP_ExtractEventChapterNumber"));
                    xstatus = LPSSIGNUP_ExtractEventChapterNumber(event_name, (XUCHAR *)chapter_number);
                }
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventChapterNumber: ",
                    "Not a valid booking type"));
                xstatus = XSTATUS_ERROR;
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventChapterNumber: ",
                "xstatus %d", xstatus));
       }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventChapterNumber", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventSchedulerEventInfo(_in_ LOCATOR *event_locator,
    _out_ LPS_BOOKABLE_EVENT_INFO *evt_info)
{
    XSTATUS     xstatus     = XSTATUS_ERROR     ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if ((event_locator != NULL) && (evt_info != NULL) )
    {
        xstatus = getSchedulerEventInfo(event_locator, evt_info);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventInfo: ",
            "loc_type:[%d] origin_type:[%d]", event_locator->loc_type, event_locator->origin_type));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventInfo: ",
        "xstatus[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventSchedulerEventInfo", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventServiceName(_in_ LOCATOR *event_locator, _out_ UBYTE *service_name, _in_out_ USHORT *size)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list =  EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED;
    ULONG epg_prop_state = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventServiceName", "Entry"));

    if ((NULL != size) && (NULL != service_name) && (NULL != event_locator))
    {
        xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                                            (ULONG *)&pvr_prop_list,
                                            (ULONG *)&epg_prop_state,
                                            1);

        if ((XSTATUS_OK == xstatus) && (FALSE == epg_prop_state))
        {
            LPS_API_DPSetXTVEventEPGProps(event_locator->loc.xtv_prog_id);
        }

        xstatus = LPS_API_DPGetStringProperty(event_locator->loc.xtv_prog_id,
                    EMD_PLANNER_PROP_CHANNEL_NAME, service_name, size);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventServiceName", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventBookingInfo(_in_ LOCATOR *event_locator,
    _out_ XTV_EVENT_BOOKING_OPTION *booking_option_info)
{
    XBOOL   is_remind = XFALSE;
    XBOOL   is_record = XFALSE;
    XBOOL   is_manual = XFALSE;
    XULONG  xbooking_type = F_XBOOKING_TYPE_UNDEF;
    XBOOL   is_download = XFALSE;
    XBOOL   is_auto_tune = XFALSE;
    XLONG   booking_time_offset = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS dbp_status = DP_API_STATUS_NOT_OK;
#define NUM_PROPS_EVENT_BOOKING_INFO    12
    ULONG result_list[NUM_PROPS_EVENT_BOOKING_INFO]     = {0};
    ULONG pvr_prop_list[NUM_PROPS_EVENT_BOOKING_INFO]   =   {
                                                                EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY,
                                                                EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE,
                                                                EMD_PLANNER_PROP_EXPIRATION_TIME,
                                                                EMD_PLANNER_PROP_BOOKING_START_TIME,
                                                                EMD_PLANNER_PROP_UTC_OFFSET_AT_START_TIME,
                                                                EMD_PLANNER_PROP_STRATEGY_RECORD,
                                                                EMD_PLANNER_PROP_BOOKING_TYPE,
                                                                EMD_PLANNER_PROP_STRATEGY_REMIND,
                                                                EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                                                EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                                                                EMD_PLANNER_PROP_IS_AUTO_TUNE,
                                                                EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE
                                                            };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventBookingInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (booking_option_info != NULL))
    {
        xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                                   &pvr_prop_list, &result_list, NUM_PROPS_EVENT_BOOKING_INFO);

        if(XSTATUS_OK == xstatus)
        {
            booking_option_info->event_booking_priority = (XULONG)result_list[0];
            booking_option_info->event_final_expiray_date = (XULONG)result_list[1];
            booking_option_info->event_expiray_date = (XULONG)result_list[2];
            booking_option_info->event_booking_time = (XULONG)result_list[3];
            booking_time_offset = (XLONG)result_list[4];
            is_record = (XBOOL)result_list[5];
            xbooking_type = (XULONG)result_list[6];
            is_remind = (XBOOL)result_list[7];
            is_manual = (XBOOL)result_list[8];
            is_download = (XBOOL)result_list[9];
            is_auto_tune = (XBOOL)result_list[10];
	    booking_option_info->offer_type = result_list[11];

            booking_option_info->event_utc_booking_offset = ((booking_time_offset == INVALID_UTC_BOOKING_TIME_OFFSET) ?
                                                             booking_time_offset : (booking_time_offset / NUMBER_OF_MILLISECONDS_PER_SEC));

            booking_option_info->event_booking_type =
                    LPS_API_UTIL_GetXTVEventBookingTypeFromParams(xbooking_type,
                                                                  is_remind,
                                                                  is_record,
                                                                  is_manual,
                                                                  is_download,
                                                                  is_auto_tune);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventBookingInfo: ",
                     "xtv_prog_id[%u] booking_type[%u] priority[%u] final_expiry[%u] "
                     "event_expiry[%u] booking_time[%u] booking_offset[%u] offer_type[%u]",
                     event_locator->loc.xtv_prog_id, booking_option_info->event_booking_type,
                     booking_option_info->event_booking_priority, booking_option_info->event_final_expiray_date,
                     booking_option_info->event_expiray_date, booking_option_info->event_booking_time,
                     booking_option_info->event_utc_booking_offset,booking_option_info->offer_type));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_GetXTVEventBookingInfo",
                     "DBP_GetContentProperties() failed, status[0x%X], xtv_prog_id[%u]",
                     dbp_status, event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventBookingInfo: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventBookingInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
                                    _out_ XTV_EVENT_DISK_INFO *disk_info)
{
    return GetDiskInfo(event_locator->loc.xtv_prog_id, disk_info);
}

XSTATUS LPS_API_GetXTVDownloadedEventDiskSize(XULONG *total_downloaded_disk_size)
{
/*This API is not implemented*/
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_SetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
                                    _in_ XTV_EVENT_DISK_INFO *disk_info,
                                    _in_ XTV_DISK_RECORD_INFO disk_record_info_code)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventDiskInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (disk_info != NULL))
    {
        xstatus = LPSDP_SetXTVEventDiskInfo(event_locator->loc.xtv_prog_id,
                                            disk_info,
                                            disk_record_info_code);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetXTVEventDiskInfo", "Exit"));
    return xstatus;
}

/* Sets the copy flag for an XTV event booked for record */
XSTATUS LPS_API_SetXTVEventCopyInfo(_in_ LOCATOR *event_locator, _in_ XBOOL copy_property)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                  catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                 program_handle          = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventCopyInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(event_locator != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                       &program_handle);
        if(xstatus == XSTATUS_OK)
        {
        xstatus = LPSXCTLGSER_SetXTVEventCopyProperty(catalog_handle, program_handle,
                                                        copy_property);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetXTVEventCopyInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetPlaybackStatus (_in_ LOCATOR *event_locator, BOOLEAN  *playback_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_PLAYING_FLAG;
    ULONG  playing = 0;

    if ((NULL == event_locator) || (NULL == playback_status) || (DBP_INVALID_PROGRAM_ID == event_locator->loc.xtv_prog_id))
    {
        return xstatus;
    }

    *playback_status = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetPlaybackStatus", "Entry"));
    LPS_MUTEX_LOCK;

    xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                (ULONG *)&pvr_prop_list, &playing, 1);
    if (XSTATUS_OK == xstatus)
    {
        *playback_status = (BOOLEAN)playing;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetPlaybackStatus", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVLastPlaybackPosition (_in_ LOCATOR *event_locator, XULONG last_playback_position)
{
    EMD_PLANNER_PROP prop = {EMD_PLANNER_PROP_LAST_PLAYED_POSITION};
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != event_locator)
    {
        xstatus = LPS_API_DPSetNumberProperties(event_locator->loc.xtv_prog_id,
                                                (ULONG *)&prop,
                                                (ULONG *)&last_playback_position,
                                                1);
        if(XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition: ",
                     "last_playback_position[%u] updated for xtv_prog_id[%u]",
                     last_playback_position, event_locator->loc.xtv_prog_id));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition",
                     "LPS_API_DPSetNumberProperties() failed, xstatus[%d] xtv_prog_id[%u]",
                     xstatus, event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventStatusInfo(_in_ LOCATOR *event_locator,
                                      _out_ XTV_EVENT_STATUS_INFO *event_status_info)
{
    return GetXTVEventStatusInfo(event_locator->loc.xtv_prog_id, event_status_info);
}

XSTATUS LPS_API_GetManualRecordFrequency(_in_ LOCATOR *xtv_evt_locator, _out_ XULONG *frequency)
{
    XSTATUS         xstatus             = XSTATUS_ERROR;
    XSIGNUP_HANDLE  xsignup_handle      = XSIGNUP_ILLEGAL_HANDLE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetManualRecordFrequency", "Entry"));
    LPS_MUTEX_LOCK;

    if((xtv_evt_locator != NULL) && (frequency != NULL))
    {
            xstatus = LPSXCTLGSER_GetSignupHandle(xtv_evt_locator, &xsignup_handle);
            if (XSTATUS_OK == xstatus)
            {
                xstatus = LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid(xsignup_handle, frequency);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetManualRecordFrequency: ",
                    "frequency = %d", *frequency));
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetManualRecordFrequency: ",
                    " Failed to get proper signup handle"));
            }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetManualRecordFrequency", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventPpvInfo(_in_out_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    return LPSXCTLGSER_GetXTVEventPPVData(ppv_info);
}

XSTATUS LPS_API_GetXTVEventBookingType(_in_ LOCATOR *event_locator,
                                       _out_ XTV_BOOKING_TYPE *booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG l_booking_type = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventBookingType", "Entry"));

    xstatus = LPSDP_GetXTVEventBookingType(event_locator->loc.xtv_prog_id, &l_booking_type);
    *booking_type = (XTV_BOOKING_TYPE)l_booking_type;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventBookingType: ",
                        "prog_id %lu booking_type %lu xstatus = 0x%x", event_locator->loc.xtv_prog_id, *booking_type, xstatus));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventBookingType", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVEventBookingType(_in_ LOCATOR *event_locator, _in_ XTV_BOOKING_TYPE booking_type)
{
    XSTATUS xstatus         = XSTATUS_ERROR;
    XULONG current_time     = 0;
    XULONG event_start_time = 0;
    XULONG is_reminder_shown = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventBookingType", "Entry"));
    LPS_MUTEX_LOCK;
    if(event_locator != NULL)
    {
        xstatus = LPSDP_SetXTVEventBookingType(event_locator->loc.xtv_prog_id, booking_type);
        xstatus |= LPSDP_GetXTVEventReminderShownProp(event_locator->loc.xtv_prog_id,&is_reminder_shown);
        xstatus |= LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
        xstatus |= LPSDP_GetXTVEventStartTime(event_locator->loc.xtv_prog_id, &event_start_time);
        if ((xstatus == XSTATUS_OK) && is_reminder_shown)
        {
            /*
             * jira: IPDTH-21686 - Actions on Reminder notification (Auto tune disabled) after event has started
             * In ACCEPT Reminder REF interface, Accept and Auto tune options are set. If the event
             * is started, then set auto tune option returns error. So it was discussed that MW will handle this
             * condition gracefully. In case the other failure, MW needs to fix.
             * Theoritically there will not be any other failures.
             */
            if ((current_time <= event_start_time))
            {
                xstatus = LPSDP_SetXTVEventReminderInfo(event_locator->loc.xtv_prog_id);
            }
        }
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetXTVEventBookingType", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_IsSeriesEvent(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_series_event)
{
    XSTATUS        xstatus         = XSTATUS_ERROR         ;
    CRID_INFO      crid_info       = {0}                   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsSeriesEvent", "Entry"));


    if((event_locator != NULL) && (is_series_event != NULL))
    {
        LPSDP_GetXTVEventCridInfo((event_locator->loc).xtv_prog_id, &crid_info);
        *is_series_event = (crid_info.series_id != ILLEGAL_SERIES_ID);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsSeriesEvent", "Exit"));
    return xstatus;
}

/* Stub for XTV6.0 */
XSTATUS LPS_API_BookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc )
{
    XSTATUS             xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP    prop = EMD_PLANNER_PROP_IS_REMINDER_SHOWN;
    ULONG               val = TRUE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookedEventAccepted", "Entry"));
    LPS_MUTEX_LOCK;
    if( NULL != booked_xtv_event_loc )
    {
        xstatus = LPS_API_DPSetNumberProperties(booked_xtv_event_loc->loc.xtv_prog_id,
                                              (ULONG *)&prop, (ULONG *)&val, 1);

        LPSDP_ClearReminderInformation(booked_xtv_event_loc->loc.xtv_prog_id);
        UpdateNextReminderEvent();
        LPSXCTLGSER_UpdateReminders();
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookedEventAccepted: ",
            "proghandle[%d] xstatus[%d]", booked_xtv_event_loc->loc.xtv_prog_id, xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_BookedEventAccepted", "Exit"));
    return xstatus;
}

/*  PDL Download Status Info */
XSTATUS LPS_API_GetPDLEventInfo(_in_   LOCATOR* event_locator, _out_ PDL_EVENT_INFO*  pdl_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetPDLEventInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (pdl_info != NULL))
    {
        xstatus = LPSDP_GetPDLEventInfo(event_locator,
                                        pdl_info);
        if(XSTATUS_OK != xstatus)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetPDLEventInfo: ",
                     "LPSDP_GetPDLEventInfo() failed, xstatus[%d] xtv_prog_id[%u]",
                     xstatus, event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetPDLEventInfo: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetPDLEventInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventContentStatus(_in_  LOCATOR*          xtv_event_loc,
                                         _out_ XCONTENT_STATUS*  content_status)
{
    ULONG   dbp_content_status = E_XCONTENT_STATUS_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_CONTENT_STATUS;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventContentStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if((xtv_event_loc != NULL) && (content_status != NULL))
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                                             (ULONG *)&pvr_prop_list,
                                             &dbp_content_status,
                                             1);
        if(XSTATUS_OK == xstatus)
        {
            *content_status = (XCONTENT_STATUS)dbp_content_status;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventContentStatus: ",
                     "xtv_prog_id[%u] content_status[%u]",
                     xtv_event_loc->loc.xtv_prog_id, *content_status));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_GetXTVEventContentStatus",
                     "LPS_API_DPGetCacheProperty() failed, xstatus[%d], xtv_prog_id[%u]",
                     xstatus, xtv_event_loc->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventContentStatus: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventContentStatus", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetPDLEventDownloadStatus(_in_  LOCATOR*                    xtv_event_loc,
                                          _out_ XDOWNLOAD_BOOKING_STATUS*  download_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS;
    ULONG l_download_status = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetPDLEventDownloadStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && download_status != NULL)
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, &l_download_status, 1);
        *download_status =(XDOWNLOAD_BOOKING_STATUS)l_download_status;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetPDLEventDownloadStatus", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_IsDownloadEvent(_in_  LOCATOR* xtv_event_loc, _out_ BOOLEAN* is_download)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG is_download_event = 0;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsDownloadEvent", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && is_download != NULL)
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, &is_download_event, 1);

        if(xstatus == OK)
            *is_download = (BOOLEAN)is_download_event;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsDownloadEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_IsBookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc, _out_ ULONG *isaccepted )
{
    XSTATUS             xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsBookedEventAccepted", "Entry"));
    LPS_MUTEX_LOCK;

    if((booked_xtv_event_loc != NULL) && (isaccepted != NULL))
    {
        xstatus = LPSDP_GetXTVEventReminderShownProp(booked_xtv_event_loc->loc.xtv_prog_id,isaccepted);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsBookedEventAccepted: ",
                    "proghandle[%d] isAccepted[%d]", booked_xtv_event_loc->loc.xtv_prog_id, *isaccepted));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsBookedEventAccepted", "Exit"));
    return (xstatus);
}

XSTATUS LPS_API_QueryFecm(_in_ LOCATOR *xtv_event_locator, _out_ UBYTE* fecm ,_out_ USHORT *length)
{
    XSTATUS      xstatus          = XSTATUS_ERROR;
    XDATA        property_data    = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_QueryFecm", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_locator != NULL && fecm != NULL && length != NULL)
    {
        property_data.data      = fecm;
        property_data.length    = *length;

        xstatus=LPS_API_XCtlgGetXTVPropPurchasePackets( xtv_event_locator->loc.xtv_prog_id, &property_data);

        if(xstatus==XSTATUS_OK)
        {
            *length = property_data.length;
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_QueryFecm", "Exit"));
    return xstatus;
}

#ifdef FEATURE_BOOKMARKS
XSTATUS LPS_API_AddBookmark( _in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position,
    _out_ XTV_BOOKING_STATUS *booking_state)
{
    XSTATUS              xstatus                = XSTATUS_ERROR;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL;
    XULONG              bookmark_cnt            = 0;
    BOOLEAN             already_exists          = FALSE              ;
    XULONG              bookmark_index          = 0                  ;
    XDURATION           value                   = 0                  ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_AddBookmark", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && booking_state != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, xtv_event_loc, &program_handle);

        if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
        {
            xstatus = LPSXCTLGSER_GetXTVEventTotalBookMarks(catalog_handle, program_handle,&bookmark_cnt);

            if(xstatus == XSTATUS_OK && bookmark_cnt != 0)
            {
                /*bookmark count should be less than maximum allowed bookmark positions specified in client.h*/
                if(bookmark_cnt < CLIENT_GetMaxAllowedBookmarks())
                {
                    for(bookmark_index = 0; bookmark_index < bookmark_cnt; bookmark_index++)
                    {
                        /* does this skip point already exist? */
                        if (((xstatus = LPSXCTLGSER_GetXTVEventBookMark(catalog_handle, program_handle,
                                bookmark_index,&value)) == XSTATUS_OK) && (bookmark_position == value))
                            {
                                already_exists = TRUE;
                                break;
                        }
                    }
                   *booking_state = XTV_BOOKING_STATUS_NONE;
                }
                else
                {
                    *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKMARK_LIMIT;
                    xstatus = XSTATUS_ERROR;
                }
            }
            if(xstatus == XSTATUS_OK && !already_exists)
            {
                /*sets the user given bookmark position.*/
                xstatus = LPSXCTLGSER_SetXTVEventBookMark(catalog_handle,program_handle,
                                                bookmark_position );
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_AddBookmark: ", "xstatus[%d] ", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_AddBookmark", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_DeleteBookmark( _in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position)
{
    XSTATUS              xstatus                = XSTATUS_ERROR;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL;
    USHORT              bookmark_index          = 0                  ;
    XDURATION           value                   = 0                  ;
    XULONG              bookmark_cnt            = 0                  ;
    BOOLEAN             already_exists          = FALSE              ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_DeleteBookmark", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, xtv_event_loc, &program_handle);
        if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
        {
            xstatus = LPSXCTLGSER_GetXTVEventTotalBookMarks(catalog_handle, program_handle,&bookmark_cnt);
            if(xstatus == XSTATUS_OK)
            {
                for(bookmark_index = 0; bookmark_index < bookmark_cnt; bookmark_index++)
                {
                    if (LPSXCTLGSER_GetXTVEventBookMark(catalog_handle, program_handle,
                            bookmark_index,&value) == XSTATUS_OK)
                    {
                        /* find out the index for given duration*/
                        if(value == bookmark_position)
                        {
                            already_exists = TRUE;
                            break;
                        }
                    }
                }
            }
            if(already_exists == TRUE)
            {
                xstatus = LPSXCTLGSER_ClearXTVEventBookMark(catalog_handle,program_handle,
                                            bookmark_index );
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_DeleteBookmark: ", "xstatus[%d] ",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_DeleteBookmark", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_MoveToPreviousBookmark( _in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_duration)
{
    XSTATUS              xstatus                = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;
    ULONG               bookmark_index          = 0                     ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_MoveToPreviousBookmark", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && bookmark_duration != NULL )
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, xtv_event_loc, &program_handle);

        if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
        {
            xstatus = LPSXCTLGSER_GetXTVEventPlayBackPosition( catalog_handle,
                                    program_handle, (XULONG *)bookmark_duration);
            if(xstatus == XSTATUS_OK)
            {
                /*In this call, bookmark_duration serves as both input for the
                current played positon and as output to get previous bookmark postion. */
                xstatus = LPSXCTLGSER_GetXTVEventPreviousBookMark(catalog_handle,program_handle,
                                                bookmark_duration, &bookmark_index);
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_MoveToPreviousBookmark: ",
            "status [%d], bookmark-position [%d] ",xstatus, *bookmark_duration));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_MoveToPreviousBookmark", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_MoveToNextBookmark( _in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_duration)
{
    XSTATUS              xstatus                = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;
    ULONG               bookmark_index          = 0                     ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_MoveToNextBookmark", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && bookmark_duration != NULL )
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, xtv_event_loc, &program_handle);

        if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
        {
            xstatus = LPSXCTLGSER_GetXTVEventPlayBackPosition( catalog_handle,
                                    program_handle, (XULONG *)bookmark_duration);
            if(xstatus == XSTATUS_OK)
            {
                /*In this call, bookmark_duration serves as both input for the
                current played positon and as output to get next bookmark postion. */
                xstatus = LPSXCTLGSER_GetXTVEventNextBookMark(catalog_handle,program_handle,
                                                bookmark_duration, &bookmark_index);
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_MoveToNextBookmark: ",
            "status [%d], bookmark-position [%d] ", xstatus, *bookmark_duration));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_MoveToNextBookmark", "Exit"));

    return xstatus;
}

#endif /* FEATURE_BOOKMARKS */

/************************************************************************************************************/
/*Function to update the Nvram card ppv slot data on callback of EV_CA_EVENT_ACCOUNT_SLOT_UPDATE                        */
/*                                                                                                          */
/*1 if  EV_CA_EVENT_ACCOUNT_SLOT_UPDATE has valid smart card  slot number then iterate through all nvram card slot data    */
/*  to find out the nvram slot which has the smart card reference matches with event slot TAG.                             */
/*  Read the smart card at this slot and update the nvram card slot PPV data.                                               */
/*2 if  EV_CA_EVENT_ACCOUNT_SLOT_UPDATE has 0xFFFF instead of valid smart card  slot number.                           */
/*  This means there is more then 1 update on smart card.                                                           */
/*  we have to iterate through all the smart card slot to find the updates. For this  iterate through */
/*  all nvram history information and find out the corresponding nvram card slot data .      */
/*  If the slot has reported back filed FALSE then read the card slot using the slot reference and update. */
/*  Read the smart card at this slot and update the nvram card slot PPV data.                              */
/*                                                                                                         */
/*                                                                                                         */
/*In the same function we have to take care if card slot data is empty for a valid event program id or reference. */
/*Read the smart card slot at same reference and update the NVRAM. This scenario will happen only when we are running       */
/*new image on the top of 1-1 card map OLD image. In order to keep old purchase information safe in new image               */
/*we need to handle this extra read only if valid event has empty card ppv data.                                            */
/************************************************************************************************************/
XSTATUS LPS_API_UpdateNvramPPVCardSlotData( _in_ PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload)
{
    XSTATUS xstatus             = XSTATUS_ERROR;
    STATUS  status              = ERROR;
    GCA_STATUS  gca_status      = GCA_NOT_SUPPORTED;
    USHORT  nvram_slot_number   = INVALID_NVRAM_SLOT_NUMBER ;
    USHORT card_slot_number = INVALID_NVRAM_SLOT_NUMBER;
    USHORT max_allowed_ppv_booking = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    CA_IPPV_ACCOUNT_SLOT_DATA   data                    = {0};
    NVRAM_CARD_SLOT_PPVDATA         card_data               = {0};
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID extra_data    = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY    booked_prog     = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData",
        "Entry on smart card update"));
    LPS_MUTEX_LOCK;

    /* As per t009 document  if EV_CA_EVENT_ACCOUNT_SLOT_UPDATE gives the smart card slot number as 0xFFFF tha means
       application should read all relevant slots.*/
    if ((payload != NULL) && ((ULONG)(payload->account_tag) < max_allowed_ppv_booking))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
            "Event has valid slot number = %x",(int)(payload->account_tag)));

        gca_status = APICaReadCardSlot(payload->account_slot_type,
                        payload->account_tag, (void *)(&data),
                        TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID, (void *)(&extra_data));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
            "APICaReadCardSlot gca_status = %x ", gca_status));

        if (gca_status == GCA_OK)
        {
            /* VERN3-T-009-Conditional Access API.doc,
                     cancelled: flag that informs if the IPPV was cancelled. If equal to 1, the IPPV was cancelled. */
            if (data.cancelled != IPPV_EVENT_PURCHASE_CANCELED)
            {
                status = UpdateNvramPPVSlotDataOnCallback(&data,&extra_data,(UBYTE)(ULONG)(payload->account_tag));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                    "UpdateNvramPPVSlotDataOnCallback Status = %d ", status));
            }
            else
            {
                status = FindNvramIndexFromPurchaseSlotReferance((UBYTE)(ULONG)(payload->account_tag),
                                            &nvram_slot_number,(extra_data.purchase_date));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                    "FindNvramIndexFromPurchaseSlotReferance Status = %d ", status));

                if ((nvram_slot_number != INVALID_NVRAM_SLOT_NUMBER) && (status==OK))
                {
                    ClearNVRAMBookedProgramHistoryAndCardPPVData(nvram_slot_number);
                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                        "Error invalid nvram slot number = %x status: %d",nvram_slot_number,status));
                }
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                "Error at APICaReadCardSlot gca_status=%x", gca_status));
        }
    }
    else /*slot number is 0xFFFF. read all the valid smart card slot and update nvram purchase info*/
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                "Event  slot number = %x",(int)(payload->account_tag)));

        for (nvram_slot_number = FIRST_NVRAM_PPV_SLOT;
            (nvram_slot_number - FIRST_NVRAM_PPV_SLOT) < max_allowed_ppv_booking;nvram_slot_number++)
        {

            status = LPSLIST_ReadAndValidateBookedProgramHistory(&booked_prog, nvram_slot_number);
            if (status == OK)
            {
                status = ERROR;

                if ((STORAGE_API_GetCardPPVData(&card_data, (nvram_slot_number - FIRST_NVRAM_PPV_SLOT)) != OK) ||
                    (card_data.card_slot_ref == INVALID_NVRAM_SLOT_NUMBER))
                {
                    card_slot_number = nvram_slot_number - FIRST_NVRAM_PPV_SLOT;
                    status = OK;
                }
                else
                {   /*card slot has valid data*/
                    if ((card_data.purchase_date !=NVRAM_ILLEGAL_LONG_VALUE)&&
                        (card_data.card_slot_ref != INVALID_NVRAM_SLOT_NUMBER) &&
                        !(card_data.reported_flag) )/*look for the slot those are yet not reported back*/
                    {
                        card_slot_number = card_data.card_slot_ref;
                        status = OK;
                    }
                }
                if (OK == status)
                {
                    gca_status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV, (TAG)(ULONG)card_slot_number,
                                    (void *)(&data), TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                                    (void *)(&extra_data));
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                        "APICaReadCardSlot gca_status = %x card_slot_number=%d ", gca_status, card_slot_number));

                    if (gca_status == GCA_OK )/* Card read is sucess update the nvram also*/
                    {
                        /* VERN3-T-009-Conditional Access API.doc,
                        cancelled: flag that informs if the IPPV was cancelled. If equal to 1, the IPPV was cancelled. */
                        if (data.cancelled != IPPV_EVENT_PURCHASE_CANCELED)
                        {
                            /* CQ# 661185 : Update the NVRAM only if purchase date is valid else retain the same value */
                            if (IsPurchaseDateValid(extra_data.purchase_date))
                            {
                                card_data.purchase_date = extra_data.purchase_date;
                            }
                            else
                            {
                                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                                    "Retaining the card_data.purchase_date=%u ", card_data.purchase_date));
                            }
                            card_data.expiration_date   = data.expiration_date;
                            card_data.viewed_flag       = data.viewed;
                            card_data.reported_flag     = data.reported;
                            card_data.card_slot_ref     = card_slot_number;

                            status = STORAGE_API_PutCardPPVData(&card_data, (nvram_slot_number - FIRST_NVRAM_PPV_SLOT));
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                                "STORAGE_API_PutCardPPVData Status = %d ", status));
                        }
                        else
                        {
                            ClearNVRAMBookedProgramHistoryAndCardPPVData(nvram_slot_number);
                        }
                    }
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                            "Error at APICaReadCardSlot slot number = %x gca_status=%x",card_slot_number, gca_status));
                    }
                }
            }
        }
    }
    if (status == OK)
    {
        xstatus = XSTATUS_OK;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_UpdateNvramPPVCardSlotData", "Exit"));

    return xstatus;
}

/*Function to modify the event name*/
XSTATUS LPS_API_SetEventName(_in_ LOCATOR *xtv_event_loc, _in_ XSTRING event_name)
{
    XSTATUS                 xstatus                 = XSTATUS_ERROR;
    XULONG                  length                  = MW_MAX_EVENT_NAME;
    XCATHANDLE              catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE             program_handle          = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetEventName", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && event_name != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc,
                        &program_handle);
        if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
        {
            xstatus = LPSXCTLGSER_SetXTVEventName(catalog_handle, program_handle, event_name, length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetEventName: ",
                "event_name : %s, length : %d, xstatus : %d\n", event_name, length, xstatus));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetEventName: ",
                "program_handle : %d, xstatus : %d\n", program_handle, xstatus));
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetEventName", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _out_ UBYTE *price, _in_out_ USHORT *length)
{
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_SetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _in_ XSTRING price)
{
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_IsXTVEvtIdEqual(_in_  XPROGRAM_ID xtv_evt_id_1,
                                _in_  XPROGRAM_ID xtv_evt_id_2,
                                _out_ BOOLEAN     *is_equal )
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsXTVEvtIdEqual", "Entry"));

    if (is_equal != NULL)
    {
        *is_equal = FALSE;
        if( xtv_evt_id_1 == xtv_evt_id_2 )
        {
            *is_equal   = TRUE;
        }
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsXTVEvtIdEqual", "Exit"));
    return XSTATUS_OK;
}

/* so far, we were using the catalog private buffer only for BISS config. now we have a
 * requirement to store the EPG info bit along with existing data.*/
XSTATUS LPS_API_GetXTVEventPrivateData(_in_ LOCATOR *event_locator, _in_ UBYTE item_id,
                                       _out_ UBYTE *catalog_data,_out_ USHORT *length )
{
    XSTATUS         xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_GetXTVEventPrivateData", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != event_locator && NULL != catalog_data && NULL != length)
    {
        xstatus = LPSXCTLGSER_GetXTVEventPrivateData (event_locator, item_id, catalog_data, length);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventPrivateData: ",
        "return status[%d]",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventPrivateData", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVEventPrivateData(_in_ LOCATOR *xtv_event_locator,
                                       _in_ UBYTE item_id,
                                       _in_ UBYTE *catalog_data,
                                       _in_ USHORT length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_SetXTVEventPrivateData", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != xtv_event_locator && NULL != catalog_data )
    {
	LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPrivateData: ",
    		"prog id = %ld, item_id = %d ", xtv_event_locator->loc.xtv_prog_id,item_id));

	xstatus = LPSXCTLGSER_SetXTVEventPrivateData (xtv_event_locator,item_id,catalog_data);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPrivateData: ",
        "return status[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventPrivateData", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetOPPVEventIdentifier(_in_ LOCATOR *locator,
                                       _in_ USHORT length, _out_ UBYTE *oppv_id )
{
    XSTATUS             xstatus         = XSTATUS_ERROR ;
    XCATHANDLE          catalog_handle  = XCATHANDLE_ILLEGAL ;
    XPROGHANDLE         program_handle  = XPROGHANDLE_ILLEGAL ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_GetOPPVEventIdentifier", "Entry"));
    LPS_MUTEX_LOCK;

    if((locator != NULL) && (length > 0) && (oppv_id != NULL) )
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, locator, &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetOPPVIdentifier(catalog_handle, program_handle,
                        length, oppv_id);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetOPPVEventIdentifier: ",
        "return Status=%u",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetOPPVEventIdentifier", "Exit"));

    return xstatus;
}

#ifdef FEATURE_IP_PDL
XSTATUS LPS_API_GetIPEventLocator(_in_ LOCATOR *event_locator, _out_ LOCATOR *ip_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS dbp_status = DP_API_STATUS_NOT_OK;
#define NUM_PROPS_IP_LOC_INFO    3
    DBP_CONTENT_PROPERTY ppvr_res_content[NUM_PROPS_IP_LOC_INFO] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetIPEventLocator", "Entry"));
    LPS_MUTEX_LOCK;

    /* EMANI: TODO: E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET we are not checking whether it is IP_PROGRAM or not */
    if((event_locator != NULL) && (ip_event_locator != NULL))
    {
        result.num_of_properties = NUM_PROPS_IP_LOC_INFO;
        result.content_property = ppvr_res_content;

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_CATALOGUE_ID;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_IP_PROGRAM_ID;
        ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_GROUP_PROGRAMME_ID;

        dbp_status = DBP_GetContentProperties(event_locator->loc.xtv_prog_id,
                                              &result);

        if(DP_API_STATUS_OK == dbp_status)
        {
            ip_event_locator->loc_type = LOCATOR_TYPE_IP_EVENT;
            ip_event_locator->origin_type = ORIGIN_TYPE_REMOTE_NETWORK;

            ip_event_locator->loc.ip_evt_loc.catalogue_id = (USHORT)(ppvr_res_content[0].property_value.integer_value);
            ip_event_locator->loc.ip_evt_loc.programme_id = (ULONG)(ppvr_res_content[1].property_value.integer_value);
            ip_event_locator->loc.ip_evt_loc.group_programme_id = (ULONG)(ppvr_res_content[2].property_value.integer_value);

            xstatus = XSTATUS_OK;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
                     "xtv_prog_id[%u] catalogue_id[%u] prog_id[%u] group_prog_id[%u]",
                     event_locator->loc.xtv_prog_id, ip_event_locator->loc.ip_evt_loc.catalogue_id,
                     ip_event_locator->loc.ip_evt_loc.programme_id,
                     ip_event_locator->loc.ip_evt_loc.group_programme_id));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_GetIPEventLocator",
                     "DBP_GetContentProperties() failed, status[0x%X], xtv_prog_id[%u]",
                     dbp_status, event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetIPEventLocator", "Exit"));
    return xstatus;
}
#endif /*FEATURE_IP_PDL */

XSTATUS LPS_API_GetEventServiceType(_in_ LOCATOR *event_locator, _out_ XUSHORT *evt_service_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG service_type = 0;

    if ((NULL != event_locator) && (NULL != evt_service_type))
    {
        xstatus = LPSDP_GetPropertyUpdatingEPGEventProp(event_locator,
                                                        EMD_PLANNER_PROP_RADIO_SERVICE_TYPE,
                                                        &service_type);

        if (XSTATUS_OK == xstatus)
        {
            *evt_service_type = (USHORT)((service_type > 0) ? SRVC_TYPE_DIGITAL_RADIO : SRVC_TYPE_DIGITAL_TV);
        }
    }
    return xstatus;
}

XSTATUS LPS_API_GetEventDVBServiceType(_in_ LOCATOR *event_locator, _out_ SERVICE_TYPE *dvb_service_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG service_type = 0;

    if ((NULL != event_locator) && (NULL != dvb_service_type))
    {
        xstatus = LPSDP_GetPropertyUpdatingEPGEventProp(event_locator,
                                                        EMD_PLANNER_PROP_SERVICE_TYPE,
                                                        &service_type);

        if (XSTATUS_OK == xstatus)
        {
            *dvb_service_type = (SERVICE_TYPE)service_type;
        }
    }
    return xstatus;
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
XSTATUS LPS_API_IsCACompatible(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_ca_compatible)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_IsCACompatible", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (is_ca_compatible != NULL))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsCACompatible: ",
            "Input : loc_type [%d]", event_locator->loc_type));

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsCACompatible: ",
            "LPSXCTLGSER_GetXTVGeneralCatalogHandle : returned : catalog_handle [%u]", catalog_handle));

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                   &program_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsCACompatible: ",
            "LPSXCTLGSER_GetXTVEventProgramHandler : returned : program_handle [%u], status [%d]",
            program_handle, xstatus));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_IsCACompatible: ",
            "either event_locator or is_ca_compatible field is NULL"));
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetCACompatibility(catalog_handle, program_handle, (XBOOL*)is_ca_compatible);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsCACompatible: ",
            "LPSXCTLGSER_GetCACompatibility : returned : is_ca_compatible [%d], status [%d]",
            *is_ca_compatible, xstatus));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsCACompatible: ",
        "return : status [%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsCACompatible", "Exit"));
    return xstatus;
}
#endif/* FEATURE_XTV_TWO_STEP_INIT */

XSTATUS LPS_API_ConvertEvent(_in_ LOCATOR *from_loc, _in_ LOCATOR *to_loc, XULONG booking_type,
    _out_ LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XLOCATOR_IP_PROGRAM ip_prog_loc = {0};
    XCATALOG_CONVERT_ITEM_PARAMS_HANDLE param_handle = 0;
    CRID_INFO crid_info = {0};
    EMD_PLANNER_PROP prop[] = {EMD_PLANNER_PROP_CRID, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT};
    ULONG prop_values[2] = {0, 0};

    if ((NULL == from_loc) || (NULL == to_loc) || (NULL == xtv_locator) ||
        (LOCATOR_TYPE_XTV_EVENT != from_loc->loc_type) ||
        ((LOCATOR_TYPE_IP_EVENT != to_loc->loc_type) && (LOCATOR_TYPE_UNKNOWN != to_loc->loc_type)) ||
        (XTV_BOOKING_TYPE_CONTENT_DOWNLOAD != booking_type))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
            " Input variable validation failed"));
        return XSTATUS_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_ConvertEvent", "Entry"));
    LPS_MUTEX_LOCK;
    xstatus = XCATALOG_ConvertItemCreateParams(&param_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
        "<XCATALOG_ConvertItemCreateParams Param handle = %x xstatus = %d>",
        param_handle, xstatus));

    if (XSTATUS_OK == xstatus)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, from_loc, &program_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
            "<LPSXCTLGSER_GetXTVEventProgramHandler xstatus = %d>", xstatus));

        if (XSTATUS_OK == xstatus)
        {
            /* Get the UCRID from XTV Catalog */
            xstatus = LPSDP_GetXTVEventCridInfo((from_loc->loc).xtv_prog_id, &crid_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
                "LPSDP_GetXTVEventCridInfo upid =%d xstatus[%d]", crid_info.upid, xstatus));

            /* If Locator Type is UNKNOWN, then Engine has to create the dummy locator with UCRID has programId */
            if ((XSTATUS_OK == xstatus) && (LOCATOR_TYPE_UNKNOWN == to_loc->loc_type))
            {
                to_loc->loc.ip_evt_loc.programme_id = crid_info.upid;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
                    "<IP Event Program Id = %d>", to_loc->loc.ip_evt_loc.programme_id));
            }
            /* convert IP locator to xlocator */
            xstatus = APIXLocatorIPEventMake(to_loc->loc.ip_evt_loc, &ip_prog_loc);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
                "<APIXLocatorIPEventMake xstatus = %d>", xstatus));

            if (XSTATUS_OK == xstatus)
            {
                xstatus = XCATALOG_ConvertItemSetLocator(param_handle, (XLOCATOR*)&ip_prog_loc);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
                    "<XCATALOG_ConvertItemSetLocator xstatus = %d>", xstatus));
                if (XSTATUS_OK == xstatus)
                {
                    xstatus = XCATALOG_ConvertItem(catalog_handle, program_handle,
                                param_handle, E_XCATALOG_CONVERT_ITEM_TYPE_PUSH,
                                E_XCATALOG_CONVERT_ITEM_TYPE_CIMP);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
                        "<XCATALOG_ConvertItem xstatus = %d>", xstatus));
                    if (XSTATUS_OK == xstatus)
                    {
                        /* Since user is converting the xpush event to PDL event hence we are stripping off the
                           group name. Event name will be updated in the x catalog for that particular converted PDL event.*/
                        ExtractXpushEventNameFromTitle(catalog_handle, program_handle);
                    }
                }
            }
        }
        xstatus |= XCATALOG_ConvertItemReleaseParams(param_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
            "<XCATALOG_ConvertItemReleaseParams xstatus = %d>", xstatus));
    }

    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_XCtlgGetXTVLocatorFromIPLocator(to_loc, xtv_locator);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
            "<LPS_API_XCtlgGetXTVLocatorFromIPLocator xstatus = %d>", xstatus));
        prop_values[0]= crid_info.upid ; /* Assigning upid value after fetching it from prog Id */
        prop_values[1]= 1 ;/*Downld property has to be 1*/
        xstatus = LPS_API_DPSetNumberProperties((from_loc->loc).xtv_prog_id,
                                                (ULONG *)prop,
                                                (ULONG *)prop_values,
                                                2);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
            "<LPS_API_DPSetNumberProperties xstatus = %d>", xstatus));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
        "<return xstatus = %d>", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_ConvertEvent", "Exit"));
    return xstatus;
}

BOOLEAN LPS_API_IsCatchUpAvailable(_in_ LOCATOR *evt_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_catchup_available = FALSE;
    ULONG   record_replay_info = 0;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_RECORD_REPLAY_DESC;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_IsCatchUpAvailable", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != evt_loc)
    {
        xstatus = LPS_API_DPGetCacheProperty(evt_loc->loc.xtv_prog_id,
                                             (ULONG *)&pvr_prop_list,
                                             &record_replay_info,
                                             1);
        if(XSTATUS_OK == xstatus)
        {
            if((record_replay_info & CATCH_UP_BIT_MASK) == CATCH_UP_BIT_MASK)
            {
                is_catchup_available = TRUE;
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsCatchUpAvailable: ",
                     "xtv_prog_id[%u] is_catchup_available[%u]",
                     evt_loc->loc.xtv_prog_id, is_catchup_available));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_IsCatchUpAvailable",
                     "LPS_API_DPGetCacheProperty() failed, xstatus[%d], xtv_prog_id[%u]",
                     xstatus, evt_loc->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_IsRestartable: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsCatchUpAvailable", "Exit"));
    return is_catchup_available;
}

BOOLEAN LPS_API_IsRestartable(_in_ LOCATOR *evt_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_restartable = FALSE;
    ULONG   record_replay_info = 0;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_RECORD_REPLAY_DESC;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_IsRestartable", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != evt_loc)
    {
        xstatus = LPS_API_DPGetCacheProperty(evt_loc->loc.xtv_prog_id,
                                             (ULONG *)&pvr_prop_list,
                                             &record_replay_info,
                                             1);
        if(XSTATUS_OK == xstatus)
        {
            if((record_replay_info & RESTART_BIT_MASK) == RESTART_BIT_MASK)
            {
                is_restartable = TRUE;
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsRestartable: ",
                     "xtv_prog_id[%u] is_restartable[%u]",
                     evt_loc->loc.xtv_prog_id, is_restartable));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_IsRestartable",
                     "LPS_API_DPGetCacheProperty() failed, xstatus[%d], xtv_prog_id[%u]",
                     xstatus, evt_loc->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_IsRestartable: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsRestartable", "Exit"));
    return is_restartable;
}


BOOLEAN LPS_API_IsPlayingRemotely(_in_ LOCATOR *xtv_loc)
{
    BOOLEAN is_playing = FALSE;
#ifdef FEATURE_MR_DVR_SERVER
    XSTATUS xstatus = XSTATUS_ERROR;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XULONG remote_session_count = 0;
    XBOOL playback_status = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_IsPlayingRemotely", "Entry"));
    LPS_MUTEX_LOCK;

    if (xtv_loc != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                xtv_loc, &program_handle);

        xstatus |= LPSXCTLGSER_GetXTVEventRemotePlaySessionCount(catalog_handle,
                program_handle, &remote_session_count);

        xstatus |= LPSXCTLGSER_GetXTVEventPlayBackStatus(catalog_handle,
                program_handle, &playback_status);

        if ((xstatus == XSTATUS_OK) && (playback_status == XTRUE)
            && (remote_session_count > 0))
        {
            is_playing = TRUE;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsPlayingRemotely: ",
        "return:[%d] play_back_status:[%d] remote_session_count:[%d]", xstatus,
        playback_status, remote_session_count));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsPlayingRemotely", "Exit"));
#endif /* FEATURE_MR_DVR_SERVER */
    return is_playing;
}

XSTATUS LPS_API_IsPPVContent(LOCATOR *xtv_loc, XBOOL *is_ppv)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL !=  is_ppv) && (NULL != xtv_loc))
        xstatus = LPS_API_XCtlgIsPPVOPPVContent(xtv_loc->loc.xtv_prog_id, is_ppv);

    return xstatus;
}

/*Below Function will add the PPV History Info in the NVRAM or update the already existing slot.*/
STATUS LPS_API_SetPurchaseHistoryInfo(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
                                      _in_ UBYTE* event_name ,
                                      _in_ UBYTE content_type ,
                                      _in_ LOCATOR *loc,
                                      _in_ USHORT catalog_id)
{
    STATUS status                  = ERROR ;
    USHORT max_allowed_ppv_booking = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    NVRAM_BOOKED_PROGRAM_HISTORY nvram_ppv_history  = {0};

    if(purchase_info == NULL)
    {
        return status;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(purchase_info->nvram_slot_number == INVALID_NVRAM_SLOT_NUMBER)
    {
        /* Case 1: Invalid slot number means purchase information is not stored in NVRAM still.
           The best available slot will be picked from the available PPV slots and it will
           be filled with the passed purchase information. This will be the case in PPV events, EPG
           goes for purchase first and then book the event in NVRAM. */
        status = BookAndStoreHistoryInNVRAM(purchase_info, event_name, content_type, loc, catalog_id);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
            "New Slot booked in NVRAM. slotNum[%d]", purchase_info->nvram_slot_number));
    }
    /* This loop will always execute for IPPV purchase history only. */
    else if((purchase_info->nvram_slot_number-FIRST_NVRAM_PPV_SLOT) < max_allowed_ppv_booking)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
            "slotNum[%d]", purchase_info->nvram_slot_number));

        /* Case 2: Valid NVRAM slot means the event has been booked already. The passed event information
         * needs to be updated in the booked program history structure in the same NVRAM ppv slot. */
        STORAGE_API_GetBookedProgramHistory(&nvram_ppv_history, purchase_info->nvram_slot_number);
        if(event_name != NULL)
        {
            memcpy(nvram_ppv_history.event_name , event_name, EPGE_NV_MAX_EVENT_NAME_SIZE);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
            "eventName: [%s]", event_name));
        if((PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN != nvram_ppv_history.content_type) &&
            (PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN != nvram_ppv_history.content_type))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
                    "Overwriting content_type with %x(OLD:%x)",
                    content_type,nvram_ppv_history.content_type));
            nvram_ppv_history.content_type  = content_type;
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
            "content_type: [%x]", content_type));

        UpdateProgramAndCatalogId(&nvram_ppv_history, loc, catalog_id);
        if(purchase_info->ex_purchase_data != NULL)
        {
            memcpy(nvram_ppv_history.ex_purchase_data, purchase_info->ex_purchase_data,
                                                       EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
        }
        status = STORAGE_API_PutBookedProgramHistory(&nvram_ppv_history,(USHORT)(purchase_info->nvram_slot_number),
            &(purchase_info->dvb_event_locator.loc.evt_ref));
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
            "Event Information updated.: status: [%x]", status));

#ifdef FEATURE_ENABLE_GROUP_HISTORY
        if (status == OK)
        {
            status = StoreContentIdentifierInNVRAM(loc, purchase_info->nvram_slot_number);
        }
#endif /* defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) */
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
        "status[%d] ", status));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo", "Exit"));

    return status;
}

void LPS_API_ResetAllBookedProgram(void)
{
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    XSTATUS xstatus = XSTATUS_OK;
    NVRAM_BOOKED_PROGRAM booked_program = {0};
    USHORT nvram_index = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_ResetAllBookedProgram: ", "Entry"));
    LPS_MUTEX_LOCK;

    for(nvram_index=0;nvram_index<EPGE_NV_NUM_ALLOWED_BOOKINGS;nvram_index++)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ResetAllBookedProgram: ",
            "Initialising NVRAM_BOOKED_PROGRAM"));

        if (SYSTEM_STATUS_OK != ClearNVRAMBookedProgramBySlotIndex(nvram_index))
        {
            /* PSCLite catalogs are not yet ready, directly reset all the booked programs in NVRAM */
            InitializeBookedProgramDataToDefault(&booked_program);
            xstatus |= STORAGE_API_PutBookedProgram(&booked_program,nvram_index);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_ResetAllBookedProgram", "Exit"));
#endif
}

void LPS_API_ResetAllBookedProgramHistory(void)
{
    USHORT nvram_slot_index                             = 0;
    LOCATOR dvb_event_locator                           = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY booked_program_history = {0};
    USHORT allowed_ppv_bookings                         = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    XSTATUS xstatus = XSTATUS_ERROR;
#endif

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_ResetAllBookedProgramHistory: ", "Entry"));
    LPS_MUTEX_LOCK;
    InitializeBookedProgramHistoryDataToDefault(&booked_program_history);
    for(nvram_slot_index = FIRST_NVRAM_PPV_SLOT ;
        (nvram_slot_index - FIRST_NVRAM_PPV_SLOT) < allowed_ppv_bookings; nvram_slot_index++)
    {
        /* As STORAGE_PutBookedProgramHistory will just reset few slots of Nvram entry
         * like price_value,currency_format_num etc.
         * But as in case of Zapper same entry is being shared among Booked program and
         * History so it is better to clear whole slot, so clearing the whole entry
         * by calling Psclite functions.*/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
        if (SYSTEM_STATUS_OK == ClearNVRAMBookedProgramBySlotIndex(nvram_slot_index))
        {
            xstatus = XSTATUS_OK;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ResetAllBookedProgram: ",
            "nvram_slot_index[%d], status[%d]",nvram_slot_index,xstatus));
        if(xstatus != XSTATUS_OK)
#endif
        {
            STORAGE_API_PutBookedProgramHistory(&booked_program_history,nvram_slot_index,
                &(dvb_event_locator.loc.evt_ref));
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_ResetAllBookedProgramHistory", "Exit"));
}

#ifdef FEATURE_MR_DVR_SERVER
/* update session count can be +ve/ -ve, Depending upon this it will
   increment or decrement the session count */
XSTATUS LPS_API_UpdateRemoteSessionCount(_in_ XUCHAR *file_name, _in_ XLONG update_count)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG remote_session_count = 0;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle[XCATALOG_MAX_SAME_FILE_NAME_ITEMS] = {XPROGHANDLE_ILLEGAL};
    XULONG no_of_items_found = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_UpdateRemoteSessionCount", "Entry"));
    LPS_MUTEX_LOCK;

    if(file_name!=NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        /* Since ARA module is not directly linked to catalog, form the
           payload engine receives only the filename and not the program handle.
           Hence calling XTV api to get the prog handle for the specified file
           name. As of now there will be only one program id that XTV returns.
           In future there can be multiple program ids for same filename. */
        xstatus = LPSXCTLGSER_GetXTVProgramHandleFromFilename(catalog_handle,
                    ((XUCHAR*)file_name), program_handle, &no_of_items_found);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateRemoteSessionCount: ",
            "folderName:[%s] program_handle:[%d] no_of_items_found:[%d]", file_name,
            program_handle[0], no_of_items_found));

        if(no_of_items_found > 0)
        {
            xstatus = LPSXCTLGSER_GetXTVEventRemotePlaySessionCount(catalog_handle,
                        program_handle[0], &remote_session_count);

            if (xstatus == XSTATUS_OK)
            {
                remote_session_count += update_count;
                xstatus = LPSXCTLGSER_SetXTVEventRemotePlaySessionCount(catalog_handle,
                            program_handle[0], remote_session_count);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateRemoteSessionCount: ",
                    "Set: remote_session_count[%u]update_count:%u", remote_session_count, update_count));
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateRemoteSessionCount: ",
        "Set: xstatus[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_UpdateRemoteSessionCount", "Exit"));

    return xstatus;
}
#endif /* FEATURE_MR_DVR_SERVER */

XSTATUS LPS_API_GetEventIdFromProgId(XPROGRAM_ID xtv_prog_id, USHORT *event_id)
{
    DVB_EVENT_REF   event_ref = {0};
    DBP_CONTENT_PROPERTY ppvr_res_content[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result  = INITIALIZE_DBP_CONTENT_ELEMENT;
    SYSTEM_STATUS   dbp_status = DP_API_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetEventIdFromProgId", "Entry"));
    LPS_MUTEX_LOCK;

    if(event_id != NULL)
    {
        result.content_property = &ppvr_res_content[0];

        DBP_UPDATE_PRIV_CONTENT_PROP(ppvr_res_content,
                                     EMD_PLANNER_PROP_EVENT_REF,
                                     &event_ref,
                                     sizeof(DVB_EVENT_REF),
                                     result.num_of_properties);

        dbp_status = DBP_GetContentProperties(xtv_prog_id, &result);
        if(DP_API_STATUS_OK == dbp_status)
        {
            *event_id = event_ref.event_id;
            xstatus = XSTATUS_OK;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetEventIdFromProgId: ",
                     "xtv_prog_id[%u] event_ref[%u,%u,%u] xstatus[%d]",
                     xtv_prog_id, event_ref.transport_stream_id, event_ref.service_id,
                     event_ref.event_id, xstatus));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_GetEventIdFromProgId",
                     "DBP_GetContentProperties() failed, status[0x%X], xtv_prog_id[%u]",
                     dbp_status, xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetEventIdFromProgId: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetEventIdFromProgId", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXtvLocatorFromDvbLocator(_in_ LOCATOR *dvb_evt_locator,
    _in_ ULONG xtv_filter_type, _out_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXtvLocatorFromDvbLocator", "Entry"));

    LPS_MUTEX_LOCK;

    if ((NULL != dvb_evt_locator) && (NULL != xtv_event_locator))
    {
        xstatus = getXtvLocatorFromDvbLocator(dvb_evt_locator, xtv_filter_type,
                    xtv_event_locator);
    }

    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXtvLocatorFromDvbLocator", "Exit"));
    return xstatus;
}

XBOOL LPS_API_IsEventLocked(_in_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG   keep_flag = 0;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_KEEP_FLAG;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_IsEventLocked", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != xtv_event_locator)
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_locator->loc.xtv_prog_id,
                                             (ULONG *)&pvr_prop_list,
                                             &keep_flag,
                                             1);
        if(XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventLocked: ",
                     "xtv_prog_id[%u] is_locked[%u]",
                     xtv_event_locator->loc.xtv_prog_id, keep_flag));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_IsEventLocked",
                     "LPS_API_DPGetCacheProperty() failed, xstatus[%d], xtv_prog_id[%u]",
                     xstatus, xtv_event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_IsEventLocked: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsEventLocked", "Exit"));
    return ((XBOOL)keep_flag);
}


#ifdef FEATURE_HEP_BILL_ON_VIEW
XSTATUS LPS_API_SetXTVEventPpvAuxInfo(_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    SYSTEM_STATUS           sstatus                             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element              = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop                         = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT     update_content_element              = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_MIN_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    XTV_EVENT_REPORTED_VIEWED_INFO report_viewed = {0};
    ULONG       len_report_viewed = sizeof(report_viewed);

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != ppv_info)
    {
        filter_content_element.content_property = &filter_prop;
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property, EMD_PLANNER_PROP_PROGRAMID,
          ppv_info->xtv_event_locator.loc.xtv_prog_id, filter_content_element.num_of_properties);

        /* Link the properties */
        update_content_element.content_property   = &update_prop[0];
        update_content_element.num_of_properties = 1;

        sstatus = LPSDP_MakePPVAuxilaryInfo(ppv_info, &update_content_element, &report_viewed, &len_report_viewed);

        if (DP_API_STATUS_OK == sstatus)
            sstatus = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxInfo: ",
                "sstatus = %u", sstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxInfo", "Exit"));
    return DP_DB_MapSystemStatusToXstatus(sstatus);
}

XSTATUS LPS_API_SetXTVEventPpvAuxilaryInfo(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_GetXTVEventPpvAuxInfo(_in_out_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG result_list[BOOK_NO_OF_UPDATE_PROP]     = {0};
    ULONG pvr_prop_list[]   =   {
                                    EMD_PLANNER_PROP_OFFER_ID,
                                    EMD_PLANNER_PROP_IS_HEP_PURCHASED,
                                };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != ppv_info) && (DBP_INVALID_PROGRAM_ID != ppv_info->xtv_event_locator.loc.xtv_prog_id))
    {
        xstatus = LPS_API_DPGetCacheProperty(ppv_info->xtv_event_locator.loc.xtv_prog_id, (ULONG *)&pvr_prop_list,
            (ULONG *)&result_list[0], sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP));
    }

    if (XSTATUS_OK == xstatus)
    {
        ppv_info->ppv_aux_data.offer_id = result_list[0];
        ppv_info->ppv_aux_data.action_type = (result_list[1] == TRUE) ? LPS_PURCHASE_ACTION_TYPE_HEADEND : LPS_PURCHASE_ACTION_TYPE_INVALID;

        /* It is assumed that all head end purchases are DOMAIN based. Only entity type is not stored in the disk. */
        ppv_info->ppv_aux_data.purchase_type = (result_list[1] == TRUE) ? LPS_PURCHASE_TYPE_DOMAIN : LPS_PURCHASE_TYPE_DEVICE;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo:",
            "Offer ID = %lu, Purchase Action Type = %lu, Purchase Type = %lu",
                ppv_info->ppv_aux_data.offer_id, ppv_info->ppv_aux_data.action_type,
                ppv_info->ppv_aux_data.purchase_type));
    }

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo: ", "xstatus = %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo", "Exit"));
    return xstatus;
}
#endif /* FEATURE_HEP_BILL_ON_VIEW */


XSTATUS LPS_API_SetXTVEventPpvInfo(_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    UBYTE   first_nvram_ppv_slot = FIRST_NVRAM_PPV_SLOT;
    UBYTE   ca_service_data[CA_SERV_DATA_LENGTH] = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG  event_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    LOCATOR event_locator = {0};
    /* For purchaseHistoryImpl*/
    static UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]   = {0};
    XUSHORT event_length   = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT update_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY update_prop[BOOK_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    SYSTEM_STATUS dp_status = DP_API_STATUS_NOT_OK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPS_API_SetXTVEventPpvInfo",
                    "Entry"));

    if(NULL != ppv_info)
    {
        event_locator  = ppv_info->xtv_event_locator;
        xstatus = LPSDP_GetXTVEventBookingType(event_locator.loc.xtv_prog_id,
                                               &event_booking_type
                                              );
        if(XSTATUS_OK == xstatus)
        {
            filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
            filter_prop.property_value.integer_value = event_locator.loc.xtv_prog_id;
            filter_content_element.num_of_properties = 1;
            filter_content_element.content_property = &filter_prop;

            update_content_element.content_property = &update_prop[0];

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_SetXTVEventPpvInfo",
                     "xtv_prog_id[%u]", event_locator.loc.xtv_prog_id));

            xstatus = LPSDP_MakeXTVEventPPVData(ppv_info,
                                                event_booking_type,
                                                ca_service_data,
                                                &update_content_element,
                                                NULL);
            if(XSTATUS_OK == xstatus)
            {
                dp_status = DBP_UpdateContent(&filter_content_element,
                                              &update_content_element,
                                              1
                                             );
                if(DP_API_STATUS_OK != dp_status)
                {
                    xstatus = XSTATUS_ERROR;
                    LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "LPS_API_SetXTVEventPpvInfo",
                             "DBP_UpdateContent() failed, status[0x%X], xtv_prog_id[%u]",
                             dp_status, event_locator.loc.xtv_prog_id));
                }
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                         "LPS_API_SetXTVEventPpvInfo",
                         "LPSDP_MakeXTVEventPPVData() failed, status[%u], xtv_prog_id[%u]",
                         xstatus, event_locator.loc.xtv_prog_id));
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                     "LPS_API_SetXTVEventPpvInfo",
                     "LPSDP_GetXTVEventBookingType() failed, status[%u], xtv_prog_id[%u]",
                     xstatus, event_locator.loc.xtv_prog_id));
        }
    }

    if((XSTATUS_OK == xstatus) &&
       (PPV_TYPE_UNKNOWN != ppv_info->ppv_type) &&
       (((ULONG)(ppv_info->purchase_slot_number)) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS) &&
       (ppv_info->nvram_slot_number >= first_nvram_ppv_slot) &&
       ((ppv_info->nvram_slot_number - first_nvram_ppv_slot) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
      )
    {
        xstatus  = LPS_API_GetXTVEventName(&event_locator,FALSE,
                        (XUCHAR *)event_title,&event_length);
        xstatus |= LPS_API_SetPurchaseHistoryInfo(ppv_info,event_title,
                        PPV_HISTORY_CONTENT_TYPE_PPV, &event_locator, 0);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvInfo: ",
                "Status = %d ", xstatus));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "LPS_API_SetXTVEventPpvInfo",
                   "status = %u", xstatus));
    return xstatus;
}


/* Special function for CA 4 ITV to directly set the History item */
XSTATUS LPS_API_SetHistoryInfo(USHORT slot_number, UBYTE *title, UBYTE *price)
{
    XSTATUS         status          = XSTATUS_ERROR;
    GCA_STATUS      gca_status      = GCA_CARD_ERROR;
    LPS_BOOKING_PURCHASE_INFO   purchase_info   = {0};
    CA_IPPV_ACCOUNT_SLOT_DATA                   purchase_id_data        = {0};
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID   purchase_id_extra_data  = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetHistoryInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if ((title != NULL) && (*title != '\0') && (price != NULL) && (*price != '\0'))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
            "slot_number[%d] title[%s] price[%s], ", slot_number, title, price));

        purchase_info.purchase_slot_number  = (TAG)((ULONG)slot_number);
        /* Updating Price value */
        memcpy((char *)(purchase_info.price_array),
                price,
                EPGE_MAX_PRICE_STRING_LENGTH);

        /* Set to default values */
        purchase_info.ppv_type          = PPV_TYPE_IPPV;
        purchase_info.nvram_slot_number = INVALID_NVRAM_SLOT_NUMBER;

        /* Read the purchase details from CASM */
        gca_status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
                            purchase_info.purchase_slot_number,
                            (void *)(&purchase_id_data),
                            TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                            (void *)&(purchase_id_extra_data));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
            "APICaReadCardSlot returned. Status = %d. Output - Data: Expiration date = %ld, "
            "viewed = %d, cancelled = %d, reported = %d, extra authorisation = %d",
            gca_status, purchase_id_data.expiration_date, purchase_id_data.viewed,
            purchase_id_data.cancelled, purchase_id_data.reported,
            purchase_id_data.extra_authorisation));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
            "Output - Extra Data: Purchase Method = %ld, Purchase Date = %ld, Cancellation Date = %ld,"
            " CA Service ID = %ld, Series slot ID = %d", purchase_id_extra_data.purchase_method,
            purchase_id_extra_data.purchase_date, purchase_id_extra_data.cancellation_date,
            purchase_id_extra_data.ca_service_id, purchase_id_extra_data.series_slot_id));

        if(gca_status == GCA_OK)
        {
            /* If failed to get the purchase date, set the current time as purcahse date */
            if (IsPurchaseDateValid(purchase_id_extra_data.purchase_date) == FALSE)
            {
                LPS_UTIL_GetCurrentUTCTimeAsLong(&purchase_id_extra_data.purchase_date);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
                    "Purchase date is invalid, so getting from LPS_UTIL_GetCurrentUTCTimeAsLong [%u] ",
                    purchase_id_extra_data.purchase_date));
            }

            purchase_info.purchase_id_data          = purchase_id_data;
            purchase_info.purchase_id_extra_data    = purchase_id_extra_data;
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
                "Error at APICaReadCardSlot gca_status=%x", gca_status));
        }

        /*
         * Check to avoid the set purchase history info call for the project,
         * who doesn't want to set the PPV history info into the NVRAM
         */
        if (((ULONG)(purchase_info.purchase_slot_number)) <
                EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
        {
            status = LPS_API_SetPurchaseHistoryInfo(&purchase_info,
                                                        title,
                                                        PPV_HISTORY_CONTENT_TYPE_PPV,
                                                        NULL,
                                                        0);
        }
        else if (EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS == 0)
        {
            status = XSTATUS_OK;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
                "No need to store the PPV history info in NVRAM"));
        }
        else
        {
            status = XSTATUS_ERROR;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
                "Slot[%d] reached max[%d] NVRAM support", purchase_info.purchase_slot_number,
                  EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
            "<Invalid Parameters>"));
    }

    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetHistoryInfo: ",
        "status = %d", status));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetHistoryInfo", "Exit"));

    return status;
}

/* Book an scheduled event */
XSTATUS LPS_API_BookEvent(_in_  XTV_BOOKABLE_EVENT *bookable_event,
                          _in_  XTV_EVENT_BOOKING_OPTION *booking_option,
                          _out_ LOCATOR *booked_xtv_event_loc,
                          _out_ XTV_BOOKING_STATUS *booking_state,
                          _out_ XTV_BOOKING_TYPE *old_booking_type)
{
    XSTATUS                     xstatus              = XSTATUS_ERROR;
    UBYTE                       nvarm_slot_num       = INVALID_NVRAM_SLOT_NUMBER;
    UBYTE                       first_nvram_ppv_slot = FIRST_NVRAM_PPV_SLOT;
    XTV_PROGRAM_EVENT_LOCATOR   prog_event_loc       = {{0}};
    ULONG                       existing_prog_id     = DBP_INVALID_PROGRAM_ID;

    if((bookable_event == NULL) ||
       (booking_option == NULL) ||
       (booked_xtv_event_loc == NULL) ||
       (booking_state == NULL) ||
       (old_booking_type == NULL))
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookEvent", "Entry"));
    LPS_MUTEX_LOCK;

    xstatus = DoPreCheckForBookEvent(bookable_event, booking_option, booking_state,
                  &prog_event_loc, old_booking_type, &existing_prog_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookEvent: ",
        " booking_state=%d, xstatus=%d", *booking_state, xstatus));
    /* program_handle validity should not be checked here, For new booking it will update in DoEventBooking */
    if(xstatus == XSTATUS_OK)
    {
        nvarm_slot_num = booking_option->event_ppv_data.nvram_slot_number;
#ifndef ENABLE_IBSI_SUPPORT
        xstatus |= DoEventBooking(&prog_event_loc, bookable_event,
                        booking_option, booked_xtv_event_loc, booking_state, existing_prog_id);
#else
xstatus |= DoIBSIEventBooking(&prog_event_loc, bookable_event,
                booking_option, booked_xtv_event_loc, booking_state, existing_prog_id);
#endif
    }

    /*Below code will set the PPV data in NVRAM for History*/
    /* The check for slot number will make sure that slot number is with in the macro define in memcfg.h*/
    if ((xstatus == XSTATUS_OK) && (booking_option->event_ppv_data.ppv_type != PPV_TYPE_UNKNOWN) &&
        (((ULONG)(booking_option->event_ppv_data.purchase_slot_number)) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
        && (nvarm_slot_num >= first_nvram_ppv_slot)
        && ((nvarm_slot_num - first_nvram_ppv_slot) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS))
    {
#ifndef ENABLE_IBSI_SUPPORT
        xstatus |= LPS_API_SetPurchaseHistoryInfo(
                            &(booking_option->event_ppv_data),
                            bookable_event->event_info.evt_grid.event_title,
                            PPV_HISTORY_CONTENT_TYPE_PPV,
                            booked_xtv_event_loc,
                            0);
#else
        xstatus |= LPS_API_SetPurchaseHistoryInfo(
                    &(booking_option->event_ppv_data),
                    bookable_event->event_info.ibsi_event_info.event_name,
                    PPV_HISTORY_CONTENT_TYPE_PPV,
                    booked_xtv_event_loc,
                    0);
#endif
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookEvent: ",
            " LPS_API_SetPurchaseHistoryInfo return Status = %d",  xstatus));
    }

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
    if (xstatus == XSTATUS_OK)
    {
        /* Post Event Booked notification to PVR task to initiate image downloading */
        PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_BOOKED_PROGRAM, (void *)&booked_xtv_event_loc->loc.xtv_prog_id,
            sizeof(booked_xtv_event_loc->loc.xtv_prog_id));
    }
#endif

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookEvent: ",
        " return Status = %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_BookEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_BookIPEvent(_in_ IP_EVENT*                  ip_event,
                            _in_ XTV_EVENT_BOOKING_OPTION*  booking_option,
                            _out_ LOCATOR*                  booked_xtv_event_loc,
                            _out_ XTV_BOOKING_STATUS*       booking_state)
{
    XSTATUS                     xstatus             = XSTATUS_OK;
    XIP_PROGRAM_BOOKING_PARAMS  booking_params      = {0};
    BOOLEAN                     is_time_available   = FALSE;
    UBYTE                       nvarm_slot_num      = INVALID_NVRAM_SLOT_NUMBER;

    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    UBYTE   catalog_buffer[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] = {0};
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    XULONG  program_id = DBP_INVALID_PROGRAM_ID;
    XULONG grp_hash_key = 0;
    XDATA   content_id_data = {0};
    XDATA   content_inst_id_data = {0};
    XDATA   group_id_data = {0};
    UBYTE   ca_service_data[CA_SERV_DATA_LENGTH] = {0};
    UBYTE   content_id_ref[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    UBYTE   content_inst_id_ref[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    UBYTE   group_id_ref[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    USHORT  content_len = 0;
    UBYTE   first_nvram_ppv_slot = FIRST_NVRAM_PPV_SLOT;
    UBYTE   content_type         = PPV_HISTORY_CONTENT_TYPE_PDL;
    UBYTE   *ip_event_name       = NULL;
#ifdef FEATURE_HEP_BILL_ON_VIEW
    XTV_EVENT_REPORTED_VIEWED_INFO report_viewed = {0};
    ULONG       len_report_viewed = sizeof(report_viewed);
#endif /*FEATURE_HEP_BILL_ON_VIEW*/
#if (defined FEATURE_VOD_DLD_SUPPORT) || (defined MEDIA_URI_STORAGE_IN_DISK)
UBYTE ivp_content_instance[2*EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
UBYTE *media = NULL;
USHORT media_len = 0;
#endif

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "Entry"));
    LPS_MUTEX_LOCK;

    booking_params.version      = E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_VERSION1;
    booking_params.strategy     = (XBOOKING_STRATEGY) F_XBOOKING_STRATEGY_CIMP;
    is_time_available           = LPS_UTIL_IsSystemTimeAvailable();
    update_content_element.content_property = &update_prop[0];
    filter_content_element.content_property = &filter_prop;

    if((ip_event != NULL) && (booking_option != NULL) && (booked_xtv_event_loc != NULL)
            && (booking_state != NULL))
    {
        if(is_time_available != TRUE)
        {
            *booking_state = XTV_BOOKING_STATUS_SYSTEM_TIME_NOT_AVAILABLE;
            xstatus = XSTATUS_ERROR;
            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "time not available"));
        }
        else if ((XTV_BOOKING_TYPE_CONTENT_DOWNLOAD == (XTV_BOOKING_TYPE)booking_option->event_booking_type) ||
                 (XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD ==
                        (XTV_BOOKING_TYPE)booking_option->event_booking_type))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                EMD_PLANNER_PROP_CATALOGUE_ID, ip_event->evt_loc.loc.ip_evt_loc.catalogue_id,
                update_content_element.num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                EMD_PLANNER_PROP_IP_PROGRAM_ID, ip_event->evt_loc.loc.ip_evt_loc.programme_id,
                update_content_element.num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                EMD_PLANNER_PROP_GROUP_PROGRAMME_ID, ip_event->group_program_id,
                update_content_element.num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                EMD_PLANNER_PROP_STRATEGY_CIMP, TRUE,
                update_content_element.num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, TRUE,
                update_content_element.num_of_properties);
        }

        nvarm_slot_num = booking_option->event_ppv_data.nvram_slot_number;
    }

    // TODO : XCATALOG_ERR_DB_FULL status can be known from data_provider itself even before booking.
    // On bootup when restoring the last program ID itself, no., PDL booking, non-pdl
    // bookings, reminders can be noted and used easily here.
    // Since now we will have to roll back everything on XTV failures.
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSDP_MakeXTVBookingProperties(program_id, XTV_BOOKING_STATUS_NONE,
                                                 booking_option,
                                                 &update_content_element,
                                                 ca_service_data,
                                                 &ip_event->evt_loc,
                                                 NULL);

    DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE,
        booking_option->offer_type, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,
                CU_CONTENT_SOURCE_LOCAL, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_CONTENT_FLAG,
                ip_event->event_content, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_PARENTAL_RATING,
                ip_event->event_rating, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_GENRE,
                (ip_event->event_category & 0xF0) >> 4,
                update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_SUBGENRE,
                (ip_event->event_category & 0x0F),
                update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,
                ip_event->asset_resolution_type, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_DURATION,
                ip_event->event_duration, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_PROGRAM_SIZE_KB,
                ip_event->event_estimated_size, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB,
                ip_event->event_expected_size, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_CATCHUP_EVT_START_TIME,
                ip_event->catchup_evt_start_time, update_content_element.num_of_properties);

        if (ip_event->series_id != INVALID_SERIES_ID)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                EMD_PLANNER_PROP_SERIES_ID, ip_event->series_id,
                update_content_element.num_of_properties);
        }

        xstatus |= LPSDP_MakePDLContentType(ip_event->event_content_type, update_content_element.content_property,
            &update_content_element.num_of_properties);

#if (((defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) && (defined FEATURE_VOD_DLD_SUPPORT)) || (defined MEDIA_URI_STORAGE_IN_DISK))
        /* Add CDN URL for vod poster to planner DB. */
        if (ip_event->media_info.num_of_media_objects > 0)
        {
            media =  ip_event->media_info.media_data[0].media_uri;

            APIStrLen(media, &media_len);
            /*APIStrLen will return length including null hence subracting 1*/
            media_len -= 1;

            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_EVENT_MEDIA,
                    media, media_len, update_content_element.num_of_properties);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ", "ip_event_media : %s, length : %d", media, media_len));
        }
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
        /* store ip event type to database */
        if (ip_event->ip_event_type != 0)
        {
                DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_IP_EVENT_TYPE,
                    ip_event->ip_event_type, update_content_element.num_of_properties);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ",
                        "ip_event_type : %d ", ip_event->ip_event_type));
        }

#endif

        if (NULL != ip_event->event_name)
        {
            USHORT  title_desc_length = 0;

            APIStrLen(ip_event->event_name, &title_desc_length);
            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_TITLE,
                                         ip_event->event_name, (ULONG)title_desc_length,
                                         update_content_element.num_of_properties);
        }

        if (NULL != ip_event->oecm_url)
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_OECM_URL,
                                         ip_event->oecm_url, strlen((char *)(ip_event->oecm_url)),
                                         update_content_element.num_of_properties);
        }

        if (NULL != ip_event->download_id)
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_DOWNLOAD_ID,
                                         ip_event->download_id, strlen((char *)(ip_event->download_id)),
                                         update_content_element.num_of_properties);
        }

        if (NULL != ip_event->url)
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_CONTENT_SRC_URL,
                                         ip_event->url, strlen((char *)(ip_event->url)),
                                         update_content_element.num_of_properties);
        }

        if((NULL != ip_event->asset_id) &&
           (0U < ip_event->asset_id_len)
          )
        {
            ULONG   title_desc_length = 0;

            title_desc_length   = (ip_event->asset_id_len > EPGE_MAX_ASSET_ID_LENGTH) ? \
                EPGE_MAX_ASSET_ID_LENGTH : ip_event->asset_id_len;
            DBP_UPDATE_PRIV_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_XTV_S_ASSET_ID,
                                            ip_event->asset_id, title_desc_length,
                                            update_content_element.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                                        EMD_PLANNER_PROP_XTV_S_ASSET_ID_LENGTH,
                                        title_desc_length,
                                        update_content_element.num_of_properties
                                       );
        }

        if((NULL != ip_event->fecm) &&
           (0U < ip_event->fecm_len)
          )
        {
            ULONG   title_desc_length = 0;

            title_desc_length = (ip_event->fecm_len > EPGE_MAX_FECM_LENGTH) ?\
                 EPGE_MAX_FECM_LENGTH : ip_event->fecm_len;
            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_PURCHASE_PACKET,
                                         ip_event->fecm, title_desc_length,
                                         update_content_element.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                                        EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID,
                                        XTRUE,
                                        update_content_element.num_of_properties
                                       );
        }

        /* Setting the EPG private data to XTV */
        if ((EPGE_MAX_EPG_BIT_INFO_LENGTH > 0) && (NULL != ip_event->epg_info_data))
        {
            if (NULL != ip_event->epg_info_data)
            {
                LPSXCTLGSER_MakeXTVEventPrivateData(XTV_EPG_INFO_BIT,
                    ip_event->epg_info_data, &catalog_buffer[0], &update_content_element);
            }
        }

        if (NULL != ip_event->event_synopsis)
        {
            USHORT  title_desc_length = 0;

            APIStrLen(ip_event->event_synopsis, (USHORT*)(&title_desc_length));
            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_SYNOPSIS,
                                         ip_event->event_synopsis, (ULONG)title_desc_length,
                                         update_content_element.num_of_properties);
        }


#ifdef FEATURE_EXT_EVENT_INFO
        if (NULL != ip_event->ext_event_info)
        {
            USHORT  title_desc_length = 0;

            APIStrLen(ip_event->ext_event_info, &title_desc_length);
            DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_PLANNER_PROP_EXTENDED_INFO,
                                         ip_event->ext_event_info, (ULONG)title_desc_length,
                                         update_content_element.num_of_properties);
        }
#endif /*FEATURE_EXT_EVENT_INFO*/

#if defined (FEATURE_GLOBAL_SEARCH) || defined (FEATURE_VOD_DLD_SUPPORT)
        /* Content ID */
        content_id_data.data = content_id_ref;
        content_id_data.length = 0;

        if (OK == LPS_API_UTIL_GetContentReference(&(ip_event->evt_loc), &content_id_data.data[0], EPGE_MAX_LOCATOR_URI_LENGTH))
        {
            APIStrLen(&content_id_data.data[0], &content_len);
            /*APIStrLen will return length including null hence subracting 1*/
            content_id_data.length = content_len -1;

            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "updating content id [%s]", content_id_data.data));

            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CONTENTID,
                    (UBYTE *)content_id_data.data, (ULONG)content_id_data.length,
                    update_content_element.num_of_properties);
        }

        /* Content Instance ID */
        content_inst_id_data.data = content_inst_id_ref;
        content_inst_id_data.length = 0;

        if (OK == LPS_API_UTIL_GetContentInstanceReference(&(ip_event->evt_loc), CU_GET_REF_TYPE_CONTENT_INST_ID, EPGE_MAX_LOCATOR_URI_LENGTH, content_inst_id_data.data))
        {
            APIStrLen(content_inst_id_data.data, &content_len);
            /*APIStrLen will return length including null hence subracting 1*/
            content_inst_id_data.length = content_len -1;
            xstatus = XSTATUS_OK;
        }
        else
        {
            xstatus =  XSTATUS_ERROR;
        }

        if (XSTATUS_OK == xstatus)
        {
#ifdef FEATURE_VOD_DLD_SUPPORT
            content_inst_id_data.length = (XUSHORT)snprintf((char*)&ivp_content_instance[0], sizeof(ivp_content_instance), "%s%c%s", content_id_data.data, '~', content_inst_id_data.data);
            content_inst_id_data.data = &ivp_content_instance[0];
#endif
            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "updating content instance id [%s] len[%d]", content_inst_id_data.data, content_inst_id_data.length));
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_INSTANCE_ID,
                    (UBYTE *)content_inst_id_data.data, (ULONG)content_inst_id_data.length,
                    update_content_element.num_of_properties);
        }
        else /* If content instance id is not present then update that field with content id itself */
        {
            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "updating content instance id with content id [%s]", content_id_data.data));
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_INSTANCE_ID,
                    (UBYTE *)content_id_data.data, (ULONG)content_id_data.length,
                    update_content_element.num_of_properties);
        }
#endif

#ifdef FEATURE_GLOBAL_SEARCH
        /* Group ID */
        group_id_data.data = group_id_ref;
        group_id_data.length = 0;
        xstatus = LPSXCTLGSER_PopulateXTVEventIdentifierData(E_XCATALOG_PROP_GROUP_ID,
                        &(ip_event->parent_loc), &group_id_data);
        if (XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "updating group id"));
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_PDL_GROUP_ID,
                    (UBYTE *)group_id_data.data, (ULONG)group_id_data.length,
                    update_content_element.num_of_properties);

            grp_hash_key = DB_UTIL_GetHash((const char *) group_id_data.data);

            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY,
                    grp_hash_key,
                    update_content_element.num_of_properties);
        }
#endif

        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "about to add entry"));

        sys_status = DBP_AddContent(&update_content_element, 1, &program_id);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            booked_xtv_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
            booked_xtv_event_loc->loc.xtv_prog_id = program_id;
            xstatus = XSTATUS_OK;

            /* For purchase History Impl*/
            /* The check for slot number will make sure that slot number is with in the macro define in memcfg.h*/
            if ((xstatus == XSTATUS_OK) && (booking_option->event_ppv_data.ppv_type != PPV_TYPE_UNKNOWN)
                &&(((ULONG)(booking_option->event_ppv_data.purchase_slot_number)) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
                && (nvarm_slot_num >= first_nvram_ppv_slot)
                && ((nvarm_slot_num - first_nvram_ppv_slot) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS))
            {
                /* ULive02381414 - For Buy to own asset the content type should be set as PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN in NVRAM*/
                if (E_XPURCHASED_OFFER_TYPE_BUYTOOWN == booking_option->offer_type)
                {
                    content_type = PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN;
                }
                else
                {
                    /* Set content type as PDL for other assets*/
                    content_type = PPV_HISTORY_CONTENT_TYPE_PDL;
                }

#ifdef FEATURE_OFFER_TITLE_IN_PURCHASE_HISTORY
                ip_event_name = ip_event->offer_title;          /* ULive02384178 Offer title needs to be set in Purchase history if the feature is defined. */
#else
                ip_event_name = ip_event->event_name;
#endif

                xstatus |= LPS_API_SetPurchaseHistoryInfo(
                                                &(booking_option->event_ppv_data),
                                                ip_event_name,
                                                content_type,
                                                booked_xtv_event_loc,
                                                ip_event->evt_loc.loc.ip_evt_loc.catalogue_id);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ",
                    "LPS_API_SetPurchaseHistoryInfo Card slot no %d, NVRAM slot no %d (Status = %d) ",
                    booking_option->event_ppv_data.purchase_slot_number, nvarm_slot_num, xstatus));
            }/* END PPV History */
        }
        else if(sys_status == DP_API_STATUS_MAX_LIMIT_REACHED)
        {
            *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
            xstatus = XSTATUS_ERROR;
        }
        else
        {
            xstatus = DP_DB_MapSystemStatusToXstatus(sys_status);
        }

#ifdef FEATURE_HEP_BILL_ON_VIEW
        if (xstatus == XSTATUS_OK)
        {
            update_content_element.num_of_properties = 0;
            booking_option->event_ppv_data.xtv_event_locator.loc.xtv_prog_id = program_id;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ",
                "ppv_aux_data->action_type = %u program_id[%u]", booking_option->event_ppv_data.ppv_aux_data.action_type, program_id));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ",
                "offer_id = %u entity_type[%u] purchase_type[%u]"
                , booking_option->event_ppv_data.ppv_aux_data.offer_id
                , booking_option->event_ppv_data.ppv_aux_data.entity_type
                , booking_option->event_ppv_data.ppv_aux_data.purchase_type));

            sys_status |= LPSDP_MakePPVAuxilaryInfo(&(booking_option->event_ppv_data), &update_content_element, &report_viewed, &len_report_viewed);

            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
                    EMD_PLANNER_PROP_PROGRAMID, program_id,
                    filter_content_element.num_of_properties);

                sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ",
                "DBP_UpdateContent status = 0x%x program_id[%u]", sys_status, program_id));
        }
#endif /*FEATURE_HEP_BILL_ON_VIEW*/

    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_BookIPEvent", "Exit xstatus[0x%x]", xstatus));

    return xstatus;
}

#ifdef FEATURE_SYNC_AND_GO
/* Adding a transcode booking in catalog */
XSTATUS LPS_API_BookTranscodeEvent(_in_  LOCATOR *xtv_event_src_loc,
            _in_  XULONG transcode_profile_id,
            _out_ LOCATOR *xtv_transcode_event_loc)
{
    LPS_TRANSCODE_BOOKING_OPTIONS  booking_options = {0};
    ULONG                          xtv_prog_id = {0};
    XSTATUS                        xstatus = XSTATUS_PARAM_ERROR ;

    if ((xtv_event_src_loc == NULL) ||
        (xtv_transcode_event_loc == NULL) ||
        (transcode_profile_id == ILLEGAL_PROFILE_ID))
    {
        return xstatus;
    }

    booking_options.transcode_event_property.profile_id = transcode_profile_id;
    booking_options.transcode_event_property.source_id = xtv_event_src_loc->loc.xtv_prog_id;
    booking_options.xtv_book_type = XTV_BOOKING_TYPE_TRANSCODE;
    booking_options.option = XTV_SERIES_TRANSCODE_BOOK_OPTION_NONE;

    xstatus = LPS_API_BookTranscodeEx(&booking_options,&xtv_prog_id);
    if((xstatus == XSTATUS_OK) ||
            (xstatus == XCATALOG_WARN_PROGRAM_ALREADY_EXIST))
    {
        xtv_transcode_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_transcode_event_loc->loc.xtv_prog_id = xtv_prog_id;
    }
    return xstatus;
}

static XSTATUS BookTranscodeEventEx(
                        _in_ LPS_TRANSCODE_BOOKING_OPTIONS *booking_options,
                        _out_ ULONG *xtv_transcode_event)
{
    XSTATUS                 xstatus     = XSTATUS_ERROR ;
    SYSTEM_STATUS           sstatus  = SYSTEM_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    content_element.content_property = &update_prop[0];

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "BookTranscodeEventEx", "Entry"));

    DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property, EMD_TRANSCODE_PROP_PROGRAMID,
        booking_options->transcode_event_property.source_id, content_element.num_of_properties);
    DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property, EMD_TRANSCODE_PROP_TRANSCODE_PROFILE,
        booking_options->transcode_event_property.profile_id, content_element.num_of_properties);

    /* Currently taking first preference audio language since db does not support array of languages */
    if (booking_options->transcode_event_property.audio_lang[0][0] != '\0')
    {
        DBP_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_TRANSCODE_PROP_AUDIO_LANGUAGE,
            booking_options->transcode_event_property.audio_lang[0],
            sizeof(booking_options->transcode_event_property.audio_lang[0]), content_element.num_of_properties);
    }

    /* Currently taking first preference subtitle language since db does not support array of languages */
    if (booking_options->transcode_event_property.subt_lang[0][0] != '\0')
    {
        DBP_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_TRANSCODE_PROP_SUBTITLE_LANGUAGE,
            booking_options->transcode_event_property.subt_lang[0],
            sizeof(booking_options->transcode_event_property.subt_lang[0]), content_element.num_of_properties);
    }
    sstatus = DBP_AddTranscodeContent(&content_element, 1, xtv_transcode_event);
    xstatus = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookTranscodeEventEx: ", "xstatus[%d]", xstatus));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "BookTranscodeEventEx", "Exit"));

    return xstatus;
}

/* Adding a transcode booking in catalog/EVO-DB
   Adding series transcode booking in EVO_DB */
XSTATUS LPS_API_BookTranscodeEx(
                        _in_ LPS_TRANSCODE_BOOKING_OPTIONS *booking_options,
                        _out_ ULONG *xtv_transcode_event)
{
    XSTATUS                 xstatus     = XSTATUS_ERROR ;

    if ((NULL == booking_options) ||
        (XTV_BOOKING_TYPE_MAX <= booking_options->xtv_book_type) ||
        (NULL == xtv_transcode_event) ||
        (ILLEGAL_PROFILE_ID == booking_options->transcode_event_property.profile_id))
    {
        return XSTATUS_PARAM_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookTranscodeEx", "Entry"));
    LPS_MUTEX_LOCK;

    if (booking_options->xtv_book_type == XTV_BOOKING_TYPE_TRANSCODE)
    {
        xstatus = BookTranscodeEventEx(booking_options,xtv_transcode_event);
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    else if (booking_options->xtv_book_type == XTV_BOOKING_TYPE_SERIES_TRANSCODE)
    {
        xstatus = BookTranscodeSeriesEx(booking_options,xtv_transcode_event);
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookTranscodeEventEx: ", "xstatus[%d]", xstatus));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_BookTranscodeEventEx", "Exit"));

    return xstatus;
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static XSTATUS BookTranscodeSeriesEx(
                        _in_ LPS_TRANSCODE_BOOKING_OPTIONS *booking_options,
                        _out_ ULONG *trans_signup_id)
{
    XSTATUS                 xstatus     = XSTATUS_ERROR ;
    SYSTEM_STATUS           sstatus  = SYSTEM_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    E_XSIGNUP_ADD_ACTION    action = E_XSIGNUP_ADD_ACTION_NONE;
    content_element.content_property = &update_prop[0];

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "BookTranscodeSeriesEx", "Entry"));

    xstatus = CheckIfSeriesTranscodePermitted(&(booking_options->transcode_event_property),trans_signup_id);
    if(xstatus == XSTATUS_OK)
    {
        DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property, EMD_TRANS_SIGNUP_PROP_SRC_ID,
            booking_options->transcode_event_property.source_id, content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property, EMD_TRANS_SIGNUP_PROP_SERIES_ID,
            booking_options->transcode_event_property.series_id, content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property, EMD_TRANS_SIGNUP_PROP_TRANSCODE_PROFILES,
            booking_options->transcode_event_property.profile_id, content_element.num_of_properties);
        /* Currently taking first preference audio language since db does not support array of languages */
        if (booking_options->transcode_event_property.audio_lang[0][0] != '\0')
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_TRANS_SIGNUP_PROP_AUDIO_LANGUAGE,
                booking_options->transcode_event_property.audio_lang[0],
                sizeof(booking_options->transcode_event_property.audio_lang[0]), content_element.num_of_properties);
        }

        /* Currently taking first preference subtitle language since db does not support array of languages */
        if (booking_options->transcode_event_property.subt_lang[0][0] != '\0')
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_TRANS_SIGNUP_PROP_SUBTITLE_LANGUAGE,
                booking_options->transcode_event_property.subt_lang[0],
                sizeof(booking_options->transcode_event_property.subt_lang[0]), content_element.num_of_properties);
        }

        GetSeriesTranscodeSignupAction(booking_options->option,&action);
        sstatus = DBP_AddSeriesTranscodeProgram(&content_element, action, trans_signup_id);
        xstatus = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookTranscodeSeriesEx: ", "xstatus[%d]", xstatus));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "BookTranscodeSeriesEx", "Exit"));

    return xstatus;
}

static void GetSeriesTranscodeSignupAction(_in_ XTV_SERIES_TRANSCODE_BOOK_OPTION option,
                                               _out_ E_XSIGNUP_ADD_ACTION *action)
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "GetSeriesTranscodeSignupAction", "Entry"));

    switch(option)
    {
        case XTV_SERIES_TRANSCODE_BOOK_OPTION_TO_BE_REC:
            *action = E_XSIGNUP_ADD_ACTION_TO_BE_REC;
            break;
        case XTV_SERIES_TRANSCODE_BOOK_OPTION_TO_BE_REC_N_EXT_SERIES_REC:
            *action = E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC;
            break;
        case XTV_SERIES_TRANSCODE_BOOK_OPTION_TO_BE_REC_N_EXT_SERIES_REC_N_USER_REC:
            *action = E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC_N_USER_REC;
            break;
        default:
            *action = E_XSIGNUP_ADD_ACTION_NONE;
            break;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSeriesTranscodeSignupAction: ", "option[%d] action[%d]", option, *action));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetSeriesTranscodeSignupAction", "Exit"));
}

static void AppendActiveTranscodeSignupCheck( _in_out_ UBYTE *sql_query, _in_out_ ULONG *query_len )
{

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "AppendActiveTranscodeSignupCheck", "Entry"));

    *query_len += sprintf((char *)(sql_query + *query_len),SQL_AND);

    *query_len += sprintf((char *)(sql_query + *query_len)," ((%s & %d) == 0) ",
            (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP,EMD_TRANS_SIGNUP_PROP_FLAGS),
            (DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE|DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AppendActiveTranscodeSignupCheck", "sql_query %s ",sql_query,*query_len));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AppendActiveTranscodeSignupCheck", "Exit"));
}

static XSTATUS FindNumberOfActiveTranscodeSignupsPerSignup(ULONG source_signup_id, ULONG *count)
{
    XSTATUS status = XSTATUS_ERROR;
    SYSTEM_STATUS sstatus  = DP_API_STATUS_NOT_OK;
    DP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    UBYTE filter_str[SQL_QUERY_SIZE_512] = {0};
    ULONG query_length = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "FindNumberOfActiveTranscodeSignupsPerSignup", "Entry"));

    *count = 0;
    content_request.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
    req_res.request = &content_request;
    req_res.result = &content_result;
    req_res.request->filter_str = filter_str;

    query_length += sprintf((char *)filter_str," %s = %lu ",
        (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP, EMD_TRANS_SIGNUP_PROP_SRC_ID),source_signup_id);

    AppendActiveTranscodeSignupCheck(filter_str,&query_length);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "sql_query %s ",filter_str));
    sstatus = DBP_GetContentCountEx(&req_res);

    status = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);

    if(XSTATUS_OK == status)
    {
        *count = content_result.total_available_results;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindNumberOfActiveTranscodeSignupsPerSignup", "count = %lu , status = %d",*count, status));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindNumberOfActiveTranscodeSignupsPerSignup", "Exit"));
    return status;
}

static XSTATUS FindNumberOfActiveTranscodeSignups(ULONG *count)
{
    XSTATUS status = XSTATUS_ERROR;
    SYSTEM_STATUS sstatus  = DP_API_STATUS_NOT_OK;
    DP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    UBYTE filter_str[SQL_QUERY_SIZE_512] = {0};
    ULONG query_length = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "FindNumberOfActiveTranscodeSignups", "Entry"));

    *count = 0;
    content_request.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
    req_res.request = &content_request;
    req_res.result = &content_result;
    req_res.request->filter_str = filter_str;

    query_length += sprintf((char *)filter_str," %s != 0 ",
        (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP, EMD_TRANS_SIGNUP_PROP_TRANS_ID));

    AppendActiveTranscodeSignupCheck(filter_str,&query_length);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindNumberOfActiveTranscodeSignups", "sql_query %s ",filter_str));
    sstatus = DBP_GetContentCountEx(&req_res);

    status = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);

    if(XSTATUS_OK == status)
    {
        *count = content_result.total_available_results;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindNumberOfActiveTranscodeSignups", "count = %lu , status = %d",*count, status));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindNumberOfActiveTranscodeSignups", "Exit"));
    return status;
}

static XSTATUS CreateQueryToCheckDuplicateTranscodeSignup( _in_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_event_prop,
                                _out_ UBYTE *sql_query)
{
    XSTATUS status = XSTATUS_ERROR;
    ULONG query_len = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "CreateQueryToCheckDuplicateTranscodeSignup", "Entry"));

    do
    {

        if(transcode_event_prop->source_id)
        {
            query_len += sprintf((char *)(sql_query + query_len), "%s = %ld ",
                    (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP,EMD_TRANS_SIGNUP_PROP_SRC_ID),
                    transcode_event_prop->source_id);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CreateQueryToCheckDuplicateTranscodeSignup :",
                "PVRQUERY_GetContentPropValue: Invalid params Source Id"));
            status = XSTATUS_PARAM_ERROR;
            break;
        }

        if(transcode_event_prop->profile_id)
        {
            query_len += sprintf((char *)(sql_query + query_len), "AND %s = %ld ",
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP,EMD_TRANS_SIGNUP_PROP_TRANSCODE_PROFILES),
                transcode_event_prop->profile_id);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CreateQueryToCheckDuplicateTranscodeSignup :",
                "PVRQUERY_GetContentPropValue: Invalid params profile Id"));
            status = XSTATUS_PARAM_ERROR;
            break;
        }

        if(transcode_event_prop->audio_lang[0][0] == '\0')
        {
            query_len += sprintf((char *)(sql_query + query_len),"AND %s IS NULL ",
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP,EMD_TRANS_SIGNUP_PROP_AUDIO_LANGUAGE));
        }
        else
        {
            query_len += sprintf((char *)(sql_query + query_len),"AND %s LIKE \'%s\' ",
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP,EMD_TRANS_SIGNUP_PROP_AUDIO_LANGUAGE),
                transcode_event_prop->audio_lang[0]);
        }

        if(transcode_event_prop->subt_lang[0][0] == '\0')
        {
            query_len += sprintf((char *)(sql_query + query_len),"AND %s IS NULL ",
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP,EMD_TRANS_SIGNUP_PROP_SUBTITLE_LANGUAGE));
        }
        else
        {
            query_len += sprintf((char *)(sql_query + query_len),"AND %s LIKE \'%s\' ",
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANS_SIGNUP,EMD_TRANS_SIGNUP_PROP_SUBTITLE_LANGUAGE),
                transcode_event_prop->subt_lang[0]);
        }

        status = XSTATUS_OK;

    }while(FALSE);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CreateQueryToCheckDuplicateTranscodeSignup",
        "sql_query %s , status %d",sql_query,status));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CreateQueryToCheckDuplicateTranscodeSignup", "Exit"));
    return status;
}

static XSTATUS CheckForDuplicateTranscodeSignup( _in_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_event_prop,
                                                 _out_ ULONG *trans_signup_id)
{
    XSTATUS status = XSTATUS_ERROR;
    SYSTEM_STATUS sstatus  = DP_API_STATUS_NOT_OK;
    DP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    UBYTE filter_str[SQL_QUERY_SIZE_512] = {0};
    ULONG                       transcode_signup_id = DBP_INVALID_PROGRAM_ID;
    DBP_SERIES_TRANSCODE_FLAGS  transcode_signup_flags = DBP_SERIES_TRANSCODE_FLAGS_MAX;
    EMD_PLANNER_PROP            pvr_property_id[] = {
                                                        EMD_TRANS_SIGNUP_PROP_TRANS_ID,
                                                        EMD_TRANS_SIGNUP_PROP_FLAGS
                                                    };
    DP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[] = {
                                                        INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                        INITIALIZE_DBP_CONTENT_RES_PROP_VALUE
                                                    };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "CheckForDuplicateTranscodeSignup", "Entry"));

    *trans_signup_id = DBP_INVALID_PROGRAM_ID;

    status = CreateQueryToCheckDuplicateTranscodeSignup(transcode_event_prop,filter_str);
    if(status == XSTATUS_OK)
    {

        content_request.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id[0];
        content_request.num_of_req_results = 1U;
        content_request.filter_str = filter_str;
        content_result.content_res_props = &ppvr_result_prop[0];

        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,&transcode_signup_id,content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,(ULONG *)&transcode_signup_flags,content_request.content_req_prop.num_props);

        /* Verify if Transcode profile combinations exists in Trans SignUp Db */
        if (DP_API_STATUS_OK != (sstatus = DBP_GetContent(&content_request,&content_result)))
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckForDuplicateTranscodeSignup :",
                  "DBP_GetContent failed"));

            status = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);
        }


        if ((XSTATUS_OK == status) && (transcode_signup_id != DBP_INVALID_PROGRAM_ID))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckForDuplicateTranscodeSignup :",
            "transcode_signup_id = %ld,transcode_signup_flags = %d",transcode_signup_id,transcode_signup_flags));

            if((transcode_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE) ||
                            (transcode_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL))
            {
                *trans_signup_id = transcode_signup_id;
                status = XSTATUS_OK;
            }
            else
            {
                status = XCATALOG_WARN_PROGRAM_ALREADY_EXIST;
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckForDuplicateTranscodeSignup :",
                      "DBP_GetContent: Transcode profile exists "));
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckForDuplicateTranscodeSignup :", "status = %d",status));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CheckForDuplicateTranscodeSignup :", "Exit"));
    return status;
}

static XSTATUS CheckIfSeriesTranscodePermitted( _in_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_event_prop,
                                                _out_ ULONG *trans_signup_id)

{
    XSTATUS status = XSTATUS_OK;
    ULONG   trans_signup_count = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "CheckIfSeriesTranscodePermitted", "Entry"));
    if (NULL == transcode_event_prop)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckIfSeriesTranscodePermitted :",
                 "CheckIfSeriesTranscodePermitted: Invalid params"));
        status = XSTATUS_PARAM_ERROR;
    }

    /* Step 1: Check if maximum number of transcode signups has reached */
    if(status == XSTATUS_OK)
    {
        status = FindNumberOfActiveTranscodeSignups(&trans_signup_count);
        if(trans_signup_count >=
            EPGE_MAX_NUM_COLLECTION_TRANSCODE_SIGNUPS)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "CheckIfSeriesTranscodePermitted :",
                 "Maximum transcode signups reached for source signup [%lu] ",transcode_event_prop->source_id));
            status = XCATALOG_ERR_DB_FULL;
        }
    }

    /* Step 2: Check if maximum transcode signups has reached for the given source signup */
    if(status == XSTATUS_OK)
    {
        trans_signup_count = 0;
        status = FindNumberOfActiveTranscodeSignupsPerSignup(transcode_event_prop->source_id,&trans_signup_count);
        if(trans_signup_count >=
            EPGE_MAX_NUM_COLLECTION_SERIES_TRANSCODE_PER_SIGNUP)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "CheckIfSeriesTranscodePermitted :",
                 "Maximum transcode signups reached for source signup [%lu] ",transcode_event_prop->source_id));
            status = XCATALOG_ERR_DB_FULL;
        }
    }

     /* Step 3: check if transcode signup already exists for requested profile, audio and subtitle */
    if(status == XSTATUS_OK)
    {
        status = CheckForDuplicateTranscodeSignup(transcode_event_prop,trans_signup_id);
        if (XSTATUS_OK != status)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckIfSeriesTranscodePermitted :",
                  "CheckForDuplicateTranscodeSignup returned status %d",status));
        }
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CheckIfSeriesTranscodePermitted", "Exit"));
    return status;
}

#endif

XSTATUS LPS_API_DeleteTranscodeEvent(_in_ LOCATOR *event_locator,
            _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option,
            _in_ ULONG transcode_id)
{
    XSTATUS                 xstatus             = XSTATUS_OK;
    SYSTEM_STATUS          sstatus = DP_API_STATUS_NOT_OK;
    DP_CONTENT_PROPERTY content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DP_CONTENT_REQUEST req  = INITIALIZE_DBP_CONTENT_REQUEST;

    if ( (event_locator == NULL) || (cancel_option == XTV_TRANSCODE_EVENT_DELETE_OPTION_NONE) )
    {
        return XSTATUS_PARAM_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_DeleteTranscodeEvent", "Entry"));
    LPS_MUTEX_LOCK;

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    if ((cancel_option == XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED)
        || (cancel_option == XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE))
    {
        xstatus = LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags(transcode_id, cancel_option);
        if (xstatus == XSTATUS_OK)
        {
            req.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
            req.source = CATALOG_SOURCE_CATALOG;
            req.filter_content.content_property = &content_property[0];

            DBP_UPDATE_INT_CONTENT_PROP(req.filter_content.content_property,
                                        EMD_TRANS_SIGNUP_PROP_TRANS_ID, transcode_id,
                                        req.filter_content.num_of_properties);
        }
    }
    else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    {
        req.db_type = PVRDB_DB_TYPE_TRANSCODE;
        req.source = CATALOG_SOURCE_CATALOG | CATALOG_SOURCE_PLANNER;
        req.filter_content.content_property = &content_property[0];

        DBP_UPDATE_INT_CONTENT_PROP(req.filter_content.content_property,
                                    EMD_TRANSCODE_PROP_TRANSCODEID, transcode_id,
                                    req.filter_content.num_of_properties);
    }

    if (xstatus == XSTATUS_OK)
    {
        sstatus = DBP_DeleteContentEx(&req);
        xstatus = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);
    }
    LPS_MUTEX_UNLOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_DeleteTranscodeEvent: ",
        "sstatus[%d] xstatus[%d]", sstatus, xstatus));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_DeleteTranscodeEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetSideloadState(_in_ LOCATOR *event_locator, _in_ UBYTE type,
        _out_ USHORT *sideload_state)
{
    XSTATUS             xstatus             = XSTATUS_ERROR ;
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL ;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL ;
    F_XBOOKING_TYPE     xbooking_type       = F_XBOOKING_TYPE_UNDEF;
    LPS_TRANSCODE_STATE transcode_status    = LPS_TRANSCODE_STATE_NONE;
    LPS_TRANSFER_STATE  transfer_state      = LPS_TRANSFER_STATE_NONE;

    if ((event_locator == NULL) || (sideload_state == NULL))
    {
        return XSTATUS_PARAM_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetSideloadState", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus  = LPSXCTLGSER_LockXTVCatalog(catalog_handle);

    xstatus |= LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);
    xstatus |= LPSXCTLGSER_GetXTVEventBookingTypeProperty(catalog_handle, program_handle, &xbooking_type);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventBookingTypeProperty:",
        "xbooking_type[%ld]", xbooking_type));


    if(xstatus == XSTATUS_OK)
    {
        if ((xbooking_type & F_XBOOKING_TYPE_TRANSCODE) == F_XBOOKING_TYPE_TRANSCODE )
        {
            if (type == TRANSCODE_STATE)
            {
                xstatus = LPSXCTLGSER_GetXTVEventTranscodeStatus(catalog_handle, program_handle,
                    &transcode_status);
                if(xstatus == XSTATUS_OK)
                {
                    *sideload_state = transcode_status;
                }
            }
            else if (type == TRANSFER_STATE)
            {
                xstatus = LPSXCTLGSER_GetXTVEventTransferStatus(catalog_handle, program_handle,
                    &transfer_state);
                if(xstatus == XSTATUS_OK)
                {
                    *sideload_state = transfer_state;
                }
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSXCTLGSER_GetXTVEventTranscodeStatus","sideload_state[%ld]",
                *sideload_state));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
            LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "LPS_API_GetSideloadState","xbooking_type[%ld]", xbooking_type));
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetSideloadState: ",
        "xstatus[%d]", xstatus));

    LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetSideloadState", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetTranscodedLocators(_in_ LOCATOR *source_event_locator,
    _out_ USHORT *no_of_locators, _out_ LOCATOR *transcoded_event_locator)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    USHORT          loop_index      = 0;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle_list[XCATALOG_MAX_TRANS_PROFILE_IDS] = {XPROGHANDLE_ILLEGAL};

    if ( (no_of_locators == NULL) ||
        (transcoded_event_locator == NULL) )
    {
        return XSTATUS_PARAM_ERROR;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetTranscodedLocators", "Entry"));

    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
    xstatus |= LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, source_event_locator,
        &program_handle);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetTranscodedLocators: ",
        "LPSXCTLGSER_GetXTVEventProgramHandler returns %d", xstatus));

    if (xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetTranscodedLocators(catalog_handle, program_handle,
            no_of_locators, prog_handle_list);

        if (xstatus == XSTATUS_OK)
        {
            for (loop_index = 0; loop_index < *no_of_locators; loop_index++)
            {
                LPSXCTLGSER_GetXTVEventLocator(catalog_handle,
                                                prog_handle_list[loop_index],
                                                &transcoded_event_locator[loop_index]);
            }
        }
    }
    LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetTranscodedLocators", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetTranscodeEventProperty(_in_ LOCATOR *event_locator,
            _out_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_property)
{
    XSTATUS             xstatus             = XSTATUS_ERROR ;
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL ;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL ;
    F_XBOOKING_TYPE     xbooking_type       = F_XBOOKING_TYPE_UNDEF;

    if ((event_locator == NULL) || (transcode_property == NULL))
    {
        return XSTATUS_PARAM_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetTranscodeEventProperty", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus  = LPSXCTLGSER_LockXTVCatalog(catalog_handle);

    xstatus |= LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus |= LPSXCTLGSER_GetXTVEventSourceProgramID(catalog_handle,
            program_handle, &transcode_property->source_id);

        xstatus |= LPSXCTLGSER_GetXtvTranscodeEventProfileId(catalog_handle,
            program_handle, &transcode_property->profile_id);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetTranscodeEventProperty: ",
        "xstatus[%d]", xstatus));

    LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetTranscodeEventProperty", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventTranscodeBookingStatus(_in_ LOCATOR* xtv_event_loc,
                                         _out_ XTRANSCODE_BOOKING_STATUS* transcode_booking_status)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventTranscodeBookingStatus", "Entry"));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventContentStatus", "Exit"));
    return xstatus;
}
#endif /* FEATURE_SYNC_AND_GO */

XSTATUS LPS_API_GetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator, _out_ LOCATOR *scheduler_locator)
{
    XSTATUS                     xstatus         = XSTATUS_ERROR;
    LOCATOR                     service_loc     = {0};
    EPG_SERVICE_INFO            serv_info       = {{0}};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventLocator", "Entry"));
    LPS_MUTEX_LOCK;

    if ((event_locator != NULL) && (scheduler_locator != NULL))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventLocator: ",
            "origin_type[%d]", event_locator->origin_type));

        xstatus = LPSDP_GetEventRefFromProgID(event_locator->loc.xtv_prog_id, &scheduler_locator->loc.evt_ref);

        if (XSTATUS_OK == xstatus)
        {
            scheduler_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;

            service_loc.loc.srv_ref.original_network_id =
                scheduler_locator->loc.evt_ref.original_network_id;
            service_loc.loc.srv_ref.transport_stream_id =
                scheduler_locator->loc.evt_ref.transport_stream_id;
            service_loc.loc.srv_ref.service_id =
                scheduler_locator->loc.evt_ref.service_id;

            /* Update event cache type and index from service information */
            if (OK == LPSSERVICE_GetEPGServiceInfoFromServiceLocator(
                        &service_loc, &serv_info))
            {
                scheduler_locator->extra_info.cache_info =
                                serv_info.serv_locator.extra_info.cache_info;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventLocator: ",
        "xstatus[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventLocator", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventRecordTimeInfo(_in_ LOCATOR *event_locator,
                                          _out_ XTV_EVENT_RECORD_TIME_INFO *record_time_info)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                  catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                 program_handle          = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventRecordTimeInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if ((event_locator != NULL) && (record_time_info != NULL))
    {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordTimeInfo: ",
            "origin_type[%d]", event_locator->origin_type));
             catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
             xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                                        event_locator, &program_handle);
         if (xstatus == XSTATUS_OK)
         {
             xstatus = LPSXCTLGSER_GetXTVEventRecordStartTime(catalog_handle, program_handle,
                                                 &(record_time_info->xtv_event_record_start_time));
             xstatus |= LPSXCTLGSER_GetXTVEventRecordDuration(catalog_handle, program_handle,
                                                 &(record_time_info->xtv_event_record_duration));
         }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordTimeInfo: ",
        " xstatus[%d] start_Time[%u] duration[%u]",
        xstatus,
        record_time_info->xtv_event_record_start_time,
        record_time_info->xtv_event_record_duration));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordTimeInfo", "Exit"));
    return xstatus;
}

/* Get start time of an event */
XSTATUS LPS_API_GetXTVEventStartTimeInfo(
                                          _in_ LOCATOR *event_locator,
                                          _out_ ULONG *event_start_time)
{
    XSTATUS     xstatus        = XSTATUS_ERROR;
    XCATHANDLE  catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_GetXTVEventStartTimeInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if ((event_locator != NULL) && (event_start_time != NULL))
    {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                "LPS_API_GetXTVEventStartTimeInfo: ",
                                "origin_type[%d]", event_locator->origin_type));
         catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
         xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                                event_locator, &program_handle);
         if (xstatus == XSTATUS_OK)
         {
            xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle,
                                                program_handle, event_start_time);
         }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
          "LPS_API_GetXTVEventStartTimeInfo: status[%d] start_Time[%u]\n ",
          xstatus, *event_start_time));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                                   "LPS_API_GetXTVEventStartTimeInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_IsEventBooked(_in_ LOCATOR *dvb_event_locator, _in_ ULONG eventStartTime,
_out_ XTV_BOOKING_TYPE *booking_type)
{
    SYSTEM_STATUS          sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY   pvr_res_content[] = {
                                                 {EMD_PLANNER_PROP_BOOKING_TYPE},
                                                 {EMD_PLANNER_PROP_STRATEGY_REMIND},
                                                 {EMD_PLANNER_PROP_STRATEGY_RECORD},
                                                 {EMD_PLANNER_PROP_IS_MANUAL_RECORD},
                                                 {EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT},
                                                 {EMD_PLANNER_PROP_IS_AUTO_TUNE},
                                                 {EMD_PLANNER_PROP_RECORD_BOOKING_STATUS},
                                                 {EMD_PLANNER_PROP_CONTENT_STATUS},
                                                 {EMD_PLANNER_PROP_XTV_EVENT_STATUS}
                                            };
    DBP_CONTENT_ELEMENT     filter      = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_property[5] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     result  = INITIALIZE_DBP_CONTENT_ELEMENT;
    LPS_BOOKABLE_EVENT_INFO sch_event_info    = {{0}};
    UBYTE                   event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]  = {0};
    NDS_TIME                evt_time          = {0};
    STATUS                  status = OK;
    BOOLEAN                 is_event_booked = FALSE;
    XRECORD_BOOKING_STATUS  rec_booking_status = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XCONTENT_STATUS         content_status = E_XCONTENT_STATUS_ILLEGAL;
    XEVENT_STATUS           xtv_event_status = E_XEVENT_STAT_ILLEGAL;
#ifdef FEATURE_IP_PDL
    IP_EVENT_LOC            ip_locator = {0};
    ULONG                   program_id_list[XCATALOG_MAX_SAME_REF_ITEMS] = {DBP_INVALID_PROGRAM_ID};
    ULONG                   num_items_found = XCATALOG_MAX_SAME_REF_ITEMS;
#endif

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsEventBooked", "Entry"));

    do
    {
        if ((NULL == dvb_event_locator) || (NULL == booking_type))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
                "returning with NULL_PARAMETER"));
            break;
        }

        *booking_type = XTV_BOOKING_TYPE_UNKNOWN;
        result.num_of_properties = sizeof(pvr_res_content)/sizeof(DBP_CONTENT_PROPERTY);
        result.content_property =  &pvr_res_content[0];

        /* Initialize the filter properties */
        filter.content_property = &ppvr_property[0];

        if (dvb_event_locator->loc_type == LOCATOR_TYPE_IP_EVENT)
        {
#ifndef FEATURE_IP_PDL
            return XSTATUS_ERROR;
#else /* FEATURE_IP_PDL */
            ip_locator = dvb_event_locator->loc.ip_evt_loc;
            sstatus = LPSDP_FindAllRefEventsByIpProgramLoc(&ip_locator,
                            &num_items_found, &program_id_list[0]);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
                "sstatus[0x%x] num_items_found[%d], program_id_list[0]=[0x%x]",
                sstatus, num_items_found, program_id_list[0]));

            if((sstatus == DP_API_STATUS_OK)
                && (num_items_found > 0))
            {
                is_event_booked = TRUE;
                DBP_UPDATE_INT_CONTENT_PROP(filter.content_property,
                                            EMD_PLANNER_PROP_PROGRAMID,
                                            program_id_list[0],
                                            filter.num_of_properties);

                sstatus =
                    PVRDB_Prepared_Stmt_Execute(PVRDB_DB_TYPE_PLANNER,
                                                PVRDB_SQL_PREPARE_STMT_GET_CONTENT,
                                                &filter,
                                                &result);
            }
#endif /* FEATURE_IP_PDL */
        }
        else
        {
            if (eventStartTime == 0)
            {
                /* Need to fetch the event start time */
                sch_event_info.evt_grid_item.event_name = event_title;
                status = LPSDVBEIM_GetEventInfo(dvb_event_locator, &sch_event_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
                if (status == OK)
                {
                    evt_time.mutc = sch_event_info.evt_grid_item.event_start_time;
                    evt_time.mjd  = sch_event_info.evt_grid_item.event_start_day;
                    APINdsTimeToAnsiTimeType(&evt_time, &eventStartTime);
                }
                else
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
                        "LPSDVBEIM_GetEventInfo() returned status: 0x%x",
                        status));
                    break;
                }
            }

            DBP_UPDATE_PRIV_CONTENT_PROP(filter.content_property,
                        EMD_PLANNER_PROP_EVENT_REF, &dvb_event_locator->loc.evt_ref, sizeof(DVB_EVENT_REF),
                        filter.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(filter.content_property,
                        EMD_PLANNER_PROP_EVENT_START_TIME, eventStartTime,
                        filter.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(filter.content_property,
                        EMD_PLANNER_PROP_TEMP_BOOKED, FALSE,
                        filter.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(filter.content_property,
                        EMD_PLANNER_PROP_IS_SHOW, TRUE,
                        filter.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(filter.content_property,
                        EMD_PLANNER_PROP_IS_DELETED, FALSE,
                        filter.num_of_properties);

            sstatus =
                PVRDB_Prepared_Stmt_Execute(PVRDB_DB_TYPE_PLANNER,
                                            PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_EVENT_REF_START_TIME,
                                            &filter,
                                            &result);

            if (SYSTEM_STATUS_IS_OK(sstatus))
            {
                rec_booking_status = pvr_res_content[6].property_value.integer_value;
                content_status = pvr_res_content[7].property_value.integer_value;
                xtv_event_status = pvr_res_content[8].property_value.integer_value;

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
                                    "rec_booking_status[0x%x] content_status[0x%x] xtv_event_status[0x%x]",
                                    rec_booking_status, content_status, xtv_event_status));

                /* Booked, current recording (in progress or ending) will be considered as booked events. */
                if ((E_XRECORD_BOOKING_STATUS_TO_RECORD == rec_booking_status) ||
                    (E_XRECORD_BOOKING_STATUS_STARTING_RECORD == rec_booking_status) ||
                    (E_XRECORD_BOOKING_STATUS_ENDING_RECORD == rec_booking_status) ||
                    ((E_XRECORD_BOOKING_STATUS_RECORDING == rec_booking_status) &&
                     (E_XCONTENT_STATUS_ALL == content_status)) ||
                    ((E_XRECORD_BOOKING_STATUS_RECORDING == rec_booking_status) &&
                     (E_XCONTENT_STATUS_PARTIAL == content_status)) ||
                    (E_XEVENT_STAT_REMIND == xtv_event_status) ||
                    (E_XEVENT_STAT_REMINDED == xtv_event_status) ||
                    (E_XEVENT_REMIND_STAT_FAILED == xtv_event_status) ||
                    (E_XEVENT_AUTOTUNE_STAT_TO_AUTOTUNE == xtv_event_status) ||
                    (E_XEVENT_AUTOTUNE_STAT_REMINDED == xtv_event_status) ||
                    (E_XEVENT_AUTOTUNE_STAT_AUTOTUNED == xtv_event_status) ||
                    (E_XEVENT_AUTOTUNE_STAT_FAILED == xtv_event_status))
                {
                    is_event_booked = TRUE;
                }
            }
        }

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
                "status[0x%x] sstatus[0x%x] cannot proceed further",
                status, sstatus));
            break;
        }

        if (FALSE == is_event_booked)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
                                    "Event is not booked"));
            break;
        }

        *booking_type = LPS_API_UTIL_GetXTVEventBookingTypeFromParams(
                                                pvr_res_content[0].property_value.integer_value,
                                                pvr_res_content[1].property_value.integer_value,
                                                pvr_res_content[2].property_value.integer_value,
                                                pvr_res_content[3].property_value.integer_value,
                                                pvr_res_content[4].property_value.integer_value,
                                                pvr_res_content[5].property_value.integer_value);
    } while (FALSE);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
        "sstatus[%ld] xbooktype[%ld] booktype[%ld] is_rem[%ld] is_rec[%ld] is_man[%ld] is_dl[%ld] is_auto_tune[%ld]\n",
                        sstatus, *booking_type,
                        pvr_res_content[0].property_value.integer_value,
                        pvr_res_content[1].property_value.integer_value,
                        pvr_res_content[2].property_value.integer_value,
                        pvr_res_content[3].property_value.integer_value,
                        pvr_res_content[4].property_value.integer_value,
                        pvr_res_content[5].property_value.integer_value));

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

STATUS LPS_API_RecoverNvramCardSlotPPVData(void)
{
    STATUS card_slot_status                     = XSTATUS_ERROR;
    STATUS xstatus                              = XSTATUS_ERROR;
    USHORT ppv_card_slot_index                  = 0;
    USHORT max_card_ppv_slot                    = EPGE_NV_NUM_CARD_PPV_SLOT;
    NVRAM_CARD_SLOT_PPVDATA card_ppv_data   = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_RecoverNvramCardSlotPPVData", "Entry"));
    LPS_MUTEX_LOCK;

    for(ppv_card_slot_index = 0; ppv_card_slot_index < max_card_ppv_slot ;ppv_card_slot_index++)
    {
        card_slot_status = STORAGE_API_GetCardPPVData(&card_ppv_data,ppv_card_slot_index);
        if((card_slot_status == NSTATUS_ERROR_CSUM) || (card_slot_status == NSTATUS_ERROR_EMPTY))
        {
            InitializeCardSlotPPVDataToDefault(&card_ppv_data);
            card_slot_status = STORAGE_API_PutCardPPVData(&card_ppv_data,ppv_card_slot_index);
            xstatus = XSTATUS_OK;
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_RecoverNvramCardSlotPPVData", "Exit"));

    return xstatus;
}

STATUS LPS_API_RecoverNvramBookedProgramHistory(void)
{
    STATUS bookedstatus                                 = XSTATUS_ERROR;
    STATUS xstatus                                      = XSTATUS_ERROR;
    USHORT booked_program_index                         = 0;
    USHORT max_history_booking                          = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
    LOCATOR dvb_event_locator                           = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY booked_program_history = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_RecoverNvramBookedProgramHistory", "Entry"));
    LPS_MUTEX_LOCK;

    for(booked_program_index = FIRST_NVRAM_PPV_SLOT;
        (booked_program_index - FIRST_NVRAM_PPV_SLOT) < max_history_booking;
        booked_program_index++)
    {
        bookedstatus = STORAGE_API_GetBookedProgramHistory(&booked_program_history,
                        booked_program_index);

        if((bookedstatus == NSTATUS_ERROR_CSUM) || (bookedstatus == NSTATUS_ERROR_EMPTY))
        {
            InitializeBookedProgramHistoryDataToDefault(&booked_program_history);
            bookedstatus = STORAGE_API_PutBookedProgramHistory(&booked_program_history,
                            booked_program_index, &(dvb_event_locator.loc.evt_ref));
            xstatus = XSTATUS_OK;
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_RecoverNvramBookedProgramHistory", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetXTVEventReviewBufferBookingInfo(_in_ LOCATOR *event_locator,
    _out_ XULONG *rb_bevent_booking_info)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferBookingInfo", "Entry"));

    /* This is called from xtveim.c function, but no caller to XTVEIM function.
     * Hence this function is stubbed.
     */
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferBookingInfo: ",
        "Stubbing this function as no caller for this function"));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferBookingInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_UnlinkBookingFromSeries(_in_ LOCATOR *xtv_locator)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSIGNUP_HANDLE xsignup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XSTATUS xstatus = XSTATUS_ERROR;

    if(NULL == xtv_locator)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UnlinkBookingFromSeries: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferBookingInfo", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator, &program_handle);

    LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, (XULONG *)&booking_type);

    if (XTV_BOOKING_TYPE_SERIES == booking_type)
    {
        /* Assigning Invalid signup handle in XTV event catalogue record */
        xstatus = LPSXCTLGSER_SetXTVEventSignupHandle(catalog_handle,
            program_handle, &xsignup_handle);

        xstatus |= LPSDP_SetXTVEventBookingType(xtv_locator->loc.xtv_prog_id, XTV_BOOKING_TYPE_SCHEDULE_RECORD);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferBookingInfo", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventRecordStartTimeOffset(_in_ LOCATOR *event_locator,
    _out_ XLONG *record_offset)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP    pvr_prop_list = EMD_PLANNER_PROP_EIT_START_OFFSET;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventRecordStartTimeOffset", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != event_locator) && (NULL != record_offset))
    {
        xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                                             (ULONG *)&pvr_prop_list,
                                             (ULONG *)record_offset,
                                             1);
        if(XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordStartTimeOffset: ",
                     "xtv_prog_id[%u] record_offset[%u]", event_locator->loc.xtv_prog_id, *record_offset));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_GetXTVEventRecordStartTimeOffset",
                     "LPS_API_DPGetCacheProperty() failed, xstatus[%d], xtv_prog_id[%u]",
                     xstatus, event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordStartTimeOffset", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventRecordEndTimeOffset(_in_ LOCATOR *event_locator,
    _out_ XLONG *record_offset)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP    pvr_prop_list = EMD_PLANNER_PROP_EIT_END_OFFSET;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != event_locator) && (NULL != record_offset))
    {
        xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                                             (ULONG *)&pvr_prop_list,
                                             (ULONG *)record_offset,
                                             1);
        if(XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset: ",
                     "xtv_prog_id[%u] record_offset[%u]", event_locator->loc.xtv_prog_id, *record_offset));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset",
                     "LPS_API_DPGetCacheProperty() failed, xstatus[%d], xtv_prog_id[%u]",
                     xstatus, event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventReviewBufferRecordInfo(_in_ LOCATOR *event_locator, _out_ XBOOL *rb_event)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG is_rb_event = 0;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_IS_REVIEW_BUFFER;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferRecordInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(event_locator != NULL && rb_event != NULL)
    {
        xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, &is_rb_event, 1);

        if(xstatus == OK)
            *rb_event = (XBOOL)is_rb_event;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventReviewBufferRecordInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventServiceChannelNumber(_in_ LOCATOR *event_locator,
    _out_ SERVICE_CHANNEL_NUM * channel_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG channel_num = 0;

    if ((NULL != event_locator) && (NULL != channel_number))
    {
        xstatus = LPSDP_GetPropertyUpdatingEPGEventProp(event_locator,
                                                        EMD_PLANNER_PROP_CHANNEL_NUMBER,
                                                        &channel_num);

        if (XSTATUS_OK == xstatus)
        {
            *channel_number = (SERVICE_CHANNEL_NUM)channel_num;
        }
    }
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventContentType(_in_ LOCATOR *event_locator, _out_ UBYTE *content_type)
{
    PDL_EVENT_INFO pdl_info = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventContentType", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (content_type != NULL))
    {
        xstatus = LPSDP_GetPDLEventInfo(event_locator,
                                        &pdl_info);
        if(XSTATUS_OK == xstatus)
        {
            *content_type = pdl_info.content_type;
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventContentType: ",
                     "LPSDP_GetPDLEventInfo() failed, xstatus[%d] xtv_prog_id[%u]",
                     xstatus, event_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventContentType: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventContentType", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventDuration(_in_ LOCATOR *event_locator, _out_ XULONG *duration)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_DURATION;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventDuration", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != event_locator) && (NULL != duration))
    {
        xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, (ULONG *)duration, 1);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventDuration", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_UpdateEventOfferType(_in_ LOCATOR *event_locator, _in_ UBYTE offer_type)
{
    EMD_PLANNER_PROP prop       = {EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE};
    SYSTEM_STATUS    sstatus    = DP_API_STATUS_NOT_OK;
    ULONG temp_offer_type       = offer_type;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_UpdateEventOfferType", "Entry"));
    LPS_MUTEX_LOCK;
    if (DBP_INVALID_PROGRAM_ID != event_locator->loc.xtv_prog_id)
    {
        sstatus = LPS_API_DPSetNumberProperties(event_locator->loc.xtv_prog_id, (ULONG *)&prop,
                                                        &temp_offer_type, 1);
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_UpdateEventOfferType ", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

#ifdef FEATURE_HEP_BILL_ON_VIEW

/*API to get group id and purchase offer type of an asset/event*/
static XSTATUS GetXTVEventGroupOfferInfo(_in_ LOCATOR *event_locator, _out_ UBYTE *group_id, _out_ UBYTE *offer_type)
{
    SYSTEM_STATUS               sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[1]    = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[2] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP            pvr_prop_list[]     = {
                                                        EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE,
                                                        EMD_PLANNER_PROP_PDL_GROUP_ID,
                                                      };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetXTVEventGroupOfferInfo", "Entry"));
    LPS_MUTEX_LOCK;
    if ((DBP_INVALID_PROGRAM_ID != event_locator->loc.xtv_prog_id) && (NULL != group_id)
            &&(NULL != offer_type))
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            event_locator->loc.xtv_prog_id, content_request.filter_content.num_of_properties);

        /* Assign properties memory */
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, offer_type,
            content_request.content_req_prop.num_props);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop, group_id,
            EPGE_MAX_LOCATOR_URI_LENGTH, content_request.content_req_prop.num_props);

        content_result.content_res_props = &ppvr_result_prop[0];
        content_request.num_of_req_results = 1; /* one record */

        sstatus = DBP_GetContent(&content_request, &content_result);

    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetXTVEventGroupOfferInfo ", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

#ifdef FEATURE_ENABLE_GROUP_HISTORY

/*API to update rental expiry date for assets purchased with group offer*/
static STATUS UpdateRentalExpiryInNVRAM(_in_ LOCATOR *event_locator, _in_ XULONG rental_expiry_date)
{
    XSTATUS                             xstatus                                 = XSTATUS_ERROR;
    UBYTE                               offer_type                              = 0;
    UBYTE                               group_id[EPGE_MAX_LOCATOR_URI_LENGTH]   = {0};
    UBYTE                               *nvram_group_id                         = NULL;
    STATUS                              status                                  = ERROR;
    BOOLEAN                             is_nvram_slot_index_found               = FALSE;
    USHORT                              nvram_slot_for_update                   = 0;
    BOOLEAN                             is_equal                                = FALSE;
    USHORT                              loop_index                              = 0;
    USHORT                              max_allowed_ppv_booking                 = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    NVRAM_CARD_SLOT_PPVDATA             card_data                               = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY        booked_prog                             = {0};
    NVRAM_UNIFIED_CONTENT_IDENTIFIER    nv_content_id                           = {0};

    if((event_locator != NULL) && (rental_expiry_date != 0))
    {
        xstatus = GetXTVEventGroupOfferInfo(event_locator, group_id, &offer_type);
        if (xstatus == XSTATUS_OK)
        {
            if ((group_id[0] != '\0') && (E_XPURCHASED_OFFER_TYPE_TVOD_GROUP == offer_type))
            {
                /*Find the nvram slot number having asset with content identifier having corresponding input group id*/
                for (loop_index = FIRST_NVRAM_PPV_SLOT; (loop_index - FIRST_NVRAM_PPV_SLOT) < max_allowed_ppv_booking; loop_index++)
                {
                    if ((STORAGE_API_GetCardPPVData(&card_data, (loop_index - FIRST_NVRAM_PPV_SLOT)) == OK) &&
                                                        (STORAGE_API_GetBookedProgramHistory(&booked_prog, loop_index)==OK))
                    {
                        if (booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP)
                        {
                            /* Since Locator type is Group Content, fetch the content identifier from NVRAM */
                            if (STORAGE_API_GetUnifiedContentIdentifier(&nv_content_id, (loop_index - FIRST_NVRAM_PPV_SLOT)) == OK)
                            {
                                nvram_group_id = (UBYTE *)strtok((char *)nv_content_id.content_identifier, (const char *)"~");
                                nvram_group_id = (UBYTE *)strtok(NULL, (const char *)"~");
                                if (NULL != nvram_group_id)
                                {
                                    status = APIStrCmp(group_id, nvram_group_id, &is_equal);
                                    if (OK == status && TRUE == is_equal)
                                    {
                                        is_nvram_slot_index_found = TRUE;
                                        nvram_slot_for_update = loop_index;
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                                                            "Error in fetching content identifier from NVRAM"));
                            }
                        }
                        else
                        {
                            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                                                        "Content type is not PPV_HISTORY_CONTENT_TYPE_GROUP"));
                        }
                    }
                }
                /*if nvram slot is found with proper group id, update the rental expiry date for that event/asset*/
                if(TRUE == is_nvram_slot_index_found)
                {
                    card_data.expiration_date = rental_expiry_date;
                    status = STORAGE_API_PutCardPPVData(&card_data,(nvram_slot_for_update - FIRST_NVRAM_PPV_SLOT));
                    if (status == OK)
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                                 "NVRAM slot updated successfully"));
                    }
                }
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                         "Either Individual asset or non TVOD asset"));
                status = OK;
            }
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                 "returning with NULL_PARAMETER"));
    }
    return status;
}
#endif

XSTATUS LPS_API_GetXTVEventRating(_in_ LOCATOR *event_locator, _out_ XUCHAR *rating)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    ULONG evt_rating = 0;

    if ((NULL != event_locator) && (NULL != rating))
    {
        xstatus = LPSDP_GetPropertyUpdatingEPGEventProp(event_locator,
                                                        EMD_PLANNER_PROP_PARENTAL_RATING,
                                                        &evt_rating);
        if (XSTATUS_OK == xstatus)
        {
            *rating = (XUCHAR)evt_rating;
        }
    }
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventIsHep(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_hep)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    ULONG is_hep_event = 0;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_IS_HEP_PURCHASED;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventIsHep", "Entry"));

    if ((NULL != event_locator) && (NULL != is_hep))
    {
        xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, &is_hep_event, 1);

        if (XSTATUS_OK == xstatus)
            *is_hep = (BOOLEAN)is_hep_event;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventIsHep", "Exit"));
    return xstatus;
}


XSTATUS LPS_API_SetXTVEventRentalExpiryDate(_in_ LOCATOR *event_locator,_in_ XULONG offer_id,_in_ XULONG rental_expiry_date)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;
    ULONG numItems = 0;
    ULONG cnt = 0;
    ULONG *pprogid      = NULL;
    ULONG prop_id_list[]                    = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE  *p_ppvr_result_prop = NULL;
    DBP_CONTENT_PROPERTY ppvr_property[3]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  result              = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_update_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    do
    {
        if ((NULL == event_locator) || (DBP_INVALID_PROGRAM_ID == event_locator->loc.xtv_prog_id))
        {
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Request properties to get programIDs for a particular offerID */
        req_res.request = &request;
        request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
        request.content_req_prop.prop_id_list = &prop_id_list[0];
        request.filter_content.content_property = &ppvr_property[0];

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_OFFER_ID,
            offer_id, request.filter_content.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_TEMP_BOOKED,
            FALSE, request.filter_content.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DELETED,
            FALSE, request.filter_content.num_of_properties);

        /* Response properties */
        req_res.result = &result;

        sstatus = DBP_GetContentCountEx(&req_res);
        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate ",
            ": DBP_GetContentCountEx returns error %u", sstatus));
            break;
        }

        numItems = result.total_available_results;

        if (numItems == 0)
        {
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        p_ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *) APIMalloc (
                                    sizeof (DBP_CONTENT_RES_PROP_VALUE) * numItems);
        if (p_ppvr_result_prop == NULL)
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate ",
                ": malloc returns error for p_ppvr_result_prop for numItems[%d]", numItems));
            break;
        }

        pprogid = (ULONG *) APIMalloc (sizeof (ULONG) * numItems);
        if (pprogid == NULL)
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate ",
                ": malloc returns error for pprogid for numItems[%d]", numItems));
            break;
        }

        request.num_of_req_results = numItems;

        for (cnt = 0; cnt < numItems; cnt++)
        {
            /* Initialize the result properties */
            p_ppvr_result_prop[cnt].integer_value = &pprogid[cnt];
        }

        result.content_res_props = &p_ppvr_result_prop[0];

        sstatus = DBP_GetContent(&request, &result);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate ",
                "sstatus[0x%x] num_of_results_filled[%d] total_available_results[%d]",
                sstatus, result.num_of_results_filled, result.total_available_results));
            break;
        }

        /* Initialize the filter properties */
        filter_content_element.content_property = &ppvr_update_property[0];

        /* Initialize/Link the set properties values */
        update_content_element.content_property = &update_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE,
            rental_expiry_date, update_content_element.num_of_properties);

        /* For EMD, createSession interface uses the program id */
        for (cnt = 0; cnt < numItems; cnt++)
        {
            filter_content_element.num_of_properties = 0;
            DBP_UPDATE_INT_CONTENT_PROP(ppvr_update_property,
                EMD_PLANNER_PROP_PROGRAMID, pprogid[cnt], filter_content_element.num_of_properties);

            sstatus = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate ", "sstatus[%u]", sstatus));
        }
#ifdef FEATURE_ENABLE_GROUP_HISTORY
        status = UpdateRentalExpiryInNVRAM(event_locator, rental_expiry_date);
        if (OK == status)
        {
            sstatus = DP_API_STATUS_OK;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate ",
                                        "updating rental expiry in NVRAM successfull"));
        }
#endif
    }while (FALSE);

    if (pprogid != NULL)
    {
        APIFree(pprogid);
        pprogid = NULL;
    }

    if (p_ppvr_result_prop != NULL)
    {
        APIFree(p_ppvr_result_prop);
        p_ppvr_result_prop = NULL;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate ", "Exit"));
    return(DP_DB_MapSystemStatusToXstatus(sstatus));
}

XSTATUS LPS_API_GetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    SYSTEM_STATUS               sstatus         = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop= INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    EMD_PLANNER_PROP            pvr_prop_list   =   EMD_PLANNER_PROP_VIEWED_REPORTED;
    XTV_EVENT_REPORTED_VIEWED_INFO view_report_enc = {0};
    ULONG dec_size = sizeof(XTV_EVENT_REPORTED_VIEWED_INFO);
    GCA_STATUS gstatus = GCA_INVALID_PARAMETERS;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventReportedViewedProperty", "Entry"));
    LPS_MUTEX_LOCK;

    if (DBP_INVALID_PROGRAM_ID != event_locator->loc.xtv_prog_id)
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_list;
        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            event_locator->loc.xtv_prog_id, content_request.filter_content.num_of_properties);

        content_result.content_res_props = &ppvr_result_prop;
        content_request.num_of_req_results = 1; /* one record */

        DBP_UPDATE_PRIV_CONTENT_RES_PROP(content_result.content_res_props, &view_report_enc,
            sizeof(XTV_EVENT_REPORTED_VIEWED_INFO), content_request.content_req_prop.num_props);

        sstatus = DBP_GetContent(&content_request, &content_result);

        if(SYSTEM_STATUS_IS_OK(sstatus))
        {
            /*Decrypt*/
            sstatus = DP_API_STATUS_NOT_OK;
            LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty: ",
                                    "calling MakeDataCryption sstatus = %u", 0));

            gstatus = MakeDataCryption(CASM_CRYPTO_OPERATION_TYPE_DECRYPT,
                                                      ((UBYTE*) &view_report_enc), sizeof(XTV_EVENT_REPORTED_VIEWED_INFO),
                                                      ((UBYTE*) reported_viewed), &dec_size);

            LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty: ",
                                    "completed MakeDataCryption sstatus = %u", gstatus));

            if(gstatus == GCA_OK)
            {
                sstatus = DP_API_STATUS_OK;
            }
        }
    }


    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventReportedViewedProperty", "Exit"));
    return DP_DB_MapSystemStatusToXstatus(sstatus);
}

XSTATUS LPS_API_SetXTVEventReportedViewedProperty(
                        _in_ LOCATOR *event_locator,
                     _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    SYSTEM_STATUS           sstatus                             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element              = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop                         = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT     update_content_element              = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_MIN_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    XTV_EVENT_REPORTED_VIEWED_INFO view_report_enc = {0};
    ULONG enc_size = 0;
    GCA_STATUS gstatus = GCA_INVALID_PARAMETERS;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != event_locator) && (NULL != reported_viewed))
    {
        filter_content_element.content_property = &filter_prop;
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property, EMD_PLANNER_PROP_PROGRAMID,
          event_locator->loc.xtv_prog_id, filter_content_element.num_of_properties);

        /* Link the properties */
        update_content_element.content_property = &update_prop[0];

        /* encrypt and assign */
        enc_size = sizeof(view_report_enc);
        gstatus = MakeDataCryption(CASM_CRYPTO_OPERATION_TYPE_ENCRYPT,
                                                  ((UBYTE*) reported_viewed), sizeof(XTV_EVENT_REPORTED_VIEWED_INFO),
                                                  ((UBYTE*) &view_report_enc), &enc_size);

        if(gstatus == GCA_OK)
        {
            DBP_UPDATE_PRIV_CONTENT_PROP(update_content_element.content_property,
                                     EMD_PLANNER_PROP_VIEWED_REPORTED,
                                     &view_report_enc,
                                     enc_size,
                                     update_content_element.num_of_properties);

            sstatus = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
            sstatus = DP_API_STATUS_OK;
        }

        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty: ",
            "sstatus = %u", sstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty", "Exit"));
    return DP_DB_MapSystemStatusToXstatus(sstatus);;
}
#endif /* FEATURE_HEP_BILL_ON_VIEW */

#ifdef FEATURE_MULTI_OFFER
XSTATUS LPS_API_GetMultiOfferMetaData(_in_ LOCATOR *event_locator, _out_ XDATA *property_data)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;

    if((NULL == event_locator) || (NULL == property_data))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetMultiOfferMetaData: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetMultiOfferMetaData", "Entry"));
    LPS_MUTEX_LOCK;
    xstatus = LPSXCTLGSER_GetMultiOfferMetaData(event_locator, property_data);
    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetMultiOfferMetaData", "Exit"));
    return xstatus;
}
#endif /* FEATURE_MULTI_OFFER */

XSTATUS LPS_API_BookReviewBufferEvent(_in_  LOCATOR *rb_event_loc,
                                      _in_  DVB_SERVICE_INFO *service_info,
                                      _out_ LOCATOR *xtv_booked_event_loc,
                                      _out_ XTV_BOOKING_STATUS *booking_state)
{
    DBP_CONTENT_ELEMENT         update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    ULONG                       program_id = DBP_INVALID_PROGRAM_ID;
    XSTATUS                     xstatus = XSTATUS_ERROR;
    XSTREAM_DEFINITION_TYPE     xservice_type = XSTREAM_DEFINITION_TYPE_UNDEF;
    ULONG                       sfrb_flag = (ULONG)XFALSE;
    ULONG                       is_review_buffer = (ULONG)XFALSE;
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;

    DBP_CONTENT_REQUEST         request                 = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          result                  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT  req_res                 = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  prop_val[BOOK_NO_OF_UPDATE_PROP]
                                                = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_PROPERTY        update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY        ppvr_property[] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG                       prop_id_list[]  = {
                                                    EMD_PLANNER_PROP_PROGRAMID,
                                                   EMD_PLANNER_PROP_IS_REVIEW_BUFFER,
                                                   EMD_PLANNER_PROP_SAVE_FROM_RB
                                                   };
    ULONG                       temp_prog_id = DBP_INVALID_PROGRAM_ID;
    UBYTE                       offset = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookReviewBufferEvent", "Entry"));
    LPS_MUTEX_LOCK;

    if( (rb_event_loc != NULL) && (xtv_booked_event_loc != NULL) &&
        (booking_state != NULL) && (service_info!=NULL))
    {
        program_id = rb_event_loc->loc.xtv_prog_id;

        /* Request properties */
        req_res.request = &request;
        request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
        request.content_req_prop.prop_id_list = &prop_id_list[0];
        request.filter_content.content_property = &ppvr_property[0];
        request.num_of_req_results = 1;

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            program_id, request.filter_content.num_of_properties);

        /* Responce properties */
        req_res.result = &result;
        result.content_res_props = &prop_val[0];
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &temp_prog_id, offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &is_review_buffer, offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &sfrb_flag, offset);

        status = DBP_GetContentPropertiesEx(&req_res);

        if ((DP_API_STATUS_OK == status) && (DBP_INVALID_PROGRAM_ID != temp_prog_id))
        {
            if (XFALSE == (XBOOL)sfrb_flag)
            {
                update_content_element.content_property = &update_prop[0];
                /* Use Review buffer property as identifier for Booking review buffer event. */
                DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                                            EMD_PLANNER_PROP_IS_REVIEW_BUFFER,
                                            is_review_buffer,
                                            update_content_element.num_of_properties);

                DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                                            EMD_PLANNER_PROP_BOOKING_TYPE,
                                            F_XBOOKING_TYPE_EXPLICIT,
                                            update_content_element.num_of_properties);
                /* Set service type, if radio service. */
                if((service_info->serv_type == SRVC_TYPE_DIGITAL_RADIO) ||
                   (service_info->serv_type == SRVC_TYPE_FM_RADIO))
                {
                    DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                        EMD_PLANNER_PROP_RADIO_SERVICE_TYPE, XTRUE,
                        update_content_element.num_of_properties);
                }
                else
                {
                    DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                        EMD_PLANNER_PROP_RADIO_SERVICE_TYPE, XFALSE,
                        update_content_element.num_of_properties);
                }
                /* To set the DVB service type value */
                DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                    EMD_PLANNER_PROP_SERVICE_TYPE, service_info->serv_type,
                    update_content_element.num_of_properties);

                LPSBOOK_GetXTVServiceResolutionTypeFromService(service_info, &xservice_type);

                DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                    EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE, (XULONG)xservice_type,
                    update_content_element.num_of_properties);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent: ",
                    "serviceType[%d] resolutionType[%d] status[%d]", service_info->serv_type,
                    xservice_type, xstatus));

                /*
                 * CQ636515 - Setting the catalog property if EPG properties are set
                 * need not check the return status of this API as it should not
                 * affect other functions
                 */
                DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                    EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED, XTRUE,
                    update_content_element.num_of_properties);

                if(!SYSTEM_STATUS_IS_OK(DBP_AddContent(&update_content_element, 1, &program_id)))
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent: ",
                        "Failed to add content"));
                }
                else
                {
                    xstatus = XSTATUS_OK;
                    /* Get prog id */
                    xtv_booked_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
                    xtv_booked_event_loc->loc.xtv_prog_id = program_id;
                }
            }
            else
            {
                *booking_state = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent: ",
                    "RB EVENT IS ALREADY BOOKED "));
            }
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetXTVEventFullyViewedStatus(_in_ LOCATOR *xtv_event_loc, _in_ XBOOL is_fully_viewed)
{
    EMD_PLANNER_PROP prop = {EMD_PLANNER_PROP_FULLY_VIEWED_FLAG};
    ULONG dp_is_fully_viewed = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != xtv_event_loc)
    {
        dp_is_fully_viewed = (ULONG)is_fully_viewed;
        xstatus = LPS_API_DPSetNumberProperties(xtv_event_loc->loc.xtv_prog_id,
                                                (ULONG *)&prop,
                                                &dp_is_fully_viewed,
                                                1);
        if(XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus: ",
                     "is_fully_viewed[%u] updated for xtv_prog_id[%u]",
                     is_fully_viewed, xtv_event_loc->loc.xtv_prog_id));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus",
                     "LPS_API_DPSetNumberProperties() failed, xstatus[%d] xtv_prog_id[%u]",
                     xstatus, xtv_event_loc->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetXTVEventViewedStatus(_in_ LOCATOR *xtv_event_loc,_in_ XBOOL is_viewed)
{
    EMD_PLANNER_PROP prop = {EMD_PLANNER_PROP_IS_VIEWED};
    ULONG dp_is_viewed = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != xtv_event_loc)
    {
        dp_is_viewed = (ULONG)is_viewed;
        xstatus = LPS_API_DPSetNumberProperties(xtv_event_loc->loc.xtv_prog_id,
                                                (ULONG *)&prop,
                                                &dp_is_viewed,
                                                1);
        if(XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus: ",
                     "is_viewed[%u] updated for xtv_prog_id[%u]",
                     is_viewed, xtv_event_loc->loc.xtv_prog_id));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus",
                     "LPS_API_DPSetNumberProperties() failed, xstatus[%d] xtv_prog_id[%u]",
                     xstatus, xtv_event_loc->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus: ",
                 "returning with NULL_PARAMETER"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus", "Exit"));
    return xstatus;
}

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS LPS_API_RecoverNvramBookedProgram(void)
{
   STATUS xstatus                      = XSTATUS_ERROR;
   STATUS bookedstatus                 = XSTATUS_ERROR;
   USHORT booked_program_index         = 0;
   NVRAM_BOOKED_PROGRAM booked_program = {0};

   LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_RecoverNvramBookedProgram", "Entry"));
   LPS_MUTEX_LOCK;

   for(booked_program_index = 0; booked_program_index< (UBYTE)EPGE_NV_NUM_ALLOWED_BOOKINGS;
        booked_program_index++)
   {
       bookedstatus = STORAGE_API_GetBookedProgram(&booked_program, booked_program_index);
       if((bookedstatus == NSTATUS_ERROR_CSUM) || (bookedstatus == NSTATUS_ERROR_EMPTY))
       {
           InitializeBookedProgramDataToDefault(&booked_program);
           bookedstatus = STORAGE_API_PutBookedProgram(&booked_program,booked_program_index);
           LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_RecoverNvramBookedProgram: ",
                "bookedstatus = %d \n",bookedstatus));
           xstatus = XSTATUS_OK;
       }
   }
   LPS_MUTEX_UNLOCK;

   LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_RecoverNvramBookedProgram", "Exit"));
   return xstatus;
}
#endif

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
XSTATUS LPS_API_GetXTVEventRMDPropsUpdatedValue (_in_ LOCATOR *event_locator,
    _out_ XULONG *are_rmd_props_updated)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventRMDPropsUpdatedValue", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventRMDPropsUpdatedValue(catalog_handle,program_handle,
            are_rmd_props_updated);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRMDPropsUpdatedValue", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVEventRMDPropsUpdatedValue (_in_ LOCATOR *event_locator,
    _in_ XULONG are_rmd_props_updated)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventRMDPropsUpdatedValue", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetXTVEventRMDPropsUpdatedValue(catalog_handle,program_handle,
                    are_rmd_props_updated);
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventRMDPropsUpdatedValue", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetEventImageData (_in_ LOCATOR *event_locator, _in_ DP_RMD_MEDIA *dp_media)
{
    SYSTEM_STATUS           sys_status                       = DP_API_STATUS_NOT_OK;
    XSTATUS                xstatus                 = XSTATUS_ERROR;
    ULONG                   prop_index                   = 0;
    XULONG                  data_desc_length                 = 0;
    XUCHAR*               media_data                   = NULL;
    ULONG                       str_len                             = 0;
    DBP_CONTENT_ELEMENT     filter_content_element           = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element           = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1]                   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[BOOK_MIN_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetEventImageData","Entry"));
    LPS_MUTEX_LOCK;
    if((NULL != event_locator) && (NULL != dp_media))
    {
        filter_content_element.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
          event_locator->loc.xtv_prog_id, filter_content_element.num_of_properties);

        /*calculate the total bytes of memory to be allocated to media buffer*/
        str_len = CaluclateSizeOfMediaList(dp_media);
        media_data= (XUCHAR *)APIMalloc(str_len);
        if(NULL != media_data)
        {
            memset(media_data, 0x00, str_len);
            /*Populate all instances of DP_MEDIA_LIST to media buffer*/
            PopulateMediaDataToMediaBuffer(dp_media,media_data);
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_MEDIA_INFO,media_data, str_len,prop_index);
        }
        /* Link the properties */
        update_content_element.content_property   = &update_prop[0];
        update_content_element.num_of_properties  = prop_index;
        /* Update the content with the list of properties */
        sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
    }
    else
    {
        sys_status = DP_API_STATUS_NOT_OK;
    }
    LPS_MUTEX_UNLOCK;
    if(NULL != media_data)
    {
        APIFree(media_data);
        media_data = NULL;
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetEventImageData", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sys_status);
}

STATUS LPS_API_SetTertiaryMetadata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_TERTIARY_METADATA* tertiary_data)
{
    SYSTEM_STATUS     sys_status                   = DP_API_STATUS_OK;
    STATUS                  status                           = ERROR;
    ULONG                   prop_index                   = 0;
    XUCHAR                *data_desc                      = NULL;
    XULONG                 data_desc_length             = 0;
    XULONG                  grp_hash_key                 = 0;
    XUCHAR                  * credit_data                   = NULL;
    DBP_CONTENT_ELEMENT     filter_content_element            = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element         = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1]                           = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetTertiaryMetadata", "Entry"));
    LPS_MUTEX_LOCK;
    if((tertiary_data != NULL) && (xtv_event_locator != NULL))
   {
        filter_content_element.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
          xtv_event_locator->loc.xtv_prog_id, filter_content_element.num_of_properties);

        if(tertiary_data->episode_number)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                EMD_PLANNER_PROP_EPISODE_NUMBER, tertiary_data->episode_number,prop_index);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                "Episode Number: [%d]",tertiary_data->episode_number));
        }
        if(tertiary_data->season_number)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                EMD_PLANNER_PROP_SEASON_NUMBER, tertiary_data->season_number,prop_index);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                "Season Number: [%d]",tertiary_data->season_number));
        }
        if(tertiary_data->audio_format)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                EMD_PLANNER_PROP_AUDIO_TYPE, tertiary_data->audio_format,prop_index);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                "Audio Format: [%d]",tertiary_data->audio_format));
         }
        if(tertiary_data->aspect_ratio)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                EMD_PLANNER_PROP_ASPECT_RATIO, tertiary_data->aspect_ratio,prop_index);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                "Aspect Ratio: [%d]",tertiary_data->aspect_ratio));
        }
        if(tertiary_data->year_of_release)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_YEAROFRELEASE, tertiary_data->year_of_release,prop_index);
        }
        if(tertiary_data->star_rating)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_STAR_RATING, tertiary_data->star_rating,prop_index);
        }
        if(tertiary_data->country_of_release != '\0')
        {
            data_desc = tertiary_data->country_of_release;
            APIStrLen(data_desc, (USHORT*)(&data_desc_length));
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_COUNTRYOFPRODUCTION,
                (UBYTE *)data_desc, (ULONG)data_desc_length, prop_index);
        }
        if (tertiary_data->dp_marketing_message[0] != '\0')
        {
            data_desc = tertiary_data->dp_marketing_message;
            APIStrLen(data_desc, (USHORT*)(&data_desc_length));
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_MARKETING_MSG,
                (UBYTE *)data_desc, (ULONG)data_desc_length, prop_index);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                "EventMarketingMsg: length: [%d] MarketingMsg: [%s]", data_desc_length, data_desc));
        }
        if (tertiary_data->dp_audio_lang_list.num_of_lang > 0)
        {
            data_desc_length = sizeof(DP_RMD_AUDIO_LANG_LIST);
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_AUDIO_LANGUAGE,
                &tertiary_data->dp_audio_lang_list,data_desc_length, prop_index);
        }
        if (tertiary_data->dp_subtitle_lang_list.num_of_lang > 0)
        {
            data_desc_length = sizeof(DP_RMD_SUBTITLE_LANG_LIST);
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SUBTITLE_LANGUAGE,
                &tertiary_data->dp_subtitle_lang_list,data_desc_length, prop_index);
        }
        if (tertiary_data->dp_critics_list.num_of_critics > 0)
        {
            data_desc_length = sizeof(DP_RMD_CRITIC_REVIEWS);
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CRITICS_REVIEW,
                    &tertiary_data->dp_critics_list, data_desc_length, prop_index);
        }
        if (tertiary_data->dp_credit_list.num_credits > 0)
        {
            ULONG str_len = 0;
            /*calculate the total bytes of memory to be allocated to credit buffer*/
            str_len = CaluclateSizeOfCreditList(&tertiary_data->dp_credit_list);
            credit_data = (XUCHAR *)APIMalloc(str_len);
            if(NULL != credit_data)
            {
                memset(credit_data, 0x00, str_len);
                /*Populate all instances of DP_CREDIT_LIST to credit buffer*/
                PopulateCreditDataToBuffer(&tertiary_data->dp_credit_list,credit_data);
                DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CREDIT,credit_data, str_len,prop_index);
            }
        }
        /* Link the properties */
        update_content_element.content_property   = &update_prop[0];
        update_content_element.num_of_properties  = prop_index;
        /* Update the content with the list of properties */
        sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
            "DBP_UpdateContent data update : status [%d]", sys_status));
    }
    else
    {
        sys_status = DP_API_STATUS_NOT_OK;
    }
    if( sys_status == DP_API_STATUS_OK )
    {
        status = OK;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
    "return : status [%d]", status));
    LPS_MUTEX_UNLOCK;
    if(NULL != credit_data)
    {
        APIFree(credit_data);
        credit_data = NULL;
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata", "Exit"));
    return status;
}

XSTATUS LPS_API_GetSeasonAndEpisodeNumber(_in_ LOCATOR *event_locator,
            _out_ ULONG *season_number, _out_ ULONG *episode_number)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber", "Entry"));

    /* This is called from xtveim.c function, but no caller to XTVEIM function.
     * Hence this function is stubbed.
     */
    xstatus = XSTATUS_OK;
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber: ",
        "Stubbing this function as no caller for this function"));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber", "Exit"));
    return xstatus;
}

XSTATUS LPSBOOK_GetEventImageData (_in_ LOCATOR *event_locator, _in_out_ DP_RMD_MEDIA_LIST* media_list)
{

    SYSTEM_STATUS                     sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT            content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP            pvr_prop_list[] =   {EMD_PLANNER_PROP_MEDIA_INFO};
    UBYTE                                 *media_buffer = NULL;
    ULONG                                 prog_id = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPSBOOK_GetEventImageData", "Entry"));

    prog_id = event_locator->loc.xtv_prog_id;
    media_buffer = (UBYTE *)DP_Malloc(DP_RMD_MEDIA_BUFFER_MAX_LEN);

    if ((DBP_INVALID_PROGRAM_ID != prog_id) && (NULL != media_buffer))
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;
        content_request.content_req_prop.num_props  = 1;
        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, content_request.filter_content.num_of_properties);

        DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,media_buffer,
            DP_RMD_MEDIA_BUFFER_MAX_LEN, content_request.content_req_prop.num_props);

        content_result.content_res_props = &ppvr_result_prop[0];
        content_request.num_of_req_results = 1; /* one record */

        sstatus = DBP_GetContent(&content_request, &content_result);
    }
    if (SYSTEM_STATUS_IS_OK(sstatus) && (content_result.num_of_results_filled > 0)
        &&(NULL != media_buffer))
    {
        ExtractMediaInfoFromBuffer(media_buffer, media_list);
        if(NULL == media_list->media_list[0].uri)
        {
            sstatus = DP_API_STATUS_NOT_OK;
        }
    }
    else
    {
        sstatus = DP_API_STATUS_NOT_OK;
    }
    if(NULL != media_buffer)
    {
        DP_Free(media_buffer);
        media_buffer = NULL;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_GetEventImageData ", "sstatus[%u]",sstatus));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPSBOOK_GetEventImageData ", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
STATUS LPS_API_SetGroupInfodata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_GROUP_INFO* group_info)
{

    SYSTEM_STATUS           sys_status                       = DP_API_STATUS_NOT_OK;
    STATUS                  status                           = ERROR;
    ULONG                   prop_index                       = 0;
    XUCHAR                  *data_desc                       = NULL;
    XULONG                  data_desc_length                 = 0;
    DBP_CONTENT_ELEMENT     filter_content_element           = INITIALIZE_DBP_CONTENT_ELEMENT;
    XULONG                  grp_hash_key                     = 0;
    DBP_CONTENT_ELEMENT     update_content_element           = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1]                   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetGroupInfodata","Entry"));
    LPS_MUTEX_LOCK;
    if((group_info != NULL) && (xtv_event_locator != NULL))
    {
        /* Fill Filter properties */
        filter_content_element.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
              xtv_event_locator->loc.xtv_prog_id, filter_content_element.num_of_properties);

    /* Fill the properties */
    if(group_info->group_type)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_GROUP_TYPE,
                                    group_info->group_type, prop_index);
    }
    /* Need to revist this code when PDL has series id on PVR box */
    if(group_info->group_type == DP_RMD_CONTENT_GROUP_SERIES)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SERIES_ID,
                                    group_info->series_id, prop_index);
    }
    if(group_info->group_id != '\0')
    {
        data_desc = group_info->group_id;
        APIStrLen(data_desc, (USHORT*)(&data_desc_length));
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_PDL_GROUP_ID,
                                     (UBYTE *)data_desc, (ULONG)data_desc_length, prop_index);

        grp_hash_key = DB_UTIL_GetHash((const char *) data_desc);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY,
                                    grp_hash_key, prop_index);
    }
    if(group_info->group_title != '\0')
    {
        data_desc = group_info->group_title;
        APIStrLen(data_desc, (USHORT*)(&data_desc_length));
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_GRP_TITLE,
                                     (UBYTE *)data_desc, (ULONG)data_desc_length, prop_index);
    }
    /* Link the properties */
    update_content_element.content_property   = &update_prop[0];
    update_content_element.num_of_properties  = prop_index;

    /* Update the content with the list of properties */
    sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetGroupInfodata: ",
            "DBP_UpdateContent data update : status [%d]", sys_status));
    }
    else
    {
        sys_status = DP_API_STATUS_NOT_OK;
    }
    if( sys_status == DP_API_STATUS_OK )
    {
        status = OK;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetGroupInfodata: ",
        "return : status [%d]", status));
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetGroupInfodata", "Exit"));
    return status;
}
STATUS LPS_API_SetParentGroupInfodata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_GROUP_INFO* group_info)
{
	return ERROR;
}

#endif /* FEATURE_GROUP_PROP_IN_HDD */

XSTATUS LPS_API_GetXTVEventResolutionType(_in_ LOCATOR* xtv_event_loc,
    _out_ ULONG* event_content_type)
{
    /* Get the event resolution Type [SD/HD/3D] from the program handler*/
    return LPSDP_GetPropertyUpdatingEPGEventProp(xtv_event_loc,
                                                 EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,
                                                 event_content_type);
}

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
XSTATUS LPS_API_GetXTVEventStorageLocation(_in_ LOCATOR event_locator,
    _out_ XTV_EVENT_STORAGE_LOCATION *location)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventStorageLocation", "Entry"));
    LPS_MUTEX_LOCK;

    if(location != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &event_locator, &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventStorageLocation(catalog_handle, program_handle, location);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventStorageLocation", "Exit"));
    return xstatus;
}

BOOLEAN LPS_API_IsContentAvailable(_in_ LOCATOR *xtv_loc)
{
    BOOLEAN is_content_available = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XBOOL content_status = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsContentAvailable", "Entry"));
    LPS_MUTEX_LOCK;

    if (xtv_loc != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                      xtv_loc, &program_handle);
        xstatus |= LPSXCTLGSER_GetXTVContentAvailableStatus(catalog_handle,
                        program_handle, &content_status);
        if ((xstatus == XSTATUS_OK) && (content_status == XTRUE))
        {
            is_content_available = TRUE;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsContentAvailable: ",
                "return xstatus:[%d] is_content_available:[%d]",  xstatus, is_content_available));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsContentAvailable", "Exit"));
    return is_content_available;
}
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

XSTATUS LPS_API_GetClientBits(_in_ LOCATOR *xtv_event_loc,
    _out_ CLIENT_BIT_MASK *client_bit_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_CLIENT_BITS;
    ULONG l_client_bit_mask = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetClientBits", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != xtv_event_loc) && (NULL != client_bit_mask))
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, &l_client_bit_mask, 1);
        *client_bit_mask = (CLIENT_BIT_MASK)l_client_bit_mask;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetClientBits", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_UpdateClientBits (_in_ LOCATOR *event_locator,
    _in_ CLIENT_BIT_MASK client_bit_mask, _in_ BOOLEAN set)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    CLIENT_BIT_MASK client_bit = CLIENT_BIT_MASK_UNDEF;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_CLIENT_BITS;
    ULONG l_client_bit = 0;

    if (NULL == event_locator)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_UpdateClientBits", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateClientBits: ",
        "client_bit_mask=%d set=%d", client_bit_mask, set));

    LPS_MUTEX_LOCK;

    xstatus = LPS_API_DPGetCacheProperty(event_locator->loc.xtv_prog_id,
                (ULONG *)&pvr_prop_list, &l_client_bit, 1);
    client_bit = (CLIENT_BIT_MASK)l_client_bit;

    if(xstatus == XSTATUS_OK)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateClientBits: ",
        "LPS_API_DPGetCacheProperty : returned client_bit : %u, xstatus=%d", client_bit, xstatus));

        if (TRUE == set)
        {
            client_bit |= client_bit_mask;
        }
        else
        {
            client_bit &= (~client_bit_mask);
        }

        l_client_bit = 0;
        l_client_bit = (ULONG)client_bit;
        xstatus = LPS_API_DPSetNumberProperties(event_locator->loc.xtv_prog_id,
                                          (ULONG *)&pvr_prop_list, &l_client_bit, 1);
    }

    LPS_MUTEX_UNLOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateClientBits: ",
        "xstatus=%d", xstatus));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_UpdateClientBits", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetXTVEventEncryptionInfo(_in_ LOCATOR *xtv_event_loc,
    _out_ ULONG *encrytion_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_ENCRYPTION_TYPE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventEncryptionInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != xtv_event_loc) && (NULL != encrytion_type))
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, (ULONG *)encrytion_type, 1);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventEncryptionInfo: ",
        "xstatus=%d encrytion_type = %d", xstatus, *encrytion_type));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventEncryptionInfo", "Exit"));
    return xstatus;
}

/*************************************************************************************/
/****************************** Public Functions ******************************************/
/* Below Function will get the XTV service Type from DVB_SERVICE_INFO */
void LPSBOOK_GetXTVServiceResolutionTypeFromService(_in_ DVB_SERVICE_INFO *service_info,
    _out_ XSTREAM_DEFINITION_TYPE* xstream_type)
{
    LOCATOR service_locator = {0};
    UBYTE stream_content = 0;
    UBYTE component_type = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSBOOK_GetXTVServiceResolutionTypeFromService", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_GetXTVServiceResolutionTypeFromService: ",
        "service_info->serv_type : %u", service_info->serv_type));

    switch(service_info->serv_type)
    {
    case SRVC_TYPE_AVC_HD_DIGITAL_TV:
        *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
        break;
    case SRVC_TYPE_3D_HD_DIGITAL_TV:
        *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
        break;
    case SRVC_TYPE_HEVC_DIGITAL_TV:
        service_locator.loc_type  = LOCATOR_TYPE_DVB_SERVICE;
        service_locator.loc.srv_ref.service_id = service_info->serv_ref.service_id;
        service_locator.loc.srv_ref.original_network_id = service_info->serv_ref.original_network_id;
        service_locator.loc.srv_ref.transport_stream_id = service_info->serv_ref.transport_stream_id;

        /* Pls refer to ETSI EN 300 468 V1.15.1  spec : Table 26: stream_content and component_type  for details of componenet_type */
        /*For 4K services if component type is 4 then only we will show the UHD icon else we will show HD*/

        if(OK == LPSSERVICE_GetStreamCompType(&service_locator, &stream_content, &component_type))
        {
            *xstream_type = (component_type == SERVICE_COMP_TYPE_HEVC_UHD_VIDEO) ? XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K : XSTREAM_DEFINITION_TYPE_VIDEO_HD;
        }
        else
        {
            /*for 4k sevice if LPSSERVICE_GetStreamCompType is returning an error by defualt we are filling resolution type as HD*/
            *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
            LPS_ERR((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "LPSBOOK_GetXTVServiceResolutionTypeFromService: ",
                "LPSSERVICE_GetStreamCompType is returning INVALID component_type"));
        }
        break;
    case SRVC_TYPE_HEVC_HDR_DIGITAL_TV:
        service_locator.loc_type  = LOCATOR_TYPE_DVB_SERVICE;
        service_locator.loc.srv_ref.service_id = service_info->serv_ref.service_id;
        service_locator.loc.srv_ref.original_network_id = service_info->serv_ref.original_network_id;
        service_locator.loc.srv_ref.transport_stream_id = service_info->serv_ref.transport_stream_id;

        /* Pls refer to ETSI EN 300 468 V1.15.1  spec : Table 26: stream_content and component_type  for details of componenet_type */
        /* For UHD HDR services, if stream content is 0x09 and component type is 0x05 or 0x07 then it is HDR10 content
         * if stream content is 0x0B and component type is 0x04 or 0x05 then it is HLG content
         * If the above stream content and component type gets matched then we will show HDR icon else we will show HD
         */

        if(OK == LPSSERVICE_GetStreamCompType(&service_locator, &stream_content, &component_type))
        {
            if(SERVICE_STREAM_CONTENT_TYPE_HDR10 == stream_content)
            {
                if((SERVICE_COMP_TYPE_HEVC_UHD_HDR_PQ_60_FPS_VIDEO == component_type) ||
                   (SERVICE_COMP_TYPE_HEVC_UHD_HDR_PQ_120_FPS_VIDEO == component_type))
                {
                    *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10;
                }
                else
                {
                    *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                }
            }
            else if(SERVICE_STREAM_CONTENT_TYPE_HLG == stream_content)
            {
                if((SERVICE_COMP_TYPE_HEVC_UHD_HDR_HLG_100_FPS_VIDEO == component_type) ||
                   (SERVICE_COMP_TYPE_HEVC_UHD_HDR_HLG_120_FPS_VIDEO == component_type))
                {
                    *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG;
                }
                else
                {
                    *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                }
            }
            else
            {
                *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
            }
        }
        else
        {
            /*for UHD HDR sevice if LPSSERVICE_GetStreamCompType is returning an error by defualt we are filling resolution type as HD*/
            *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
            LPS_ERR((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "LPSBOOK_GetXTVServiceResolutionTypeFromService: ",
                "LPSSERVICE_GetStreamCompType is returning INVALID component_type"));
        }
        break;
    default:
        *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
        break;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_GetXTVServiceResolutionTypeFromService: ",
        "service_info->serv_type : %u, component_type : %x, *xstream_type : %u", service_info->serv_type, component_type, *xstream_type));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPSBOOK_GetXTVServiceResolutionTypeFromService", "Exit"));

}


XSTATUS LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo(_in_ LOCATOR *event_loc,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _in_ LPS_BOOKABLE_EVENT_INFO *event_info,
    _out_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc)
{
    XSTATUS         xstatus                     = XSTATUS_ERROR     ;
    XBOOL           valid_event                 = XTRUE             ;
    DVB_EVENT_REF   event_ref                   = {0}               ;
    NDS_TIME        event_start_time            = {0}               ;
    LONG            event_duration              = 0                 ;

    if((NULL == event_loc) || (NULL == prog_event_loc))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo", "Entry"));

    LPS_MUTEX_LOCK;
    if(event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        event_ref = (event_loc->loc).evt_ref;
        if (NULL != event_info)
        {
#ifndef ENABLE_IBSI_SUPPORT
            event_start_time = event_info->evt_grid.start_date_time;
            event_duration = event_info->evt_grid.event_duration;
#else
            APIAnsiTimeTypeToNdsTime(&(event_info->ibsi_event_info.start_date_time),&event_start_time);
            event_duration = event_info->ibsi_event_info.duration;
#endif

        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo: ",
            "loc_type = LOCATOR_TYPE_DVB_EVENT, eventRef[%d:%d:%d:%d], event_start_time[%ld], "
            "event_duration[%ld] ", event_ref.event_id, event_ref.service_id,
            event_ref.transport_stream_id, event_ref.original_network_id, event_start_time,
            event_duration));
    }
    else if(event_loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
    {
        event_ref = event_loc->extra_info.ts_evt_ref;
        if (NULL != event_info)
        {
            event_start_time.mjd = event_info->nvod_ts_grid_item.ts_event_start_day;
            event_start_time.mutc = event_info->nvod_ts_grid_item.ts_event_start_time;
            event_duration = event_info->nvod_ts_grid_item.ts_event_duration;
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo: ",
            "loc_type = LOCATOR_TYPE_DVB_TS_EVENT, eventRef[%d:%d:%d:%d], event_start_day[%ld], "
            "event_start_time[%ld],event_duration[%ld] ", event_ref.event_id, event_ref.service_id,
            event_ref.transport_stream_id, event_ref.original_network_id, event_start_time.mjd,
            event_start_time.mutc, event_duration));
    }
    else if((event_loc->loc_type == LOCATOR_TYPE_DVB_SERVICE) ||
            (event_loc->loc_type == LOCATOR_TYPE_DVB_TS_SERVICE))
    {
        valid_event = XFALSE;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo: ",
            "loc_type = %s, valid_event = XFALSE ",
            ((event_loc->loc_type == LOCATOR_TYPE_DVB_SERVICE)?"LOCATOR_TYPE_DVB_SERVICE":\
            ((event_loc->loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)?"LOCATOR_TYPE_DVB_TS_SERVICE":"Unhandled"))
            ));

        LPSDVBEIM_GetEventRefFromServiceRef(&(event_loc->loc.srv_ref), &event_ref );

        if (NULL != xtv_booking_option)
        {
            APIAnsiTimeTypeToNdsTime(&(xtv_booking_option->manual_record_option.manual_record_start_time),
                &event_start_time);
            event_duration = ((xtv_booking_option->manual_record_option.manual_record_duration)/(1000));
        }
    }

    xstatus = APIXLocatorEventMake(valid_event, &event_ref, &(prog_event_loc->xtv_event_locator));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo: ",
        "APIXLocatorEventMake called, xstatus=%d, valid_event=%d, eventRef[%d:%d:%d:%d]",
        xstatus,valid_event, event_ref.event_id,event_ref.service_id,
        event_ref.transport_stream_id, event_ref.original_network_id));

    if(xstatus == XSTATUS_OK)
    {
        APINdsTimeToAnsiTimeType(&event_start_time, &((prog_event_loc->xtv_event_start_time).time));
        prog_event_loc->xtv_event_duration = event_duration * 1000;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo", "Exit"));

    return xstatus;
}


XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRef(_in_ LOCATOR *dvb_event_locator,
    _out_ LOCATOR *xtv_locator)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_PROGRAMID;
    LPS_BOOKABLE_EVENT_INFO sch_event_info = {{0}};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    ULONG event_start_time = 0;
    NDS_TIME evt_time = {0};
    USHORT no_of_properties = 1;
    STATUS status = ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_IsEventBooked", "Entry"));

    if ((NULL == dvb_event_locator) || (NULL == xtv_locator))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVLocatorFromDVBLocatorByRef: ",
            "returning with NULL_PARAMETER"));
        return XSTATUS_ERROR;
    }

    /* Need to fetch the event start time from CORE. */
    sch_event_info.evt_grid_item.event_name = event_title;
    status = LPSDVBEIM_GetEventInfo(dvb_event_locator, &sch_event_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
    if (OK == status)
    {
        evt_time.mutc = sch_event_info.evt_grid_item.event_start_time;
        evt_time.mjd  = sch_event_info.evt_grid_item.event_start_day;
        APINdsTimeToAnsiTimeType(&evt_time, &event_start_time);

        xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
        sstatus = DBP_GetNumberPropertiesByEvtRef(&dvb_event_locator->loc.evt_ref, event_start_time,
                     &pvr_prop_list,&xtv_locator->loc.xtv_prog_id, &no_of_properties);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVLocatorFromDVBLocatorByRef", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRefForSFRB(_in_ LOCATOR *dvb_event_locator,
    _out_ LOCATOR *xtv_locator)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_PROGRAMID;
    LPS_BOOKABLE_EVENT_INFO sch_event_info = {{0}};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    ULONG event_start_time = 0;
    NDS_TIME evt_time = {0};
    USHORT no_of_properties = 1;
    STATUS status = ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_IsEventBooked", "Entry"));

    if ((NULL == dvb_event_locator) || (NULL == xtv_locator))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVLocatorFromDVBLocatorByRef: ",
            "returning with NULL_PARAMETER"));
        return XSTATUS_ERROR;
    }

    /* Need to fetch the event start time from CORE. */
    sch_event_info.evt_grid_item.event_name = event_title;
    status = LPSDVBEIM_GetEventInfo(dvb_event_locator, &sch_event_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);

    if (OK == status)
    {
        evt_time.mutc = sch_event_info.evt_grid_item.event_start_time;
        evt_time.mjd  = sch_event_info.evt_grid_item.event_start_day;
        APINdsTimeToAnsiTimeType(&evt_time, &event_start_time);

        xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
        sstatus = DBP_GetNumberPropertiesByEvtRefForSFRB(&dvb_event_locator->loc.evt_ref, event_start_time,
                     &pvr_prop_list,&xtv_locator->loc.xtv_prog_id, &no_of_properties);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVLocatorFromDVBLocatorByRef", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}


XSTATUS LPS_API_CancelGroupEvent(_in_ LOCATOR *group_locator,
                                 _in_ XTV_CANCEL_OPTION_INFO *cancel_option_info)
{
    XSTATUS                 xstatus                         = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_CancelGroupEvent", "Entry"));
    if ( (group_locator == NULL) || (cancel_option_info == NULL) )
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }
    LPS_MUTEX_LOCK;
    switch(cancel_option_info->cancel_pref)
    {
        case XTV_EVENT_PREF_PDL_GROUP:
            xstatus = DeletePDLGroup(group_locator, cancel_option_info->cancel_option);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_SetXTVBookingServiceInfoProperties: ",
                        "Xstatus[%d]", xstatus));
            break;
        case XTV_EVENT_PREF_SERIES:
        case XTV_EVENT_PREF_SIGNUP:
            xstatus = LPS_API_XSeriesDeleteSeriesEx(group_locator, cancel_option_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSeriesDeleteSeriesEx: ",
                        "Xstatus[%d]", xstatus));
            break;
        case XTV_EVENT_PREF_NONE:
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent", "XTV_EVENT_PREF_NONE"));
            break;
        default:
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent: ", "Cancel prefrenece type is not valid\n"));
            break;
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CancelGroupEvent", "Exit"));
    return xstatus;
}

static XSTATUS DeletePDLGroup(_in_ LOCATOR *group_locator, XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS                 xstatus                         = XSTATUS_ERROR;
    SYSTEM_STATUS           sstatus                         = DP_API_STATUS_NOT_OK;
    ULONG                   grp_hash_key                    = 0;
    ULONG                   filter_stmt_len                 = 0;
    DBP_CONTENT_ELEMENT     filter_content_element          = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_property[3]                = {INITIALIZE_DBP_CONTENT_PROPERTY, INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_DELETE_REQUEST      del_req                         = INITIALIZE_DBP_DELETE_REQUEST;
    UBYTE                   filter_stmt[BOOK_SQL_STR_LEN]   = {0};
    XCHAR                   pdl_group_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]  = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_CancelGroupEvent", "Entry"));
    do
    {
        if (cancel_option != XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent: ",
                "Unsupported Cancel option: %d",cancel_option));
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        xstatus = LPS_API_UTIL_GetGroupFromCU(group_locator->content_identifier, (UBYTE*)pdl_group_id,
                                                  MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if ((xstatus != XSTATUS_OK) || (strlen((char*)pdl_group_id) == 0))
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent: ",
                "Get group string is failed xstatus [0X%x] or PDL Group ID string length: %d is invalid",xstatus, strlen((char*)pdl_group_id)));
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        LPS_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent", "PDL Group ID extracted: %s", pdl_group_id));

        grp_hash_key = DB_UTIL_GetHash((const char *)pdl_group_id);

        /* TODO: Handle PDL Purchase Roll-back here depending upon the cancel_option. */


        /* Initialize the request properties. */
        /* Set the Group-hash Key */
        filter_content_element.content_property = &ppvr_property[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
                                    EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY, grp_hash_key,
                                    filter_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
                                    EMD_PLANNER_PROP_IS_DELETED, FALSE,
                                    filter_content_element.num_of_properties);

        if (cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE)
        {
            /* Delete only fully download or failed assets. */
            DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
                                    EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDED,
                                    filter_content_element.num_of_properties);
        }

        filter_stmt_len = DBP_FormatContentQuery(&filter_content_element, &filter_stmt[0]);
        if (filter_stmt_len == 0)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent", "DBP_FormatContentQuery failed"));
            sstatus = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        LPS_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent", "Filter String formed: %s", filter_stmt));

        /* Set the Group Locator globally and pass it as User-Ctx to the Delete API. */
        memcpy(&f_group_locator_in_cancel, group_locator, sizeof(LOCATOR));
        del_req.filter_str       = filter_stmt;
        del_req.type             = EMD_DELETION_TYPE_PDL_GROUP;
        sstatus = DBP_DeleteContentByFilter(&del_req, (ULONG)&f_group_locator_in_cancel);
        if(!SYSTEM_STATUS_IS_OK(sstatus))
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CancelGroupEvent: ",
                "Failed to delete the group content"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
    }while(FALSE);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CancelGroupEvent", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

BOOLEAN LPS_API_IsHEVCBookingSupported( _in_ LOCATOR * service_locator)
{
    BOOLEAN         ret                  = TRUE;
    UBYTE             stream_type          = 0;
    UBYTE             component_type       = 0;
    BOOLEAN         hevc_4k_allowed      = FALSE;
    BOOLEAN         hevc_hd_allowed      = FALSE;
    DVB_SERVICE_INFO  service_info       = {0};

    if(OK == LPSSERVICE_GetDVBServiceInfo(service_locator,&service_info))
    {
        /* Pls refer to ETSI EN 300 468 V1.15.1  spec : Table 26: stream_content and component_type for details of componenet_type*/
        if((CLIENT_IsHEVCServiceAllowed(&hevc_4k_allowed,&hevc_hd_allowed) == OK)&&(service_info.serv_type == 0x1F ))
        {
            if(LPSSERVICE_GetStreamCompType(service_locator,&stream_type,&component_type)== OK)
            {
                /* Pls refer to ETSI EN 300 468 V1.15.1  spec : Table 26: stream_content and component_type for details of componenet_type*/
                if(component_type ==0x4)
                {
                    if (FALSE == hevc_4k_allowed)
                    {
                        return FALSE;
                    }
                }
                /* Pls refer to ETSI EN 300 468 V1.15.1  spec : Table 26: stream_content and component_type for details of componenet_type*/
                else if((component_type ==0x0)||(component_type ==0x1)||(component_type ==0x2)||(component_type ==0x3))
                {
                    if(FALSE == hevc_hd_allowed)
                    {
                        return FALSE;
                    }
                }
            }
        }
    }
	return ret;
}

#ifdef FEATURE_ENABLE_HEP_SUPPORT
XSTATUS LPS_API_GetESTEventFlag (_in_ LOCATOR *xtv_event_loc, _out_ XBOOL *is_ESTEvent)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG is_ESTContent = 0;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_IS_EST_CONTENT;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "'LPS_API_GetESTEventFlag", "Entry"));
    LPS_MUTEX_LOCK;
    if ((NULL != xtv_event_loc) && (NULL != is_ESTEvent))
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                                         (ULONG *)&pvr_prop_list, &is_ESTContent, 1);
        if(xstatus == OK)
            *is_ESTEvent = (BOOLEAN)is_ESTContent;
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"'LPS_API_GetESTEventFlag", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetESTEventFlag(_in_ LOCATOR* xtv_event_locator, _in_ XBOOL is_ESTEvent)
{
    EMD_PLANNER_PROP prop = {EMD_PLANNER_PROP_IS_EST_CONTENT};
    ULONG is_ESTContent = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    LPS_MUTEX_LOCK;
    if(NULL != xtv_event_locator)
    {
        is_ESTContent = (ULONG)is_ESTEvent;
        xstatus = LPS_API_DPSetNumberProperties(xtv_event_locator->loc.xtv_prog_id,
                                                (ULONG *)&prop,
                                                &is_ESTContent,
                                                1);
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetESTEventFlag", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetOfferID (_in_ LOCATOR *xtv_event_loc, _out_ ULONG  *offer_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_OFFER_ID;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetOfferID", "Entry"));
    LPS_MUTEX_LOCK;
    if ((NULL != xtv_event_loc) && (NULL != offer_id))
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, offer_id, 1);
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetOfferID", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetOfferID(_in_ LOCATOR *xtv_event_loc, _in_ ULONG offer_id)
{
    EMD_PLANNER_PROP prop       = {EMD_PLANNER_PROP_OFFER_ID};
    SYSTEM_STATUS    sstatus      = DP_API_STATUS_NOT_OK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetOfferID", "Entry"));
    LPS_MUTEX_LOCK;
    if (DBP_INVALID_PROGRAM_ID != xtv_event_loc->loc.xtv_prog_id)
    {
        sstatus = LPS_API_DPSetNumberProperties(xtv_event_loc->loc.xtv_prog_id, (ULONG *)&prop,
                                                        &offer_id, 1);
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetOfferID ", "Exit"));
    return DP_DB_MapXStatusToSystemStatus(sstatus);
}

XSTATUS LPS_API_SetFecm(_in_ LOCATOR* xtv_event_locator, _in_ UBYTE * fecm, _in_ USHORT fecm_len)
{
    SYSTEM_STATUS     sys_status                   = DP_API_STATUS_OK;
    STATUS                  status                         = ERROR;
    ULONG                   prop_index                  = 0;
    DBP_CONTENT_ELEMENT     filter_content_element            = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element         = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1]                          = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetFecm", "Entry"));

    LPS_MUTEX_LOCK;
    if (NULL != xtv_event_locator)
    {
        filter_content_element.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
        xtv_event_locator->loc.xtv_prog_id, filter_content_element.num_of_properties);

        update_content_element.content_property   = &update_prop[0];
        if(0 < fecm_len)
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop,
                                                                      EMD_PLANNER_PROP_PURCHASE_PACKET,
                                                                      fecm,
                                                                      (ULONG)fecm_len,
                                                                      prop_index);

            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                                                                   EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID,
                                                                   XTRUE,
                                                                   prop_index);
        /* Update the content with the list of properties */
            update_content_element.num_of_properties  = prop_index;
            sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetFecm: ",
        "DBP_UpdateContent data update : status [%d]", sys_status));
    }
    LPS_MUTEX_UNLOCK;
    return DP_DB_MapSystemStatusToXstatus(sys_status);
}
#endif

XSTATUS LPS_API_SetContentOffsetInfo(_in_ LOCATOR *event_locator,
                                     _in_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    XSTATUS xstatus  = XSTATUS_ERROR;

    xstatus = XSTATUS_ERROR;/* Not supported */

    return xstatus;
}

XSTATUS LPS_API_GetContentOffsetInfo(_in_ LOCATOR *event_locator,
                                     _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    XSTATUS xstatus  = XSTATUS_ERROR;

    xstatus = XSTATUS_ERROR;/* Not supported */

    return xstatus;
}

XSTATUS LPS_API_GetNumOfContentOffsets(_in_ LOCATOR *event_locator,
                                       _out_ USHORT *num_of_offsets)
{
    XSTATUS xstatus  = XSTATUS_ERROR;

    xstatus = XSTATUS_ERROR;/* Not supported */

    return xstatus;
}

/*************************************************************************************/
/****************************** Local Functions ******************************************/
/* */

static XSTATUS CheckForEventExpired(_in_ NDS_TIME *event_start_time, _in_ ULONG duration,
                                    _in_ XTV_BOOKING_TYPE booking_type, _out_ BOOLEAN *expired_time)
{
    XSTATUS xstatus  = XSTATUS_OK;

    if((booking_type != XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) &&
        (booking_type != XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
    {
        *expired_time = LPS_UTIL_IsEventExpired(event_start_time, duration);
    }
    else
    {
        *expired_time = FALSE;
    }
    return xstatus;
}


XSTATUS CheckForBookedXTVEventExpired(_in_ ULONG program_id, _out_ XBOOL *isExpired)
{
    #define NUM_PROPS_EVENT_BOOKNG_TYPE (8)

    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    ULONG               start_time  = 0;
    ULONG               duration    = 0;
    NDS_TIME            event_time  = {0};
    XTV_BOOKING_TYPE    booking_type= XTV_BOOKING_TYPE_UNKNOWN;

    XBOOL               is_remind = XFALSE;
    XBOOL               is_record = XFALSE;
    XBOOL               is_manual = XFALSE;
    XULONG              xbooking_type = F_XBOOKING_TYPE_UNDEF;
    XBOOL               is_download = XFALSE;
    XBOOL               is_auto_tune = XFALSE;
    DBP_CONTENT_PROPERTY ppvr_res_content[NUM_PROPS_EVENT_BOOKNG_TYPE] =
                        {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result;

    result.num_of_properties = NUM_PROPS_EVENT_BOOKNG_TYPE;
    result.content_property =  &ppvr_res_content[0];

    ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_STRATEGY_RECORD;
    ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_BOOKING_TYPE;
    ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_STRATEGY_REMIND;
    ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_IS_MANUAL_RECORD;
    ppvr_res_content[4].pvr_property_id = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
    ppvr_res_content[5].pvr_property_id = EMD_PLANNER_PROP_IS_AUTO_TUNE;
    ppvr_res_content[6].pvr_property_id = EMD_PLANNER_PROP_DURATION;
    ppvr_res_content[7].pvr_property_id = EMD_PLANNER_PROP_EVENT_START_TIME;

    status = DBP_GetContentProperties(program_id, &result);

    if (status == DP_API_STATUS_OK)
    {
        is_record = (XBOOL) ppvr_res_content[0].property_value.integer_value;
        xbooking_type = (XULONG) ppvr_res_content[1].property_value.integer_value;
        is_remind = (XBOOL) ppvr_res_content[2].property_value.integer_value;
        is_manual = (XBOOL) ppvr_res_content[3].property_value.integer_value;
        is_download = (XBOOL) ppvr_res_content[4].property_value.integer_value;
        is_auto_tune = (XBOOL) ppvr_res_content[5].property_value.integer_value;
        duration = ppvr_res_content[6].property_value.integer_value;
        start_time = ppvr_res_content[7].property_value.integer_value;

        booking_type = LPS_API_UTIL_GetXTVEventBookingTypeFromParams(xbooking_type, is_remind,
                                    is_record, is_manual, is_download, is_auto_tune);
    }

    duration = (duration / 1000);
    if(status == DP_API_STATUS_OK)
    {
        APIAnsiTimeTypeToNdsTime(&start_time, &event_time);

        if((booking_type != XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) &&
           (booking_type != XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
        {
            *isExpired = LPS_UTIL_IsEventExpired(&event_time, duration);
        }
        else
        {
            *isExpired = FALSE;
        }
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

static XBOOL CheckConflictAndCommitStatus(_in_ LOCATOR *booked_xtv_event_loc,
    _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option)
{
    ULONG conflict_mask = 0;
    ULONG existed_conflict_mask = 0;
    XBOOL commit = FALSE;

    switch (booking_commit_option)
    {
        case XTV_EVENT_BOOKING_COMMIT_OPTION_DISCARD_BOOKING:
            /* TODO : PPVR_NEXT_SPRINT */
            /* TODO : Refer CheckConflictAndCommitStatus in lps_book.c */
            commit = XFALSE;
            break;

        case XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT:
            commit = XTRUE;
            break;

        case XTV_EVENT_BOOKING_COMMIT_OPTION_CHECK_ALL_CONFLICT:
            conflict_mask = CONFLICT_TYPE_MASK_ALL;
            break;

        case XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_DISK_CONFLICT:
            conflict_mask = CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK;
            break;

        case XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_TUNER_CONFLICT:
            conflict_mask = CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK;
            break;

        default:
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckConflictAndCommitStatus: ",
            "Unknown Type booking_commit_option = %ul\n", booking_commit_option));
            break;
    }

    if (conflict_mask != 0)
    {
        LPS_API_XRCMCheckConflict(booked_xtv_event_loc, conflict_mask, &existed_conflict_mask);
        if (existed_conflict_mask == 0)
        {
            commit = XTRUE;
        }
    }

    return commit;
}

/*Clears the Booked Event of given Slot*/
static XSTATUS ResetTheBookedEventFromPPVHistory(XPROGHANDLE program_handle)
{
    XSTATUS status                  =  XSTATUS_ERROR;
    LOCATOR dvb_event_locator       = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY booked_program_history = {0};

    InitializeBookedProgramHistoryDataToDefault(&booked_program_history);
    status = STORAGE_API_PutBookedProgramHistory(&booked_program_history, program_handle,
                &(dvb_event_locator.loc.evt_ref));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResetTheBookedEventFromPPVHistory: ",
        "STORAGE_API_PutBookedProgramHistory - status = %d", status));
    return status;
}

/*Below funcation will reset the NVRAM BOOKED PROGRAM HISTORY STRUCTURE in nvram*/
static XSTATUS InitializeBookedProgramHistoryDataToDefault(
    NVRAM_BOOKED_PROGRAM_HISTORY* booked_program_history)
{
    XSTATUS xstatus         =   XSTATUS_ERROR;
    if(booked_program_history != NULL)
    {
     booked_program_history->_inuse_and_checksum     = (UBYTE) 0 ;
     memset(booked_program_history->event_name,0,EPGE_NV_MAX_EVENT_NAME_SIZE);
     booked_program_history->price_value         = NVRAM_ILLEGAL_PRICE_VALUE;
     booked_program_history->currency_format_num = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
     booked_program_history->content_type        = NVRAM_ILLEGAL_CONTENT;
     booked_program_history->program_id          = NVRAM_ILLEGAL_PROGRAM_ID;
     booked_program_history->catalog_id          = NVRAM_ILLEGAL_CATALOG_ID;
     memset(booked_program_history->ex_purchase_data,0,EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
     xstatus = XSTATUS_OK;
    }
    return(xstatus);
}

/*Reset the card PPV data of given Slot with defult values*/
static XSTATUS ResetTheCardPPVData(XPROGHANDLE program_handle)
{
    XSTATUS status  = XSTATUS_ERROR;
    NVRAM_CARD_SLOT_PPVDATA card_data   = {0};

    InitializeCardSlotPPVDataToDefault(&card_data);

    status = STORAGE_API_PutCardPPVData(&card_data,(program_handle  - FIRST_NVRAM_PPV_SLOT));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResetTheCardPPVData: ",
        "STORAGE_API_PutCardPPVData -  status = %d", status));
    return status;
}

#if (defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY))
/*Reset the card unified content  identifier data of given Slot with defult values*/
static XSTATUS ResetNvramUnifiedContentIdentifier(_in_ UBYTE slot_index)
{
    STATUS status  = ERROR;
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0};

    status = STORAGE_API_PutUnifiedContentIdentifier(&nv_content_id, (slot_index - FIRST_NVRAM_PPV_SLOT));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResetNvramUnifiedContentIdentifier: ",
        "status = %d",status));
    return (status == OK ? XSTATUS_OK : XSTATUS_ERROR);
}
#endif

/*Below funcation will reset the NVRAM_CARD_SLOT_PPVDATA STRUCTURE in nvram*/
static XSTATUS InitializeCardSlotPPVDataToDefault(NVRAM_CARD_SLOT_PPVDATA* card_slot_data)
{
    XSTATUS xstatus         =   XSTATUS_ERROR;
    if(card_slot_data != NULL)
    {
        card_slot_data->_inuse_and_checksum     = (UBYTE) 0 ;
        card_slot_data->purchase_date   = NVRAM_ILLEGAL_LONG_VALUE;
        card_slot_data->expiration_date = NVRAM_ILLEGAL_LONG_VALUE;
        card_slot_data->viewed_flag     = NVRAM_ILLEGAL_BYTE_VALUE;
        card_slot_data->reported_flag       = NVRAM_ILLEGAL_BYTE_VALUE;
        card_slot_data->card_slot_ref       = INVALID_NVRAM_SLOT_NUMBER;
        xstatus = XSTATUS_OK;
    }
    return(xstatus);
}

/* Roll back the changes which XTV cannot revert back like the changes done for
   Change strategy or Resume recording if any while commiting the event booking with FALSE */
static XSTATUS RollBackChanges(_in_ ULONG program_id, _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
                                        _in_ XTV_BOOKING_TYPE original_booking_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG   prop_index = 0;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RollBackChanges: ",
        "called xtv_booking_strategy = %d", xtv_booking_strategy));

    /* Fill Filter properties */
    filter_content_element.content_property = &filter_prop[0];
    DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
              program_id, filter_content_element.num_of_properties);

    if(xtv_booking_strategy == XTV_BOOKING_STATUS_CHANGE_STRATEGY)
    {
        if (original_booking_type != XTV_BOOKING_TYPE_UNKNOWN)
        {
            LPSDP_MakeXTVEventBookingType(program_id, original_booking_type,
                                                &update_prop[0],
                                                &prop_index);
        }
        /* Fill the properties */
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TEMP_BOOKED, XFALSE, prop_index);
    }
    else if(xtv_booking_strategy == XTV_BOOKING_STATUS_RESUME_RECORDING)
    {
        /* Fill the properties */
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_RECORD_RESUME, XFALSE, prop_index);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TEMP_BOOKED, XFALSE, prop_index);
    }

    if (prop_index > 0)
    {
        /* Link the properties */
        update_content_element.content_property = &update_prop[0];
        update_content_element.num_of_properties = prop_index;

        /* Update the content with the list of properties */
        status = DBP_UpdateContent(&filter_content_element,
                                         &update_content_element, 1);
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

/*ULive00482482- RB event booking type needs to be changed as NONE */
static void CheckAndFinishRBPropertyChange(_in_ LOCATOR *event_locator)
{
    ULONG               event_index     = 0;
    XULONG              total_rb_events = 0;
    ULONG               prop_index      = 0;
    ULONG               *prog_ids       = NULL;
    UBYTE   filter_stmt[BOOK_SQL_STR_LEN] = {0};
    DBP_CONTENT_ELEMENT filter_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT update_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_prop[1]        = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY ppvr_property[1]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id[1] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop = NULL;
    DBP_CONTENT_PROPERTY update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    // Get number of events in RB
    ppvr_property[0].pvr_property_id = EMD_PLANNER_PROP_IS_REVIEW_BUFFER;
    ppvr_property[0].property_value.integer_value = TRUE;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &ppvr_property[0];

    sstatus = DBP_GetContentCount(&filter_content_element, &total_rb_events);
    if (SYSTEM_STATUS_IS_OK(sstatus))
    {
        if(total_rb_events > 0)
        {
            prog_ids = (ULONG *)APIMalloc(total_rb_events * sizeof(ULONG));
            ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *)APIMalloc(total_rb_events * sizeof(DBP_CONTENT_RES_PROP_VALUE));
            memset(ppvr_result_prop, 0, (total_rb_events * sizeof(DBP_CONTENT_RES_PROP_VALUE)));
        }

        if ((total_rb_events > 0) && (NULL != prog_ids) && (NULL != ppvr_result_prop))
        {
            /* Initialize the request properties */
            pvr_prop_id[0] = EMD_PLANNER_PROP_PROGRAMID;
            content_request.content_req_prop.num_props = 1;
            content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

            /* Initialize the filter properties */
            DBP_FormatContentQuery(&filter_content_element,
                                            &filter_stmt[0]);
            content_request.filter_str = &filter_stmt[0];

            /* Sort as NONE and Index to begin with as Zero. */
            content_request.num_of_req_results = total_rb_events;

            /* Initialize the result properties */
            for (event_index = 0; event_index < total_rb_events; event_index++)
            {
                ppvr_result_prop[event_index].integer_value = (ULONG *)&prog_ids[event_index];
            }

            content_result.content_res_props = &ppvr_result_prop[0];
            DBP_GetContent(&content_request, &content_result);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAndFinishRBPropertyChange: ",
            "[LPS_API_GetEventList] sstatus=0x%x total_rb_events = %d", \
            sstatus, total_rb_events));

        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            for (event_index = 0; event_index < total_rb_events; event_index++)
            {
                /*Check if the event is RB event or not*/
                if (prog_ids[event_index] == event_locator->loc.xtv_prog_id)
                {
                    /* Fill Filter properties */
                    filter_content_element.num_of_properties = 0;
                    filter_content_element.content_property = &filter_prop[0];
                    DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
                              event_locator->loc.xtv_prog_id, filter_content_element.num_of_properties);

                    /*Change the booking type as NONE for the RB event before deleting the event.*/
                    DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_BOOKING_TYPE,
                        F_XBOOKING_TYPE_UNDEF, prop_index);

                    /* Link the properties */
                    update_content_element.content_property = &update_prop[0];
                    update_content_element.num_of_properties = prop_index;

                    /* Update the content with the list of properties */
                    sstatus = DBP_UpdateContent(&filter_content_element,
                                                     &update_content_element, 1);
                    break;
                }
            }
        }

        if (NULL != prog_ids)
        {
            APIFree(prog_ids);
        }

        if (NULL != ppvr_result_prop)
        {
            APIFree(ppvr_result_prop);
        }
    }
}

static XBOOL IsBookingtypeSeriesOrPush(_in_ F_XBOOKING_TYPE xbooking_type)
{
    XBOOL ret = XFALSE;

    if (((xbooking_type &  F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING) &&
        (((xbooking_type & F_XBOOKING_TYPE_PUSH ) == F_XBOOKING_TYPE_PUSH)  ||
         ((xbooking_type & F_XBOOKING_TYPE_SERIES) ==  F_XBOOKING_TYPE_SERIES)))
    {
        ret = XTRUE;
    }

    return ret;
}

/* Reterive and cache the event information from the xtv core */
static XSTATUS getSchedulerEventInfo(_in_ LOCATOR *evt_loc, _out_ LPS_BOOKABLE_EVENT_INFO *evt_info)
{
#define GET_SCHEDULER_EVENT_INFO_PROP_NUM   (6)
    SYSTEM_STATUS sstatus       = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY ppvr_res_content[GET_SCHEDULER_EVENT_INFO_PROP_NUM]
                                = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DVB_EVENT_REF evt_ref       = {0};
    NDS_TIME nds_time_type      = {0};
    ULONG start_time            = 0;

    if ((evt_loc != NULL) && (evt_info != NULL))
    {
        /*booking type info*/
        result.content_property =  &ppvr_res_content[0];

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_EVENT_REF;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_DURATION;
        ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_EVENT_START_TIME;
        ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_PARENTAL_RATING;
        ppvr_res_content[4].pvr_property_id = EMD_PLANNER_PROP_GENRE;
        ppvr_res_content[5].pvr_property_id = EMD_PLANNER_PROP_CONTENT_FLAG;

        DBP_UPDATE_PRIV_CONTENT_PROP(ppvr_res_content, EMD_PLANNER_PROP_EVENT_REF,
            &evt_ref, sizeof(DVB_EVENT_REF), result.num_of_properties);

        result.num_of_properties = GET_SCHEDULER_EVENT_INFO_PROP_NUM;

        sstatus = DBP_GetContentProperties(evt_loc->loc.xtv_prog_id, &result);

        if (DP_API_STATUS_OK == sstatus)
        {
            evt_info->evt_grid_item.event_id = evt_ref.event_id;
            evt_info->evt_grid_item.event_duration = ppvr_res_content[1].property_value.integer_value;
            start_time = ppvr_res_content[2].property_value.integer_value;
            evt_info->evt_grid_item.event_rating = (UBYTE) ppvr_res_content[3].property_value.integer_value;
            evt_info->evt_grid_item.event_genre = (UBYTE) ppvr_res_content[4].property_value.integer_value;
            evt_info->evt_grid_item.event_content = (UBYTE) ppvr_res_content[5].property_value.integer_value;

            APIAnsiTimeTypeToNdsTime(&start_time, &nds_time_type);
            evt_info->evt_grid_item.event_start_day = nds_time_type.mjd;
            evt_info->evt_grid_item.event_start_time = nds_time_type.mutc;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "getSchedulerEventInfo :",
            "event_id[%u] duration[%u] day[%u] time[%u] rating[%u] genre[%u] content[%u]",
            (evt_info->evt_grid_item).event_id,
            evt_info->evt_grid_item.event_duration,
            evt_info->evt_grid_item.event_start_day,
            evt_info->evt_grid_item.event_start_time,
            evt_info->evt_grid_item.event_rating,
            evt_info->evt_grid_item.event_genre,
            evt_info->evt_grid_item.event_content));
    }

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

/**********************************************************************************************************
Update the NVRAm slot with updated PPV data on smart card
    static Function to update the Nvram card ppv slot data on callback of EV_CA_EVENT_ACCOUNT_SLOT_UPDATE:

    1. If viewed flag update at smart card or update in expiry date :-
       In this case engine will get a callback [EV_CA_EVENT_ACCOUNT_SLOT_UPDATE]
       and will update the new data at respective nvram slot that has card slot matched with receive callback.

    2. Any update in if report back happen at smart card for a particular slot:-
       In nvram we can have two ppv info structures that have same smart card slot number
       and if got EV_CA_EVENT_ACCOUNT_SLOT_UPDATE reported_flag of NVRAM_CARD_SLOT_PPVDATA field will tell
       which slot need to update. If slot is alreay reported in NVRAM no need to update that.
**********************************************************************************************************/
static STATUS UpdateNvramPPVSlotDataOnCallback(_in_ CA_IPPV_ACCOUNT_SLOT_DATA *data,
    _in_ CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID *extra_data , _in_ UBYTE card_slot_ref )
{
    STATUS  status              = ERROR;
    USHORT nvram_slot_for_update = INVALID_NVRAM_SLOT_NUMBER;
    NVRAM_CARD_SLOT_PPVDATA card_data   = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "UpdateNvramPPVSlotDataOnCallback", "Entry"));

    /*Find the Nvramslot number whose purchase slot number matches with recived card slot referance*/
    status = FindNvramIndexFromPurchaseSlotReferance(card_slot_ref,&nvram_slot_for_update,
                (extra_data->purchase_date));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateNvramPPVSlotDataOnCallback: ",
        "FindNvramIndexFromPurchaseSlotReferance Status = %d nvram_slot_for_update=%x ",
        status,nvram_slot_for_update));

    /*After above function success we have NVRAM slot (nvram_slot_for_update)
     * that need to be updated with latest data.*/
    /* update the data in NVRAM*/
    if((nvram_slot_for_update != INVALID_NVRAM_SLOT_NUMBER)&&(status==OK))
    {
        STORAGE_API_GetCardPPVData(&card_data, (nvram_slot_for_update - FIRST_NVRAM_PPV_SLOT));

        /* CQ# 661185 : Update the NVRAM only if purchase date is valid else retain the same value */
        if (IsPurchaseDateValid(extra_data->purchase_date))
        {
            card_data.purchase_date = extra_data->purchase_date;
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateNvramPPVSlotDataOnCallback: ",
                "Retaining the card_data.purchase_date=%u ", card_data.purchase_date));
        }
        card_data.expiration_date   = data->expiration_date;
        card_data.viewed_flag       = data->viewed;
        card_data.reported_flag     = data->reported;
        card_data.card_slot_ref     = card_slot_ref;

        status = STORAGE_API_PutCardPPVData(&card_data,(nvram_slot_for_update - FIRST_NVRAM_PPV_SLOT));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateNvramPPVSlotDataOnCallback: ",
            "STORAGE_API_PutCardPPVData Status = %d at slot number = %don smart card slot update callback ",
            status,nvram_slot_for_update));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UpdateNvramPPVSlotDataOnCallback", "Exit"));

    return status;
} /* End of UpdateNvramPPVSlotDataOnCallback() */

/*****************************************************************************************************
Function to find the NVRAM slot which has the same card number as input parameter card slot referance
******************************************************************************************************/
static STATUS FindNvramIndexFromPurchaseSlotReferance(_in_ UBYTE card_slot_ref,
    _out_ USHORT *nvram_slot_index,ULONG purchase_date)
{
    STATUS  status      = ERROR;
    USHORT  loop_index  = 0;
    USHORT max_allowed_ppv_booking = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    NVRAM_CARD_SLOT_PPVDATA card_data           = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY booked_prog    = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "FindNvramIndexFromPurchaseSlotReferance",
        "Entry"));

    for (loop_index= FIRST_NVRAM_PPV_SLOT; (loop_index -FIRST_NVRAM_PPV_SLOT) < max_allowed_ppv_booking; loop_index++)
    {
        status = LPSLIST_ReadAndValidateBookedProgramHistory(&booked_prog, loop_index);
        if(status == OK)
        {
            if((STORAGE_API_GetCardPPVData(&card_data, (loop_index -FIRST_NVRAM_PPV_SLOT)) != OK) ||
               (card_data.card_slot_ref == INVALID_NVRAM_SLOT_NUMBER))
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UpdateNvramPPVCardSlotData: ",
                    "No information at NVRAM_CARD_SLOT_PPVDATA even though NVRAM_BOOKED_PROGRAM_HISTORY "
                    "has valid info for same slot "));

                /*This means we dont have valid card info at nvram even though event is valid */
                /* read the smart card at the same slot and update the nvram card slot data also*/
                /* This candition will happen only when we did the OTA of new history info design change on the top of OLD*/
                *nvram_slot_index = loop_index;
                status = OK;
                break; /*We found the candidate no need to go further*/
            }
            else    /*NVRAM_CARD_SLOT_PPVDATA has valid data*/
            {
                if((!card_data.reported_flag)&&(card_data.card_slot_ref == card_slot_ref)&&
                    (card_data.purchase_date == purchase_date))
                {
                    *nvram_slot_index = loop_index;
                    status = OK;
                    break; /*We found the candidate no need to go further*/
                }
            }
        }
    }/*For loop ends*/

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"FindNvramIndexFromPurchaseSlotReferance",
        "Exit, status = %d nvram_slot_index = %d",status,*nvram_slot_index));

    return status;
} /*End of UpdateNvramPPVSlotDataOnCallback()*/

/* CQ# 661185 : Since verifier doesn't support purchase date for P5 cards and will return
 * 0xFFFF(according T009) instead of actual purchase date, the purchase date has to be filled
 * with the event start time */
static BOOLEAN IsPurchaseDateValid(ULONG purchase_date)
{
    return ((purchase_date != 0xFFFF) ? TRUE : FALSE);
}

static void ClearNVRAMBookedProgramHistoryAndCardPPVData(USHORT nvram_slot_number)
{
    STATUS  status              = ERROR;

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    if (SYSTEM_STATUS_OK == ClearNVRAMBookedProgramBySlotIndex(nvram_slot_number))
    {
        status = OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ClearNVRAMBookedProgramHistoryAndCardPPVData: ",
        "STORAGE_API_PutBookedProgram Status = %d nvram_slot_number=%d", status, nvram_slot_number));
#else
    if ((ResetTheBookedEventFromPPVHistory(nvram_slot_number)) == XSTATUS_OK)
    {
        status = OK;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ClearNVRAMBookedProgramHistoryAndCardPPVData: ",
        "ResetTheBookedEventFromPPVHistory Status = %d nvram_slot_number=%d", status, nvram_slot_number));
#endif

    if (status == OK)/*If History info sucess set the purchase releated info also in NVRAM*/
    {
        ResetTheCardPPVData(nvram_slot_number);
#ifdef FEATURE_ENABLE_GROUP_HISTORY
        ResetNvramUnifiedContentIdentifier(nvram_slot_number);
#endif
    }
}

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
static SYSTEM_STATUS ClearNVRAMBookedProgramBySlotIndex(USHORT nvram_slot_number)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;
    ULONG prog_id = DBP_INVALID_PROGRAM_ID;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id = 0;
    DBP_CONTENT_PROPERTY ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_PROGRAMID, content_request.content_req_prop.num_props);

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_NVRAM_SLOT_NUM,
        (ULONG)nvram_slot_number, content_request.filter_content.num_of_properties);
    content_request.filter_content.content_property = &ppvr_property[0];

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the result properties */
    ppvr_result_prop.integer_value = &prog_id;
    content_result.content_res_props = &ppvr_result_prop;

    /* Find the Program ID by providing Locator and Start time */
    sstatus = DBP_GetContent(&content_request, &content_result);

    if (SYSTEM_STATUS_IS_OK(sstatus) &&
        (DBP_INVALID_PROGRAM_ID != prog_id) &&
        (content_result.num_of_results_filled > 0))
    {
        /* Delete nvram and db content */
        sstatus = DBP_DeleteContent(prog_id);
    }
    else
    {
        /* sqlite will return API status ok even if slot is not avilable */
        sstatus = SYSTEM_STATUS_NOT_OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ClearNVRAMBookedProgramHistoryAndCardPPVData: ",
        "db Status = %d nvram_slot_number=%d prog_id[%u]",
        sstatus, nvram_slot_number, prog_id));

    return sstatus;
}

static XSTATUS InitializeBookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program)
{
    XSTATUS     xstatus     = XSTATUS_ERROR;
    if(booked_program != NULL)
    {
        booked_program->_inuse_and_checksum                 = (UBYTE)0;
        booked_program->booking_status                      = NVRAM_ILLEGAL_BOOKING_STATUS;
        booked_program->event_ref.event_id                  = NVRAM_ILLEGAL_EVENT_ID;
        booked_program->event_ref.service_id                = NVRAM_ILLEGAL_SERVICE_ID;
        booked_program->event_ref.transport_stream_id       = NVRAM_ILLEGAL_TRANSPORT_STREAM_ID;
        booked_program->event_ref.original_network_id       = NVRAM_ILLEGAL_ORIGINAL_NETWORK_ID;
        memset(booked_program->extra_data,0,EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM);
        booked_program->pseudo_ch                           = NVRAM_ILLEGAL_PSEUDO_CHANNEL;
        memset(booked_program->event_name,0,EPGE_NV_MAX_EVENT_NAME_SIZE);
        booked_program->content                             = NVRAM_ILLEGAL_CONTENT;
        booked_program->rating                              = NVRAM_ILLEGAL_RATING;
        booked_program->booking_flags                       = NVRAM_ILLEGAL_BOOKING_FLAG;
        booked_program->start_date                          = NVRAM_ILLEGAL_START_DATE;
        booked_program->start_time                          = NVRAM_ILLEGAL_START_TIME;
        booked_program->duration                            = NVRAM_ILLEGAL_DURATION;
        booked_program->ppv_slot                            = NVRAM_ILLEGAL_PPV_SLOT;
        booked_program->currency_format_num                 = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
        booked_program->price_value                         = NVRAM_ILLEGAL_PRICE_VALUE;
        booked_program->prog_handle                         = NVRAM_ILLEGAL_PROG_HANDLE;
        booked_program->commited                            = (UBYTE)FALSE;
        xstatus = XSTATUS_OK;
    }
    return (xstatus);
}
#endif

/*Below function will avoid the duplicate set of history info data in NVRAM*/
static BOOLEAN CompareHistoryInfo(_in_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
    _in_ NVRAM_CARD_SLOT_PPVDATA *card_data)
{
    BOOLEAN is_duplicate = FALSE;

    if((purchase_info != NULL)&&(card_data != NULL))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CompareHistoryInfo: ",
            "PurchaseInfo purchase_date: [%x] purchase_slot: [%d] nvram purchase_date: [%x]"
            "nvram purchase_slot: [%d]", purchase_info->purchase_id_extra_data.purchase_date,
            purchase_info->purchase_slot_number, card_data->purchase_date, card_data->card_slot_ref));

        if(((purchase_info->purchase_id_extra_data.purchase_date)==(card_data->purchase_date))&&
        ((ULONG)(purchase_info->purchase_slot_number)==(card_data->card_slot_ref)))
        {
            is_duplicate = TRUE;
        }
    }
    return is_duplicate;
}

/*************************************************************************************************************
    Function to find a free nvram slot based on the following strategy:
    1.Find a free slot -> Slot will consider as free slot if NVRAM read will give status error for that.
       Initially all the slots [from 0 to 49] are free.
       We are starting  picking the slot from 0 until we reaches up to end [49].
       Now if no slot is free in nvram we need to find out best slot to delete/override.
    2.To find out the best slot to delete here we have two criteria
      (a) Find out an nvram slot that has an event/asset that is not viewed & expired.
         (b) If criteria (a) fails, then we will found out the event/asset that has viewed and has least/oldest expiry date
         (c) if criteria (b) had conflict of same expiry date , use oldest purchase date among them .
     This best slot to delete will use to accommodate the next purchase.

     This strategy ensures that maximum amount of recent purchase history could be maintained in the NVRAM.
     Algorithms is efficient to find a slot in only one pass of NVRAM.
*************************************************************************************************************/
static STATUS FindFreeNvramPPVSlot(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
    _in_ LOCATOR *loc, _in_out_ BOOLEAN *is_duplicate)
{
    STATUS      status                  = ERROR;
    NDS_TIME    nds_time                = {0};
    UBYTE       free_slot               = INVALID_NVRAM_SLOT_NUMBER;
    ULONG       current_time            = 0;
    UBYTE       best_slot_to_delete     = INVALID_NVRAM_SLOT_NUMBER;
    ULONG       best_slot_expiry_date   = 0;
    ULONG       best_slot_purchase_date = 0;
    USHORT      loop_index              = 0;
    UBYTE       bto_best_slot_to_delete     = INVALID_NVRAM_SLOT_NUMBER;
    ULONG       bto_best_slot_expiry_date   = 0;
    ULONG       bto_best_slot_purchase_date = 0;
    USHORT max_allowed_ppv_booking = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    NVRAM_CARD_SLOT_PPVDATA         card_data   = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY    booked_prog = {0};
#ifdef FEATURE_ENABLE_GROUP_HISTORY
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0,};
    LOCATOR     cu_loc = {0};
#endif

    /* At the end we should have found either a free slot or a slot that can be deleted.
       This will be used to store latest purchase data for history information*/
    for (loop_index = FIRST_NVRAM_PPV_SLOT; (loop_index - FIRST_NVRAM_PPV_SLOT) < max_allowed_ppv_booking; loop_index++)
    {
        if ((STORAGE_API_GetCardPPVData(&card_data, (loop_index - FIRST_NVRAM_PPV_SLOT)) == OK) &&
            (STORAGE_API_GetBookedProgramHistory(&booked_prog, loop_index)==OK))
        {
#ifdef FEATURE_ENABLE_GROUP_HISTORY
            if (booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP)
            {
                /* Since Locator type is Group Content, fetch the content identifier from NVRAM */
                if (STORAGE_API_GetUnifiedContentIdentifier(&nv_content_id, (loop_index - FIRST_NVRAM_PPV_SLOT)) == OK)
                {
                    status = LPS_API_UTIL_GetLocatorFromCU(nv_content_id.content_identifier, &cu_loc);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
                        "LPS_API_UTIL_GetLocatorFromCU [%d]", status));
                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
                        "Error in fetching content identifier from NVRAM"));
                }
            }
            else
#endif
            {
                if ((booked_prog.program_id != NVRAM_ILLEGAL_PROGRAM_ID)
                    && (booked_prog.program_id  != INVALID_PROGRAM_ID))
                {
                    status = OK;
                }
            }

            if ((OK == status) &&
                (card_data.purchase_date !=NVRAM_ILLEGAL_LONG_VALUE)&&
                /*Duplicate check will make sure that same purchase data not occupied at two nvram slot*/
                (card_data.card_slot_ref != INVALID_NVRAM_SLOT_NUMBER)&&
                ((*is_duplicate = CompareHistoryInfo(purchase_info,&card_data)) == FALSE)
                )
            {

                /* Check if this slot could be deleted */
                /* A slot can be deleted based on following conditions:
                 *  2-(a). It has expired and not viewed  , we found best cabdidate to delete.
                 *  2-(b). It is expired & viewed find out least expiry date.
                 *  2-(c). If we found two slots with same expiry is (2 point),select slot
                 *          that have least purchase date to delete
                 */
                /*Get the system curent time and convert it to ANSI time*/
                status = APIGetUtcNdsCurrentTime(&nds_time);
                status = APINdsTimeToAnsiTimeType(&nds_time, &current_time);

                if((status == OK) &&
                    (booked_prog.content_type != PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN) &&
                    (booked_prog.content_type != PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN))
                {       /* criteria 2-(a): expired and not viewed */
                    if((card_data.expiration_date <= current_time)&&(card_data.viewed_flag == 0 /*not viewed*/))
                    {
                        best_slot_to_delete = loop_index;
                        break; /*We found best candidate no need to go further*/
                    }
                    /* criteria 2-(b): expired and viewed*/
                    else if((card_data.expiration_date <= current_time) && (card_data.viewed_flag == 1 /*viewed*/))
                    {
                        /* This slot satisfies deletion criteria (2-(b)).
                          * Now see if this is a better candidate than the previous slot found in this category
                          */
                        if(best_slot_to_delete == INVALID_NVRAM_SLOT_NUMBER)
                        {
                            best_slot_to_delete     = loop_index;
                            best_slot_expiry_date   = card_data.expiration_date;
                            best_slot_purchase_date = card_data.purchase_date;
                        }
                        else if(best_slot_expiry_date > card_data.expiration_date)
                        {
                            best_slot_to_delete     = loop_index;
                            best_slot_expiry_date   = card_data.expiration_date;
                            best_slot_purchase_date = card_data.purchase_date;
                        }
                        else if(best_slot_expiry_date == card_data.expiration_date)
                        {     /*criteria 2-(c)*/
                            if( best_slot_purchase_date > card_data.purchase_date)
                            {
                                best_slot_to_delete     = loop_index;
                                best_slot_expiry_date   = card_data.expiration_date;
                                best_slot_purchase_date = card_data.purchase_date;
                            }
                        }
                        else
                        {
                            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
                                "Error in finding free slot criteria-2(c)"));
                        }
                    } /*elseif criteria 2-(b)*/
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
                            "Error in finding free slot criteria-2(b)"));
                    }
                }
                else if((status == OK) &&
                    ((booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN) ||
                     (booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN)))
                {
                    /* criteria 2-(b.iii): expired BTO asset*/
                    if(card_data.expiration_date <= current_time)
                    {
                        /* This slot satisfies deletion criteria (2-(b.iii)).
                          * Now see if this is a better candidate than the previous slot found in this category
                          */
                        if(bto_best_slot_to_delete == INVALID_NVRAM_SLOT_NUMBER)
                        {
                            bto_best_slot_to_delete     = loop_index;
                            bto_best_slot_expiry_date   = card_data.expiration_date;
                            bto_best_slot_purchase_date = card_data.purchase_date;
                        }
                        else if(bto_best_slot_expiry_date > card_data.expiration_date)
                        {
                            bto_best_slot_to_delete     = loop_index;
                            bto_best_slot_expiry_date   = card_data.expiration_date;
                            bto_best_slot_purchase_date = card_data.purchase_date;
                        }
                        else if(bto_best_slot_expiry_date == card_data.expiration_date)
                        {     /*criteria 2-(e)*/
                            if( bto_best_slot_purchase_date > card_data.purchase_date)
                            {
                                bto_best_slot_to_delete     = loop_index;
                                bto_best_slot_expiry_date   = card_data.expiration_date;
                                bto_best_slot_purchase_date = card_data.purchase_date;
                            }
                        }
                        else
                        {
                            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
                                "Error in finding free slot criteria-2(b.iv)"));
                        }
                    } /*elseif criteria 2-(b)*/
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
                            "Error in finding free slot criteria-2(b.iii)"));
                    }
                }
            }
            else /* A slot was found as free slot because of Invaild data.Through criteria(1)for free slot*/
            {
                free_slot = loop_index;
                break; /*No need to go further we found the slot*/
            }
        }
        else /* A slot was found as free slot because fon Nvram slot curruption[status ERROR].*/
        {
            free_slot = loop_index;
            break;/* No need to look further - we found free slot sucessfully */
        }
    }/*For loop ends*/

    /*After above for loop we have slot number with us that need to be used .*/

    /* Now take the slot that is best to be used according to the criteria that we setted at begnning */
    if(free_slot != INVALID_NVRAM_SLOT_NUMBER)
    {
        purchase_info->nvram_slot_number = free_slot;
        status = OK;
    }
    else if(best_slot_to_delete != INVALID_NVRAM_SLOT_NUMBER)
    {
        purchase_info->nvram_slot_number = best_slot_to_delete;

        /* reset the history and card data nvram structure at this slot with nvram defult values */
        ResetTheBookedEventFromPPVHistory(best_slot_to_delete);
        ResetTheCardPPVData(best_slot_to_delete);
#ifdef FEATURE_ENABLE_GROUP_HISTORY
        ResetNvramUnifiedContentIdentifier(best_slot_to_delete);
#endif
        status = OK;
    }
    else
    {
        /* Could not find any slot in NVRAM */
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
            "Error: Not able to find any free slot"));
        status = ERROR;
    }
    return status;
} /*End of FindFreeNvramPPVSlot()*/

/* Gets the event SI time, Since purchase date is termed as event schedule start time */
static STATUS GetPurchaseDateFromEvent(_in_ LOCATOR *dvb_event_locator, _in_ ULONG *evt_start_time)
{
    STATUS status = ERROR;
    LPS_BOOKABLE_EVENT_INFO sch_event_info = {{0}};
    NDS_TIME nds_time = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};

    sch_event_info.evt_grid_item.event_name = event_title;
    status = LPSDVBEIM_GetEventInfo(dvb_event_locator, &sch_event_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
    if (status == OK)
    {
        nds_time.mjd = sch_event_info.evt_grid_item.event_start_day;
        nds_time.mutc = sch_event_info.evt_grid_item.event_start_time;
        status = APINdsTimeToAnsiTimeType(&nds_time, evt_start_time);
    }
    return status;
}

static STATUS BookAndStoreHistoryInNVRAM(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
    _in_ UBYTE* event_name , _in_ UBYTE content_type , _in_ LOCATOR *loc,
    _in_ USHORT catalog_id)
{
    NVRAM_BOOKED_PROGRAM_HISTORY nvram_ppv_history  = {0};
    NVRAM_CARD_SLOT_PPVDATA nvram_card_ppv_data     = {0};
    USHORT max_allowed_booking                      = 0;
    USHORT first_slot                               = INVALID_SLOT_NUMBER;
    STATUS status                                   = ERROR ;
    ULONG evt_start_time                            = 0;
    BOOLEAN is_duplicate = FALSE;
#ifdef FEATURE_ENABLE_SUBSCRIPTION_HISTORY
    NDS_TIME nds_time                               = {0};
#endif
#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0,};
#endif
#ifdef FEATURE_ENABLE_SUBSCRIPTION_HISTORY
    if (IS_SUBCRIPTION_ENTITLEMENT_AUTHORISED(purchase_info))
    {
        status = FindFreeNvramSubscriptionSlot(purchase_info, loc, &is_duplicate);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
            "FindFreeNvramPPVSlot Status = %d Best Slot = %d", status,purchase_info->nvram_slot_number));
        first_slot = FIRST_NVRAM_SUBSCRIPTION_SLOT;
        max_allowed_booking = EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
    }
    else
#endif /* FEATURE_ENABLE_SUBSCRIPTION_HISTORY */
    {
        /* Function call will find the best NVRAM slot to be used to the set the passed purchase info.
         * The best slot will be updated in the nvram_slot_number of the purchase_info structure. */
        status = FindFreeNvramPPVSlot(purchase_info, loc, &is_duplicate);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
            "FindFreeNvramPPVSlot Status = %d Best Slot = %d", status,purchase_info->nvram_slot_number));

        first_slot = FIRST_NVRAM_PPV_SLOT;
        max_allowed_booking = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
        "Status = %d is_duplicate = %d", status, is_duplicate));

    if ((status == OK) && (is_duplicate == TRUE))
    {
        /* Read the data from NVRAM. */
        status = STORAGE_API_GetBookedProgramHistory(&nvram_ppv_history, purchase_info->nvram_slot_number);
        status |= STORAGE_API_GetCardPPVData(&nvram_card_ppv_data,
                    (purchase_info->nvram_slot_number - FIRST_NVRAM_PPV_SLOT));

#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
        status |= STORAGE_API_GetUnifiedContentIdentifier(&nv_content_id,
                    (purchase_info->nvram_slot_number - FIRST_NVRAM_PPV_SLOT));
#endif
    }

    if(status == OK ) /*Free slot is available in NVRAM*/
    {
        if(event_name != NULL)
        {
            memcpy(nvram_ppv_history.event_name ,event_name,EPGE_NV_MAX_EVENT_NAME_SIZE);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                "Error :Event Name is Null"));
        }

        if((PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN != nvram_ppv_history.content_type) &&
            (PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN != nvram_ppv_history.content_type))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                    "Overwriting content_type with %x(OLD:%x)",content_type,nvram_ppv_history.content_type));
            nvram_ppv_history.content_type  = content_type;
        }

        UpdateProgramAndCatalogId(&nvram_ppv_history, loc, catalog_id);

        if(purchase_info->ppv_type != PPV_TYPE_UNKNOWN)
        {
            if ((purchase_info->nvram_slot_number - first_slot) < max_allowed_booking)
            {
                if (is_duplicate == FALSE)
                {
                    /* Update these data only if a new entry. */
                    memcpy(nvram_ppv_history.ex_purchase_data ,purchase_info->ex_purchase_data,
                                EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);

                    /*Get the price value and currecny format from paased prive string*/
                    LPSLIST_GetPriceValueFromString(purchase_info->price_array,
                                           &nvram_ppv_history.price_value,
                                           &nvram_ppv_history.currency_format_num);
               }
                /*Put the History Info in NVRAM */
                status = STORAGE_API_PutBookedProgramHistory(&nvram_ppv_history,
                            (USHORT)purchase_info->nvram_slot_number,
                            &(purchase_info->dvb_event_locator.loc.evt_ref));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                    "STORAGE_API_PutBookedProgramHistory Status = %d nvram_slot_number=%d",
                    status, purchase_info->nvram_slot_number));

                if(status == OK)/*If History info sucess set the purchase releated info also in NVRAM*/
                {
                    if (is_duplicate == FALSE)
                    {
                        nvram_card_ppv_data.purchase_date   = purchase_info->purchase_id_extra_data.purchase_date;
                        nvram_card_ppv_data.expiration_date = purchase_info->purchase_id_data.expiration_date;
                        nvram_card_ppv_data.viewed_flag     = purchase_info->purchase_id_data.viewed;
                        nvram_card_ppv_data.reported_flag   = purchase_info->purchase_id_data.reported;
                        nvram_card_ppv_data.card_slot_ref   = (UBYTE)((ULONG)(purchase_info->purchase_slot_number));

#ifdef FEATURE_ENABLE_SUBSCRIPTION_HISTORY
                        if (!(IS_SUBCRIPTION_ENTITLEMENT_AUTHORISED(purchase_info)))
                        {
#endif
                            if (!(IsPurchaseDateValid(purchase_info->purchase_id_extra_data.purchase_date)))
                            {
                                if (GetPurchaseDateFromEvent(&(purchase_info->dvb_event_locator), &evt_start_time) == OK)
                                {
                                    nvram_card_ppv_data.purchase_date = evt_start_time;
                                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                                        " GetPurchaseDateFromEvent evt_start_time[%u]", evt_start_time));
                                }
                                else
                                {
                                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                                        "GetPurchaseDateFromEvent failed to get event time"));
                                }
                            }
#ifdef FEATURE_ENABLE_SUBSCRIPTION_HISTORY
                        }
                        else
                        {
                            /* For Subscription store the current time. */
                            APIGetUtcNdsCurrentTime(&nds_time);
                            APINdsTimeToAnsiTimeType(&nds_time, &nvram_card_ppv_data.purchase_date);

                            /* In case of subscription, this value will not be set. */
                            nvram_card_ppv_data.viewed_flag= TRUE;

                            /* For subscription entitlement, FED shall be displayed as expiration date. */
                           nvram_card_ppv_data.expiration_date = purchase_info->final_expiration_date;

                            if (nvram_card_ppv_data.expiration_date == 0)
                            {
                                nvram_card_ppv_data.expiration_date =
                                    nvram_card_ppv_data.purchase_date + CLIENT_GetDefaultExpirationTime();
                            }
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                                " purchase_date[%x], expiration_date: [%x]", nvram_card_ppv_data.purchase_date,
                                nvram_card_ppv_data.expiration_date));
                        }
#endif
                        status = STORAGE_API_PutCardPPVData(&nvram_card_ppv_data,
                                    (USHORT)(purchase_info->nvram_slot_number - FIRST_NVRAM_PPV_SLOT));

                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                            " STORAGE_API_PutCardPPVData Status = %d ", status));
                    }
#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
                    /* If PPV card slot data successfully wriiten to NVRAM */
                    if ((status == OK) && (loc != NULL) && (loc->loc_type == LOCATOR_TYPE_GROUP_CONTENT))
                    {
                        memcpy(nv_content_id.content_identifier, loc->content_identifier,
                               EPGE_NV_MAX_LOCATOR_URI_LENGTH);

                        status = STORAGE_API_PutUnifiedContentIdentifier(&nv_content_id,
                            (USHORT)(purchase_info->nvram_slot_number - FIRST_NVRAM_PPV_SLOT));

                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                            " STORAGE_PutUnifiedContentIdentifier content_identifier[%s] Status = %d ",
                            loc->content_identifier,  status));
                    }
#endif /* FEATURE_ENABLE_SUBSCRIPTION_HISTORY */

                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                        "Error :Failed to set NVRAM BOOKED PROGREM HISTORY info"));
                }
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                    "Error :Selected Slot number is not in the range"));
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
                "Error :Either Purchase info is NULL or Selected event is not a PPV event"));
            status = ERROR;
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "BookAndStoreHistoryInNVRAM: ",
            "Error :No free NVRAM slot for set History information"));
        status = ERROR;
    }
    return status;
}

XSTATUS getXtvLocatorFromDvbLocator(_in_ LOCATOR *dvb_evt_locator,
    _in_ ULONG xtv_filter_type, _out_ LOCATOR *xtv_event_locator)
{
    XTV_EVENT_LIST xtv_evt_list = {0};
    XTV_EVENT_FILTER xtv_evt_filter = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XULONG total_events_in_view = 0;

    /* To get number of bookings in that list */
    xtv_evt_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK |\
                                             XTV_EVENT_FILTER_XFILTER_EVENT_MASK;

    xtv_evt_filter.xtv_evt_filter_xfilter_type = (XULONG)xtv_filter_type;
    xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
    xtv_evt_filter.xtv_evt_filter_locator = *dvb_evt_locator;

    if (XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER == xtv_filter_type)
    {
        cat_handle = LPSXCTLGSER_GetXTVReviewBufferCatalogHandle();
    }
    else
    {
        cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    }
    LPSXCTLGSER_GetXTVEventListSize(cat_handle, &total_events_in_view);

    xtv_evt_list.xtv_event_id_list = (XPROGRAM_ID *)APIMalloc(total_events_in_view * sizeof(XPROGRAM_ID));
    xtv_evt_list.xtv_event_id_list_size = total_events_in_view;

    if (NULL != xtv_evt_list.xtv_event_id_list)
    {
        if ((XSTATUS_OK == LPS_API_GetEventList(&xtv_evt_filter, &xtv_evt_list))
            && (0 < xtv_evt_list.xtv_event_id_list_size))
        {
            xtv_event_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_locator->origin_type = ORIGIN_TYPE_LOCAL;
            xtv_event_locator->loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[0];
            xstatus = XSTATUS_OK;
        }

        APIFree(xtv_evt_list.xtv_event_id_list);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getXtvLocatorFromDvbLocator: ",
        " Event list size: %d ", xtv_evt_list.xtv_event_id_list_size));
    return xstatus;
}

static XSTATUS SetChangeStrategy(_in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
                                 _in_ XTV_BOOKING_STATUS booking_status,
                                 _in_ XTV_BOOKING_TYPE new_booking_type,
                                 _in_ ULONG existing_prog_id)
{
    DBP_CONTENT_ELEMENT filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;

    DBP_CONTENT_ELEMENT  update_content = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY update_prop[STRATEGY_CHANGE_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    XBOOL is_rb_recording               = XFALSE;
    ULONG *indx                         = NULL;
    XSTATUS xstatus                     = XSTATUS_OK;

    do
    {
        if (DBP_INVALID_PROGRAM_ID == existing_prog_id)
        {
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetChangeStrategy: ",
                " ERROR!!! CALLED WITH INVALID PROGRAM ID "));
            xstatus = XSTATUS_ERROR;
            break;
        }

        update_content.content_property = &update_prop[0];
        indx = &update_content.num_of_properties;

        DBP_StartChangeProcess(existing_prog_id);

        if (booking_status == XTV_BOOKING_STATUS_RESUME_RECORDING)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetChangeStrategy: ",
                " RESUMING THE RECORDING"));

            LPSDP_GetXTVEventReviewBufferInfo(event_program_loc, &is_rb_recording);

            if (is_rb_recording == XFALSE)
            {
                DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TEMP_BOOKED, XTRUE, *indx);
            }
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_RECORD_RESUME, XTRUE, *indx);
        }
        else if (booking_status == XTV_BOOKING_STATUS_CHANGE_STRATEGY)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetChangeStrategy: ",
                " CHANGING BOOKING STRATEGY"));
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TEMP_BOOKED, XTRUE, *indx);
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_RECORD_RESUME, XFALSE, *indx);
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_RECORD, XFALSE, *indx);
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_REMIND, XFALSE, *indx);

            if ((new_booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD) ||
                (new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)  ||
                (new_booking_type == XTV_BOOKING_TYPE_SERIES) ||
                (new_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD))
            {
                /* CQ174319: only Booking upgrading is handled here so that to query for the
                    new program handle if it changes (if the reminder program is already part of review buffer) */
                DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, *indx);
            }
        }

        /* Fill Filter properties */
        filter_content_element.content_property = &filter_prop;

        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_PROGRAMID, existing_prog_id,
            filter_content_element.num_of_properties);

        DBP_UpdateContent(&filter_content_element, &update_content, NUM_OF_CONTENTS_01);
    } while(FALSE);

    return xstatus;
}

#ifdef PPVR_SERIES_SUPPORTED
static STATUS getBookingSeriesCridInfo(CRID_INFO *crid_info,_in_ LOCATOR *event_loc)
{
    STATUS status = ERROR;

    /* Create the crid information */
    if(event_loc != NULL )
    {
        status = APISchGetSeriesCridInfo(event_loc->loc.evt_ref, crid_info);
    }

    return status;
}
#endif

static void ExtractXpushEventNameFromTitle(_in_ XCATHANDLE catalog_handle,
                                           _in_ XPROGHANDLE program_handle)
{
    XSTATUS status = XSTATUS_ERROR;
    XUCHAR event_title[MAX_SERIES_EVENT_NAME] = {0};
    XUCHAR event_name[MAX_SERIES_EVENT_NAME] = {0} ;
    USHORT length = MAX_SERIES_EVENT_NAME ;

    status = LPSXCTLGSER_GetXTVEventName(catalog_handle, program_handle, event_title, &length);
    if (status == XSTATUS_OK)
    {
        status = LPSSIGNUP_ExtractEventName(event_title, event_name);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractXpushEventNameFromTitle: ",
            " <LPSSIGNUP_ExtractEventName EventName = %s>", event_name));

        if (XSTATUS_OK == status)
        {
            APIStrLen(event_name, &length);
            /* Not updating the xstatus of the below API because it is just to extract the Event name from the entire string
            and set only the Event name with XTV if it is successfully converted to user quata */
            status = LPSXCTLGSER_SetXTVEventName(catalog_handle, program_handle, event_name, length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractXpushEventNameFromTitle: ",
                " <LPSXCTLGSER_SetXTVEventName status = %d>", status));
        }
    }
}

static XSTATUS getContentInstanceIDFromEventLoc(_in_ LOCATOR *event_loc, UBYTE *identifier, USHORT *len)
{

    XSTATUS xstatus = XSTATUS_OK;

    *len = sprintf((char *)identifier, "dvb://%hu.%hu.%hu;%hu", (event_loc->loc.evt_ref.original_network_id),
                                 (event_loc->loc.evt_ref.transport_stream_id),
                                 (event_loc->loc.evt_ref.service_id),
                                 (event_loc->loc.evt_ref.event_id));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getContentInstanceIDFromEventLoc: ",
    "Content/Instance ID[%s], status:%d",identifier,xstatus));

    *len +=1;

    return xstatus;

}

#ifndef ENABLE_IBSI_SUPPORT
#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
static XSTATUS setBookingMediaInfoProperty(_in_ LOCATOR *event_loc,
        _in_ XTV_BOOKABLE_EVENT *event_info,  _out_ DBP_CONTENT_ELEMENT *update_content)
{

    static UBYTE media[MAX_MEDIA_SIZE] = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT media_len = 1024;
    DBP_CONTENT_PROPERTY *update_prop           = NULL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
            "setBookingMediaInfoProperty", "Entry"));

    /* PPVR_NEXT_SPRINT
       Get Event Media information from EventDB and populate PVR DB
       Make sure only those media objects are added in PVR which is
       mentioned in configuration (TODO) */

    update_prop = update_content->content_property;

    if(event_info->media_info.num_of_media_objects > 0)
    {
        media_len = sprintf((char *)media, "%s", event_info->media_info.media_data[0].media_uri);
        xstatus = XSTATUS_OK;
    }
    else
    {
        /* TODO: These function will get changed after Data Provider's DB module's refactoring. */
        if (DP_API_STATUS_OK == PVRDB_GetMediaObject(media, &media_len, event_loc))
        {
            xstatus = XSTATUS_OK;
        }
    }

    if (media_len && xstatus == XSTATUS_OK)
    {
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EVENT_MEDIA,
            media, media_len, update_content->num_of_properties);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
            "event_media : %s, length : %d", media, media_len));
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
            "No Event Media Found"));
        /* even if fetching media info fails, book should still proceed hence return success. */
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}
#endif
#endif /* ENABLE_IBSI_SUPPORT */

#ifdef ENABLE_IBSI_SUPPORT
XSTATUS LPS_API_AddIBSIContentID(_in_ LOCATOR *event_loc,
                                _out_ DBP_CONTENT_ELEMENT *update_content)
{
    DVB_EVENT_IBSI_BOOKING_INFO ibsi_event_info         = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    if (OK == LPSDVBEIM_GetIBSIEventInfo(event_loc, &ibsi_event_info))
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
            EMD_PLANNER_PROP_RMD_CONTENT_ID, ibsi_event_info.content_id,
            update_content->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
            EMD_PLANNER_PROP_RMD_CONTENT_ID_EXPIRY, ibsi_event_info.content_id_expiry_date,
            update_content->num_of_properties);
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}
#endif

static XSTATUS setContentIDProperties(_in_ LOCATOR *event_loc,
                                      _in_ UBYTE *contentID,
                                      _in_ UBYTE *instanceID,
                                      _out_ DBP_CONTENT_ELEMENT *update_content)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT contentID_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
    USHORT instanceID_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
    DBP_CONTENT_PROPERTY *update_prop = NULL;

    update_prop = update_content->content_property;
    xstatus = LPSDVBEIM_GetContentID(event_loc,contentID,&contentID_len);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setContentIDProperties: ",
             " LPSDVBEIM_GetContentID:xstatus:%d", xstatus));
    if(xstatus != XSTATUS_OK)
    {
        xstatus = getContentInstanceIDFromEventLoc(event_loc,contentID,&contentID_len);
    }
    xstatus = LPSDVBEIM_GetInstanceID(event_loc,instanceID,&instanceID_len);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setContentIDProperties: ",
        " LPSDVBEIM_GetInstanceID:xstatus:%d", xstatus));
    if(xstatus != XSTATUS_OK)
    {
        xstatus = getContentInstanceIDFromEventLoc(event_loc,instanceID,&instanceID_len);
    }

    DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CONTENTID,
            contentID, contentID_len, update_content->num_of_properties);
    DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_INSTANCE_ID,
            instanceID, instanceID_len, update_content->num_of_properties);

    return xstatus;
}

static XSTATUS
    setBookingEventInfoProperties(_in_ LOCATOR *event_loc,
        _in_ LPS_BOOKABLE_EVENT_INFO *event_info,  _out_ DBP_CONTENT_ELEMENT *update_content)
{
    EXTENDED_EVENT_INFO ext_event_info                                  = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]                  = {0};
    static UBYTE default_event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]   = {0};
    UBYTE event_synopsis[SYNOPSIS_MAX_SIZE + 1]                         = {0};
    XUCHAR *title               = NULL;
    USHORT length               = 0;
    XSTATUS xstatus             = XSTATUS_ERROR;
    DBP_CONTENT_PROPERTY *update_prop           = NULL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "setBookingEventInfoProperties", "Entry"));

    do
    {
        if (NULL == update_content)
            break;

        update_prop = update_content->content_property;

        DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, CU_CONTENT_SOURCE_LOCAL, update_content->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE, XTRUE, update_content->num_of_properties);

        /* 1 - setting Event name. its primary property so if its fail then booking should fail*/
        if (event_info->evt_grid.event_title == NULL)
        {
            xstatus = XSTATUS_ERROR;
            break;
        }

        xstatus = APIStrLen(event_info->evt_grid.event_title, &length);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
            "title length[%d]",length));

        /* Check status since consumer memory is used */
        if ((length <= 1) && (xstatus == XSTATUS_OK))
        {
            ext_event_info.event_title = event_title;
            ext_event_info.event_title_length = sizeof(event_title);
            ext_event_info.event_synopsis = event_synopsis;
            ext_event_info.event_synopsis_length = (UBYTE)sizeof(event_synopsis);

            ext_event_info.default_event_title_length = 0;

            xstatus = LPSDVBEIM_GetExtendedEventInfo(event_loc, &ext_event_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
                " LPSDVBEIM_GetExtendedEventInfo:xstatus:%d", xstatus));

            if ((xstatus == XSTATUS_OK) && (ext_event_info.event_title_length > 0) && (ext_event_info.event_title[0] != 0))
            {
                APIStrCpy(event_info->evt_grid.event_title, ext_event_info.event_title);
                length = ext_event_info.event_title_length;
            }
            else
            {
                xstatus = XSTATUS_ERROR;
            }
        }

        if (xstatus == XSTATUS_OK)
        {
            title = event_info->evt_grid.event_title;

            xstatus = LPSDP_MakeXTVEventName(title, length,
                                    &update_prop[0],
                                    &update_content->num_of_properties);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
                "LPSDP_MakeXTVEventName:: Title  Name : %s, title_length : %d, "
                "xstatus : %d", title, length, xstatus));
        }

        if (xstatus != XSTATUS_OK)
        {
            break;
        }

        /* All these properties are secondory property so if these fails then booking should not fail
         * and booking should be successful
         */
        if (NULL != event_info->evt_grid.synopsis)
        {
            length = 0;
            xstatus = APIStrLen(event_info->evt_grid.synopsis, &length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
                "synp length[%d]", length));

            /*
             * - Is Application provided data
             * - Is data locally fetched
             */
            if ((length > 1) && (xstatus == XSTATUS_OK))
            {
                /* Don't do. App data  */
            }
            else if (NULL == ext_event_info.event_synopsis)
            {
                ext_event_info.event_title = event_title;
                ext_event_info.event_title_length = sizeof(event_title);
                ext_event_info.event_synopsis = event_synopsis;
                ext_event_info.event_synopsis_length = (UBYTE)sizeof(event_synopsis);

                xstatus = LPSDVBEIM_GetExtendedEventInfo(event_loc, &ext_event_info);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventName: ",
                    " LPSDVBEIM_GetExtendedEventInfo:xstatus:%d", xstatus));
                if ((xstatus == XSTATUS_OK) && (ext_event_info.event_synopsis_length > 0))
                {
                    APIStrCpy(event_info->evt_grid.synopsis, ext_event_info.event_synopsis);
                    length = ext_event_info.event_synopsis_length;
                }
                else
                {
                    xstatus = XSTATUS_ERROR;
                }
            }
            else if ((xstatus == XSTATUS_OK) && (ext_event_info.event_synopsis_length > 0))
            {
                APIStrCpy(event_info->evt_grid.synopsis, ext_event_info.event_synopsis);
                length = ext_event_info.event_synopsis_length;
            }

            if (xstatus == XSTATUS_OK)
            {
                title = event_info->evt_grid.synopsis;
                xstatus = LPSDP_MakeXTVEventSynopsis(title,
                                                    length,
                                                    &update_prop[0],
                                                    &update_content->num_of_properties);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
                    "LPSDP_MakeXTVEventSynopsis:: event_synopsis : %s, title_length : %d, "
                    "xstatus : %d", title, length, xstatus));
            }
        }

        /* TODO: In case of implementation in lps_dvbeim_new.c,
         * it does not respect the memory passed by the caller.
         * Also in case if any other user have invoked LPSDVBEIM_GetExtendedEventInfo,
         * the data will be lost. So, it is better to have copy of the data in the static variable.
         * otherwise data stored in the update_prop will be lost.
         * TECH DEBT will be created to resolve it
         */

        /*Fetching the details for the default event title*/
        {
            ext_event_info.event_title = event_title;
            ext_event_info.event_title_length = sizeof(event_title);
            ext_event_info.event_synopsis = event_synopsis;
            ext_event_info.event_synopsis_length = (UBYTE)sizeof(event_synopsis);

            ext_event_info.default_event_title = default_event_title;
            ext_event_info.default_event_title_length = sizeof(default_event_title);

            xstatus = LPSDVBEIM_GetExtendedEventInfo(event_loc, &ext_event_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
                " LPSDVBEIM_GetExtendedEventInfo:xstatus:%d", xstatus));

            if ((xstatus == XSTATUS_OK) && (ext_event_info.default_event_title_length > 0))
            {
                APIStrCpy(default_event_title, ext_event_info.default_event_title);

                /* Pass the exact length without null bytes */
                ext_event_info.default_event_title_length = strnlen_s(
                        (const char *)default_event_title, ext_event_info.default_event_title_length);

                xstatus = LPSDP_MakeXTVDefaultEventName(default_event_title,
                                        ext_event_info.default_event_title_length,
                                        &update_prop[0],
                                        &update_content->num_of_properties);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
                    "LPSDP_MakeXTVDefaultEventName:: Default Title  Name : %s, default_title_length : %d, "
                    "xstatus : %d", default_event_title, ext_event_info.default_event_title_length, xstatus));
            }
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setBookingEventInfoProperties: ",
            "xstatus : %d", xstatus));

        xstatus = XSTATUS_OK;

    }while(FALSE);

    return xstatus;
}

#ifdef ENABLE_IBSI_SUPPORT
static XSTATUS DoIBSIEventBooking(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                              _in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _in_out_ XTV_BOOKING_STATUS *booking_state,
                              _in_ ULONG program_id)
{
    XSTATUS         xstatus = XSTATUS_OK;
    XULONG          new_program_id = DBP_INVALID_PROGRAM_ID;
    SYSTEM_STATUS sys_status                    = DP_API_STATUS_NOT_OK;
    LOCATOR *event_loc                          = NULL;
    DVB_EVENT_REF   event_ref = {0};
    XTV_BOOKING_TYPE booking_type               = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    DBP_CONTENT_ELEMENT filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    LPS_BOOKABLE_EVENT_INFO     *event_info = NULL;
    DVB_SERVICE_INFO            *service_info = NULL;
    EXTENDED_DVB_SERVICE_INFO   *ext_service_info = NULL;
#ifdef PPVR_SERIES_SUPPORTED
    CRID_INFO   crid_info = {0};
    ULONG       ansi_exp_time = 0;
    NDS_TIME    nds_time = {0};
    USHORT      length = 0;
    ULONG       episode_number = 0;
#endif
    STATUS  status = ERROR;
    BOOLEAN is_UpdateRequest = FALSE;
    BOOLEAN is_BookingInfoAvailable = FALSE;
    UBYTE   ca_service_data[CA_SERV_DATA_LENGTH] = {0};
    UBYTE contentID[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE instanceID[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
#ifdef FEATURE_HEP_BILL_ON_VIEW
    XTV_EVENT_REPORTED_VIEWED_INFO report_viewed = {0};
    ULONG       len_report_viewed = sizeof(report_viewed);
    SYSTEM_STATUS view_info_status = DP_API_STATUS_NOT_OK;
#endif /*FEATURE_HEP_BILL_ON_VIEW*/


    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DoIBSIEventBooking", "Entry"));

    event_loc = &(bookable_event->event_loc);
    event_info = &(bookable_event->event_info);
    service_info = &(bookable_event->service_info);
    ext_service_info = &(bookable_event->ext_service_info);

    booking_type = (XTV_BOOKING_TYPE)booking_option->event_booking_type;
    /* Here only DVB event type is handled. Based on the use case, we need to handle for other types*/
    if (event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        service_info->serv_ref.service_id = event_loc->loc.evt_ref.service_id;
        service_info->serv_ref.transport_stream_id = event_loc->loc.evt_ref.transport_stream_id;
        service_info->serv_ref.original_network_id = event_loc->loc.evt_ref.original_network_id;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                "*booking_type = %d", booking_type));
    
    /* Link the properties */
    update_content_element.content_property = &update_prop[0];

    /* Fill Filter properties */
    filter_content_element.content_property = &filter_prop;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
        "*booking_state = %d program_id %ld", *booking_state, program_id));

    if ((DBP_INVALID_PROGRAM_ID != program_id) &&
        ((*booking_state == XTV_BOOKING_STATUS_RESUME_RECORDING)||
            (*booking_state == XTV_BOOKING_STATUS_CHANGE_STRATEGY)))
    {
        is_UpdateRequest = TRUE;
    }

    if (is_UpdateRequest == TRUE)
    {
        xstatus = SetChangeStrategy(prog_event_loc, *booking_state, booking_type, program_id);

#ifdef FEATURE_OPEN_APP_SUPPORT
        if ((XSTATUS_OK == xstatus) && (*booking_state == XTV_BOOKING_STATUS_RESUME_RECORDING))
        {
            LOCATOR xtv_locator;

            xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_locator.loc.xtv_prog_id = program_id;
            LPS_API_UnlinkBookingFromSeries(&xtv_locator);
        }
#endif

        if ((XSTATUS_OK == xstatus) && (XTV_BOOKING_STATUS_CHANGE_STRATEGY == *booking_state))
        {
            /* Search the catalog again, since the Upgrading the booking process may change the program handle
               if the program is already part of review buffer */
            xstatus = LPSDP_GetOnlyShowableProgramIDFromLoc(
                                                prog_event_loc,
                                                TRUE,
                                                &new_program_id);

            if((xstatus == XSTATUS_OK) && (new_program_id != DBP_INVALID_PROGRAM_ID) &&
                (new_program_id != program_id))
            {
                /* ULive01494286  Previously on Upgrading the booking process, when the program was already part
                 of review buffer, the approach was to change the program handle, remove the reminder entry
                 permanently and during revert process create new reminder entry. But now when reminder is
                 upgraded to record, xtv will change the visibility property between reminder and record(where
                 RB is visible and reminder is invisible). Reverting changes is to change the visibility property again.
                 Hence we need to retain the original reminder program handle in case the user cancels the Upgrade, */
                DBP_FinishChangeProcess(program_id, TRUE);
                program_id = new_program_id;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                    "Upgrading process has changed the program handle new_program_id = %ld ",
                    new_program_id));
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                    "SetChangeStrategy status = %d existing_prog_id %ld", xstatus, program_id));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                "status[%d]", xstatus));
    if (xstatus == XSTATUS_OK)
    {

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property ,
            EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, CU_CONTENT_SOURCE_LOCAL, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
            EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE, XTRUE, update_content_element.num_of_properties);

        if (NULL != event_info->ibsi_event_info.event_name)
        {
            xstatus = LPSDP_MakeXTVEventName(event_info->ibsi_event_info.event_name, 
                                        event_info->ibsi_event_info.event_name_length,
                                        update_content_element.content_property,
                                        &update_content_element.num_of_properties);
        }
        if (NULL != event_info->ibsi_event_info.event_description)
        {
            xstatus = LPSDP_MakeXTVEventSynopsis(event_info->ibsi_event_info.event_description, 
                                        event_info->ibsi_event_info.event_description_length,
                                        update_content_element.content_property,
                                        &update_content_element.num_of_properties);
        }
        is_BookingInfoAvailable =(xstatus==X_OK )? TRUE : FALSE;

        xstatus |= setContentIDProperties(event_loc,
                                          contentID,
                                          instanceID,
                                          &update_content_element);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                    " Status = %d", xstatus));

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
            EMD_PLANNER_PROP_RMD_CONTENT_ID, event_info->ibsi_event_info.content_id,
            update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
            EMD_PLANNER_PROP_RMD_CONTENT_ID_EXPIRY, event_info->ibsi_event_info.content_id_expiry_date,
            update_content_element.num_of_properties);

    }
    /*If event information is not available, do not book the entry*/
    if ((is_UpdateRequest == FALSE) && (is_BookingInfoAvailable == FALSE))
    {
        return  XSTATUS_ERROR;
    }

    (void) LPSDP_MakeXTVBookingProperties(program_id, *booking_state,
                        booking_option, &update_content_element, ca_service_data, event_loc, prog_event_loc);

    (void) LPSDP_MakeXTVBookingServiceInfoProperties(service_info, ext_service_info,
                        &update_content_element);

    /* Setting the EPG private data to XTV */
    /* For IP event the epg info bit will be set in ENGAPIXTVEimBookIPEvent() */
    if ((EPGE_MAX_EPG_BIT_INFO_LENGTH > 0) &&
        ((event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)||
        (event_loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)||
        (event_loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)))
    {
        if (status == OK)
        {
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EPG_INFO_BITS,
                event_info->ibsi_event_info.epg_info_bits, EPGE_MAX_EPG_BIT_INFO_LENGTH+1,
                update_content_element.num_of_properties);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                " EPG info bit is set."));
        }
    }

    if (event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_PARENTAL_RATING,
                                    event_info->ibsi_event_info.event_rating, update_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_GENRE,
                                    event_info->ibsi_event_info.genre, update_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SUBGENRE,
                                    (event_info->ibsi_event_info.sub_genre), update_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CONTENT_FLAG,
                                    event_info->evt_grid.event_content, update_content_element.num_of_properties);
    }

    /* CQ636515 - Setting the catalog property if EPG properties are set.*/
        /*need not check the return status of this API as it should not affect other functions.*/
    DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED, XTRUE, update_content_element.num_of_properties);

#ifdef PPVR_SERIES_SUPPORTED
    /* If the booking type is serie, then set series crid information to PVR DB*/
    (void)getBookingSeriesCridInfo(&crid_info,event_loc);

    if(crid_info.series_id != ILLEGAL_SERIES_ID)
    {

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CRID,
                                crid_info.upid, update_content_element.num_of_properties);

        nds_time.mjd  = crid_info.upid_exp_date;
        nds_time.mutc = 0;
        APINdsTimeToAnsiTimeType(&nds_time, &ansi_exp_time);

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CRID_EXP_DATE,
                                ansi_exp_time, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SERIES_ID,
                                crid_info.series_id, update_content_element.num_of_properties);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
            "set series info series_id = %d",crid_info.series_id ));

    }

    if (NULL != event_info->ibsi_event_info.event_name)
    {
        xstatus = APIStrLen(event_info->ibsi_event_info.event_name, &length);
        episode_number = DBP_UTIL_GetEpisodeNumberFromEventTitle(
                                      event_info->ibsi_event_info.event_name, length);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
            "xstatus of APIStrLen[%x] length[%d] episode_number[%d]", xstatus, length, episode_number));
        if (0 != episode_number)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_LINEAR_EPISODE_NUMBER,
                              episode_number, update_content_element.num_of_properties);
        }
    }

#endif

    if ((booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
        (booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
        (booking_option->event_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_IS_REMINDER_SHOWN, XFALSE, update_content_element.num_of_properties);
    }

    if (is_UpdateRequest == FALSE)
    {
        /*This is an add request*/
        xstatus = LPSDP_MakeAddEvent(prog_event_loc, booking_type,
                &(booking_option->event_ppv_data),
                &update_content_element, &event_ref);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                    "LPSDP_MakeAddEvent  Status = %d",  xstatus));

        if (!SYSTEM_STATUS_IS_OK(sys_status = DBP_AddContent(&update_content_element, 1, &program_id)))
        {
            xstatus = XSTATUS_ERROR;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "DoIBSIEventBooking: ",
                "Failed to add content"));
        }

        if(sys_status == DP_API_STATUS_MAX_LIMIT_REACHED)
        {
            *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
            xstatus = XSTATUS_ERROR;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                    "sys_status = 0x%x xstatus = %u",  sys_status, xstatus));
    }

    if (xstatus == XSTATUS_OK)
    {
        if (program_id == DBP_INVALID_PROGRAM_ID)
        {
            /* Get prog id */
            xstatus = LPSDP_GetXTVEventProgramIDFromLoc(prog_event_loc,
                                                        TRUE,
                                                        &program_id);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
                    "LPSDP_GetXTVEventProgramIDFromLoc: status[%d] program_id[%u] time[0x%x]", xstatus, program_id,
                    prog_event_loc->xtv_event_start_time.time));
        booked_xtv_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
        booked_xtv_event_loc->loc.xtv_prog_id = program_id;
    }
#ifdef FEATURE_HEP_BILL_ON_VIEW
    if (xstatus == XSTATUS_OK)
    {
        if (FALSE == is_UpdateRequest)
        {
            is_UpdateRequest = TRUE;
            update_content_element.num_of_properties = 0;
        }

        booking_option->event_ppv_data.xtv_event_locator.loc.xtv_prog_id = program_id;
        view_info_status = LPSDP_MakePPVAuxilaryInfo(&(booking_option->event_ppv_data), &update_content_element, &report_viewed, &len_report_viewed);
        if(!(SYSTEM_STATUS_IS_OK(view_info_status)))
        {
            is_UpdateRequest = FALSE;
        }
    }
#endif/* FEATURE_HEP_BILL_ON_VIEW */

    if (is_UpdateRequest == TRUE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_PROGRAMID, program_id,
            filter_content_element.num_of_properties);

        sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoIBSIEventBooking: ",
            "DBP_UpdateContent status = 0x%x program_id[%u]", sys_status, program_id));
    }
    UpdateNextReminderEvent();
    LPSXCTLGSER_UpdateReminders();

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DoIBSIEventBooking", "Exit"));

    return SYSTEM_STATUS_TO_XSTATUS(sys_status);
}

#else
static XSTATUS DoEventBooking(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                              _in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _in_out_ XTV_BOOKING_STATUS *booking_state,
                              _in_ ULONG program_id)
{
    XSTATUS         xstatus = XSTATUS_OK;
    XULONG          new_program_id = DBP_INVALID_PROGRAM_ID;
    SYSTEM_STATUS sys_status                    = DP_API_STATUS_NOT_OK;
    LOCATOR *event_loc                          = NULL;
    DVB_EVENT_REF   event_ref = {0};
    XTV_BOOKING_TYPE booking_type               = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    DBP_CONTENT_ELEMENT filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    LPS_BOOKABLE_EVENT_INFO     *event_info = NULL;
    DVB_SERVICE_INFO            *service_info = NULL;
    EXTENDED_DVB_SERVICE_INFO   *ext_service_info = NULL;
#ifdef PPVR_SERIES_SUPPORTED
    CRID_INFO   crid_info = {0};
    ULONG       ansi_exp_time = 0;
    NDS_TIME    nds_time = {0};
    USHORT      length = 0;
    ULONG       episode_number = 0;
#endif
#ifdef FEATURE_EXT_EVENT_INFO
    EXTENDED_EVENT_DESCRIPTION  extended_event_descr = {0};
    ULONG   evt_start_time = 0;
#endif /*FEATURE_EXT_EVENT_INFO*/
    STATUS  status = ERROR;
    UBYTE   epg_info_data[EPGE_MAX_EPG_BIT_INFO_LENGTH+1] = {0};
    BOOLEAN is_UpdateRequest = FALSE;
    BOOLEAN is_BookingInfoAvailable = FALSE;
    UBYTE   ca_service_data[CA_SERV_DATA_LENGTH] = {0};
    UBYTE contentID[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE instanceID[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
#ifdef FEATURE_HEP_BILL_ON_VIEW
    XTV_EVENT_REPORTED_VIEWED_INFO report_viewed = {0};
    ULONG       len_report_viewed = sizeof(report_viewed);
    SYSTEM_STATUS view_info_status = DP_API_STATUS_NOT_OK;
#endif /*FEATURE_HEP_BILL_ON_VIEW*/


    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DoEventBooking", "Entry"));

    event_loc = &(bookable_event->event_loc);
    event_info = &(bookable_event->event_info);
    service_info = &(bookable_event->service_info);
    ext_service_info = &(bookable_event->ext_service_info);

    booking_type = (XTV_BOOKING_TYPE)booking_option->event_booking_type;
    /* Here only DVB event type is handled. Based on the use case, we need to handle for other types*/
    if (event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        service_info->serv_ref.service_id = event_loc->loc.evt_ref.service_id;
        service_info->serv_ref.transport_stream_id = event_loc->loc.evt_ref.transport_stream_id;
        service_info->serv_ref.original_network_id = event_loc->loc.evt_ref.original_network_id;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                "*booking_type = %d", booking_type));
    /* Link the properties */
    update_content_element.content_property = &update_prop[0];

    /* Fill Filter properties */
    filter_content_element.content_property = &filter_prop;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
        "*booking_state = %d program_id %ld", *booking_state, program_id));

    if ((DBP_INVALID_PROGRAM_ID != program_id) &&
        ((*booking_state == XTV_BOOKING_STATUS_RESUME_RECORDING)||
            (*booking_state == XTV_BOOKING_STATUS_CHANGE_STRATEGY)))
    {
        is_UpdateRequest = TRUE;
    }

    if (is_UpdateRequest == TRUE)
    {
        xstatus = SetChangeStrategy(prog_event_loc, *booking_state, booking_type, program_id);

#ifdef FEATURE_OPEN_APP_SUPPORT
        if ((XSTATUS_OK == xstatus) && (*booking_state == XTV_BOOKING_STATUS_RESUME_RECORDING))
        {
            LOCATOR xtv_locator;

            xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_locator.loc.xtv_prog_id = program_id;
            LPS_API_UnlinkBookingFromSeries(&xtv_locator);
        }
#endif

        if ((XSTATUS_OK == xstatus) && (XTV_BOOKING_STATUS_CHANGE_STRATEGY == *booking_state))
        {
            /* Search the catalog again, since the Upgrading the booking process may change the program handle
               if the program is already part of review buffer */
            xstatus = LPSDP_GetOnlyShowableProgramIDFromLoc(
                                                prog_event_loc,
                                                TRUE,
                                                &new_program_id);

            if((xstatus == XSTATUS_OK) && (new_program_id != DBP_INVALID_PROGRAM_ID) &&
                (new_program_id != program_id))
            {
                /* ULive01494286  Previously on Upgrading the booking process, when the program was already part
                 of review buffer, the approach was to change the program handle, remove the reminder entry
                 permanently and during revert process create new reminder entry. But now when reminder is
                 upgraded to record, xtv will change the visibility property between reminder and record(where
                 RB is visible and reminder is invisible). Reverting changes is to change the visibility property again.
                 Hence we need to retain the original reminder program handle in case the user cancels the Upgrade, */
                DBP_FinishChangeProcess(program_id, TRUE);
                program_id = new_program_id;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    "Upgrading process has changed the program handle new_program_id = %ld ",
                    new_program_id));
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    "SetChangeStrategy status = %d existing_prog_id %ld", xstatus, program_id));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                "status[%d]", xstatus));
    if (xstatus == XSTATUS_OK)
    {
        xstatus = setBookingEventInfoProperties(event_loc, event_info,
                &update_content_element);
        is_BookingInfoAvailable =(xstatus==X_OK )? TRUE : FALSE;
#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
        xstatus |= setBookingMediaInfoProperty(event_loc, bookable_event,
                                            &update_content_element);
#endif
        xstatus |= setContentIDProperties(event_loc,
                                          contentID,
                                          instanceID,
                                          &update_content_element);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    " Status = %d", xstatus));

    }
    /*If event information is not available, do not book the entry*/
    if ((is_UpdateRequest == FALSE) && (is_BookingInfoAvailable == FALSE))
    {
        return  XSTATUS_ERROR;
    }

    (void) LPSDP_MakeXTVBookingProperties(program_id, *booking_state,
                        booking_option, &update_content_element, ca_service_data, event_loc, prog_event_loc);

    (void) LPSDP_MakeXTVBookingServiceInfoProperties(service_info, ext_service_info,
                        &update_content_element);

    /* Setting the EPG private data to XTV */
    /* For IP event the epg info bit will be set in ENGAPIXTVEimBookIPEvent() */
    if ((EPGE_MAX_EPG_BIT_INFO_LENGTH > 0) &&
        ((event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)||
        (event_loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)||
        (event_loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)))
    {
        status = LPSDVBEIM_GetEPGInfoBits(event_loc,
                                          EPGE_MAX_EPG_BIT_INFO_LENGTH,
                                          epg_info_data);

        if (status == OK)
        {
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EPG_INFO_BITS,
                epg_info_data, EPGE_MAX_EPG_BIT_INFO_LENGTH+1,
                update_content_element.num_of_properties);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                " EPG info bit is set."));
        }
    }

    if (event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
#ifdef FEATURE_EXT_EVENT_INFO
        extended_event_descr.descr = NULL;

        extended_event_descr.len = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;

        APINdsTimeToAnsiTimeType(&event_info->evt_grid.start_date_time, &evt_start_time);

        status = LPSDVBEIM_GetExtendedEventDescription(event_loc, &(extended_event_descr.descr),
                                &(extended_event_descr.len), evt_start_time);

        if((extended_event_descr.descr != NULL) &&
           (extended_event_descr.len > 0) &&
           (status == OK))
        {
            LPSDP_MakeXTVExtEventDesc(extended_event_descr.descr,
                                         extended_event_descr.len,
                                         &update_prop[0],
                                         &update_content_element.num_of_properties);

            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EXTENDED_INFO,
                extended_event_descr.descr, extended_event_descr.len,
                update_content_element.num_of_properties);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                "No extended information for this event."));
        }
#endif /*FEATURE_EXT_EVENT_INFO*/

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_PARENTAL_RATING,
                                    event_info->evt_grid.event_rating, update_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_GENRE,
                                    ((event_info->evt_grid.user_nibble & 0xF0) >> 4), update_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SUBGENRE,
                                    (event_info->evt_grid.user_nibble & 0x0F), update_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CONTENT_FLAG,
                                    event_info->evt_grid.event_content, update_content_element.num_of_properties);
    }

    /* CQ636515 - Setting the catalog property if EPG properties are set.*/
        /*need not check the return status of this API as it should not affect other functions.*/
    DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED, XTRUE, update_content_element.num_of_properties);

#ifdef PPVR_SERIES_SUPPORTED
    /* If the booking type is serie, then set series crid information to PVR DB*/
    (void)getBookingSeriesCridInfo(&crid_info,event_loc);

    if(crid_info.series_id != ILLEGAL_SERIES_ID)
    {

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CRID,
                                crid_info.upid, update_content_element.num_of_properties);

        nds_time.mjd  = crid_info.upid_exp_date;
        nds_time.mutc = 0;
        APINdsTimeToAnsiTimeType(&nds_time, &ansi_exp_time);

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CRID_EXP_DATE,
                                ansi_exp_time, update_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SERIES_ID,
                                crid_info.series_id, update_content_element.num_of_properties);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "set series info series_id = %d",crid_info.series_id ));

    }

    if (NULL != event_info->evt_grid.event_title)
    {
        xstatus = APIStrLen(event_info->evt_grid.event_title, &length);
        episode_number = DBP_UTIL_GetEpisodeNumberFromEventTitle(
                                      event_info->evt_grid.event_title, length);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "xstatus of APIStrLen[%x] length[%d] episode_number[%d]", xstatus, length, episode_number));
        if (0 != episode_number)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_LINEAR_EPISODE_NUMBER,
                              episode_number, update_content_element.num_of_properties);
        }
    }

#endif

    if ((booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
        (booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
        (booking_option->event_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop,
            EMD_PLANNER_PROP_IS_REMINDER_SHOWN, XFALSE, update_content_element.num_of_properties);
    }

    if (is_UpdateRequest == FALSE)
    {
        /*This is an add request*/
        xstatus = LPSDP_MakeAddEvent(prog_event_loc, booking_type,
                &(booking_option->event_ppv_data),
                &update_content_element, &event_ref);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    "LPSDP_MakeAddEvent  Status = %d",  xstatus));

        if (!SYSTEM_STATUS_IS_OK(sys_status = DBP_AddContent(&update_content_element, 1, &program_id)))
        {
            xstatus = XSTATUS_ERROR;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "DoEventBooking: ",
                "Failed to add content"));
        }

        if(sys_status == DP_API_STATUS_MAX_LIMIT_REACHED)
        {
            *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
            xstatus = XSTATUS_ERROR;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    "sys_status = 0x%x xstatus = %u",  sys_status, xstatus));
    }

    if (xstatus == XSTATUS_OK)
    {
        if (program_id == DBP_INVALID_PROGRAM_ID)
        {
            /* Get prog id */
            xstatus = LPSDP_GetXTVEventProgramIDFromLoc(prog_event_loc,
                                                        TRUE,
                                                        &program_id);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    "LPSDP_GetXTVEventProgramIDFromLoc: status[%d] program_id[%u] time[0x%x]", xstatus, program_id,
                    prog_event_loc->xtv_event_start_time.time));
        booked_xtv_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
        booked_xtv_event_loc->loc.xtv_prog_id = program_id;
    }
#ifdef FEATURE_HEP_BILL_ON_VIEW
    if (xstatus == XSTATUS_OK)
    {
        if (FALSE == is_UpdateRequest)
        {
            is_UpdateRequest = TRUE;
            update_content_element.num_of_properties = 0;
        }

        booking_option->event_ppv_data.xtv_event_locator.loc.xtv_prog_id = program_id;
        view_info_status = LPSDP_MakePPVAuxilaryInfo(&(booking_option->event_ppv_data), &update_content_element, &report_viewed, &len_report_viewed);
        if(!(SYSTEM_STATUS_IS_OK(view_info_status)))
        {
            is_UpdateRequest = FALSE;
        }
    }
#endif/* FEATURE_HEP_BILL_ON_VIEW */

    if (is_UpdateRequest == TRUE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_PROGRAMID, program_id,
            filter_content_element.num_of_properties);

        sys_status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "DBP_UpdateContent status = 0x%x program_id[%u]", sys_status, program_id));
    }
    UpdateNextReminderEvent();
    LPSXCTLGSER_UpdateReminders();

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DoEventBooking", "Exit"));

    return SYSTEM_STATUS_TO_XSTATUS(sys_status);
}
#endif
/*Function to check whether booking event is current tuned live event */
static BOOLEAN IsCurrentTunedEvent(_in_ XTV_BOOKABLE_EVENT *bookable_event)
{
    LOCATOR current_live_locator = {0};
    ULONG evt_start_time = 0;
#ifndef ENABLE_IBSI_SUPPORT
    NDS_TIME evt_time= {0};
#endif
    ULONG curr_time = 0;
    ULONG evt_end_time = 0;
    BOOLEAN is_current_event = FALSE;
    CONTEXT_ID *context_id_list = NULL;
    USHORT number_of_contexts = 0;
    STATUS status = ERROR;
    USHORT list_index = 0;
    SERVICE_REF serv_ref = {0};

    status = LPSCONFIG_GetContextIdList(&context_id_list, &number_of_contexts);
    if (OK == status)
    {
        for (list_index = 0; (list_index < number_of_contexts); list_index++)
        {
            if (OK == LPSCONFIG_GetCurrentDecoderServiceLocator(context_id_list[list_index],
                        &current_live_locator))
            {
                serv_ref.service_id = bookable_event->event_loc.loc.evt_ref.service_id;
                serv_ref.transport_stream_id = bookable_event->event_loc.loc.evt_ref.transport_stream_id;
                serv_ref.original_network_id = bookable_event->event_loc.loc.evt_ref.original_network_id;

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsCurrentTunedEvent: ",
                    "CurrentLiveLocator[%d:%d:%d] booking_loc[%d:%d:%d]",
                    current_live_locator.loc.srv_ref.service_id,
                    current_live_locator.loc.srv_ref.transport_stream_id,
                    current_live_locator.loc.srv_ref.original_network_id,
                    (bookable_event->service_info).serv_ref.service_id,
                    (bookable_event->service_info).serv_ref.transport_stream_id,
                    (bookable_event->service_info).serv_ref.original_network_id));

                if(TRUE == LPS_UTIL_CompareDVBServiceRef(&current_live_locator.loc.srv_ref,
                    &serv_ref))
                {
                    LPS_UTIL_GetCurrentUTCTimeAsLong(&curr_time);
#ifndef ENABLE_IBSI_SUPPORT
                    evt_time.mjd = (bookable_event->event_info).evt_grid.start_date_time.mjd;
                    evt_time.mutc =(bookable_event->event_info).evt_grid.start_date_time.mutc;

                    APINdsTimeToAnsiTimeType(&evt_time, &evt_start_time);
                    evt_end_time = evt_start_time + (bookable_event->event_info).evt_grid.event_duration;
#else
                    evt_start_time = bookable_event->event_info.ibsi_event_info.start_date_time;
                    evt_end_time = evt_start_time + bookable_event->event_info.ibsi_event_info.duration;
#endif
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsCurrentTunedEvent: ",
                        "curr_time[%d] evt_start[%d] evt_end[%d]", curr_time, evt_start_time,
                        evt_end_time));

                    if (evt_start_time <= curr_time && evt_end_time >= curr_time)
                    {
                        is_current_event = TRUE;
                        break;
                    }
                }
            }
        }
    }

    return is_current_event;
}

static XSTATUS DoPreCheckForBookEvent ( _in_  XTV_BOOKABLE_EVENT *bookable_event,
                                        _in_  XTV_EVENT_BOOKING_OPTION *booking_option,
                                        _out_ XTV_BOOKING_STATUS *booking_state,
                                        _out_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                        _out_  XTV_BOOKING_TYPE *old_booking_type,
                                        _out_ ULONG *program_id)
{
    XUSHORT max_allowed_bookings    = 0;
    XSTATUS xstatus                 = XSTATUS_ERROR;
    ULONG total_count               = 0;
    LOCATOR        *loc                    = NULL;
    BOOLEAN        ret                      = TRUE;
    LOCATOR        service_locator = {0};
    BOOLEAN        event_expired = FALSE;
    NDS_TIME       event_start_time = {0};
    ULONG          event_duration = 0;

#ifndef ENABLE_IBSI_SUPPORT
    event_start_time = bookable_event->event_info.evt_grid.start_date_time;
    event_duration = bookable_event->event_info.evt_grid.event_duration;
#else
    APIAnsiTimeTypeToNdsTime(&(bookable_event->event_info.ibsi_event_info.start_date_time),&event_start_time);
    event_duration = bookable_event->event_info.ibsi_event_info.duration;
#endif
    xstatus = CheckForEventExpired(&event_start_time, event_duration, booking_option->event_booking_type, &event_expired);
    if((XSTATUS_OK == xstatus) && (TRUE == event_expired))
    {
        *booking_state = XTV_BOOKING_STATUS_EVENT_EXPIRED;
        return XSTATUS_ERROR;
    }

    loc = &(bookable_event->event_loc);
    LPS_UTIL_GetServiceLocatorFromEventLocator(loc,&service_locator);
    ret= LPS_API_IsHEVCBookingSupported(&service_locator);
    if (ret == FALSE)
    {
        xstatus = XSTATUS_ERROR;
     }
    else
    {
        xstatus = LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo(&(bookable_event->event_loc),
                          booking_option, &(bookable_event->event_info), prog_event_loc);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
            "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo Status = %d",  xstatus));

        if (xstatus == XSTATUS_OK)
        {
#ifndef ENABLE_INFINITE_UX_SUPPORT
            /*For Cardless feature, update the booking status if current tuned event is booked for record */
            if ((CLIENT_IsXtvSupportReqInCardlessOp() == TRUE) &&\
                (booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD))
            {
                if (IsCurrentTunedEvent(bookable_event) == TRUE)
                {
                    xstatus = GetCurrentSystemStatus(booking_state);
                }
            }
#else
            if ((booking_option->event_booking_type != XTV_BOOKING_TYPE_SCHEDULE_REMIND) &&
                (booking_option->event_booking_type != XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND))
            {
                xstatus = GetCurrentSystemStatus(booking_state);
            }
#endif
        }

        if (xstatus == XSTATUS_OK)
        {
            xstatus = GetScheduleEventBookedState(prog_event_loc, booking_option->event_booking_type,
                       booking_state, old_booking_type, program_id);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
               "Scheduler event booked status = %d & booking_state = %d ", xstatus, *booking_state));

            xstatus |= LPSXSETUP_GetNumberOfAllowedBookings(&max_allowed_bookings);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
               "max_allowed_bookings = %d, xstatus = %d", max_allowed_bookings, xstatus));

            if (xstatus == XSTATUS_OK)
            {
                if (booking_option->event_booking_type == XTV_BOOKING_TYPE_SERIES)
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
                        "XTV Booking Type is XTV_BOOKING_TYPE_SERIES"));

                    xstatus = LPSSIGNUP_GetNumberOfActiveSignups(&total_count);
                    if ((xstatus == XSTATUS_OK) && (total_count >= EPGE_MAX_NUM_COLLECTION_SIGNUP) )
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
                            "TotalNumOfSignupBooked:EPGE_MAX_NUM_COLLECTION_SIGNUP"));

                        *booking_state = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT ;
                        xstatus = XSTATUS_ERROR;
                    }
                }
                 /* Explicit check to Ensure that PPV booking reservation is available
                 [Non PPV booking should not exceed the booking max allowed Non PPV booking Limit] */
                 else if ((*booking_state == XTV_BOOKING_STATUS_NONE) &&
                            (booking_option->event_ppv_data.ppv_type == PPV_TYPE_UNKNOWN) &&
                            (LPSLIST_GetNumOfBookingsBasedonPPVFlag(FALSE) >=
                            (max_allowed_bookings - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)))
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
                    "XTV Booking State: XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT"));

                    *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
                    xstatus = XSTATUS_ERROR;
                }
            }
        }
    }
    return xstatus;
}

static XSTATUS GetCurrentSystemStatus(_out_ XTV_BOOKING_STATUS *booking_state)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LPS_CARD_ERR_STATE  card_err_status = LPS_CARD_ERR_STATE_NONE;

    card_err_status = LPSCONFIG_GetCardErrorStatus();
    switch(card_err_status)
    {
        case LPS_CARD_ERR_STATE_NOT_INSERTED:
            *booking_state = XTV_BOOKING_STATUS_CARD_NOT_INSERTED;
            break;

        case LPS_CARD_ERR_STATE_NOT_PAIRED:
            *booking_state = XTV_BOOKING_STATUS_CARD_NOT_PAIRED;
            break;

        case LPS_CARD_ERR_STATE_XTV_NOT_SUPPORTED:
            *booking_state = XTV_BOOKING_STATUS_XTV_NOT_SUPPORTED;
            break;

        case LPS_CARD_ERR_STATE_NONE:
            xstatus = XSTATUS_OK;
            break;

        default:
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetCurrentEventBookingStatus",
                "Unknown card_err_status = %ul\n",card_err_status));
            break;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetCurrentEventBookingStatus ",
        "  booking state = %d", *booking_state));
    return xstatus;
}

#ifdef FEATURE_ENABLE_SUBSCRIPTION_HISTORY
/*************************************************************************************************************
    Function to find a free nvram slot based on the following strategy:
    1. Find a free slot -> Slot will consider as free slot if NVRAM read will give status error for that.
       Initially all the slots [from 50 to 69] are free.
       We will start picking the slot from 50 until we reaches up to end [69].
       Now if no slot is free in nvram we need to find out best slot to delete/override.
    2.To find out the best slot to delete here we have three criteria
         (a) If duplicate entry
         (b) if criteria (a) fails, we will found out the event/asset that has least/oldest expiry date
         (c) if criteria (b) had conflict of same expiry date, use oldest purchase date among them.
     This best slot to delete will use to accommodate the next subscription history.

     This strategy ensures that maximum amount of recent purchase history could be maintained in the NVRAM.
     Algorithms is efficient to find a slot in only one pass of NVRAM.
*************************************************************************************************************/
static STATUS FindFreeNvramSubscriptionSlot(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
    _in_ LOCATOR *loc, _in_out_ BOOLEAN *is_duplicate)
{
    STATUS      status                  = ERROR;
    BOOLEAN     is_equal                = TRUE;
    UBYTE       free_slot               = INVALID_NVRAM_SLOT_NUMBER;
    UBYTE       best_slot_to_delete     = INVALID_NVRAM_SLOT_NUMBER;
    ULONG       best_slot_expiry_date   = 0;
    ULONG       best_slot_purchase_date = 0;
    USHORT      loop_index              = 0;
    USHORT      max_allowed_subscription_booking = EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
    NVRAM_CARD_SLOT_PPVDATA card_data       = {0};
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0,};
    NVRAM_BOOKED_PROGRAM_HISTORY    booked_prog = {0};
    LOCATOR     cu_loc = {0};

    if (loc == NULL)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramSubscriptionSlot: ",
            "Invalid input"));
        return ERROR;
    }

    /* At the end we should have found either a free slot or a slot that can be deleted.
       This will be used to store latest purchase data for history information*/
    for (loop_index = FIRST_NVRAM_SUBSCRIPTION_SLOT;
        (loop_index - FIRST_NVRAM_SUBSCRIPTION_SLOT) < max_allowed_subscription_booking;
        loop_index++)
    {
        if ((STORAGE_API_GetUnifiedContentIdentifier(&nv_content_id, (loop_index - FIRST_NVRAM_PPV_SLOT))== OK)
            /* As subscription area starts after PPV, hence while fetching the nvram card data for the
               corresponding history slot, difference shall be deducted. */
            && ((STORAGE_API_GetCardPPVData(&card_data, (loop_index - FIRST_NVRAM_PPV_SLOT)) == OK))
            && (STORAGE_API_GetBookedProgramHistory(&booked_prog, loop_index)== OK))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindFreeNvramSubscriptionSlot: ",
                " content_identifier at [%d] [%s]", (loop_index - FIRST_NVRAM_PPV_SLOT),
                nv_content_id.content_identifier));

            /*Duplicate check will make sure that same purchase data not occupied at two nvram slot*/
            if (OK ==  LPS_API_UTIL_GetLocatorFromCU(nv_content_id.content_identifier, &cu_loc) &&
               (card_data.purchase_date != NVRAM_ILLEGAL_LONG_VALUE))
            {
                /* Check for Duplicate. */
                if ((OK == LPS_UTIL_EqualLocator(&cu_loc, loc, &is_equal))
                    && (FALSE == is_equal))
                {
                    /* Check if this slot could be deleted */
                    /* criteria 2-(a): not duplicate */
                    /* criteria 2-(b): Not expired */
                    /* This slot satisfies deletion criteria (2-(c)).
                     * Now see if this is a better candidate than the previous slot found in this category
                     */
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindFreeNvramSubscriptionSlot: ",
                        " expiration_date: [%x] purchase_date: [%x]", card_data.expiration_date,
                        card_data.purchase_date));

                    if (best_slot_to_delete == INVALID_NVRAM_SLOT_NUMBER)
                    {
                        best_slot_to_delete     = loop_index;
                        best_slot_expiry_date   = card_data.expiration_date;
                        best_slot_purchase_date = card_data.purchase_date;
                    }
                    else if (best_slot_expiry_date > card_data.expiration_date)
                    {
                        best_slot_to_delete     = loop_index;
                        best_slot_expiry_date   = card_data.expiration_date;
                        best_slot_purchase_date = card_data.purchase_date;
                    }
                    else if (best_slot_expiry_date == card_data.expiration_date)
                    {     /*criteria 2-(c)*/
                        if (best_slot_purchase_date > card_data.purchase_date)
                        {
                            best_slot_to_delete     = loop_index;
                            best_slot_purchase_date = card_data.purchase_date;
                        }
                        else
                        {
                            /* Current slot is best to be deleted. */
                        }
                    }
                    else
                    {
                        /* Current slot is best to be deleted. */
                    }
                }
                else /* Criteria 2(a) failed. */
                {
                    /* Duplicate entry. */
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindFreeNvramSubscriptionSlot: ",
                        " Duplicate Entry. locator content_identifier: [%s]", loc->content_identifier));

                    *is_duplicate = TRUE;
                    free_slot = loop_index;
                    break;
                }
            }
            else /* Criteria 1 failed. */
            {
                /* Empty Slot.*/
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindFreeNvramSubscriptionSlot: ",
                    " LPS_API_UTIL_GetLocatorFromCU() failed."));
                free_slot = loop_index;
                break;
            }
        }
        else /* Criteria 1 failed. */
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindFreeNvramSubscriptionSlot: ",
                " Free slot found."));

            /* Error reading NVRAM. */
            free_slot = loop_index;
            break;/* No need to look further - we found free slot sucessfully */
        }
    }/*For loop ends*/

    /*After above for loop we have slot number with us that need to be used .*/

    /* Now take the slot that is best to be used according to the criteria that
     * we setted at begnning */
    if (*is_duplicate == TRUE)
    {
        purchase_info->nvram_slot_number = free_slot;
        status = OK;
    }
    else if (free_slot != INVALID_NVRAM_SLOT_NUMBER)
    {
        purchase_info->nvram_slot_number = free_slot;
        status = OK;
    }
    else if (best_slot_to_delete != INVALID_NVRAM_SLOT_NUMBER)
    {
        purchase_info->nvram_slot_number = best_slot_to_delete;

        /* reset the history, card data, Content Identifier nvram structure at this slot
         * with nvram defult values */
        ResetTheBookedEventFromPPVHistory(best_slot_to_delete);
        ResetTheCardPPVData(best_slot_to_delete);
        ResetNvramUnifiedContentIdentifier(best_slot_to_delete);
        status = OK;
    }
    else
    {
        /* Will not come ever, still Could not find any slot in NVRAM */
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramSubscriptionSlot: ",
            "Error: Not able to find any free slot"));
        status = ERROR;
    }
    return status;
}
#endif

static void UpdateProgramAndCatalogId(_out_ NVRAM_BOOKED_PROGRAM_HISTORY *nvram_ppv_history,
    _in_ LOCATOR *loc, _in_ USHORT catalog_id)
{
    if ((loc != NULL) && (nvram_ppv_history != NULL))
    {
        if (loc->loc_type == LOCATOR_TYPE_IP_EVENT)
        {
            nvram_ppv_history->program_id = loc->loc.ip_evt_loc.programme_id;
        }
        else if (loc->loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            nvram_ppv_history->program_id = loc->loc.xtv_prog_id;
        }
        else
        {
            nvram_ppv_history->program_id = 0;
        }
        nvram_ppv_history->catalog_id = catalog_id;
    }
    else
    {
        nvram_ppv_history->program_id    = 0;
        nvram_ppv_history->catalog_id    = 0;
    }
}

#ifdef FEATURE_ENABLE_GROUP_HISTORY
/* Below will add the Content Identifier in NVRAM */
static STATUS StoreContentIdentifierInNVRAM(_in_ LOCATOR *loc, _in_ UBYTE nvram_slot_number)
{
    STATUS status = ERROR;
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id  = {0,};

    if (loc != NULL)
    {
        /* If content identifier is not updated in locator (as in case of individual IPPV asset),
           it is better to get the correct one & update the same in NVRAM */
        if (loc->content_identifier[0] == '\0')
        {
            /* Status handling for below function is not required as this condition check
               is applicable for individual IPPV asset,where content identifier in locator
               structure is not updated */
            LPS_API_UTIL_GetContentIdentifierFromLocator(loc, loc->content_identifier);
        }

        memcpy(nv_content_id.content_identifier, loc->content_identifier,
            EPGE_NV_MAX_LOCATOR_URI_LENGTH);

        status = STORAGE_API_PutUnifiedContentIdentifier(&nv_content_id,
                    ((USHORT)nvram_slot_number - FIRST_NVRAM_PPV_SLOT));
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StoreContentIdentifierInNVRAM: ",
            " content_identifier: [%s]", loc->content_identifier));
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "StoreContentIdentifierInNVRAM: ",
            " Unified Content Identifier Information updated."));

    }
    else
    {
        /* Memory is not allocated to locator structure from Native layer*/
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "StoreContentIdentifierInNVRAM: ",
            " Locator is NULL "));
    }
    return status;
}
#endif

static XSTATUS GetScheduleEventBookedState(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                           _in_ XTV_BOOKING_TYPE new_booking_type,
                                           _out_ XTV_BOOKING_STATUS *booking_state,
                                           _in_ XTV_BOOKING_TYPE *old_booking_type,
                                           _out_ ULONG *program_id)
{
    XSTATUS                     xstatus         = XSTATUS_ERROR;
    XBOOL                       new_booking_rec_strategy    = TRUE;
    ULONG                       old_booking_rec_strategy    = TRUE;
    XTV_EVENT_STATUS_INFO       event_status_info = {0};
    EMD_PLANNER_PROP            prop = EMD_PLANNER_PROP_STRATEGY_RECORD;

    /* Initialize the request and result properties */
    xstatus = LPSDP_GetOnlyShowableProgramIDFromLoc(
                                        prog_event_loc,
                                        TRUE,
                                        program_id);

    if ((xstatus == XSTATUS_OK) && (*program_id != DBP_INVALID_PROGRAM_ID))
    {
        if ((new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)||
            (new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
            (new_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
    {
            new_booking_rec_strategy = FALSE;
        }

        xstatus = GetXTVEventStatusInfo(*program_id, &event_status_info);

        xstatus |= LPS_API_DPGetCacheProperty(*program_id, (ULONG *)&prop,
                        (ULONG *)&old_booking_rec_strategy, 1);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetScheduleEventBookedState:",
            "new_booking_rec_strategy[%d] old_booking_rec_strategy[%d] xstatus:0x%X new_booking_type[%d]",
            xstatus, new_booking_rec_strategy, old_booking_rec_strategy, new_booking_type));

        if ((xstatus == XSTATUS_OK) && (old_booking_rec_strategy == new_booking_rec_strategy))
        {
            xstatus = XSTATUS_ERROR;
            *booking_state = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;

            if ((new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
                (new_booking_type == XTV_BOOKING_TYPE_SERIES) ||
                (new_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD))
            {
                if (event_status_info.xtv_event_record_status != XTV_EVENT_RECORD_STATUS_RECORD)
                {
                    /* resume record */
                    *booking_state = XTV_BOOKING_STATUS_RESUME_RECORDING;
                    xstatus = XSTATUS_OK;
                }
            }
        }
        else
        {
            *booking_state = XTV_BOOKING_STATUS_CHANGE_STRATEGY;
        }

        if (old_booking_type != NULL)
        {
            *old_booking_type = event_status_info.xtv_event_booking_type;
        }
    }

    if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
    {
        xstatus = XSTATUS_OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetScheduleEventBookedState: ",
        " status: [%d]", xstatus));

    return xstatus;
}

static XSTATUS GetDiskInfo(_in_ ULONG prog_id, _out_ XTV_EVENT_DISK_INFO* disk_info)
{
#define LPS_EVENT_DISK_INFO_PROP_CNT 4
    XSTATUS         xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[LPS_EVENT_DISK_INFO_PROP_CNT] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP            pvr_prop_list[LPS_EVENT_DISK_INFO_PROP_CNT] =   {
                                                        EMD_PLANNER_PROP_PROGRAM_SIZE_KB,
                                                        EMD_PLANNER_PROP_DISK_QUOTA_ID,
                                                        EMD_PLANNER_PROP_KEEP_FLAG,
                                                        EMD_PLANNER_PROP_DYNAMIC_ESTIMATED_SIZE_KB
                                                    };

    if(NULL != disk_info)
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, content_request.filter_content.num_of_properties);

        /* Assign properties memory */
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &disk_info->xtv_event_disk_recorded_size,
            content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &disk_info->xtv_event_disk_partition_type,
            content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &disk_info->xtv_event_disk_store_type,
            content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &disk_info->xtv_event_disk_estimated_size,
            content_request.content_req_prop.num_props);

        content_result.content_res_props = &ppvr_result_prop[0];
        content_request.num_of_req_results = 1; /* one record */

        status = DBP_GetContent(&content_request, &content_result);
        if (SYSTEM_STATUS_IS_OK(status) && (content_result.num_of_results_filled > 0))
        {
            xstatus = XSTATUS_OK;
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetDiskInfo: ",
                "DBP_GetContent failed: xstatus:0x%X",xstatus));

            xstatus = XSTATUS_ERROR;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetDiskInfo: ",
            "rec size[%u] est size[%u] part type[%d] store type[%d]",
            disk_info->xtv_event_disk_recorded_size,
            disk_info->xtv_event_disk_estimated_size,
            disk_info->xtv_event_disk_partition_type,
            disk_info->xtv_event_disk_store_type));
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

static XSTATUS GetXTVEventStatusInfo(_in_ ULONG prog_id, _out_ XTV_EVENT_STATUS_INFO *event_status_info)
{
    SYSTEM_STATUS           status  = DP_API_STATUS_NOT_OK;
    XTV_BOOKING_TYPE        booking_type;
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;
    XTV_EVENT_REMIND_STATUS remind_status = XTV_EVENT_REMIND_STATUS_UNKNOWN;
    XRECORD_REASON          record_status_reason = E_XREC_ERR_LAST;
    XBOOL                   viewed_status = XFALSE;
    XBOOL                   fully_viewed_status = XFALSE;
    XBOOL                   program_to_copy = XFALSE;
    XBOOL                   program_copied = XFALSE;
    XULONG                  last_play_position = 0;
    XBOOL                   cancel_status = XFALSE;
    XBOOL                   sem_disappeared_status = XFALSE;

    XBOOL                   is_remind = XFALSE                    ;
    XBOOL                   is_record = XFALSE                    ;
    XBOOL                   is_manual = XFALSE                    ;
    XULONG                  xbooking_type = F_XBOOKING_TYPE_UNDEF     ;
    XBOOL                   is_download = XFALSE                    ;
    XBOOL                   is_auto_tune = XFALSE                    ;

    XCONTENT_STATUS         content_status          = E_XCONTENT_STATUS_ILLEGAL;
    XRECORD_BOOKING_STATUS  xrecord_booking_status  = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XBOOL                   is_failed               = XFALSE;

#define NUM_PROPS_EVENT_STATUS_INFO (18)
    DBP_CONTENT_PROPERTY ppvr_res_content[NUM_PROPS_EVENT_STATUS_INFO]
        = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;

    if(NULL != event_status_info)
    {
        /*booking type info*/
        result.num_of_properties = NUM_PROPS_EVENT_STATUS_INFO;
        result.content_property =  &ppvr_res_content[0];

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_STRATEGY_RECORD;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_BOOKING_TYPE;
        ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_STRATEGY_REMIND;
        ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_IS_MANUAL_RECORD;
        ppvr_res_content[4].pvr_property_id = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
        ppvr_res_content[5].pvr_property_id = EMD_PLANNER_PROP_IS_AUTO_TUNE;

        /*event info specific props*/
        ppvr_res_content[6].pvr_property_id = EMD_PLANNER_PROP_IS_CANCELLED;
        ppvr_res_content[7].pvr_property_id = EMD_PLANNER_PROP_IS_DISAPPEARED;
        ppvr_res_content[8].pvr_property_id = EMD_PLANNER_PROP_XTV_EVENT_STATUS;
        ppvr_res_content[9].pvr_property_id = EMD_PLANNER_PROP_RECORD_REASON;
        ppvr_res_content[10].pvr_property_id = EMD_PLANNER_PROP_IS_VIEWED;
        ppvr_res_content[11].pvr_property_id = EMD_PLANNER_PROP_COPIED_STATUS;
        ppvr_res_content[12].pvr_property_id = EMD_PLANNER_PROP_COPY_STATUS;
        ppvr_res_content[13].pvr_property_id = EMD_PLANNER_PROP_LAST_PLAYED_POSITION;
        ppvr_res_content[14].pvr_property_id = EMD_PLANNER_PROP_FULLY_VIEWED_FLAG;

        /*record status info*/
        ppvr_res_content[15].pvr_property_id = EMD_PLANNER_PROP_IS_FAILED;
        ppvr_res_content[16].pvr_property_id = EMD_PLANNER_PROP_RECORD_BOOKING_STATUS;
        ppvr_res_content[17].pvr_property_id = EMD_PLANNER_PROP_CONTENT_STATUS;

        status = DBP_GetContentProperties(prog_id, &result);

        if(status == DP_API_STATUS_OK)
        {

            is_record = (XBOOL) ppvr_res_content[0].property_value.integer_value;
            xbooking_type = (XULONG) ppvr_res_content[1].property_value.integer_value;
            is_remind = (XBOOL) ppvr_res_content[2].property_value.integer_value;
            is_manual = (XBOOL) ppvr_res_content[3].property_value.integer_value;
            is_download = (XBOOL) ppvr_res_content[4].property_value.integer_value;
            is_auto_tune = (XBOOL) ppvr_res_content[5].property_value.integer_value;
            cancel_status = (XBOOL) ppvr_res_content[6].property_value.integer_value;
            sem_disappeared_status = (XBOOL) ppvr_res_content[7].property_value.integer_value;
            remind_status = (XTV_EVENT_REMIND_STATUS) ppvr_res_content[8].property_value.integer_value;
            record_status_reason = (XRECORD_REASON) ppvr_res_content[9].property_value.integer_value;
            viewed_status = (XBOOL) ppvr_res_content[10].property_value.integer_value;
            program_copied = (XBOOL) ppvr_res_content[11].property_value.integer_value;
            program_to_copy = (XBOOL) ppvr_res_content[12].property_value.integer_value;
            last_play_position = (XULONG) ppvr_res_content[13].property_value.integer_value;
            fully_viewed_status = (XBOOL) ppvr_res_content[14].property_value.integer_value;
            is_failed = (XBOOL) ppvr_res_content[15].property_value.integer_value;
            xrecord_booking_status = (XRECORD_BOOKING_STATUS) ppvr_res_content[16].property_value.integer_value;
            content_status = (XCONTENT_STATUS) ppvr_res_content[17].property_value.integer_value;

            booking_type = LPS_API_UTIL_GetXTVEventBookingTypeFromParams(xbooking_type, is_remind,
                                            is_record, is_manual, is_download, is_auto_tune);

            if(!((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)  ||
                (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)  ||
                (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)))
            {
                record_status = LPS_UTIL_GetXTVEventRecordStatusFromParams(content_status,
                                                        xrecord_booking_status, is_failed);
            }

            if(cancel_status == XTRUE)
            {
                event_status_info->xtv_event_status = XTV_EVENT_STATUS_CANCELED;
            }
            else if(sem_disappeared_status == XTRUE)
            {
                event_status_info->xtv_event_status = XTV_EVENT_STATUS_DISAPPEARED;
            }
            else
            {
                if(booking_type == XTV_BOOKING_TYPE_LIVE)
                {
                    event_status_info->xtv_event_status = XTV_EVENT_STATUS_LIVE;
                }
                else
                {
                    event_status_info->xtv_event_status = XTV_EVENT_STATUS_BOOKED;
                }
            }

            switch(remind_status)
            {
                case E_XEVENT_STAT_REMIND:
                    event_status_info->xtv_event_remind_status = XTV_EVENT_REMIND_STATUS_REMIND;
                    break;

                case E_XEVENT_STAT_REMINDED:
                    event_status_info->xtv_event_remind_status = XTV_EVENT_REMIND_STATUS_REMINDED;
                    break;

                default:
                    LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetXTVEventStatusInfo",
                        "Unknown Type xevent_status = %d", remind_status));
                    break;

            }

            event_status_info->xtv_event_record_status = record_status;
            event_status_info->xtv_event_record_status_reason = record_status_reason;
            event_status_info->xtv_event_viewed_status = viewed_status;
            event_status_info->xtv_event_fully_viewed  =  fully_viewed_status;
            event_status_info->xtv_event_program_to_copy =  program_to_copy;
            event_status_info->xtv_event_program_copied =  program_copied;
            event_status_info->xtv_event_booking_type =  (XULONG)booking_type;
            event_status_info->xtv_event_last_played_position =  last_play_position;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetXTVEventStatusInfo: ",
            "prop_type[0x%x] xtv_event_status[0x%x] xtv_event_record_status[0x%x]" \
            "xtv_event_record_status_reason[0x%x] xtv_event_remind_status[0x%x] xtv_event_viewed_status[0x%x] " \
            "xtv_event_booking_type[0x%x] xtv_event_last_played_position[0x%x] xtv_event_program_to_copy[0x%x] " \
            "xtv_event_program_copied[0x%x] xtv_event_fully_viewed[0x%x]",
                    event_status_info->prop_type,
                    event_status_info->xtv_event_status,
                    event_status_info->xtv_event_record_status,
                    event_status_info->xtv_event_record_status_reason,
                    event_status_info->xtv_event_remind_status,
                    event_status_info->xtv_event_viewed_status,
                    event_status_info->xtv_event_booking_type,
                    event_status_info->xtv_event_last_played_position,
                    event_status_info->xtv_event_program_to_copy,
                    event_status_info->xtv_event_program_copied,
                    event_status_info->xtv_event_fully_viewed));
    }
    return SYSTEM_STATUS_TO_XSTATUS(status);
}

static EMD_PLANNER_PROP GetXTVEventStringPlannerProp(_in_ DP_XTV_EVENT_STRING_TYPE type)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetXTVEventStringPlannerProp: ",
        "Type[%d]", type));

    switch(type)
    {
        case DP_XTV_EVENT_STRING_TYPE_EVENT_NAME:
            return EMD_PLANNER_PROP_TITLE;

        case DP_XTV_EVENT_STRING_TYPE_EVENT_DESCR:
            return EMD_PLANNER_PROP_SYNOPSIS;

        case DP_XTV_EVENT_STRING_TYPE_EXT_EVENT_DESCR:
            return EMD_PLANNER_PROP_EXTENDED_INFO;

        case DP_XTV_EVENT_STRING_TYPE_SERVICE_NAME:
            return EMD_PLANNER_PROP_CHANNEL_NAME;

        default :
            return EMD_PLANNER_PROP_MAX;
    }
}

static XSTATUS GetXTVEventString(_in_ ULONG xtv_prog_id,
    _in_ DP_XTV_EVENT_STRING_TYPE type,
    _in_ BOOLEAN is_parsing_required,
    _in_out_ USHORT *size,
    _out_ UBYTE *event_string)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE *event_desc = NULL;
    XTV_EVENT_STATUS_INFO event_status_info = {0};

    event_desc = APIMalloc(4 * 1024);
    if (event_desc)
    {
        memset(event_desc,0x0,4 * 1024);

        xstatus = LPS_API_DPGetStringProperty(xtv_prog_id,
                    GetXTVEventStringPlannerProp(type),
                    event_desc, size);

        event_status_info.prop_type = DP_XTV_EVENT_BOOKING_TYPE;
        GetXTVEventStatusInfo(xtv_prog_id, &event_status_info);

        if ((is_parsing_required == (BOOLEAN)XTRUE)
            && (IsBookingtypeSeriesOrPush(event_status_info.xtv_event_booking_type)))
        {
            LPSSIGNUP_ExtractEventName(event_desc, (XUCHAR *)event_string);
        }
        else
        {
            APIStrCpy(event_string, event_desc);
        }
        APIFree(event_desc);
    }
    return xstatus;
}

/* Set/Modify the event content for a PDL event */
XSTATUS LPS_API_UpdateEventContentType(_in_ LOCATOR *event_locator, _in_ UBYTE  content_type)
{
    /* Currently Not supported */
    return XSTATUS_ERROR;
}

/*************************************************************************************/
XSTATUS LPSBOOK_GetXTVBookableEvent(_in_out_ XTV_BOOKABLE_EVENT *xtv_bookable_event,
    _in_ XTV_EVENT_BOOKING_OPTION *booking_option)
{
    XSTATUS                 xstatus         = XSTATUS_ERROR ;
    LOCATOR                 *loc            = NULL          ;
    LOCATOR                 srv_loc         = {0}           ;
    XBOOL                   rb_xtv_event    = XFALSE        ;
    NDS_TIME                event_start_time= {0}           ;
    ULONG                   duration        = 0             ;
    XBOOL                   expired_time    = XFALSE        ;

    loc = &(xtv_bookable_event->event_loc);
    if((loc->loc_type == LOCATOR_TYPE_DVB_EVENT) || (loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT))
    {
#ifndef ENABLE_IBSI_SUPPORT
        event_start_time = xtv_bookable_event->event_info.evt_grid.start_date_time;
        duration = xtv_bookable_event->event_info.evt_grid.event_duration;
#else
	APIAnsiTimeTypeToNdsTime(&(xtv_bookable_event->event_info.ibsi_event_info.start_date_time),&event_start_time);
	duration = xtv_bookable_event->event_info.ibsi_event_info.duration;
#endif
        if ((booking_option->event_booking_type != XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) &&
            (booking_option->event_booking_type != XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
        {
            expired_time = LPS_UTIL_IsEventExpired(&event_start_time, duration);
        }

        if (expired_time == XFALSE)
        {
            LPS_UTIL_GetServiceLocatorFromEventLocator(loc, &srv_loc);

            switch(srv_loc.extra_info.cache_info.cache_type)
            {
                case LOCATOR_CACHE_TYPE_DVB_SI:
                case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                xstatus = LPSSERVICE_GetDVBServiceInfo(&srv_loc, &(xtv_bookable_event->service_info));
                if(xstatus == OK)
                {
                    xstatus = LPSSERVICE_GetDVBServiceExtendedInfo(&srv_loc, &(xtv_bookable_event->ext_service_info));
                }
                break;

                default:
                break;
           }
        }
    }
    else if(loc->loc_type == LOCATOR_TYPE_XTV_EVENT)
    {
        xstatus = LPS_API_GetXTVEventReviewBufferRecordInfo(loc, &rb_xtv_event);
        if((xstatus == XSTATUS_OK) && (rb_xtv_event == XTRUE))
        {
            xstatus = OK;
        }
    }
    return xstatus;
}


XSTATUS LPSBOOK_SetRMDinDisk(_in_ LOCATOR *booked_xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type)
{

    return XSTATUS_OK;
}

XSTATUS LPSBOOK_GetXTVEventBookingType(_in_ LOCATOR *event_locator,
                                       _out_ XTV_BOOKING_TYPE *booking_type)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_GetXTVEventServiceGenreInfo(_in_ LOCATOR *event_locator,
		_out_ DVB_SERVICE_GENRE_INFO * service_genre)
{
    return XSTATUS_OK;
}

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static ULONG CaluclateSizeOfCreditList( _in_ DP_RMD_CREDIT_LIST* dp_credit_list)
{
    USHORT dataset_idx = 0;
    ULONG str_len = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CaluclateSizeOfCreditList","Entry"));

    str_len = sizeof(USHORT); // Size required to hold num_of_credits field which is a USHORT variable.
    for (dataset_idx = 0; dataset_idx < dp_credit_list->num_credits; dataset_idx++)
    {
        str_len += sizeof(DP_RMD_CREDIT_TYPE);
        CALCULATE_LIST_SIZE((dp_credit_list->credit[dataset_idx].person_title),DP_RMD_PERSON_TITLE_MAX_LEN,str_len);
        CALCULATE_LIST_SIZE((dp_credit_list->credit[dataset_idx].person_given_name),DP_RMD_PERSON_GIVEN_NAME_MAX_LEN,str_len);
        CALCULATE_LIST_SIZE((dp_credit_list->credit[dataset_idx].person_family_name),DP_RMD_PERSON_FAMILY_NAME_MAX_LEN,str_len);
        CALCULATE_LIST_SIZE((dp_credit_list->credit[dataset_idx].organisation),DP_RMD_PERSON_ORGANISATION_NAME_MAX_LEN,str_len);
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CaluclateSizeOfCreditList", "Exit"));
    return str_len;
}

static void PopulateCreditDataToBuffer(  _in_ DP_RMD_CREDIT_LIST* dp_credit_list, _out_ XUCHAR* credit_data )
{
    STATUS  status = OK;
    USHORT str_len = 0;
    USHORT dataset_idx = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PopulateCreditDataToBuffer","Entry"));
    snprintf (credit_data, sizeof(USHORT), "%d",dp_credit_list->num_credits);
    credit_data +=  sizeof(USHORT);/* Increment the pointer after adding each member to the buffer*/

    for (dataset_idx = 0; dataset_idx < dp_credit_list->num_credits; dataset_idx++)
    {
            snprintf (credit_data, sizeof(DP_RMD_CREDIT_TYPE), "%d",dp_credit_list->credit[dataset_idx].classification);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PopulateCreditDataToBuffer: ",
                "classification : [%s]",credit_data));
            credit_data +=  sizeof(DP_RMD_CREDIT_TYPE);

        if (NULL != dp_credit_list->credit[dataset_idx].person_title)
        {
            memcpy(credit_data,dp_credit_list->credit[dataset_idx].person_title, DP_RMD_PERSON_TITLE_MAX_LEN);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PopulateCreditDataToBuffer: ",
                "person_title : [%s]",credit_data));
            credit_data += DP_RMD_PERSON_TITLE_MAX_LEN;
        }
        else
        {
            /*Intention is to store the data of all instances of DP_CREDIT_DATA members to char buffer and store as BLOB data in DB.
            Each time after pushing the member of DP_CREDIT_LIST to buffer, pointer will be incremented by the max size assigned to that particular member
            inside if condition. So that it will be easy while retrieving the data back from the DB by decrementing the buffer in the same fashion. But when IF
            condition is not met, else condition is provided to add null character as a delimiter between two members inside the buffer.*/
            *credit_data = '\0';
            credit_data++;
        }
        if (NULL != dp_credit_list->credit[dataset_idx].person_given_name)
        {
            memcpy(credit_data,dp_credit_list->credit[dataset_idx].person_given_name, DP_RMD_PERSON_GIVEN_NAME_MAX_LEN);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PopulateCreditDataToBuffer: ",
                "person_given_name : [%s]",credit_data));
            credit_data += DP_RMD_PERSON_GIVEN_NAME_MAX_LEN;
        }
        else
        {
            *credit_data = '\0';
            credit_data++;
        }
        if (NULL != dp_credit_list->credit[dataset_idx].person_family_name)
        {
            memcpy(credit_data,dp_credit_list->credit[dataset_idx].person_family_name, DP_RMD_PERSON_FAMILY_NAME_MAX_LEN);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PopulateCreditDataToBuffer: ",
                "person_family_name : [%s]",credit_data));
            credit_data += DP_RMD_PERSON_FAMILY_NAME_MAX_LEN;
        }
        else
        {
            *credit_data = '\0';
            credit_data++;
        }
        if (NULL != dp_credit_list->credit[dataset_idx].organisation)
        {
            memcpy(credit_data,dp_credit_list->credit[dataset_idx].organisation, DP_RMD_PERSON_ORGANISATION_NAME_MAX_LEN);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PopulateCreditDataToBuffer: ",
                "organisation : [%s]",credit_data));
            credit_data += DP_RMD_PERSON_ORGANISATION_NAME_MAX_LEN;
        }
        else
        {
            *credit_data = '\0';
            credit_data++;
        }
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PopulateCreditDataToBuffer", "Exit"));
}

static ULONG CaluclateSizeOfMediaList( _in_ DP_RMD_MEDIA* dp_media)
{
    ULONG str_len = 0;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CaluclateSizeOfMediaList","Entry"));

    str_len += sizeof(DP_RMD_MEDIA_TYPE);
    CALCULATE_LIST_SIZE((dp_media->uri),DP_RMD_MEDIA_POSTER_URI_MAX_LEN,str_len);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CaluclateSizeOfMediaList", "Exit"));
    return str_len;
}

static void PopulateMediaDataToMediaBuffer(  _in_ DP_RMD_MEDIA* dp_media, _out_ XUCHAR* media_data)
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PopulateMediaDataToMediaBuffer","Entry"));

    snprintf (media_data, sizeof(DP_RMD_MEDIA_TYPE), "%u",dp_media->media_type);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PopulateMediaDataToMediaBuffer: ",
        "media_type : [%s]",media_data));
    media_data +=  sizeof(DP_RMD_MEDIA_TYPE);

    if (NULL != dp_media->uri)
    {
        memcpy(media_data,dp_media->uri,DP_RMD_MEDIA_POSTER_URI_MAX_LEN);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PopulateMediaDataToMediaBuffer: ",
            "uri : [%s]",media_data));
        media_data += DP_RMD_MEDIA_POSTER_URI_MAX_LEN;
    }
    else
    {
        *media_data = '\0';
        media_data++;
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PopulateMediaDataToMediaBuffer", "Exit"));
}
#endif /*FEATURE_RICH_METADATA_STORAGE_IN_DISK*/

/*Series event booking for a already booked episode*/
XSTATUS LPS_API_SeriesBookingForBookedEpisode(_in_      XTV_BOOKABLE_EVENT *bookable_event)
{
    return XSTATUS_ERROR;
}

static XSTATUS FillCancelOptionInfo(_in_out_ LOCATOR *locator,
                                    _out_    XTV_CANCEL_OPTION_INFO *cancel_option_info)
{
  XSTATUS xstatus = XSTATUS_ERROR;
  XULONG series_id = 0;
  CU_GROUP_CONTENT_REF group_content_ref = {0};

  LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "FillCancelOptionInfo", "Entry"));

  xstatus = LPS_API_UTIL_GetSeriesId(locator, &series_id);
  if (XSTATUS_OK == xstatus)
  {
    group_content_ref.series_id = &series_id;
    if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                        CU_CONTENT_TYPE_GROUP,
                                        &group_content_ref,
                                        locator->content_identifier,
                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
      cancel_option_info->cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE;
      cancel_option_info->cancel_pref = XTV_EVENT_PREF_SERIES;
      cancel_option_info->is_explicit_del_req = TRUE;
      xstatus = XSTATUS_OK;
    }
    else
    {
      xstatus = XSTATUS_ERROR;
      LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FillCancelOptionInfo: ",
                                  "not able to content identifier"));
    }
  }

  LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FillCancelOptionInfo: ",
                                  "status [%X]", xstatus));

  LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"FillCancelOptionInfo", "Exit"));
  return xstatus;
}
