/*******************************************************************************
 *            Copyright (c) 2019       : Synamedia                             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in Synamedia                       *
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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_FOLDER_SUPPORT
#include "xwrap_tag.h"
#include "dvr_tag.h"
#endif

#ifdef FEATURE_GROUP_PROP_IN_HDD
#include <nds/xstd.h>
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "apimdm.h"
#endif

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
#include "lps_xctlgser.h"
#include "lps_debug.h"
#include "lps_book.h"
#include "lps_signup.h"
#include "lps_series.h"
#include "lps_manrec.h"
#include "lps_event.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_xsetup.h"
#include "lps_list.h"
#include "lps_service.h"
#include "lps_book.h"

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
/* Ensure Max bytes not exceeding XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN (refer @ x37_ctlg_proj.h)*/
/* Also refer contentOffsetInfo.java, MAX_OFFSET for MAX_CONTENT_OFFSET_INFO_LIST */
#define MAX_CONTENT_OFFSET_INFO_LIST (6U)
#define MAX_BYTES_PER_OFFSET_INFO    (6U)
#define MAX_BYTES_FOR_NUM_OF_LIST    (2U)

/* Macros to read write short & long data from / to a buffer */
#define WRITE_SHORT_SIZE(dst_, in_, idx_)   *(USHORT *)dst_ = (USHORT)in_;     \
                                            idx_ += sizeof(USHORT)
#define WRITE_LONG_SIZE(dst_, in_, idx_)    *(ULONG *)dst_ = (ULONG)in_;       \
                                            idx_ += sizeof(ULONG)
#define READ_SHORT_SIZE(out_, src_, idx_)   out_ = (USHORT)*((USHORT *)src_);  \
                                            idx_ += sizeof(USHORT)
#define READ_LONG_SIZE(out_, src_, idx_)    out_ = (ULONG)*((ULONG *)src_);    \
                                            idx_ += sizeof(ULONG)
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

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static XSTATUS
 CheckForEventExpired(_in_ NDS_TIME *event_start_time, _in_ XULONG duration,
     _in_ XTV_BOOKING_TYPE booking_type, _out_ XBOOL *expired_time);

static XSTATUS
    CheckForBookedXTVEventExpired(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *expired_time);

static XBOOL CheckConflictAndCommitStatus(_in_ LOCATOR *booked_xtv_event_loc,
                                          _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option);

static XSTATUS
    ResetTheBookedEventFromPPVHistory(XPROGHANDLE program_handle);

static
    XSTATUS ResetTheCardPPVData(XPROGHANDLE program_handle);

static XSTATUS
    InitializeCardSlotPPVDataToDefault(NVRAM_CARD_SLOT_PPVDATA* card_slot_data);

static XSTATUS RollBackChanges(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
                               _in_ XTV_BOOKING_TYPE xtv_booking_type,
                               _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
                               _in_ XTV_BOOKING_TYPE original_booking_type);

static void
    CheckAndFinishRBPropertyChange(_in_ LOCATOR *event_locator, _in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle);

static XBOOL IsBookingtypeSeriesOrPush(_in_ F_XBOOKING_TYPE xbooking_type);

static XSTATUS
    getSchedulerEventExtendedInfo(_in_ LOCATOR *evt_loc, _out_ EXTENDED_EVENT_INFO *evt_ext_info);

static XSTATUS
    getSchedulerEventInfo(_in_ LOCATOR *evt_loc, _out_ LPS_BOOKABLE_EVENT_INFO *evt_info);

static XSTATUS
    getSchedulerServiceExtendedInfo(_in_ LOCATOR *evt_loc,
        _out_ EXTENDED_DVB_SERVICE_INFO *serv_ext_info);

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

static STATUS
    SetChangeStrategy(_in_ XCATHANDLE catalog_handle,
            _in_ XPROGHANDLE program_handle,_in_ XTV_BOOKING_STATUS booking_status,_in_ XTV_BOOKING_TYPE booking_type);

static XSTATUS setXTVBookingOptionProperties(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_STATUS booking_status,
    _in_ XTV_EVENT_BOOKING_OPTION *booking_option,    _in_ LOCATOR *event_loc);

static XSTATUS
    setXTVBookingSeriesCridInfo(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc);


static XSTATUS SetXTVEventName(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc,
        _in_ LPS_BOOKABLE_EVENT_INFO *event_info);

static void SetXTVEventSynoipsis(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc,
        _in_ LPS_BOOKABLE_EVENT_INFO *event_info);

static void SetXTVBookingEventInfoSecondaryProperties(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc,
        _in_ LPS_BOOKABLE_EVENT_INFO *event_info);

static XSTATUS
    setXTVBookingEventInfoProperties(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc,
        _in_ LPS_BOOKABLE_EVENT_INFO *event_info);

static XSTATUS DoEventBooking(_in_ XCATHANDLE catalog_handle,
                              _in_ XPROGHANDLE program_handle,
                              _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                              _in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _in_out_ XTV_BOOKING_STATUS *booking_state);

/* PDL - Booking impl */
static XSTATUS
    setIPBookingInfoProperties(_in_ XCATHANDLE  catalog_handle,
                                     _in_ XPROGHANDLE   program_handle,
                                     _in_ IP_EVENT*     ip_event);

static XSTATUS GetCurrentEventBookingStatus(_out_ XTV_BOOKING_STATUS *booking_state);

static XSTATUS
        getIPProgramLocatorEventInfo(_in_ IP_EVENT*                     ip_event,
                                       _out_ XLOCATOR_IP_PROGRAM*   ip_prog_loc);
/* PDL - Booking impl - END */

static XSTATUS
    InitializeBookedProgramHistoryDataToDefault(NVRAM_BOOKED_PROGRAM_HISTORY* booked_program_history);

static XSTATUS GetSchedulerEventBookedState(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                            _in_ XTV_BOOKING_TYPE booking_type,
                                            _out_ XPROGHANDLE *program_handle,
                                            _out_ XTV_BOOKING_STATUS *booking_state,
                                            _in_ XTV_BOOKING_TYPE *old_booking_type);

static XSTATUS DoPreCheckForBookEvent (_in_ XTV_BOOKABLE_EVENT *bookable_event,
                                       _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                       _out_ XTV_BOOKING_STATUS *booking_state,
                                       _out_ XPROGHANDLE *program_handle,
                                       _out_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                       _in_ XTV_BOOKING_TYPE *old_booking_type);

static XSTATUS
    IsRBEventBooked(_in_ LOCATOR *rb_locator);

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

static STATUS UpdateRentalExpiryInNVRAM(_in_ LOCATOR *event_locator,_in_ XULONG rental_expiry_date);
#endif

static void ExtractXpushEventNameFromTitle(_in_ XCATHANDLE catalog_handle,
                                           _in_ XPROGHANDLE program_handle);

static XSTATUS
    GetProgramHandleFromDVBLocator(_in_ XCATHANDLE catalog_handle,
                                   _in_ LOCATOR *dvb_event_locator,
                                   _in_ ULONG start_time,
                                   _out_ XPROGHANDLE *prog_handle);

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
     XSTATUS         xstatus                     = XSTATUS_ERROR         ;
     XCATHANDLE      catalog_handle              = XCATHANDLE_ILLEGAL    ;
     XPROGHANDLE     program_handle              = XPROGHANDLE_ILLEGAL   ;
     XBOOL           commit_status                      = XFALSE                ;
     XBOOL           expired                     = XFALSE                ;

     if((booked_xtv_event_loc == NULL) || (NULL == is_commit_done))
     {
         return xstatus;
     }

     LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_CommitBookedEvent", "Entry"));
     LPS_MUTEX_LOCK;

     catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
     xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
     if (XSTATUS_OK == xstatus)
     {
         xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, booked_xtv_event_loc,
                                                     &program_handle);

         if(xstatus == XSTATUS_OK)
         {
             xstatus = CheckForBookedXTVEventExpired(catalog_handle, program_handle, &expired);
             if((xstatus == XSTATUS_OK) && (expired == XTRUE))
             {
                 booking_commit_option = XTV_EVENT_BOOKING_COMMIT_OPTION_DISCARD_BOOKING;
             }
         }

         if(xstatus == XSTATUS_OK)
         {
             commit_status = CheckConflictAndCommitStatus(booked_xtv_event_loc, booking_commit_option);
             *is_commit_done = commit_status;
             if(commit_status == XFALSE)
             {
                 /* CQ245865 & CQ56512: Revert back the changes of Change strategy/Resume recording
                 if any while commiting the event booking with FASLE */
                 RollBackChanges(catalog_handle,program_handle, xtv_booking_type,
                    xtv_booking_strategy, original_booking_type);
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
                     LPSXCTLGSER_CheckForReminderNotification(catalog_handle,
                                         program_handle, booked_xtv_event_loc);
                 }
                 else
                 {
                     LPSXCTLGSER_ClearReminderInformation(program_handle);
                     LPSXCTLGSER_ClearAutoTuneInformation(booked_xtv_event_loc);
                     LPSXCTLGSER_UpdateReminders();
                 }
             }

             xstatus = LPSXCTLGSER_FinishPropertiesChangeProcess(catalog_handle,
                            program_handle, commit_status);

             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CommitBookedEvent: ",
                "LPSXCTLGSER_FinishPropertiesChangeProcess Status = %d Commit = %d",
                xstatus, commit_status));
         }
         LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
     }
     else
     {
         LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_CommitBookedEvent: ",
            "Not able to lock the XTV Catalog Handler"));
     }
     LPS_MUTEX_UNLOCK;

     LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CommitBookedEvent", "Exit"));
     return xstatus;
 }

XSTATUS LPS_API_CancelXTVEvent(_in_ LOCATOR *event_locator,
                               _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS             xstatus             = XSTATUS_ERROR             ;
    XBOOL               commit              = XFALSE                    ;
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL        ;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL       ;
    XBOOL               finish_process      = XTRUE                     ;
    XTV_BOOKING_TYPE    booking_type        = XTV_BOOKING_TYPE_UNKNOWN  ;
    XSIGNUP_ID          signup_id           = 0                         ;
    BOOLEAN             is_series_booked    = FALSE;
    XTV_COLLECTION_INFO xtv_collection_info = {0};
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    F_XBOOKING_TYPE     xtv_booking_type    = F_XBOOKING_TYPE_UNDEF     ;
#endif
    XULONG            xulong_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    if(event_locator == NULL)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_CancelXTVEvent", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
    {
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_StartPropertiesChangeProcess(catalog_handle, program_handle);
            if(xstatus == XSTATUS_OK)
            {
                switch(cancel_option)
                {
                    case XTV_EVENT_CANCEL_OPTION_DELETE:
                    case XTV_EVENT_CANCEL_OPTION_CONFLICT_DELETE:
                    case XTV_EVENT_CANCEL_OPTION_ARCHIVE_STREAM_CONTENT:
                        LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, &xulong_booking_type);
                        booking_type = (XTV_BOOKING_TYPE)xulong_booking_type;

                        if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                           (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
                           (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
                        {
                            LPSXCTLGSER_ClearAutoTuneInformation(event_locator);
                            LPSXCTLGSER_ClearReminderInformation(program_handle);
                            LPSXCTLGSER_UpdateReminders( );
                        }
                        is_series_booked = LPS_API_XSignupIsEventPartOfCollection(event_locator, &xtv_collection_info);
                        if(is_series_booked)
                        {
                            LPSXSERIES_SuppressEvent(event_locator);
                        }

                        LPSEVENT_ResetDeleteNotifiedToEPGFlag();
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CancelXTVEvent: ",
                            "LPSEVENT_ResetDeleteNotifiedToEPGFlag() as not notified"));

                        /*ULive00482482- RB event booking type needs to be changed as NONE */
                        /* Also Need to handle the use case of Deletion of episode which belongs to RB and which was booked via series booking.  */
                        if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)  || (booking_type == XTV_BOOKING_TYPE_SERIES  ))
                        {
                            CheckAndFinishRBPropertyChange(event_locator, catalog_handle, program_handle);
                        }

                        LPSXCTLGSER_SetXTVEventArchiveProperty(catalog_handle, program_handle, cancel_option);

                        xstatus = LPSXCTLGSER_DeleteXTVEventFromCatalog(catalog_handle, program_handle);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                        xstatus |= LPSXCTLGSER_GetXTVEventBookingTypeProperty (catalog_handle, program_handle,
                                                                                                    &xtv_booking_type);
                        if((xstatus == XSTATUS_OK) && (xtv_booking_type != F_XBOOKING_TYPE_CSER))
#else
                        if(xstatus == XSTATUS_OK)
#endif
                        {
                            finish_process = XFALSE;
                        }
                        break;

                    case XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER:
                    case XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_CONFLICT:
                        xstatus = LPSXCTLGSER_StopXTVEventRecordingFromCatalog(catalog_handle,
                                    program_handle, cancel_option);

                        commit = XTRUE;
                        break;

                    case XTV_EVENT_CANCEL_OPTION_HISTORY:
                    case XTV_EVENT_CANCEL_OPTION_CONFLICT_HISTORY:
                        xstatus = LPSXCTLGSER_CancelXTVEventFromCatalog(catalog_handle,
                                    program_handle, cancel_option);
                        commit = XTRUE;
                        break;

                    case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
                    case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
                        {
                            xstatus = LPS_API_XSignupGetSignupIdFromXtvLocator(event_locator, &signup_id);

                            if(xstatus == XSTATUS_OK)
                            {
                                xstatus = LPS_API_XSeriesDeleteSeries(signup_id, cancel_option);
                            }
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
                    xstatus = LPSXCTLGSER_FinishPropertiesChangeProcess(catalog_handle,program_handle, commit);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_CancelXTVEvent: ",
                        "LPSXCTLGSER_FinishPropertiesChangeProcess Status = %d \t Commit = %d", xstatus, commit));
                }
            }
        }

        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CancelXTVEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_CancelGroupEvent(_in_ LOCATOR *group_locator,
                               _in_ XTV_CANCEL_OPTION_INFO *cancel_option_info)
{
    XSTATUS             xstatus             = XSTATUS_ERROR             ;
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL        ;

    if ( (group_locator == NULL) || (cancel_option_info == NULL) )
    {
        return xstatus;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_CancelGroupEvent", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
    {
        xstatus = LPS_API_XSeriesDeleteSeriesEx(group_locator, cancel_option_info);

        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CancelGroupEvent", "Exit"));
    return xstatus;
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

XSTATUS LPS_API_GetXTVEventName(_in_ LOCATOR *event_locator,
                                _in_ XBOOL is_parsing_required,
                                _out_ UBYTE *name,
                                _in_out_ USHORT *length)
    {
        XSTATUS         xstatus                 = XSTATUS_ERROR    ;
        XCATHANDLE      catalog_handle          = XCATHANDLE_ILLEGAL    ;
        XPROGHANDLE     program_handle          = XPROGHANDLE_ILLEGAL   ;
        F_XBOOKING_TYPE xbooking_type           = F_XBOOKING_TYPE_UNDEF;
        XUCHAR          event_name[MAX_SERIES_EVENT_NAME] = {0};

        LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventName", "Entry"));
        LPS_MUTEX_LOCK;

        if((event_locator != NULL) && (name != NULL) && (length != NULL))
        {
            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSXCTLGSER_GetXTVEventName(catalog_handle, program_handle,event_name, length);
                xstatus |= LPSXCTLGSER_GetXTVEventBookingTypeProperty(catalog_handle, program_handle,
                            &xbooking_type);
            }

            if (xstatus == XSTATUS_OK)
            {
                if ((is_parsing_required == XTRUE) &&
                    IsBookingtypeSeriesOrPush(xbooking_type))
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventName: ",
                        "Booking_type is Push or Series and need to parse the"
                        "event name, calling LPSSIGNUP_ExtractEventName"));

                    LPSSIGNUP_ExtractEventName(event_name, (XUCHAR *)name);
                }
                else
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventName: ",
                        "Booking_type is not push/Series: or parsing not required copy event name"));
                    APIStrCpy(name, event_name);
                }
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventName: ",
                "xstatus %d",xstatus));
        }
        LPS_MUTEX_UNLOCK;
        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventName", "Exit"));
        return xstatus;
    }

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

/* */
XSTATUS LPS_API_GetXTVEventDescription(_in_ LOCATOR *event_locator, _out_ UBYTE *description, _in_out_ USHORT *length)
{
    XSTATUS              xstatus        = XSTATUS_ERROR    ;
    EXTENDED_EVENT_INFO  evt_ext_info   = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]    = {0}   ;
    UBYTE event_synposis[SYNOPSIS_MAX_SIZE + 1]   = {0}   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventDescription", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (description != NULL) && (length != NULL))
    {
        /* lengh is updated in getSchedulerEventExtendedInfo() to avoid memory issues during type casting */
        evt_ext_info.event_title = event_title;
        evt_ext_info.event_synopsis = event_synposis;
        xstatus = getSchedulerEventExtendedInfo(event_locator, &evt_ext_info);
    }

    if(xstatus == XSTATUS_OK)
    {
        if(evt_ext_info.event_synopsis_length < *length)
        {
            *length = evt_ext_info.event_synopsis_length;
        }
        APIStrnCpy((UBYTE *)description, (const UBYTE *)(evt_ext_info.event_synopsis),
                   *length);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventDescription: ",
            "Illegal Scheduler extended event information Reterived from the core "));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventDescription", "Exit"));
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
    XSTATUS                     xstatus                 = XSTATUS_ERROR     ;
    EXTENDED_DVB_SERVICE_INFO   serv_ext_info           = {0}               ;
    UBYTE service_title[MAX_DVB_TITLE + 1]= {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventServiceName", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (service_name != NULL) && (size != NULL))
    {
        serv_ext_info.title = service_title;
        serv_ext_info.title_length =  MAX_DVB_TITLE;
        xstatus = getSchedulerServiceExtendedInfo(event_locator, &serv_ext_info);
    }

    if(xstatus == XSTATUS_OK)
    {
        if(serv_ext_info.title_length < *size)
        {
            *size = serv_ext_info.title_length;
        }
        APIStrnCpy((UBYTE *)service_name, (const UBYTE *)(serv_ext_info.title),
                   *size);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventServiceName: ",
            "Illegal data accessing of title/provider name \n"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventServiceName", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventBookingInfo(_in_ LOCATOR *event_locator,
    _out_ XTV_EVENT_BOOKING_OPTION *booking_option_info)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                  catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                 program_handle          = XPROGHANDLE_ILLEGAL   ;
    XULONG                      xulong_value            = 0                     ;
    XLONG                       xlong_value             = 0                     ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventBookingInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (booking_option_info != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                   &program_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventBookingPriority(catalog_handle, program_handle,
                                                    &xulong_value);
        booking_option_info->event_booking_priority = xulong_value;

        xstatus |= LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle,
                                                 &xulong_value);
        booking_option_info->event_booking_type = (XUSHORT) xulong_value;

        xstatus |= LPSXCTLGSER_GetXTVEventFinalExpirationDate(catalog_handle, program_handle,
                                                        &xulong_value);
        booking_option_info->event_final_expiray_date = xulong_value;

        xstatus |=LPSXCTLGSER_GetXTVEventExpirationDate(catalog_handle, program_handle,
                                                        &xulong_value );
        booking_option_info->event_expiray_date = xulong_value;

        xstatus |= LPSXCTLGSER_GetXTVEventBookingTime(catalog_handle, program_handle,
                                                            &xulong_value);
        booking_option_info->event_booking_time = xulong_value;

        xstatus |= LPSXCTLGSER_GetXTVEventBookingTimeOffset(catalog_handle, program_handle,
                                                        &xlong_value);

        booking_option_info->event_utc_booking_offset = xlong_value;

        xstatus = LPSXCTLGSER_GetXTVEventOfferType(catalog_handle, program_handle,
                                                        &xulong_value);
        booking_option_info->offer_type = xulong_value;

    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventBookingInfo", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetXTVDownloadedEventDiskSize(XULONG *total_downloaded_disk_size)
{
    XSTATUS         xstatus             = XSTATUS_ERROR         ;
    XCATHANDLE      catalog_handle      = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL   ;
    XULONG          downloaded_event_list_size      = 0         ;
    ULONG           event_list_counter              = 0         ;
    XULONG          xtv_event_disk_recorded_size    = 0         ;
    XULONG          total_disk_recorded_size        = 0         ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVDownloadedEventDiskInfo", "Entry"));

    LPS_MUTEX_LOCK;

    if(total_downloaded_disk_size != NULL)
    {
        xstatus = LPSXCTLGSER_OpenXTVDownloadedprogramCatalog();
        if(XSTATUS_ERROR != xstatus)
        {
            catalog_handle = LPSXCTLGSER_GetXTVDownloadedprogramCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventListSize(catalog_handle, &downloaded_event_list_size);
            if(XSTATUS_ERROR != xstatus)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVDownloadedEventDiskInfo: ",
                    " downloaded_event_list_size = %d\n",downloaded_event_list_size));

                if (downloaded_event_list_size)
                {
                    for(event_list_counter = 0; event_list_counter < downloaded_event_list_size; event_list_counter++)
                    {
                        xstatus = LPSXCTLGSER_GetXTVEventListIndexedProgramHandler(catalog_handle,
                        event_list_counter, &program_handle);
                        if((XSTATUS_OK == xstatus) && (XPROGHANDLE_ILLEGAL != program_handle))
                        {
                            xtv_event_disk_recorded_size = 0;
                            xstatus = LPSXCTLGSER_GetXTVEventRecordedDiskSpace(catalog_handle, program_handle,
                                      &xtv_event_disk_recorded_size);

                            if(XSTATUS_ERROR != xstatus)
                            {
                                total_disk_recorded_size += xtv_event_disk_recorded_size;
                            }
                            else
                            {
                                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVDownloadedEventDiskInfo: ",
                                "LPSXCTLGSER_GetXTVEventRecordedDiskSpace failed"));
                                break;
                            }
                        }
                        else
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVDownloadedEventDiskInfo: ",
                            "LPSXCTLGSER_GetXTVEventListIndexedProgramHandler failed"));
                            break;
                        }
                    }
                }
            }

            if (XCATHANDLE_ILLEGAL != catalog_handle)
            {
                xstatus = LPSXCTLGSER_CloseXTVDownloadedprogramCatalog();
            }

        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVDownloadedEventDiskInfo: ",
                " Opening download catalog handle failed"));
        }

        *total_downloaded_disk_size = total_disk_recorded_size;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVDownloadedEventDiskInfo: ",
        "total_downloaded_disk_size [%d]",*total_downloaded_disk_size));

    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVDownloadedEventDiskInfo", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
                                    _out_ XTV_EVENT_DISK_INFO *disk_info)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                  catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                 program_handle          = XPROGHANDLE_ILLEGAL   ;
    XBOOL                       xbool_value             = XFALSE                ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventDiskInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (disk_info != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                       &program_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventRecordedDiskSpace(catalog_handle, program_handle,
                                                      &(disk_info->xtv_event_disk_recorded_size));

        xstatus |= LPSXCTLGSER_GetXTVEventEstimatedDiskSpace(catalog_handle, program_handle,
                                                        &(disk_info->xtv_event_disk_estimated_size));

        xstatus |= LPSXCTLGSER_GetXTVEventDiskPartitionType(catalog_handle, program_handle,
                                                       &(disk_info->xtv_event_disk_partition_type));

        xstatus |= LPSXCTLGSER_GetXTVEventDiskStorageType(catalog_handle, program_handle, &xbool_value);
        disk_info->xtv_event_disk_store_type = xbool_value;

        xstatus |= LPSXCTLGSER_GetXTVEventArchiveProperty(catalog_handle, program_handle,
                                                       &(disk_info->xtv_event_disk_archived_status));
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventDiskInfo", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
                                    _in_ XTV_EVENT_DISK_INFO *disk_info,
                                    _in_ XTV_DISK_RECORD_INFO disk_record_info_code)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                  catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                 program_handle          = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventDiskInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (disk_info != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                       &program_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        if(disk_record_info_code == XTV_DISK_RECORD_INFO_SET_PARTION_TYPE)
        {
            xstatus = LPSXCTLGSER_SetXTVEventDiskPartitionType(catalog_handle, program_handle,
                                                        (disk_info->xtv_event_disk_partition_type));
        }
        else if(disk_record_info_code == XTV_DISK_RECORD_INFO_SET_STORE_TYPE)
        {
            LPSEVENT_ResetUpdatedNotifiedToEPGFlag();
            xstatus = LPSXCTLGSER_SetXTVEventDiskStorageType(catalog_handle, program_handle,
                                                        (XBOOL)disk_info->xtv_event_disk_store_type);
        }
        else if(disk_record_info_code == XTV_DISK_RECORD_INFO_ARCHIVED)
        {
            xstatus = LPSXCTLGSER_SetXTVEventArchiveProperty(catalog_handle, program_handle,
                                                            (FALSE == disk_info->xtv_event_disk_archived_status) ?
                                                            XTV_EVENT_CANCEL_OPTION_NONE :
                                                            XTV_EVENT_CANCEL_OPTION_ARCHIVE_STREAM_CONTENT);
        }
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
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XBOOL play_status = XFALSE;

    if (NULL == event_locator || NULL == playback_status)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetPlaybackStatus", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventPlayBackStatus (catalog_handle, program_handle,
                    &play_status);
        *playback_status = play_status;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetPlaybackStatus: ",
        "xstatus=%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetPlaybackStatus", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVLastPlaybackPosition (_in_ LOCATOR *event_locator, XULONG last_playback_position)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    if (NULL == event_locator)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition: ",
        "last playback position=%d", last_playback_position));

    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetXTVEventPlayBackPosition (catalog_handle, program_handle,
                    last_playback_position);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVLastPlaybackPosition: ",
        "xstatus=%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetXTVLastPlaybackPosition", "Exit"));

    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventStatusInfo(_in_ LOCATOR *event_locator,
                                      _out_ XTV_EVENT_STATUS_INFO *event_status_info)
{
    XSTATUS                         xstatus                 = XSTATUS_ERROR                         ;
    XCATHANDLE                      catalog_handle          = XCATHANDLE_ILLEGAL                    ;
    XPROGHANDLE                     program_handle          = XPROGHANDLE_ILLEGAL                   ;
    XTV_BOOKING_TYPE                booking_type            = XTV_BOOKING_TYPE_UNKNOWN              ;
    XTV_EVENT_RECORD_STATUS         record_status           = XTV_EVENT_RECORD_STATUS_UNKNOWN       ;
    XTV_EVENT_REMIND_STATUS         remind_status           = XTV_EVENT_REMIND_STATUS_UNKNOWN       ;
    XRECORD_REASON                  record_status_reason    = E_XREC_ERR_LAST;
    XBOOL                           viewed_status           = XFALSE                                ;
    XBOOL                           fully_viewed_status     = XFALSE                                ;
    XBOOL                           program_to_copy         = XFALSE                                ;
    XBOOL                           program_copied          = XFALSE                                ;
    XULONG                          last_play_position      = 0                                     ;
    XULONG                        xulong_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventStatusInfo", "Entry"));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventStatusInfo: ",
        "event_locator = %d,event_status_info=%d",event_locator,event_status_info));

    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (event_status_info != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventStatus(catalog_handle, program_handle,
                                           (XTV_EVENT_STATUS*)&(event_status_info->xtv_event_status));
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, &xulong_booking_type);
    }

    if(xstatus == XSTATUS_OK)
    {
         booking_type = (XTV_BOOKING_TYPE)xulong_booking_type;

         if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)  ||
            (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)  ||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
        {
            xstatus = LPSXCTLGSER_GetXTVEventRemindStatus(catalog_handle, program_handle, &remind_status);
        }
        else
        {
            xstatus = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle, program_handle,
                                                        &record_status);
            xstatus |= LPSXCTLGSER_GetXTVEventRecordStatusReason(catalog_handle, program_handle,
                                                            &record_status_reason);
            xstatus |= LPSXCTLGSER_GetXTVEventViewedStatus(catalog_handle, program_handle,
                                                            &viewed_status);
            xstatus |= LPSXCTLGSER_GetXTVEventCopyProperty(catalog_handle, program_handle,
                                                            &program_to_copy);
            xstatus |= LPSXCTLGSER_GetXTVEventCopiedStatus(catalog_handle, program_handle,
                                                            &program_copied);
            xstatus |= LPSXCTLGSER_GetXTVEventPlayBackPosition(catalog_handle, program_handle,
                                                            &last_play_position);
            xstatus |= LPSXCTLGSER_GetXTVEventFullyViewedStatus(catalog_handle, program_handle,
                                                            &fully_viewed_status);
        }
    }

    if(xstatus == XSTATUS_OK)
    {
        event_status_info->xtv_event_record_status = record_status;
        event_status_info->xtv_event_remind_status = remind_status;
        event_status_info->xtv_event_record_status_reason = record_status_reason;
        event_status_info->xtv_event_viewed_status = viewed_status;
        event_status_info->xtv_event_fully_viewed  =  fully_viewed_status;
        event_status_info->xtv_event_program_to_copy =  program_to_copy;
        event_status_info->xtv_event_program_copied =  program_copied;
        event_status_info->xtv_event_booking_type =  (XULONG)booking_type;
        event_status_info->xtv_event_last_played_position =  last_play_position;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventStatusInfo: ",
        "xstatus = %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventStatusInfo", "Exit"));
    return xstatus;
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
    XSTATUS                         xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                      catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                     program_handle          = XPROGHANDLE_ILLEGAL   ;
    LOCATOR                         event_locator           = {0}                   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventPpvInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(ppv_info != NULL)
    {
        event_locator  = ppv_info->xtv_event_locator;
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &event_locator, &program_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventPPVData(catalog_handle, program_handle, ppv_info);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventPpvInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventBookingType(_in_ LOCATOR *event_locator,
                                       _out_ XTV_BOOKING_TYPE *booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventBookingType", "Entry"));
    LPS_MUTEX_LOCK;
    xstatus = LPSBOOK_GetXTVEventBookingType(event_locator, booking_type);
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventBookingType", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVEventBookingType(_in_ LOCATOR *event_locator, _in_ XTV_BOOKING_TYPE booking_type)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                  catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                 program_handle          = XPROGHANDLE_ILLEGAL   ;
    XULONG                      current_time            = 0                     ;
    XULONG                      event_start_time        = 0                     ;
    XTV_EVENT_REMIND_STATUS     remind_status           = XTV_EVENT_REMIND_STATUS_UNKNOWN       ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventBookingType", "Entry"));
    LPS_MUTEX_LOCK;

    if(event_locator != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                       &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_SetXTVEventBookingType(catalog_handle, program_handle, booking_type);
            xstatus |= LPSXCTLGSER_GetXTVEventRemindStatus(catalog_handle, program_handle, &remind_status);
            xstatus |= LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
            xstatus |= LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle, &event_start_time);
        }

        if(xstatus == XSTATUS_OK)
        {
            if((remind_status == XTV_EVENT_REMIND_STATUS_REMINDED) && (current_time <= event_start_time))
            {
                xstatus = LPSXCTLGSER_SetXTVEventReminderInfo(catalog_handle,program_handle,event_locator);
            }
            else
            {
                xstatus = XSTATUS_ERROR;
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
    XCATHANDLE     catalog_handle  = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE    program_handle  = XPROGHANDLE_ILLEGAL   ;
    CRID_INFO      crid_info       = {0}                   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsSeriesEvent", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (is_series_event != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                                           &program_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventCridInfo(catalog_handle, program_handle, &crid_info);
        *is_series_event = (crid_info.series_id != ILLEGAL_SERIES_ID);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsSeriesEvent", "Exit"));
    return xstatus;
}

/* Stub for XTV6.0 */
XSTATUS LPS_API_BookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc )
{
    XSTATUS              xstatus = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookedEventAccepted", "Entry"));
    LPS_MUTEX_LOCK;

    if( NULL != booked_xtv_event_loc )
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
        {
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, booked_xtv_event_loc,
                        &program_handle);

            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSXCTLGSER_SetXTVEventReminderShownProp( catalog_handle, program_handle,
                            (XULONG)XTRUE);
                LPSXCTLGSER_ClearReminderInformation(program_handle);
                LPSXCTLGSER_UpdateReminders();
            }
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookedEventAccepted: ",
        "proghandle[%d] xstatus[%d]", program_handle, xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_BookedEventAccepted", "Exit"));
    return xstatus;
}

/*  PDL Download Status Info */
XSTATUS LPS_API_GetPDLEventInfo(_in_   LOCATOR* event_locator, _out_ PDL_EVENT_INFO*  pdl_info)
{
    XSTATUS                xstatus             = XSTATUS_ERROR;
    XCATHANDLE             catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE            program_handle      = XPROGHANDLE_ILLEGAL;
    XUSHORT                url_length          = MAX_CONTENT_URL_LEN;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetPDLEventInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator != NULL) && (pdl_info != NULL))
    {
        catalog_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus         = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetUrl(catalog_handle, program_handle, pdl_info->url, &url_length);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetPDLEventProgressivePlaybackOption(catalog_handle,
                        program_handle, &(pdl_info->progressive_playback_option));

            /* Get the content Type [movie/trailer/marketing video] from the program handler*/
            xstatus |= LPSXCTLGSER_GetXTVEventContentType(catalog_handle , program_handle ,
                        &(pdl_info->content_type));
        }

        xstatus |= LPSXCTLGSER_GetXTVEventCatchupStartTime(catalog_handle, program_handle,
                        &(pdl_info->event_catchup_starttime));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetPDLEventInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventContentStatus(_in_  LOCATOR*          xtv_event_loc,
                                         _out_ XCONTENT_STATUS*  content_status)
{
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle          = XPROGHANDLE_ILLEGAL;
    XSTATUS             xstatus             = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventContentStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && content_status != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
                xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc, &program_handle);
    }

    if(xstatus == OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventContentStatus(catalog_handle, program_handle, content_status);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventContentStatus", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetPDLEventDownloadStatus(_in_  LOCATOR*                    xtv_event_loc,
                                          _out_ XDOWNLOAD_BOOKING_STATUS*  download_status)
{
    XCATHANDLE      catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle          = XPROGHANDLE_ILLEGAL;
    XSTATUS             xstatus             = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetPDLEventDownloadStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && download_status != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc, &program_handle);
    }

    if(xstatus == OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventDownloadStatus(catalog_handle, program_handle, download_status);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetPDLEventDownloadStatus", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_IsDownloadEvent(_in_  LOCATOR* xtv_event_loc, _out_ BOOLEAN* is_download)
{
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL;
    XSTATUS             xstatus                 = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsDownloadEvent", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && is_download != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
               xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc, &program_handle);
    }

    if(xstatus == OK)
    {
        xstatus = LPSXCTLGSER_IsDownloadEvent(catalog_handle, program_handle, (XBOOL*)is_download);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsDownloadEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_IsBookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc, _out_ ULONG *isaccepted )
{
    XSTATUS             xstatus = XSTATUS_ERROR;
    XCATHANDLE          catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsBookedEventAccepted", "Entry"));
    LPS_MUTEX_LOCK;

    if((booked_xtv_event_loc != NULL) && (isaccepted != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, booked_xtv_event_loc,
                    &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventReminderShownProp( catalog_handle, program_handle, isaccepted);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsBookedEventAccepted: ",
            "proghandle[%d] isAccepted[%d]", program_handle, *isaccepted));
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
    XSTATUS    xstatus = XSTATUS_ERROR;
    XCATHANDLE    catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE    program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventPrice", "Entry"));
    LPS_MUTEX_LOCK;

    if((xtv_event_loc != NULL) && (price != NULL) && (length != NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc, &program_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventPrice(catalog_handle, program_handle,price, length);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventPrice:", "xstatus %d",xstatus));
    }
    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventPrice", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _in_ XSTRING price)
{
    XSTATUS    xstatus = XSTATUS_ERROR;
    XCATHANDLE    catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE    program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventPrice", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && price != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc,
                        &program_handle);
        if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
        {
            xstatus = LPSXCTLGSER_SetXTVEventPrice(catalog_handle, program_handle, price);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPrice: ",
                "price : %s, xstatus : %d\n", price, xstatus));
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetXTVEventPrice", "Exit"));

    return xstatus;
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
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_GetIPEventLocator", "Entry"));
    LPS_MUTEX_LOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
        "Input : event_locator[0x%x] ip_event_locator[0x%x] ", event_locator, ip_event_locator));

    if((event_locator != NULL) && (ip_event_locator != NULL))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
            "Input : loc_type [%d] xtv_prog_id [%u] ", event_locator->loc_type,
            event_locator->loc.xtv_prog_id));

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator, &program_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
            "LPSXCTLGSER_GetXTVEventProgramHandler returned status [%d] ", xstatus));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
            "Either event_locator or ip_event_locator is NULL"));
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetIPEventLocator(catalog_handle, program_handle, ip_event_locator);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
            "LPSXCTLGSER_GetIPEventLocator returned status [%d] ", xstatus));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetIPEventLocator: ",
        "status [%d] ", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetIPEventLocator", "Exit"));
    return xstatus;
}
#endif /*FEATURE_IP_PDL */

XSTATUS LPS_API_GetEventServiceType(_in_ LOCATOR *event_locator, _out_ XUSHORT *evt_service_type)
{
    XSTATUS         xstatus         =  XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_GetEventServiceType", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != evt_service_type) && (NULL != event_locator))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                    &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventServiceType( catalog_handle,program_handle,
                        (XSHORT *)evt_service_type);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetEventServiceType: ",
            "ser_type[%d] Handle[%d]", *evt_service_type, program_handle));

    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetEventServiceType: ",
        "return[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetEventServiceType", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetEventDVBServiceType(_in_ LOCATOR *event_locator, _out_ SERVICE_TYPE *dvb_service_type)
{
    XSTATUS         xstatus         =  XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_GetEventDVBServiceType", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != dvb_service_type) && (NULL != event_locator))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                        event_locator, &program_handle);

        if (xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventDVBServiceType(catalog_handle,
                        program_handle, dvb_service_type);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetEventDVBServiceType: ",
            "ser_type[%d] Handle[%d]", *dvb_service_type, program_handle));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetEventDVBServiceType: ",
        "return[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetEventDVBServiceType", "Exit"));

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
            xstatus = LPSXCTLGSER_GetXTVEventCridInfo(catalog_handle, program_handle, &crid_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
                "LPSXCTLGSER_GetXTVEventCridInfo upid =%d xstatus[%d]", crid_info.upid, xstatus));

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

        xstatus |= LPSXCTLGSER_SetXTVEventUcridProperty(catalog_handle, program_handle,
                                                crid_info.upid);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "LPS_API_ConvertEvent: ",
            "<LPSXCTLGSER_SetXTVEventUcridProperty xstatus = %d>", xstatus));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
        "<return xstatus = %d>", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_ConvertEvent", "Exit"));
    return xstatus;
}

BOOLEAN LPS_API_IsCatchUpAvailable(_in_ LOCATOR *evt_loc)
{
    XSTATUS         xstatus         =  XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;
    BOOLEAN         is_catch_up_available = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_IsCatchUpAvailable", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != evt_loc)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, evt_loc, &program_handle);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventCatchUpInfo(catalog_handle,program_handle,
                        &is_catch_up_available);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ConvertEvent: ",
        "is_catch_up_available[%d]", is_catch_up_available));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsCatchUpAvailable", "Exit"));
    return is_catch_up_available;
}

BOOLEAN LPS_API_IsRestartable(_in_ LOCATOR *evt_loc)
{
    XSTATUS         xstatus         =  XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;
    BOOLEAN         is_restartable = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_IsRestartable", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != evt_loc)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, evt_loc, &program_handle);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventRestartInfo(catalog_handle,program_handle,
                        &is_restartable);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsRestartable: ",
        "is_restartable[%d]", is_restartable));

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
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XUCHAR content_bit = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_IsPPVContent", "Entry"));
    LPS_MUTEX_LOCK;

    cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    if ((is_ppv != NULL) && (xtv_loc != NULL))
    {
        /* This will be set only when the particular prog with prog_id is a PPV event. */
        *is_ppv = XFALSE;

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(cat_handle, xtv_loc, &prog_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus |= LPSXCTLGSER_GetXTVEventContent(cat_handle, prog_handle, &content_bit);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsPPVContent: ",
                "GetXTVEventNumberProperty: xstatus[%d] content_bit[%d]",
                xstatus, content_bit));

            if ((XSTATUS_OK == xstatus) && (content_bit & CONTENT_BIT_IS_PPV_FLAG))
            {
                *is_ppv = XTRUE;
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsPPVContent: ",
            "xstatus[%d] is_ppv[%d]", xstatus, *is_ppv));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsPPVContent ", "Exit"));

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

	LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo", "Entry"));

    if (purchase_info == NULL)
    {
        return status;
    }
    else if ((FALSE == CLIENT_IsPPVHistoryAllowedForSeriesId(purchase_info->purchase_id_extra_data.series_slot_id)))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo: ",
            "PPV History not added for this purchase entry for the client."));
        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetPurchaseHistoryInfo", "Exit"));
        /*We are returning OK to avoid*/
        return OK;
    }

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
            (PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN != nvram_ppv_history.content_type)) {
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
            "Event Information updated(NVRAM Slt.No:%d).: status: [%x]",
            purchase_info->nvram_slot_number, status));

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
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_OK;
    NVRAM_BOOKED_PROGRAM booked_program = {0};
    USHORT nvram_index = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_ResetAllBookedProgram: ", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    if (catalog_handle != XCATHANDLE_ILLEGAL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if (xstatus == XSTATUS_OK)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ResetAllBookedProgram: ",
                "LPSXCTLGSER_LockXTVCatalog"));
            LPSXCTLGSER_XTVCatalogDeleteAllItems(catalog_handle);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
    }
    else
    {
        /*PSCLite catalogs are not yet ready, directly reset all the booked programs in NVRAM*/
        for(nvram_index=0;nvram_index<EPGE_NV_NUM_ALLOWED_BOOKINGS;nvram_index++)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ResetAllBookedProgram: ",
                "Initialising NVRAM_BOOKED_PROGRAM"));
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
    USHORT nvram_slot_index                             =   0 ;
    LOCATOR dvb_event_locator                           = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY booked_program_history =   {0};
    USHORT allowed_ppv_bookings                         = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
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
        cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        /* We need to pass Program Handle to Psclite; so that Psclite could interpret
         * it and ProgramHandle = (nvrm_slot + 1).*/
        xstatus = LPSXCTLGSER_DeleteXTVEventFromCatalog(cat_handle, (nvram_slot_index + 1));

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
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XDATA               xlocator_data       = {0};
    DVB_EVENT_REF       ev_ref              = {0};
    XLOCATOR_EVENT      xlocator_event      = {0};
    XBOOL               valid_event_id      = XFALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetEventIdFromProgId", "Entry"));
    LPS_MUTEX_LOCK;

    if (event_id != NULL)
    {
        xlocator_data.data = (XUCHAR *)&xlocator_event;
        xlocator_data.length = sizeof(XLOCATOR_EVENT);
        xstatus = LPSXCTLGSER_GetXTVPropLocaterEvent(xtv_prog_id, &xlocator_data);

        if (xstatus == XSTATUS_OK)
        {
            APIXLocatorEventRead(&xlocator_event,&valid_event_id,&ev_ref);
            *event_id = ev_ref.event_id;
        }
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
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XBOOL is_locked = XFALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsEventLocked", "Entry"));

    LPS_MUTEX_LOCK;

    if (NULL != xtv_event_locator)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_locator,
                                                   &program_handle);
        if (XSTATUS_OK == xstatus)
        {
            LPSXCTLGSER_GetXTVEventDiskStorageType(catalog_handle,
                program_handle, &is_locked);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsEventLocked: ",
        "is_locked %d", is_locked));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsEventLocked", "Exit"));

    return is_locked;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW

XSTATUS LPS_API_SetXTVEventPpvAuxInfo(_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxInfo", "Entry"));

    if (NULL != ppv_info)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                         &ppv_info->xtv_event_locator, &program_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = LPS_API_SetXTVEventPpvAuxilaryInfo(catalog_handle,
                    program_handle, ppv_info);
        }
    }

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxInfo: ",
        "xstatus = %d", xstatus));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetXTVEventPpvAuxilaryInfo(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_hep = XFALSE;
    LPS_PURCHASE_AUXILIARY_DATA *ppv_aux_data = NULL;
    XTV_EVENT_REPORTED_VIEWED_INFO reported_viewed_info = {0};
    LOCATOR xtv_locator = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxilaryInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != ppv_info)
    {
        ppv_aux_data = &(ppv_info->ppv_aux_data);
        is_hep = (ppv_aux_data->action_type == LPS_PURCHASE_ACTION_TYPE_HEADEND)? XTRUE: XFALSE;
        xstatus = LPSXCTLGSER_SetXTVEventIsHEP(catalog_handle, program_handle, is_hep);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxilaryInfo:",
              " is_hep = %d", is_hep));

        if (is_hep)
        {
            reported_viewed_info.report_status = (XULONG)HEP_VIEW_REPORT_STATUS_NOT_REPORTED;
        }
        else
        {
            reported_viewed_info.report_status = (XULONG)HEP_VIEW_REPORT_STATUS_INVALID;
        }

        LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle, &xtv_locator);

        reported_viewed_info.offer_id = ppv_aux_data->offer_id;
        reported_viewed_info.prog_id = xtv_locator.loc.xtv_prog_id;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxilaryInfo:",
            " Setting PROP_REPORTED_VIEWED"));
        reported_viewed_info.padding_bytes = 0x0;
        xstatus = LPSXCTLGSER_SetXTVEventReportedViewedProperty(catalog_handle, program_handle, &reported_viewed_info);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxilaryInfo:",
                     " PROP_REPORTED_VIEWED returned xstatus = %d", xstatus));

        if (XSTATUS_OK == xstatus)
        {
            /* Store the offer ID. */
            xstatus = LPSXCTLGSER_SetXTVEventOfferID(catalog_handle,program_handle, reported_viewed_info.offer_id);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxilaryInfo:"
                " Setting reported_viewed for prog_id[%d] --> ",
                "report status = %d, offer_id = %d, ", reported_viewed_info.prog_id,
                reported_viewed_info.report_status, reported_viewed_info.offer_id));
    }

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxilaryInfo: ",
        "xstatus = %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvAuxilaryInfo", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetXTVEventPpvAuxInfo(_in_out_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    BOOLEAN is_hep = XFALSE;
    LPS_PURCHASE_AUXILIARY_DATA *ppv_aux_data = NULL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != ppv_info)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                             &ppv_info->xtv_event_locator, &program_handle);
        if (XSTATUS_OK == xstatus)
        {
            ppv_aux_data = &(ppv_info->ppv_aux_data);
            xstatus = LPSXCTLGSER_GetXTVEventOfferID(catalog_handle,program_handle,
                                        (XULONG*)&(ppv_aux_data->offer_id));
            xstatus |= LPSXCTLGSER_GetXTVEventIsHEP(catalog_handle, program_handle,
                                            &is_hep);

            ppv_aux_data->action_type = (is_hep == XTRUE)? LPS_PURCHASE_ACTION_TYPE_HEADEND : LPS_PURCHASE_ACTION_TYPE_INVALID;

            /* It is assumed that all head end purchases are DOMAIN based.
                 Only entity type is not stored in the disk. */
            ppv_aux_data->purchase_type = (is_hep == XTRUE)? LPS_PURCHASE_TYPE_DOMAIN : LPS_PURCHASE_TYPE_DEVICE;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo:",
            "Offer ID = %lu, Purchase Action Type = %lu, Purchase Type = %lu",
            ppv_aux_data->offer_id, ppv_aux_data->action_type,
            ppv_aux_data->purchase_type));
    }

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo: ",
        "xstatus = %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventPpvAuxInfo", "Exit"));

    return xstatus;
}
#endif /* FEATURE_HEP_BILL_ON_VIEW */

XSTATUS LPS_API_SetXTVEventPpvInfo(_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    XSTATUS                         xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE                      catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE                     program_handle          = XPROGHANDLE_ILLEGAL   ;
    LOCATOR                         event_locator           = {0};
    /* For purchaseHistoryImpl*/
    static UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]   = {0};
    XUSHORT      event_length                           =  EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
    UBYTE           first_nvram_ppv_slot = FIRST_NVRAM_PPV_SLOT;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventPpvInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(ppv_info != NULL)
    {
        event_locator  = ppv_info->xtv_event_locator;
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &event_locator, &program_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_SetXTVEventPPVData(catalog_handle, program_handle, ppv_info);
        }
        /*For purchase History Impl AS for Xpush/PPV*/
        /* The check for slot number will make sure that slot number is with in the macro define in memcfg.h*/
        if ((xstatus == XSTATUS_OK )&& (ppv_info->ppv_type != PPV_TYPE_UNKNOWN)&&
            (((ULONG)(ppv_info->purchase_slot_number)) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS) &&
            (ppv_info->nvram_slot_number >= first_nvram_ppv_slot) &&
            ((ppv_info->nvram_slot_number - first_nvram_ppv_slot) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS))
        {
            xstatus  = LPSXCTLGSER_GetXTVEventName(catalog_handle,program_handle,
                        (XUCHAR *)event_title,&event_length);

            xstatus |= LPS_API_SetPurchaseHistoryInfo(ppv_info,event_title,
                        PPV_HISTORY_CONTENT_TYPE_PPV, &event_locator, 0);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvInfo: ",
                "Status = %d ", xstatus));
        }/* END PPV History */
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventPpvInfo", "Exit"));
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
    XCATHANDLE                  catalog_handle       = XCATHANDLE_ILLEGAL;
    UBYTE                       nvarm_slot_num       = INVALID_NVRAM_SLOT_NUMBER;
    UBYTE                       first_nvram_ppv_slot = FIRST_NVRAM_PPV_SLOT;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XTV_PROGRAM_EVENT_LOCATOR prog_event_loc = {{0}};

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
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);

    if(xstatus == XSTATUS_OK)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookEvent: ",
            " XTV Catalog is locked "));

        xstatus = DoPreCheckForBookEvent(bookable_event, booking_option, booking_state,
                      &program_handle, &prog_event_loc, old_booking_type);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookEvent: ",
            " booking_state=%d, xstatus=%d, program_handle=%ld", *booking_state,
            xstatus, program_handle));

        /* program_handle validity should not be checked here, For new booking it will update in DoEventBooking */
        if(xstatus == XSTATUS_OK)
        {
            nvarm_slot_num = booking_option->event_ppv_data.nvram_slot_number;

            xstatus |= DoEventBooking(catalog_handle, program_handle, &prog_event_loc, bookable_event,
                booking_option, booked_xtv_event_loc, booking_state);
        }

        /*Below code will set the PPV data in NVRAM for History*/
        /* The check for slot number will make sure that slot number is with in the macro define in memcfg.h*/
        if ((xstatus == XSTATUS_OK) && (booking_option->event_ppv_data.ppv_type != PPV_TYPE_UNKNOWN) &&
            (((ULONG)(booking_option->event_ppv_data.purchase_slot_number)) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
            && (nvarm_slot_num >= first_nvram_ppv_slot)
            && ((nvarm_slot_num - first_nvram_ppv_slot) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS))
        {
            xstatus |= LPS_API_SetPurchaseHistoryInfo(
                                &(booking_option->event_ppv_data),
                                bookable_event->event_info.evt_grid.event_title,
                                PPV_HISTORY_CONTENT_TYPE_PPV,
                                booked_xtv_event_loc,
                                0);
           LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookEvent: ",
                " LPS_API_SetPurchaseHistoryInfo return Status = %d",  xstatus));
        }
        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_BookEvent: ",
            "Not able to lock the XTV Catalog Handler"));
    }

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
    XSTATUS                     xstatus             = XSTATUS_PARAM_ERROR;
    XCATHANDLE                  catalog_handle      = XCATHANDLE_ILLEGAL        ;
    XPROGHANDLE                 program_handle      = XPROGHANDLE_ILLEGAL   ;
    XLOCATOR_IP_PROGRAM         ip_program_locator  = {0};
    XIP_PROGRAM_BOOKING_PARAMS  booking_params      = {0};
    BOOLEAN                     is_time_available   = FALSE;
    UBYTE                       nvarm_slot_num      = INVALID_NVRAM_SLOT_NUMBER;
    UBYTE                       first_nvram_ppv_slot = FIRST_NVRAM_PPV_SLOT;
    UBYTE                       content_type         = PPV_HISTORY_CONTENT_TYPE_PDL;
    UBYTE                       *ip_event_name      = NULL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookIPEvent", "Entry"));
    LPS_MUTEX_LOCK;

    booking_params.version      = E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_VERSION1;
    booking_params.strategy     = (XBOOKING_STRATEGY) F_XBOOKING_STRATEGY_CIMP;
    is_time_available           = LPS_UTIL_IsSystemTimeAvailable();

    if((ip_event != NULL) && (booking_option != NULL) && (booked_xtv_event_loc != NULL)
            && (booking_state != NULL))
    {
        if(is_time_available != TRUE)
        {
            *booking_state = XTV_BOOKING_STATUS_SYSTEM_TIME_NOT_AVAILABLE;
            xstatus = XSTATUS_ERROR;
        }
        else if ((XTV_BOOKING_TYPE_CONTENT_DOWNLOAD == (XTV_BOOKING_TYPE)booking_option->event_booking_type) ||
                 (XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD ==
                        (XTV_BOOKING_TYPE)booking_option->event_booking_type))
        {
            xstatus = getIPProgramLocatorEventInfo(ip_event, &ip_program_locator);
        }
        nvarm_slot_num = booking_option->event_ppv_data.nvram_slot_number;
    }
    if(xstatus == XSTATUS_OK)
    {
        catalog_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus         = LPSXCTLGSER_LockXTVCatalog(catalog_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_AddIPEventToCatalog(catalog_handle,
                                                 &ip_program_locator,
                                                 &booking_params,
                                                 &program_handle);
            if (xstatus == XSTATUS_OK)
            {
                /* KirtiK : Set Ip Event properties.*/
                xstatus = setXTVBookingOptionProperties(catalog_handle,
                                                        program_handle,
                                                        XTV_BOOKING_STATUS_NONE,
                                                        booking_option, &ip_event->evt_loc);

                xstatus |= setIPBookingInfoProperties(catalog_handle, program_handle, ip_event);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ",
                    "setIPBookingInfoProperties Status = %d ", xstatus));

                /*CQ636515 - Setting the catalog property if EPG properties are set.*/
                if (xstatus == XSTATUS_OK)
                {
                    /*need not check the return status of this API as it should not affect other functions.*/
                    LPSXCTLGSER_SetXTVEventPropsUpdatedValue(catalog_handle, program_handle, XTRUE);
                }
            }
            else if (xstatus == XCATALOG_ERR_DB_FULL)
            {
            /* The assumption here is, XTV return this status whenever booking limits are exceeded */
                *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
                 xstatus = XSTATUS_ERROR;
            }

            if(xstatus == XSTATUS_OK)
            {
                    /* Get the temporary booked xtv program id */
                xstatus = LPSXCTLGSER_GetXTVEventLocator(catalog_handle,
                                                    program_handle,
                                                    booked_xtv_event_loc);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookIPEvent: ",
                    "LPSXCTLGSER_GetXTVEventLocator Status = %d ", xstatus));
            }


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

            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
    }/* END PPV History */

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_BookIPEvent", "Exit"));

    return xstatus;
}

#ifdef FEATURE_SYNC_AND_GO
/* Adding a transcode booking in catalog */
XSTATUS LPS_API_BookTranscodeEvent(_in_  LOCATOR *xtv_event_src_loc,
            _in_  XULONG transcode_profile_id,
            _out_ LOCATOR *xtv_transcode_event_loc)
{

    XSTATUS                 xstatus             = XSTATUS_ERROR ;
    XCATHANDLE              catalog_handle      = XCATHANDLE_ILLEGAL ;
    XPROGHANDLE             program_handle      = XPROGHANDLE_ILLEGAL ;

    if ((xtv_event_src_loc == NULL) ||
        (xtv_transcode_event_loc == NULL) ||
        (transcode_profile_id == ILLEGAL_PROFILE_ID))

    {
        return XSTATUS_PARAM_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookTranscodeEvent", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus         = LPSXCTLGSER_LockXTVCatalog(catalog_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_AddTranscodeEventToCatalog (catalog_handle,
            xtv_event_src_loc->loc.xtv_prog_id, transcode_profile_id, &program_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSXCTLGSER_AddTranscodeEventToCatalog: ","xstatus[%d]", xstatus));
    }

    if ((XSTATUS_OK == xstatus || XCATALOG_WARN_PROGRAM_ALREADY_EXIST == xstatus) &&
        (program_handle != XPROGHANDLE_ILLEGAL))
    {
        LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle, xtv_transcode_event_loc);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventLocator: ",
            "xtv_transcode prog id[%ld],xstatus[%d]", xtv_transcode_event_loc->loc.xtv_prog_id, xstatus));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookTranscodeEvent: ",
        "xstatus[%d]", xstatus));

    LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_BookTranscodeEvent", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_DeleteTranscodeEvent(_in_ LOCATOR *event_locator,
            _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option,
            _in_ ULONG transcode_id)
{
    XSTATUS                 xstatus             = XSTATUS_ERROR ;
    XCATHANDLE              catalog_handle      = XCATHANDLE_ILLEGAL ;
    XPROGHANDLE             program_handle      = XPROGHANDLE_ILLEGAL ;

    if ((event_locator == NULL) || (cancel_option == XTV_TRANSCODE_EVENT_DELETE_OPTION_NONE))
    {
        return XSTATUS_PARAM_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_DeleteTranscodeEvent", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
    xstatus |= LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle,
                                                event_locator, &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        switch(cancel_option)
        {
            case XTV_TRANSCODE_EVENT_DELETE_OPTION_HISTORY:
            {
                xstatus = LPSXCTLGSER_DeleteXTVEventFromCatalog(catalog_handle,
                        program_handle);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_DeleteXTVEventFromCatalog:",
                    "xstatus[%d]", xstatus));
                /* When transcoded item is deleted during transferring XTV will notify
                XSTATUS_ASYNCHRONOUS. This engine should treat as success */
                if (xstatus == XSTATUS_ASYNCHRONOUS)
                {
                    xstatus = XSTATUS_OK;
                }
                break;
            }

            case XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE:
            case XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
            {
                /* series transcode should be handled here */
                break;
            }

            default:
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_DeleteTranscodeEvent:",
                    "Invalid cancel_option[%d]", cancel_option));
                break;
        } /* End Switch */
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_DeleteTranscodeEvent: ",
        "xstatus[%d]", xstatus));

    LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    LPS_MUTEX_UNLOCK;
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
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL;
    XSTATUS             xstatus             = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventTranscodeBookingStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if( (xtv_event_loc != NULL) && (transcode_booking_status != NULL) )
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc, &program_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventTranscodeBookingStatus(catalog_handle, program_handle,
            (XULONG *)transcode_booking_status);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventContentStatus", "Exit"));
    return xstatus;
}
#endif /* FEATURE_SYNC_AND_GO */

XSTATUS LPS_API_GetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator, _out_ LOCATOR *scheduler_locator)
{
    XSTATUS         xstatus             = XSTATUS_ERROR         ;
    XCATHANDLE      catalog_handle      = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventLocator", "Entry"));
    LPS_MUTEX_LOCK;

    if ((event_locator != NULL) && (scheduler_locator != NULL))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventSchedulerEventLocator: ",
            "origin_type[%d]", event_locator->origin_type));

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                                   event_locator, &program_handle);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventSchedulerLocator(catalog_handle, program_handle,
                                                     scheduler_locator);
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
        " xstatus[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordTimeInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_IsEventBooked(_in_ LOCATOR *dvb_event_locator, _in_ ULONG eventStartTime,
    _out_ XTV_BOOKING_TYPE *booking_type)
{
    XSTATUS     xstatus                 =   XSTATUS_ERROR;
    XCATHANDLE  booked_catalog_handle   =   XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle             =   XPROGHANDLE_ILLEGAL;
    XULONG      temp_booking_type       =   XTV_BOOKING_TYPE_UNKNOWN;

    if ((NULL == dvb_event_locator) || (NULL == booking_type))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsEventBooked", "Entry"));
    LPS_MUTEX_LOCK;

    booked_catalog_handle = LPSXCTLGSER_GetXTVBookedprogramCatalogHandle();

    xstatus = GetProgramHandleFromDVBLocator(booked_catalog_handle, dvb_event_locator,
                                             eventStartTime, &prog_handle);

    *booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    if (xstatus == XSTATUS_OK && prog_handle != XPROGHANDLE_ILLEGAL)
    {
        xstatus = LPSXCTLGSER_GetXTVEventBookingType(booked_catalog_handle, prog_handle, &temp_booking_type);
        if(xstatus == XSTATUS_OK && temp_booking_type != XTV_BOOKING_TYPE_UNKNOWN)
        {
            *booking_type = temp_booking_type;
        }
    }
    else if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
    {
        xstatus = XSTATUS_OK;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_IsEventBooked", "Exit"));
    return xstatus;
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

/* */
XSTATUS LPS_API_GetXTVEventReviewBufferBookingInfo(_in_ LOCATOR *event_locator,
    _out_ XULONG *rb_bevent_booking_info)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;
    REVIEW_BUFFER_EVENT_BOOKING_INFO booked_rb_event_info = {XFALSE,E_XCATALOG_SAVE_FROM_RB_EXTENT_NONE};

    if((NULL == event_locator) || (NULL == rb_bevent_booking_info))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferBookingInfo", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                               &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventReviewBufferBookingInfo(catalog_handle,
                    program_handle, &booked_rb_event_info);
    }

    if(xstatus == XSTATUS_OK)
    {
        if(booked_rb_event_info.booked_rb_event == XTRUE)
        {
            *rb_bevent_booking_info = booked_rb_event_info.booked_rb_event_state;
        }
    }

    LPS_MUTEX_UNLOCK;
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

        xstatus |= LPSXCTLGSER_SetXTVEventBookingType(catalog_handle,
            program_handle, XTV_BOOKING_TYPE_SCHEDULE_RECORD);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferBookingInfo", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventRecordStartTimeOffset(_in_ LOCATOR *event_locator,
    _out_ XLONG *record_offset)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if((NULL == event_locator) || (NULL == record_offset))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventRecordStartTimeOffset: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventRecordStartTimeOffset", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                               &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventEITRecordStartOffset(catalog_handle, program_handle,
                                                         record_offset);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordStartTimeOffset", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_GetXTVEventRecordEndTimeOffset(_in_ LOCATOR *event_locator,
    _out_ XLONG *record_offset)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if ((NULL == event_locator) || (NULL == record_offset))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                               &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventEITRecordEndOffset(catalog_handle, program_handle,
                                                       record_offset);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRecordEndTimeOffset", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventReviewBufferRecordInfo(_in_ LOCATOR *event_locator, _out_ XBOOL *rb_event)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if ((NULL == event_locator) || (NULL == rb_event))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferRecordInfo: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferRecordInfo", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                               &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventReviewBufferInfo(catalog_handle, program_handle,
                                                     rb_event);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventReviewBufferRecordInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventServiceChannelNumber(_in_ LOCATOR *event_locator,
    _out_ SERVICE_CHANNEL_NUM * channel_number)
{
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL        ;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL       ;
    XSTATUS             xstatus             = XSTATUS_ERROR             ;

    if ((NULL == event_locator) || (NULL == channel_number))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventServiceChannelNumber: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventServiceChannelNumber", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
    {
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                    &program_handle);
        xstatus |= LPSXCTLGSER_GetXTVEventServiceChannelNumber(catalog_handle, program_handle,
                    channel_number);
        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventServiceChannelNumber", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventServiceGenreInfo(_in_ LOCATOR *event_locator,
		_out_ DVB_SERVICE_GENRE_INFO * service_genre)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL == event_locator) || (NULL == service_genre)){
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventServiveGenreInfo: ",
                "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventServiveGenreInfo", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle)){
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                    &program_handle);
        if(XSTATUS_OK == xstatus){
            xstatus = LPSXCTLGSER_GetXTVEventServiceGenre(catalog_handle, program_handle,
                      service_genre);
        }
        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventServiveGenreInfo", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventContentType(_in_ LOCATOR *event_locator, _out_ UBYTE *content_type)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventContentType", "Entry"));
    LPS_MUTEX_LOCK;

    if((event_locator!=NULL)&&(content_type!=NULL))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                    &program_handle);

        if ((xstatus == XSTATUS_OK) &&(program_handle != XPROGHANDLE_ILLEGAL))
        {
            xstatus = LPSXCTLGSER_GetXTVEventContentType(catalog_handle, program_handle,
                        content_type);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventContentType", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventDuration(_in_ LOCATOR *event_locator, _out_ XULONG *duration)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if((NULL == event_locator) || (NULL == duration))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventDuration: ",
            "returning with NULL_PARAMETER"));

        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventDuration", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventDuration(catalog_handle, program_handle,
                    duration);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventDuration", "Exit"));
    return xstatus;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW

XSTATUS LPS_API_GetXTVEventRating(_in_ LOCATOR *event_locator, _out_ XUCHAR *rating)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if((NULL == event_locator) || (NULL == rating))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventRating: ",
            "returning with NULL_PARAMETER"));

        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventRating", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventRating(catalog_handle, program_handle,
                    rating);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventRating", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventIsHep(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_hep)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if((NULL == event_locator) || (NULL == is_hep))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventIsHep: ",
            "returning with NULL_PARAMETER"));

        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventIsHep", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventIsHEP(catalog_handle, program_handle,
                    is_hep);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventIsHep", "Exit"));
    return xstatus;
}

#ifdef FEATURE_ENABLE_GROUP_HISTORY
static STATUS UpdateRentalExpiryInNVRAM(_in_ LOCATOR *event_locator,_in_ XULONG rental_expiry_date)
{
    XSTATUS                             xstatus                     = XSTATUS_ERROR;
    STATUS                              status                      = ERROR;
    XCATHANDLE                          catalog_handle              = XCATHANDLE_ILLEGAL;
    XPROGHANDLE                         program_handle              = XPROGHANDLE_ILLEGAL;
    UBYTE                               nvarm_slot_num              = INVALID_NVRAM_SLOT_NUMBER;
    UBYTE                               *nvram_group_id             = NULL;
    USHORT                              nvram_slot_number           = INVALID_NVRAM_SLOT_NUMBER;
    USHORT                              max_allowed_ppv_booking     = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    NVRAM_CARD_SLOT_PPVDATA             card_data                   = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY        booked_prog                 = {0};
    NVRAM_UNIFIED_CONTENT_IDENTIFIER    nv_content_id               = {0};
    BOOLEAN                             is_nvram_slot_index_found   = FALSE;
    BOOLEAN                             is_equal                    = FALSE;
    XULONG                              xoffer_type                 = 0;
    UBYTE                               group_program_id[EPGE_NV_MAX_LOCATOR_URI_LENGTH] ={0};

    if ((NULL == event_locator) || (rental_expiry_date == 0))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
            "returning with NULL_PARAMETER"));

        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM", "Entry"));

    do
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                    &program_handle);

        if (XSTATUS_OK != xstatus)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                "GetXTVEventProgramHandler failed"));
            break;
        }

        xstatus = LPSXCTLGSER_GetXTVEventOfferType(catalog_handle, program_handle,
                                                        &xoffer_type);

        if (XSTATUS_OK != xstatus)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                "GetXTVEventOfferType failed"));
            break;
        }

        if (E_XPURCHASED_OFFER_TYPE_TVOD_GROUP == xoffer_type)
        {
            xstatus = LPSXCTLGSER_GetEventGroupID(  catalog_handle,
                                                    program_handle,
                                                    group_program_id);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                "xoffer_type[%u]group_program_id[%s]", xoffer_type, group_program_id ));

            if (XSTATUS_OK != xstatus)
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                    "GetXTVEventOfferType failed"));
                break;
            }

            if (group_program_id[0] != '\0')
            {
                for (nvram_slot_number = FIRST_NVRAM_PPV_SLOT;
                    (nvram_slot_number - FIRST_NVRAM_PPV_SLOT) < max_allowed_ppv_booking; nvram_slot_number++)
                {
                    status = LPSLIST_ReadAndValidateBookedProgramHistory(&booked_prog, nvram_slot_number);

                    if ((OK == status) && (PPV_HISTORY_CONTENT_TYPE_GROUP == booked_prog.content_type))
                    {
                        if (OK == STORAGE_API_GetUnifiedContentIdentifier(&nv_content_id, \
                                         (nvram_slot_number - FIRST_NVRAM_PPV_SLOT)))
                        {
                            nvram_group_id = (UBYTE *)strtok((char *)nv_content_id.content_identifier, (const char *)"~");
                            nvram_group_id = (UBYTE *)strtok(NULL, (const char *)"~");

                            if ((NULL != nvram_group_id) && \
                                ( OK == APIStrCmp(group_program_id, nvram_group_id, &is_equal)) && \
                                (TRUE == is_equal))
                            {
                                is_nvram_slot_index_found = TRUE;
                                break;
                            }
                        }
                    }
                }

                if (is_nvram_slot_index_found)
                {
                    xstatus = XSTATUS_ERROR;

                    if (OK == STORAGE_API_GetCardPPVData(&card_data, (nvram_slot_number - FIRST_NVRAM_PPV_SLOT)))
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                            "card_data.expiration_date[%lu]rental_expiry_date[%lu]", card_data.expiration_date, rental_expiry_date ));

                        card_data.expiration_date = rental_expiry_date;

                        if (OK == STORAGE_API_PutCardPPVData(&card_data, (nvram_slot_number - FIRST_NVRAM_PPV_SLOT)))
                        {
                            xstatus = XSTATUS_OK;
                        }
                    }
                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                        "NVRAM slot not found"));
                    xstatus = XSTATUS_ERROR;
                }
            }
            else
            {
                /* Group ID in catalog is invalid */
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM: ",
                    "Group ID is invalid"));
                xstatus = XSTATUS_ERROR;
                break;
            }
        }
    }while(FALSE);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UpdateRentalExpiryInNVRAM", "Exit"));
    return xstatus;
}

#endif /* FEATURE_ENABLE_GROUP_HISTORY */

XSTATUS LPS_API_SetXTVEventRentalExpiryDate(_in_ LOCATOR *event_locator,_in_ XULONG offer_id,_in_ XULONG rental_expiry_date)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if((NULL == event_locator) || (offer_id == 0) || (rental_expiry_date == 0))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate: ",
            "returning with NULL_PARAMETER"));

        return xstatus;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetXTVEventRentalExpiryDate(catalog_handle, program_handle,
                    offer_id, rental_expiry_date );
    }

#ifdef FEATURE_ENABLE_GROUP_HISTORY
    if(xstatus == XSTATUS_OK)
    {
        xstatus = UpdateRentalExpiryInNVRAM(event_locator, rental_expiry_date);
    }
#endif /* FEATURE_ENABLE_GROUP_HISTORY */

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventRentalExpiryDate", "Exit"));
    return xstatus;

}


XSTATUS LPS_API_GetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if((NULL == event_locator) || (NULL == reported_viewed))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventReportedViewedProperty: ",
            "returning with NULL_PARAMETER"));

        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVEventReportedViewedProperty", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventReportedViewedProperty(catalog_handle, program_handle,
                    reported_viewed);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVEventReportedViewedProperty", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    if((NULL == event_locator) || (NULL == reported_viewed))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty: ",
            "returning with NULL_PARAMETER"));

        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetXTVEventReportedViewedProperty(catalog_handle, program_handle,
                    reported_viewed);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventReportedViewedProperty", "Exit"));
    return xstatus;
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

#ifdef FEATURE_EXT_EVENT_INFO
/* Get event Extended description */
XSTATUS LPS_API_GetXTVExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE *extended_descr,
    _in_out_ XUSHORT *length)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle= XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;
    if((NULL == evt_loc) || (NULL == extended_descr) || (NULL == length))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVExtendedEventDescription: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVExtendedEventDescription", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, evt_loc, &program_handle);
    xstatus |= LPSXCTLGSER_GetXTVExtendedEventDescription(catalog_handle,program_handle,
                    extended_descr, length);

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVExtendedEventDescription", "Exit"));
    return xstatus;
}
#endif

/* */
XSTATUS LPS_API_BookReviewBufferEvent(_in_  LOCATOR *rb_event_loc,
                                      _in_  DVB_SERVICE_INFO *service_info,
                                      _out_ LOCATOR *xtv_booked_event_loc,
                                      _out_ XTV_BOOKING_STATUS *booking_state)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
    XSTREAM_DEFINITION_TYPE xservice_type = XSTREAM_DEFINITION_TYPE_UNDEF;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    XULONG planner_flags;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_BookReviewBufferEvent", "Entry"));
    LPS_MUTEX_LOCK;

    if( (rb_event_loc != NULL) && (xtv_booked_event_loc != NULL) && (booking_state != NULL)
        && (service_info!=NULL))
    {
        xstatus = IsRBEventBooked(rb_event_loc);
        if(xstatus == XSTATUS_OK)
        {
            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        }
        else
        {
            *booking_state = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent: ",
                "RB EVENT IS ALREADY BOOKED "));
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_AddReviewBufferEventToCatalog(catalog_handle, rb_event_loc,
                                                           &program_handle);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent: ",
                "LPSXCTLGSER_AddReviewBufferEventToCatalog Status = %d ", xstatus));

            /* CQ 250838:ON GET - Unable to playback recorded event (SFRB event) -
             * Trying to playback gives an OSD "Booking failed" */
            xstatus |= LPSXCTLGSER_SetXTVEventBookingType(catalog_handle, program_handle, booking_type);
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            xstatus |= LPSXCTLGSER_GetXTVEventPlannerFlagsProperty (catalog_handle, program_handle, &planner_flags);
            xstatus |= LPSXCTLGSER_SetXTVEventPlannerFlagsProperty(catalog_handle, program_handle,
																	   (planner_flags | F_XPLANNER_FLAGS_PLANNER));
#endif

            /* Set service type, if radio service. */
            xstatus |= LPSXCTLGSER_SetXTVEventServiceType(catalog_handle, program_handle,
                        (XUSHORT)service_info->serv_type);
            /* To set the DVB service type value */
            xstatus |= LPSXCTLGSER_SetXTVEventDVBServiceType(catalog_handle, program_handle,
                        service_info->serv_type);
            LPSBOOK_GetXTVServiceResolutionTypeFromDVBService(&service_info->serv_ref, service_info->serv_type, &xservice_type);
            xstatus |= LPSXCTLGSER_SetXTVEventResolutionType(catalog_handle , program_handle,
                        (XULONG)xservice_type);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent: ",
                "serviceType[%d] resolutionType[%d] status[%d]", service_info->serv_type,
                xservice_type, xstatus));

            if (xstatus == XSTATUS_OK)
            {
                /*CQ636515 - Setting the catalog property if EPG properties are set.*/
                /*need not check the return status of this API as it should not affect other functions.*/
                LPSXCTLGSER_SetXTVEventPropsUpdatedValue(catalog_handle, program_handle, XTRUE);
                xstatus = LPSXCTLGSER_FinishPropertiesChangeProcess(catalog_handle, program_handle, XTRUE);
            }
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle,
                            xtv_booked_event_loc);
            }
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_BookReviewBufferEvent", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_SetXTVEventFullyViewedStatus(_in_ LOCATOR *xtv_event_loc, _in_ XBOOL is_fully_viewed)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    if (NULL == xtv_event_loc)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                xtv_event_loc, &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetXTVEventFullyViewedStatus(catalog_handle, program_handle,
                    is_fully_viewed);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus: ",
            "catalog_handle[%d], program_handle[%d], is_fully_viewed[%d], status[%d]",
            catalog_handle, program_handle, is_fully_viewed, xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetXTVEventFullyViewedStatus", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetXTVEventViewedStatus(_in_ LOCATOR *xtv_event_loc,_in_ XBOOL is_viewed)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    if (NULL == xtv_event_loc)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                        xtv_event_loc, &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetXTVEventViewedStatus(catalog_handle, program_handle, is_viewed);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetXTVEventViewedStatus: ",
            "catalog_handle[%d], program_handle[%d], is_viewed[%d], status[%d]",
            catalog_handle, program_handle, is_viewed, xstatus));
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

XSTATUS LPS_API_GetEventImageData (_in_ LOCATOR *event_locator, _in_out_ PCDB_RMD_MEDIA_DATA *media_data)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;
    XDATA image_data = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetEventImageData", "Entry"));
    LPS_MUTEX_LOCK;
    xstatus = LPSBOOK_GetEventImageData(event_locator, media_data);
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetEventImageData", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_SetEventImageData (_in_ LOCATOR *event_locator, _in_ XUCHAR *data_desc,
    _in_ ULONG length)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetEventImageData", "Entry"));
    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetEventImageData(catalog_handle, program_handle, data_desc, length);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetEventImageData", "Exit"));
    return xstatus;
}

STATUS LPS_API_SetTertiaryMetadata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_TERTIARY_METADATA* tertiary_data)
{
    XSTATUS         xstatus             = XSTATUS_ERROR     ;
    STATUS          status              = ERROR             ;
    XUCHAR          *data_desc          = NULL              ;
    XULONG          data_desc_length    = 0                 ;
    XCATHANDLE      catalog_handle      = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetTertiaryMetadata", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_locator,
                &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_SetEventEpisodeNumber(catalog_handle,
                                                    program_handle,
                                                    tertiary_data->episode_number);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
            " LPSXCTLGSER_SetEventEpisodeNumber: [%d] status: [%d]",
            tertiary_data->episode_number, xstatus));

        xstatus |= LPSXCTLGSER_SetEventSeasonNumber(catalog_handle,
                                                    program_handle,
                                                    tertiary_data->season_number);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
            " LPSXCTLGSER_SetEventSeasonNumber: [%d] status: [%d]",
            tertiary_data->season_number, xstatus));

        xstatus |= LPSXCTLGSER_SetEventAudioFormat(catalog_handle,
                                                   program_handle,
                                                   tertiary_data->audio_format);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
            " LPSXCTLGSER_SetEventAudioFormat: [%d] status: [%d]",
            tertiary_data->audio_format, xstatus));

        xstatus |= LPSXCTLGSER_SetEventAspectRatio(catalog_handle,
                                                   program_handle,
                                                   tertiary_data->aspect_ratio);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
            " LPSXCTLGSER_SetEventAspectRatio: [%d] status: [%d]",
            tertiary_data->aspect_ratio, xstatus));

        xstatus |= LPSXCTLGSER_SetEventStarRating(catalog_handle,
                                                  program_handle,
                                                  tertiary_data->star_rating);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
            " LPSXCTLGSER_SetEventStarRating: [%d] status: [%d]",
            tertiary_data->star_rating, xstatus));

        xstatus |= LPSXCTLGSER_SetEventYearOfRelease(catalog_handle,
                                                program_handle,
                                                tertiary_data->year_of_release);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
            " LPSXCTLGSER_SetEventYearOfRelease: [%d] status: [%d]",
            tertiary_data->year_of_release, xstatus));

        /* string type data */
        if (tertiary_data->country_of_release[0] != '\0')
        {
            data_desc = tertiary_data->country_of_release;
            APIStrLen(data_desc, (USHORT*)(&data_desc_length));

            xstatus |= LPSXCTLGSER_SetEventCountryOfRelease(catalog_handle,
                                                            program_handle,
                                                            data_desc,
                                                            data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventCountryOfRelease: length: [%d] CountryOfRelease: [%s] "
                "status: [%d]", data_desc_length, data_desc, xstatus));
        }

        if (tertiary_data->marketing_message[0] != '\0')
        {
            data_desc = tertiary_data->marketing_message;
            APIStrLen(data_desc, (USHORT*)(&data_desc_length));

            xstatus |= LPSXCTLGSER_SetEventMarketingMsg(catalog_handle,
                                                        program_handle,
                                                        data_desc,
                                                        data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventMarketingMsg: length: [%d] MarketingMsg: [%s] status: [%d]",
                data_desc_length, data_desc, xstatus));
        }

        /* xdata type data */
        if (tertiary_data->audio_lang_list.num_of_lang > 0)
        {
            data_desc = (XUCHAR *)&tertiary_data->audio_lang_list;
            data_desc_length = sizeof(PCDB_RMD_AUDIO_LANGUAGE_LIST);
            xstatus |= LPSXCTLGSER_SetEventAudioLangList(catalog_handle,
                                                         program_handle,
                                                         data_desc,
                                                         data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventAudioLangList: length [%d] status: [%d]",
                data_desc_length, xstatus));
        }

        if (tertiary_data->subtitle_lang_list.num_of_subtitle_lang > 0)
        {
            data_desc = (XUCHAR *)&tertiary_data->subtitle_lang_list;
            data_desc_length = sizeof(PCDB_RMD_SUBTITLE_LANGUAGE_LIST);
            xstatus |= LPSXCTLGSER_SetEventSubTitleLangList(catalog_handle,
                                                            program_handle,
                                                            data_desc,
                                                            data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventSubTitleLangList: length [%d] status: [%d]",
                data_desc_length, xstatus));
        }

        if (tertiary_data->critics_list.num_of_event_critics > 0)
        {
            data_desc = (XUCHAR *)&tertiary_data->critics_list;
            data_desc_length = sizeof(PCDB_RMD_EVENT_CRITIC_LIST);
            xstatus |= LPSXCTLGSER_SetEventCriticsReviewList(catalog_handle,
                                                             program_handle,
                                                             data_desc,
                                                             data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventCriticsReviewList: length [%d] status: [%d]",
                data_desc_length, xstatus));
        }

        if (tertiary_data->award_info_list.num_of_awards > 0)
        {
            data_desc = (XUCHAR *)&tertiary_data->award_info_list;
            data_desc_length = sizeof(PCDB_RMD_AWARD_LIST);
            xstatus |= LPSXCTLGSER_SetEventAwardList(catalog_handle,
                                                     program_handle,
                                                     data_desc,
                                                     data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventAwardList: length [%d] status: [%d]",
                data_desc_length, xstatus));
        }

        if (tertiary_data->keyword_tag_list.num_of_keyword > 0)
        {
            data_desc = (XUCHAR *)&tertiary_data->keyword_tag_list;
            data_desc_length = sizeof(PCDB_RMD_KEYWORD_TAG);
            xstatus |= LPSXCTLGSER_SetEventKeywordTagList(catalog_handle,
                                                          program_handle,
                                                          data_desc,
                                                          data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventKeywordTagList: length [%d] status: [%d]",
                data_desc_length, xstatus));
        }

        if (tertiary_data->credit_list.num_of_credits > 0)
        {
            data_desc = (XUCHAR *)&tertiary_data->credit_list;
            data_desc_length = sizeof(PCDB_RMD_CREDIT);
            xstatus |= LPSXCTLGSER_SetEventCreditList(catalog_handle,
                                                      program_handle,
                                                      data_desc,
                                                      data_desc_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata: ",
                " LPSXCTLGSER_SetEventCreditList: length [%d] status: [%d]",
                data_desc_length, xstatus));
        }
    }
    if (xstatus == XSTATUS_OK)
    {
        status = OK;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetTertiaryMetadata", "Exit"));
    return status;
}

XSTATUS LPS_API_GetSeasonAndEpisodeNumber(_in_ LOCATOR *event_locator,
            _out_ ULONG *season_number, _out_ ULONG *episode_number)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != season_number) && (NULL != episode_number) && (NULL != event_locator))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                    &program_handle);

        if((xstatus == XSTATUS_OK) && (program_handle != XPROGHANDLE_ILLEGAL))
        {
            /* Get event season number */
            xstatus = LPSXCTLGSER_GetEventSeasonNumber( catalog_handle,program_handle,
                                                         (XULONG *)season_number);
            /* Get event episode number */
            xstatus |= LPSXCTLGSER_GetEventEpisodeNumber( catalog_handle,program_handle,
                                                           (XULONG *)episode_number);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber: ",
                     "Season no[%d] Episode no[%d] Handle[%d]", *season_number,*episode_number, program_handle));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber: ",
                     "program_handle : %d, xstatus : %d\n", program_handle, xstatus));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber: ",
                 "Either event_locator or season_number or episode_number is NULL"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber: ",
              "return[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetSeasonAndEpisodeNumber", "Exit"));
    return xstatus;
}
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
STATUS LPS_API_SetGroupInfodata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_GROUP_INFO* group_info)
{
        XSTATUS         xstatus             = XSTATUS_ERROR     ;
        STATUS          status              = ERROR             ;
        XUCHAR          *data_desc          = NULL              ;
        XULONG          data_desc_length    = 0                 ;
        XCATHANDLE      catalog_handle      = XCATHANDLE_ILLEGAL    ;
        XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL   ;

        LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetGroupInfodata", "Entry"));
        LPS_MUTEX_LOCK;

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_locator,
                    &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_SetEventGroupType(catalog_handle,
                                                        program_handle,
                                                        group_info->group_type);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetGroupInfodata: ",
                " LPSXCTLGSER_SetEventGroupType: [%d] status: [%d]",
                group_info->group_type, xstatus));

            if (group_info->group_type == API_MDM_CONTENT_GROUP_SERIES)
            {
                xstatus |= LPSXCTLGSER_SetEventSeriesID(catalog_handle,
                                                            program_handle,
                                                            group_info->series_id);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetGroupInfodata: ",
                    " LPSXCTLGSER_SetEventSeriesID: [%d] status: [%d]",
                    group_info->series_id, xstatus));
            }
            /* string type data */
            if (group_info->group_id[0] != '\0')
            {
                data_desc = group_info->group_id;
                APIStrLen(data_desc, (USHORT*)(&data_desc_length));

                xstatus |= LPSXCTLGSER_SetEventGroupID(catalog_handle,
                                                            program_handle,
                                                            data_desc,
                                                            data_desc_length);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetGroupInfodata: ",
                    " LPSXCTLGSER_SetEventGroupID: [%s] status: [%d]",
                    group_info->group_id, xstatus));
            }

            if (group_info->group_title[0] != '\0')
            {
                data_desc = group_info->group_title;
                APIStrLen(data_desc, (USHORT*)(&data_desc_length));

                xstatus |= LPSXCTLGSER_SetEventGroupTitle(catalog_handle,
                                                                program_handle,
                                                                data_desc,
                                                                data_desc_length);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetGroupInfodata: ",
                    " LPSXCTLGSER_SetEventGroupTitle: length: [%d] group_title: [%s] "
                    "status: [%d]", data_desc_length, data_desc, xstatus));
            }
        }
        if (xstatus == XSTATUS_OK)
        {
            status = OK;
        }

        LPS_MUTEX_UNLOCK;
        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetGroupInfodata", "Exit"));
        return status;
}

STATUS LPS_API_SetParentGroupInfodata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_GROUP_INFO* group_info)
{
        XSTATUS         xstatus             = XSTATUS_ERROR     ;
        STATUS          status              = ERROR             ;
        XUCHAR          *data_desc          = NULL              ;
        XULONG          data_desc_length    = 0                 ;
        XCATHANDLE      catalog_handle      = XCATHANDLE_ILLEGAL    ;
        XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL   ;

        LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetParentGroupInfodata", "Entry"));
        LPS_MUTEX_LOCK;

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_locator,
                    &program_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_SetParentEventGroupType(catalog_handle,
                                                        program_handle,
                                                        group_info->group_type);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetParentGroupInfodata: ",
                " LPSXCTLGSER_SetParentEventGroupType: [%d] status: [%d]",
                group_info->group_type, xstatus));

            if (group_info->group_type == API_MDM_CONTENT_GROUP_SERIES)
            {
                xstatus |= LPSXCTLGSER_SetEventSeriesID(catalog_handle,
                                                            program_handle,
                                                            group_info->series_id);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetParentGroupInfodata: ",
                    " LPSXCTLGSER_SetEventSeriesID: [%d] status: [%d]",
                    group_info->series_id, xstatus));
            }
            /* string type data */
            if (group_info->group_id[0] != '\0')
            {
                data_desc = group_info->group_id;
                APIStrLen(data_desc, (USHORT*)(&data_desc_length));

                xstatus |= LPSXCTLGSER_SetParentEventGroupID(catalog_handle,
                                                            program_handle,
                                                            data_desc,
                                                            data_desc_length);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetParentGroupInfodata: ",
                    " LPSXCTLGSER_SetParentEventGroupID: [%s] status: [%d]",
                    group_info->group_id, xstatus));
            }

            if (group_info->group_title[0] != '\0')
            {
                data_desc = group_info->group_title;
                APIStrLen(data_desc, (USHORT*)(&data_desc_length));

                xstatus |= LPSXCTLGSER_SetParentEventGroupTitle(catalog_handle,
                                                                program_handle,
                                                                data_desc,
                                                                data_desc_length);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetParentGroupInfodata: ",
                    " LPSXCTLGSER_SetParentEventGroupTitle: length: [%d] group_title: [%s] "
                    "status: [%d]", data_desc_length, data_desc, xstatus));
            }
        }

        if (xstatus == XSTATUS_OK)
        {
            status = OK;
        }

        LPS_MUTEX_UNLOCK;
        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_SetParentGroupInfodata", "Exit"));
        return status;
}

#endif /* FEATURE_GROUP_PROP_IN_HDD */

XSTATUS LPS_API_GetXTVEventResolutionType(_in_ LOCATOR* xtv_event_loc,
    _out_ ULONG* event_content_type)
{
    XCATHANDLE          catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle      = XPROGHANDLE_ILLEGAL;
    XSTATUS             xstatus             = XSTATUS_ERROR;

    if ((NULL == xtv_event_loc) || (NULL == event_content_type))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventResolutionType: ",
            "Returning with NULL Param"));

        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventResolutionType", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc, &program_handle);

    if(xstatus == OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventResolutionType(catalog_handle, program_handle, event_content_type);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventResolutionType", "Exit"));
    return xstatus;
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
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XCATHANDLE      catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle  = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "LPS_API_GetClientBits", "Entry"));
    LPS_MUTEX_LOCK;

    if ((xtv_event_loc != NULL) && (client_bit_mask != NULL))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetClientBits: ",
            "Input : loc_type [%d]", xtv_event_loc->loc_type));

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetClientBits: ",
            "LPSXCTLGSER_GetXTVGeneralCatalogHandle : returned : catalog_handle [%u]", catalog_handle));

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_loc,
            &program_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetClientBits: ",
            "LPSXCTLGSER_GetXTVEventProgramHandler : returned : program_handle [%u], status [%d]",
            program_handle, xstatus));

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetClientBits(catalog_handle, program_handle, client_bit_mask);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetClientBits: ",
                "LPSXCTLGSER_GetCACompatibility : returned : client_bit_mask [%d], status [%d]",
                *client_bit_mask, xstatus));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetClientBits: ",
            "either event_locator or is_ca_compatible field is NULL"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetClientBits: ",
        "return : status [%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetClientBits", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_UpdateClientBits (_in_ LOCATOR *event_locator,
    _in_ CLIENT_BIT_MASK client_bit_mask, _in_ BOOLEAN set)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    CLIENT_BIT_MASK client_bit = CLIENT_BIT_MASK_UNDEF;

    if (NULL == event_locator)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_UpdateClientBits", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateClientBits: ",
        "client_bit_mask=%d set=%d", client_bit_mask, set));

    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
        &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetClientBits(catalog_handle, program_handle, &client_bit);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateClientBits: ",
        "LPSXCTLGSER_GetClientBits : returned client_bit : %u, xstatus=%d", client_bit, xstatus));

        if (TRUE == set)
        {
            client_bit |= client_bit_mask;
        }
        else
        {
            client_bit &= (~client_bit_mask);
        }
        xstatus |= LPSXCTLGSER_SetClientBits(catalog_handle, program_handle, client_bit);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UpdateClientBits: ",
        "xstatus=%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_UpdateClientBits", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRef(_in_ LOCATOR *dvb_event_locator,
    _out_ LOCATOR *xtv_locator)
{
    XSTATUS     xstatus                 =   XSTATUS_ERROR;
    XCATHANDLE  general_catalog_handle   =   XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle             =   XPROGHANDLE_ILLEGAL;

    if ((NULL == dvb_event_locator) || (NULL == xtv_locator))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVLocatorFromDVBLocatorByRef: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetXTVLocatorFromDVBLocatorByRef", "Entry"));
    LPS_MUTEX_LOCK;

    general_catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xstatus = GetProgramHandleFromDVBLocator(general_catalog_handle,
                                dvb_event_locator, 0, &prog_handle);

    if ((XSTATUS_OK == xstatus) && (prog_handle != XPROGHANDLE_ILLEGAL))
    {
        xstatus = LPSXCTLGSER_GetXTVEventLocator(general_catalog_handle,
                                                 prog_handle, xtv_locator);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetXTVLocatorFromDVBLocatorByRef", "Exit"));
    return xstatus;
}

/* Set/Modify the event content for a PDL event */
XSTATUS LPS_API_UpdateEventContentType(_in_ LOCATOR *event_locator, _in_ UBYTE  content_type)
{
    XSTATUS     xstatus         = XSTATUS_ERROR;
    XCATHANDLE  catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle  = XPROGHANDLE_ILLEGAL;

    if (NULL == event_locator)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UpdateEventContentType: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_UpdateEventContentType", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                        event_locator, &program_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPSXCTLGSER_UpdateXTVEventContentType(catalog_handle,
                                        program_handle, content_type);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_UpdateEventContentType", "Exit"));
    return xstatus;
}

/* Set/Modify the event offer type for a PDL event */
XSTATUS LPS_API_UpdateEventOfferType(_in_ LOCATOR *event_locator, _in_ UBYTE  offer_type)
{
    XSTATUS     xstatus         = XSTATUS_ERROR;
    XCATHANDLE  catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle  = XPROGHANDLE_ILLEGAL;

    if (NULL == event_locator)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UpdateEventOfferType: ",
            "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_UpdateEventOfferType", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                        event_locator, &program_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPSXCTLGSER_SetXTVEventOfferType(catalog_handle,
                                        program_handle, offer_type);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_UpdateEventOfferType", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_GetXTVEventEncryptionInfo(_in_ LOCATOR *xtv_event_loc,
    _out_ ULONG *encrytion_type)
{
    XSTATUS     xstatus         = XSTATUS_ERROR;
    XCATHANDLE  catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle  = XPROGHANDLE_ILLEGAL;

    if ((NULL == xtv_event_loc) || (NULL == encrytion_type))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetXTVEventEncryptionInfo: ",
             "returning with NULL_PARAMETER"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventEncryptionInfo",
               "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                  xtv_event_loc, &program_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPSXCTLGSER_GetXTVEventEncryptionType(catalog_handle,
                     program_handle,encrytion_type);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventEncryptionInfo",
               "Exit"));
    return xstatus;
}


/*************************************************************************************/
/****************************** Public Functions ******************************************/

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
            event_start_time = xtv_bookable_event->event_info.evt_grid.start_date_time;
            duration = xtv_bookable_event->event_info.evt_grid.event_duration;

            xstatus= CheckForEventExpired(&event_start_time, duration,
                                          (XTV_BOOKING_TYPE)booking_option->event_booking_type,
                                          &expired_time);
            if((xstatus == XSTATUS_OK) && (expired_time == XTRUE))
            {
                xstatus = XSTATUS_ERROR;
            }
            if(xstatus == OK)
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

#ifdef FEATURE_ENABLE_HEP_SUPPORT
XSTATUS LPS_API_GetESTEventFlag (_in_ LOCATOR *xtv_event_loc, XBOOL *is_ESTEvent)
{
    /*to be implemented if needed for xcatalog*/
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_SetESTEventFlag(_in_ LOCATOR* xtv_event_locator, XBOOL estEvent)
{
   /*to be implemented if needed for xcatalog*/
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_GetOfferID (_in_ LOCATOR *xtv_event_loc, ULONG  *offer_id)
{
   /*to be implemented if needed for xcatalog*/
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_SetOfferID(_in_ LOCATOR *xtv_event_loc, _in_ ULONG offer_id)
{
   /*to be implemented if needed for xcatalog*/
    return XSTATUS_ERROR;
}

XSTATUS LPS_API_SetFecm(_in_ LOCATOR* xtv_event_locator, _in_ UBYTE * fecm, _in_ USHORT fecm_len)
{
   /*to be implemented if needed for xcatalog*/
    return XSTATUS_ERROR;
}
#endif

void LPSBOOK_GetXTVServiceResolutionTypeFromDVBService(_in_ SERVICE_REF *serv_ref, _in_ SERVICE_TYPE srv_type,
    _out_ XSTREAM_DEFINITION_TYPE* xstream_type)
{
    LOCATOR service_locator = {0};
    UBYTE stream_content = 0;
    UBYTE component_type = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSBOOK_GetXTVServiceResolutionTypeFromService", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_GetXTVServiceResolutionTypeFromService: ",
        "srv_type : %u", srv_type));

    switch(srv_type)
    {
    case SRVC_TYPE_AVC_HD_DIGITAL_TV:
        *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
        break;
    case SRVC_TYPE_3D_HD_DIGITAL_TV:
        *xstream_type = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
        break;
    case SRVC_TYPE_HEVC_DIGITAL_TV:
        service_locator.loc_type  = LOCATOR_TYPE_DVB_SERVICE;
        service_locator.loc.srv_ref.service_id = serv_ref->service_id;
        service_locator.loc.srv_ref.original_network_id = serv_ref->original_network_id;
        service_locator.loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;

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
        service_locator.loc.srv_ref.service_id = serv_ref->service_id;
        service_locator.loc.srv_ref.original_network_id = serv_ref->original_network_id;
        service_locator.loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;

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
        "service_info->serv_type : %u, component_type : %x, *xstream_type : %u", srv_type, component_type, *xstream_type));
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
            event_start_time = event_info->evt_grid.start_date_time;
            event_duration = event_info->evt_grid.event_duration;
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

/* Sets all the service info poperties with XTV */
XSTATUS LPSBOOK_SetXTVBookingServiceInfoProperties(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ DVB_SERVICE_INFO *dvb_serv_info,
    _in_ EXTENDED_DVB_SERVICE_INFO *ext_dvb_serv_info)
{
    XSTATUS                  xstatus        = XSTATUS_ERROR;
    XSTREAM_DEFINITION_TYPE  xservice_type  = XSTREAM_DEFINITION_TYPE_VIDEO_SD;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "LPSBOOK_SetXTVBookingServiceInfoProperties", "Entry"));

    if (ext_dvb_serv_info->title != NULL)
    {
        xstatus = LPSXCTLGSER_SetXTVEventServiceName(catalog_handle, program_handle,
                                    (XUCHAR *)(ext_dvb_serv_info->title),
                                    ext_dvb_serv_info->title_length);
    }

    xstatus = LPSXCTLGSER_SetXTVEventServiceChannelNumber(catalog_handle,program_handle,
                                                      dvb_serv_info->pseudo_ch);

    LPSBOOK_GetXTVServiceResolutionTypeFromDVBService(&dvb_serv_info->serv_ref, dvb_serv_info->serv_type, &xservice_type);
    xstatus |= LPSXCTLGSER_SetXTVEventResolutionType(catalog_handle , program_handle,
                (XULONG)xservice_type);
    /* Set service type, if radio service. */
    xstatus |= LPSXCTLGSER_SetXTVEventServiceType(catalog_handle, program_handle,
                    (XUSHORT)dvb_serv_info->serv_type);
    /* To set the DVB service type value */
    xstatus |= LPSXCTLGSER_SetXTVEventDVBServiceType(catalog_handle, program_handle,
                    dvb_serv_info->serv_type);
    xstatus |= LPSXCTLGSER_SetXTVEventServiceGenre(catalog_handle, program_handle, &dvb_serv_info->service_genre);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_SetXTVBookingServiceInfoProperties: ",
        "Xstatus[%d]", xstatus));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPSBOOK_SetXTVBookingServiceInfoProperties", "Exit"));

    return xstatus;
}

XSTATUS LPSBOOK_SetRMDinDisk(_in_ LOCATOR *booked_xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type)
{

/* <TODO> :: Needs to be implemented in LPS once DataRetriever moved from AppEngine */
#if 0
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        /* Initiate metadata request for the download booking type and when
           the booking is made persistent in XCatalog. */
        if ((xtv_booking_type == XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) ||
            (xtv_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
        {
            rmdstatus = LPS_API_GetIPEventLocator(booked_xtv_event_loc, &ip_event_loc);
            status = APPBASE_GetContentIdentifierFromLocator(&ip_event_loc, ip_event_loc.content_identifier);

            rmdstatus |= LPS_API_GetXTVEventRMDPropsUpdatedValue(booked_xtv_event_loc, &are_rmd_props_updated);
            if ((rmdstatus == XSTATUS_OK) && (are_rmd_props_updated == XTV_RMD_PROPS_NONE)
                && (status == OK))
            {
                rmdstatus = XTVEIM_RequestMetadata(&ip_event_loc, booked_xtv_event_loc);
                EPGE_DBG(("LPSBOOK_SetRMDinDisk Status = %d ",  rmdstatus));
            }
        }
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
#endif
    return XSTATUS_OK;
}

XSTATUS LPSBOOK_GetXTVEventBookingType(_in_ LOCATOR *event_locator,
                                       _out_ XTV_BOOKING_TYPE *booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XULONG xulong_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    if((NULL == event_locator) || (NULL == booking_type) )
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSBOOK_GetXTVEventBookingType: ",
                                                       " Either of input variables are NULL"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSBOOK_GetXTVEventBookingType", "Entry"));
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, &xulong_booking_type);

        if(xstatus == XSTATUS_OK && xulong_booking_type != XTV_BOOKING_TYPE_UNKNOWN)
        {
            *booking_type = (XTV_BOOKING_TYPE)xulong_booking_type;
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPSBOOK_GetXTVEventBookingType", "Exit"));

    return xstatus;
}

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
XSTATUS LPSBOOK_GetEventImageData (_in_ LOCATOR *event_locator, _in_out_ PCDB_RMD_MEDIA_DATA *media_data)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL   ;
    XDATA image_data = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSBOOK_GetEventImageData", "Entry"));

    if (media_data != NULL)
    {
        image_data.data = (XUCHAR *)media_data;
        image_data.length = sizeof(PCDB_RMD_MEDIA_DATA);

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                   &program_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetEventImageData(catalog_handle,program_handle,&image_data);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPSBOOK_GetEventImageData", "Exit"));

    return xstatus;
}

XSTATUS LPSBOOK_SetSeasonAndEpisodeNumber(_in_ XCATHANDLE catalog_handle,
                          _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG episode_number = 0;
    ULONG season_number = 0;
    EXTENDED_EVENT_INFO  ext_event_info = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSBOOK_SetSeasonAndEpisodeNumber", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != event_locator)
    {
        ext_event_info.event_title = event_title;
        ext_event_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
        ext_event_info.event_synopsis = event_synposis;
        ext_event_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;
        xstatus = LPSDVBEIM_GetExtendedEventInfo(event_locator, &ext_event_info);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_SetSeasonAndEpisodeNumber: ",
                    "LPSDVBEIM_GetExtendedEventInfo:xstatus:%d, ",xstatus));
        /*Set event season and episode number.*/
        if ((xstatus == XSTATUS_OK) && ((ext_event_info.event_synopsis_length > 0) ||
                                             (ext_event_info.event_title_length > 0)))
        {
            /* Extract Season and Episode number from event title/synopsis and set
            Format:<event Title or Synopsis><season number><delimiter><episode_number>
            Example Synopsis string :"Hello 9|11" */
            if (OK == CLIENT_ExtractSeasonAndEpisodeNumber(&ext_event_info, &season_number, &episode_number))
            {
                if (0 != season_number)
                {
                    xstatus = LPSXCTLGSER_SetEventSeasonNumber(catalog_handle, program_handle, season_number);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_SetSeasonAndEpisodeNumber: ",
                                " LPSXCTLGSER_SetEventSeasonNumber: [%d] status: [%d]",season_number, xstatus));
                }
                if (0 != episode_number)
                {
                    xstatus |= LPSXCTLGSER_SetEventEpisodeNumber(catalog_handle, program_handle, episode_number);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSBOOK_SetSeasonAndEpisodeNumber: ",
                                " LPSXCTLGSER_SetEventEpisodeNumber: [%d] status: [%d]",episode_number, xstatus));
                }
            }
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPSBOOK_SetSeasonAndEpisodeNumber", "Exit"));

    return xstatus;
}
#endif

XSTATUS LPS_API_SetContentOffsetInfo(_in_ LOCATOR *event_locator, _in_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    XSTATUS       xstatus = XSTATUS_ERROR;
    XCATHANDLE    catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE   program_handle = XPROGHANDLE_ILLEGAL;
    XUCHAR       *offset_info_buff = NULL;
    XCDATA        offset_info = {0};
    XUSHORT       num_of_bytes = 0;
    XUSHORT       count = 0;
    XUSHORT       buff_idx = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetContentOffsetInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != event_locator && NULL != offset_info_list &&
       0 < offset_info_list->num_of_offsets && \
       MAX_CONTENT_OFFSET_INFO_LIST >= offset_info_list->num_of_offsets && \
       NULL != offset_info_list->offset_info)
    {
        num_of_bytes = MAX_BYTES_FOR_NUM_OF_LIST + (offset_info_list->num_of_offsets * MAX_BYTES_PER_OFFSET_INFO);

        if(XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN >= num_of_bytes)
        {
            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                            &program_handle);
            if(XSTATUS_OK == xstatus && XPROGHANDLE_ILLEGAL != program_handle)
            {
                offset_info_buff = (XUCHAR *)APIMalloc(num_of_bytes * sizeof(XUCHAR));
                if(NULL != offset_info_buff)
                {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    memzero_s((void*)offset_info_buff, (rsize_t)num_of_bytes);
#else /* !ENABLE_SAFEC_LIB_SUPPORT */
                    memset((void *)offset_info_buff, (int)0x00, num_of_bytes);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

                    WRITE_SHORT_SIZE(offset_info_buff, offset_info_list->num_of_offsets, buff_idx);

                    for(count = 0; count < offset_info_list->num_of_offsets; count++)
                    {
                        /* writing offset type into buffer */
                        WRITE_SHORT_SIZE((offset_info_buff + buff_idx), offset_info_list->offset_info[count].offset_type, buff_idx);
                        /* writing offset value into buffer */
                        WRITE_LONG_SIZE((offset_info_buff + buff_idx), offset_info_list->offset_info[count].offset_value, buff_idx);
                    }

                    offset_info.data = (const XUCHAR *)offset_info_buff;
                    offset_info.length = num_of_bytes;

                    xstatus = LPSXCTLGSER_SetContentOffsetInfo(catalog_handle, program_handle, &offset_info);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetContentOffsetInfo: ",
                             "xstatus : %d", xstatus));

                    /* free local buffer */
                    APIFree(offset_info_buff);
                }
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetContentOffsetInfo: ",
             "xstatus : %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetContentOffsetInfo", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetContentOffsetInfo(_in_ LOCATOR *event_locator, _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    XSTATUS       xstatus = XSTATUS_ERROR;
    XCATHANDLE    catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE   program_handle = XPROGHANDLE_ILLEGAL;
    XCDATA        offset_info = {0};
    XUCHAR       *offset_info_buff = NULL;
    XUSHORT       count = 0;
    XUSHORT       buff_idx = 0;
    XUSHORT       num_of_bytes = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetContentOffsetInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != event_locator && NULL != offset_info_list && \
       0 < offset_info_list->num_of_offsets && \
       MAX_CONTENT_OFFSET_INFO_LIST >= offset_info_list->num_of_offsets && \
       NULL != offset_info_list->offset_info)
    {
        num_of_bytes = MAX_BYTES_FOR_NUM_OF_LIST + (offset_info_list->num_of_offsets * MAX_BYTES_PER_OFFSET_INFO);
        if(XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN >= num_of_bytes)
        {
            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                            &program_handle);
            if(XSTATUS_OK == xstatus && XPROGHANDLE_ILLEGAL != program_handle)
            {
                offset_info_buff = (XUCHAR *)APIMalloc(num_of_bytes * sizeof(XUCHAR));
                if(NULL != offset_info_buff)
                {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    memzero_s((void*)offset_info_buff, (rsize_t)num_of_bytes);
#else /* !ENABLE_SAFEC_LIB_SUPPORT */
                    memset((void *)offset_info_buff, (int)0x00, num_of_bytes);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

                    offset_info.data = (const XUCHAR *)offset_info_buff;
                    offset_info.length = num_of_bytes;

                    xstatus = LPSXCTLGSER_GetContentOffsetInfo(catalog_handle, program_handle, &offset_info);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetContentOffsetInfo: ",
                        "xstatus : %d", xstatus));

                    if(XSTATUS_OK == xstatus)
                    {
                        buff_idx += sizeof(offset_info_list->num_of_offsets);

                        for(count = 0; count < offset_info_list->num_of_offsets; count++)
                        {
                            /* reading offset type from buffer */
                            READ_SHORT_SIZE(offset_info_list->offset_info[count].offset_type, (offset_info_buff + buff_idx), buff_idx);
                            /* reading offset value from buffer */
                            READ_LONG_SIZE(offset_info_list->offset_info[count].offset_value, (offset_info_buff + buff_idx), buff_idx);
                        }
                    }

                    /* free local buffer */
                    APIFree(offset_info_buff);
                }
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetContentOffsetInfo: ",
             "xstatus : %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetContentOffsetInfo", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetNumOfContentOffsets(_in_ LOCATOR *event_locator,
                                       _out_ USHORT *num_of_offsets)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE   program_handle = XPROGHANDLE_ILLEGAL;
    XCDATA offset_info = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetNumOfContentOffsets", "Entry"));
    LPS_MUTEX_LOCK;

    if(NULL != event_locator && NULL != num_of_offsets)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                                                         &program_handle);
        if(XSTATUS_OK == xstatus && XPROGHANDLE_ILLEGAL != program_handle)
        {
            offset_info.data = (const XUCHAR *)num_of_offsets;
            offset_info.length = MAX_BYTES_FOR_NUM_OF_LIST;

            xstatus = LPSXCTLGSER_GetContentOffsetInfo(catalog_handle, program_handle, &offset_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetContentOffsetInfo: ",
                     "xstatus : %d", xstatus));
            if(XSTATUS_OK != xstatus)
            {
                *num_of_offsets = 0;
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetContentOffsetInfo: ",
             "xstatus : %d num_of_offsets : %d", xstatus, *num_of_offsets));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetContentOffsetInfo", "Exit"));

    return xstatus;
}

/*************************************************************************************/
/****************************** Local Functions ******************************************/
/* */
static XSTATUS
 CheckForEventExpired(_in_ NDS_TIME *event_start_time, _in_ XULONG duration,
     _in_ XTV_BOOKING_TYPE booking_type, _out_ XBOOL *expired_time)
 {
     XSTATUS                 xstatus                 = XSTATUS_OK    ;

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

static XSTATUS CheckForBookedXTVEventExpired(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XBOOL *expired_time)
{
    XSTATUS             xstatus     = XSTATUS_ERROR ;
    XULONG              start_time  = 0             ;
    XULONG              duration    = 0             ;
    NDS_TIME            event_time  = {0}           ;
    XTV_BOOKING_TYPE    booking_type= XTV_BOOKING_TYPE_UNKNOWN;
    XULONG              xulong_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    xstatus = LPSXCTLGSER_GetXTVEventDuration(catalog_handle, program_handle, &duration);
    duration = (duration / 1000);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle, &start_time);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, &xulong_booking_type);
    }

    if(xstatus == XSTATUS_OK)
    {
        booking_type = (XTV_BOOKING_TYPE)xulong_booking_type;

        APIAnsiTimeTypeToNdsTime(&start_time, &event_time);

        if((booking_type != XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) &&
           (booking_type != XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
        {
            *expired_time = LPS_UTIL_IsEventExpired(&event_time, duration);
        }
        else
        {
            *expired_time = FALSE;
        }
    }

    return xstatus;
}

static XBOOL CheckConflictAndCommitStatus(_in_ LOCATOR *booked_xtv_event_loc,
    _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option)
{
    ULONG conflilct_mask = 0;
    ULONG existed_conflict_mask = 0;
    XBOOL commit = FALSE;

    switch (booking_commit_option)
    {
     case XTV_EVENT_BOOKING_COMMIT_OPTION_DISCARD_BOOKING:
         /* For NVRAM-purchase History*/
         if ((booked_xtv_event_loc->loc.xtv_prog_id - FIRST_NVRAM_PPV_SLOT) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
         {
             ResetTheBookedEventFromPPVHistory(booked_xtv_event_loc->loc.xtv_prog_id);
             ResetTheCardPPVData(booked_xtv_event_loc->loc.xtv_prog_id);
#ifdef FEATURE_ENABLE_GROUP_HISTORY
             ResetNvramUnifiedContentIdentifier(booked_xtv_event_loc->loc.xtv_prog_id);
#endif
         }
         commit = XFALSE;
         break;

     case XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT:
         commit = XTRUE;
         break;

     case XTV_EVENT_BOOKING_COMMIT_OPTION_CHECK_ALL_CONFLICT:
         conflilct_mask = CONFLICT_TYPE_MASK_ALL;
         break;

     case XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_DISK_CONFLICT:
         conflilct_mask = CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK;
         break;

     case XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_TUNER_CONFLICT:
         conflilct_mask = CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK;
         break;

     default:
         LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckConflictAndCommitStatus: ",
            "Unknown Type booking_commit_option = %ul\n", booking_commit_option));
         break;
    }

    if (conflilct_mask != 0)
    {
     LPS_API_XRCMCheckConflict(booked_xtv_event_loc, conflilct_mask, &existed_conflict_mask);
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
static XSTATUS RollBackChanges(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_TYPE xtv_booking_type,
    _in_ XTV_BOOKING_STATUS xtv_booking_strategy, _in_ XTV_BOOKING_TYPE original_booking_type)
{
    XSTATUS     xstatus     = XSTATUS_OK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RollBackChanges: ",
        "called xtv_booking_strategy = %d", xtv_booking_strategy));

    if(xtv_booking_strategy == XTV_BOOKING_STATUS_CHANGE_STRATEGY)
    {
        if (original_booking_type != XTV_BOOKING_TYPE_UNKNOWN)
        {
            LPSXCTLGSER_SetXTVEventBookingType(catalog_handle, program_handle, original_booking_type);
        }

        /* Set E_XCATALOG_PROP_TEMP to FALSE for avoiding the event to be deleted by XTV */
        xstatus |= LPSXCTLGSER_SetXTVEventTempProperty(catalog_handle,program_handle,XFALSE);
    }
    else if(xtv_booking_strategy == XTV_BOOKING_STATUS_RESUME_RECORDING)
    {
        /* Set record resume bit to FALSE */
        xstatus = LPSXCTLGSER_SetXTVEventRecordResumeState(catalog_handle,program_handle,XFALSE);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        if(original_booking_type == XTV_BOOKING_TYPE_PRIME)
        {
            xstatus |= LPSXCTLGSER_ClearXTVEventToCSERBooking(catalog_handle, program_handle, xtv_booking_type);
        }
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

        /* Set E_XCATALOG_PROP_TEMP to FALSE for avoiding the event to be deleted by XTV */
        xstatus |= LPSXCTLGSER_SetXTVEventTempProperty(catalog_handle,program_handle,XFALSE);
    }
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    else if(xtv_booking_strategy == XTV_BOOKING_STATUS_NONE &&
        original_booking_type == XTV_BOOKING_TYPE_PRIME)
    {
        xstatus |= LPSXCTLGSER_ClearXTVEventToCSERBooking(catalog_handle, program_handle, xtv_booking_type);
        /* Set E_XCATALOG_PROP_TEMP to FALSE for avoiding the event to be deleted by XTV */
        xstatus |= LPSXCTLGSER_SetXTVEventTempProperty(catalog_handle,program_handle,XFALSE);
    }
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

    return xstatus;
}

/*ULive00482482- RB event booking type needs to be changed as NONE */
static void CheckAndFinishRBPropertyChange(_in_ LOCATOR *event_locator, _in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle)
{
    XSTATUS             xstatus           =  XSTATUS_ERROR;
    XTV_EVENT_FILTER    xtv_event_filter  = {0};
    XTV_EVENT_LIST      xtv_event_list    = {0};
    ULONG               event_index       = 0;
    F_XBOOKING_TYPE     booking_type      = F_XBOOKING_TYPE_UNDEF;
    XCATHANDLE          rb_cat_handle     = XCATHANDLE_ILLEGAL;
    XULONG              total_rb_events   = 0;

    /*Initialize the filter to create RB Event List*/
    xtv_event_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
    xtv_event_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER;
    xtv_event_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;

    rb_cat_handle = LPSXCTLGSER_GetXTVReviewBufferCatalogHandle();
    LPSXCTLGSER_GetXTVEventListSize(rb_cat_handle, &total_rb_events);

    if(total_rb_events > 0)
    {
        xtv_event_list.xtv_event_id_list = (XPROGRAM_ID *)APIMalloc(total_rb_events * sizeof(XPROGRAM_ID));
    }
    xtv_event_list.xtv_event_id_list_size = total_rb_events;

    if ((NULL != xtv_event_list.xtv_event_id_list) && (total_rb_events > 0))
    {
        xstatus = LPS_API_GetEventList(&xtv_event_filter, &xtv_event_list);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAndFinishRBPropertyChange: ",
        "[LPS_API_GetEventList] xstatus =%d xtv_event_list.xtv_event_id_list_size = %d", \
        xstatus, xtv_event_list.xtv_event_id_list_size));

    if (xstatus == XSTATUS_OK)
    {
        for (event_index = 0; event_index < total_rb_events; event_index++)
        {
            /*Check if the event is RB event or not*/
            if (xtv_event_list.xtv_event_id_list[event_index] == (event_locator->loc).xtv_prog_id)
            {
#ifndef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                /*Change the booking type as NONE for the RB event before deleting the event.*/
                xstatus = LPSXCTLGSER_SetXTVEventBookingTypeProperty(catalog_handle,
                            program_handle, F_XBOOKING_TYPE_UNDEF);
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

                break;
            }
        }
    }

    if (NULL != xtv_event_list.xtv_event_id_list)
    {
        APIFree(xtv_event_list.xtv_event_id_list);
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

/* Reterive and cache the extended event information from the core */
static XSTATUS getSchedulerEventExtendedInfo(_in_ LOCATOR *evt_loc,
    _out_ EXTENDED_EVENT_INFO *evt_ext_info)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE      catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE     program_handle          = XPROGHANDLE_ILLEGAL   ;
    USHORT length = 0;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, evt_loc, &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        length = (USHORT)(EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
        xstatus = LPSXCTLGSER_GetXTVEventName(catalog_handle, program_handle,
                                         (XUCHAR *)evt_ext_info->event_title,
                                         &length);

        evt_ext_info->event_title_length = (UBYTE) length;

        length = (USHORT)SYNOPSIS_MAX_SIZE;
        xstatus |= LPSXCTLGSER_GetXTVEventDescription(catalog_handle, program_handle,
                                                 (XUCHAR *)evt_ext_info->event_synopsis,
                                                 &length);
        evt_ext_info->event_synopsis_length = (UBYTE) length;
    }
    return xstatus;
}

/* Reterive and cache the event information from the xtv core */
static XSTATUS getSchedulerEventInfo(_in_ LOCATOR *evt_loc, _out_ LPS_BOOKABLE_EVENT_INFO *evt_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    LOCATOR event_locator = {0};
    XULONG start_time = 0;
    XULONG duration = 0;
    NDS_TIME nds_time_type = {0};

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, evt_loc,
                &program_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventDuration(catalog_handle, program_handle,
                    &duration);
        evt_info->evt_grid_item.event_duration = duration;

        xstatus |= LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle,
                    &start_time);
        APIAnsiTimeTypeToNdsTime(&start_time, &nds_time_type);
        evt_info->evt_grid_item.event_start_day = nds_time_type.mjd;
        evt_info->evt_grid_item.event_start_time = nds_time_type.mutc;

        xstatus |= LPS_API_GetXTVEventSchedulerEventLocator(evt_loc, &event_locator);
        (evt_info->evt_grid_item).event_id = ((event_locator.loc).evt_ref).event_id;

        xstatus |= LPSXCTLGSER_GetXTVEventRating(catalog_handle, program_handle,
                        &(evt_info->evt_grid_item.event_rating));
        xstatus |= LPSXCTLGSER_GetXTVEventGenere(catalog_handle, program_handle,
                        &(evt_info->evt_grid_item.event_genre));
        xstatus |= LPSXCTLGSER_GetXTVEventContent(catalog_handle, program_handle,
                        &(evt_info->evt_grid_item.event_content));
    }

    return xstatus;
}

/* This function is usefull in the frequent data acessing of title/provider name etc */
static XSTATUS getSchedulerServiceExtendedInfo(_in_ LOCATOR *evt_loc,
    _out_ EXTENDED_DVB_SERVICE_INFO *serv_ext_info)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR         ;
    XCATHANDLE      catalog_handle          = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE     program_handle          = XPROGHANDLE_ILLEGAL   ;
    USHORT          title_length            = 0;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, evt_loc, &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        title_length = serv_ext_info->title_length;
        xstatus = LPSXCTLGSER_GetXTVEventServiceName(catalog_handle, program_handle,
                                                (XUCHAR *)serv_ext_info->title,
                                                &title_length);
        serv_ext_info->title_length = title_length;
    }

    return xstatus;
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
Function to find the NVRAM slot which has the same card number as imput parameter card slot referance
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
                /* This candition will happen only when we did the OTA of new hostory info design change on the top of OLD*/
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
    NVRAM_BOOKED_PROGRAM booked_prog = {0};

    InitializeBookedProgramDataToDefault(&booked_prog);

    status = STORAGE_API_PutBookedProgram(&booked_prog,nvram_slot_number);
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
      (a) Find out an nvram slot that has an IPPV event/asset that is not viewed & expired.
      (b) If criteria (a) fails, then we will find out
            (i)  the IPPV event/asset that has viewed and has least/oldest expiry date
            (ii) if criteria (b.i) had conflict of same expiry date , use oldest purchase date among them .
            (iii) also find the BTO entry(with downloadable window expired)
            (iv) if criteria (b.iii) had conflict of same expiry date , use oldest purchase date among them .
      (c) If there are no IPPV events to be delted, use the BTO slot found.
      (d) if this too is not found, then the booking itself should not have happend(not cars slots).
          there should be a bug somewhere.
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
    UBYTE       bto_best_slot_to_delete     = INVALID_NVRAM_SLOT_NUMBER;
    ULONG       bto_best_slot_expiry_date   = 0;
    ULONG       bto_best_slot_purchase_date = 0;

    USHORT      loop_index              = 0;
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
            if (booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP)
            {
/* ULive02397365 - Changes to avoid storing content identifier for group asset purchase*/
#ifdef FEATURE_ENABLE_GROUP_HISTORY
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
#else
                	status = OK;
#endif
            }
            else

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
                ((*is_duplicate = CompareHistoryInfo(purchase_info,&card_data))== FALSE)
                )
            {

                /* Check if this slot could be deleted */
                /* A slot can be deleted based on following conditions:
                 *  2-(a). It has expired and not viewed  , we found best candidate to delete.
                 *  2-(b). It is expired & viewed find out least expiry date.
                 *  2-(c). If we found two slots with same expiry is (2 point),select slot
                 *          that have least purchase date to delete
                 */
                /*Get the system curent time and convert it to ANSI time*/
                status = APIGetUtcNdsCurrentTime(&nds_time);
                status = APINdsTimeToAnsiTimeType(&nds_time, &current_time);
                if((status == OK) &&
                    (booked_prog.content_type != PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN) &&
                    (booked_prog.content_type != PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN) &&
                    (booked_prog.content_type != PPV_HISTORY_CONTENT_TYPE_GROUP_ISU))
                {       /* criteria 2-(a): expired and not viewed */
                    if((card_data.expiration_date <= current_time)&&(card_data.viewed_flag == 0 /*not viewed*/))
                    {
                        best_slot_to_delete = loop_index;
                        break; /*We found best candidate no need to go further*/
                    }
                    /* criteria 2-(b): expired and viewed*/
                    else if((card_data.expiration_date <= current_time) && (card_data.viewed_flag == 1 /*viewed*/))
                    {
                        /* This slot satisfies deletion criteria (2-(b.i)).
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
                        {     /*criteria 2-(b.ii)*/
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
                                "Error in finding free slot criteria-2.b.ii)"));
                        }
                    } /*elseif criteria 2-(b)*/
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FindFreeNvramPPVSlot: ",
                            "Error in finding free slot criteria-2(b.i)"));
                    }
                }
                else if((status == OK) &&
                    ((booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN) ||
                     (booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN) ||
                     (booked_prog.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP_ISU)))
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

    /* 2(c) If there are no IPPV events to be delted, use the BTO slot found.*/
    if((best_slot_to_delete == INVALID_NVRAM_SLOT_NUMBER) &&
        (bto_best_slot_to_delete != INVALID_NVRAM_SLOT_NUMBER)){
        best_slot_to_delete = bto_best_slot_to_delete;
    }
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
        /*(d) if this too is not found, then the booking itself should not have happend(not cars slots).
            there should be a bug somewhere.*/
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
            (PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN != nvram_ppv_history.content_type)) {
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
                        nvram_card_ppv_data.card_slot_ref   = (UBYTE)(ULONG)(purchase_info->purchase_slot_number);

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

static XSTATUS SetChangeStrategy(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_STATUS booking_status,
    _in_ XTV_BOOKING_TYPE new_booking_type)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    XBOOL           is_rb_recording         = XFALSE;

    xstatus = LPSXCTLGSER_StartPropertiesChangeProcess(catalog_handle, program_handle);

    if(xstatus == XSTATUS_OK)
    {
        if(booking_status == XTV_BOOKING_STATUS_RESUME_RECORDING)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetChangeStrategy: ",
                " RESUMING THE RECORDING"));

            LPSXCTLGSER_GetXTVEventReviewBufferInfo(catalog_handle,program_handle,&is_rb_recording);
            if(is_rb_recording == XFALSE)
            {
                xstatus = LPSXCTLGSER_SetXTVEventTempProperty(catalog_handle,program_handle,XTRUE);
            }
            xstatus = LPSXCTLGSER_SetXTVEventRecordResumeState(catalog_handle,program_handle,XTRUE);
        }
        else if(booking_status == XTV_BOOKING_STATUS_CHANGE_STRATEGY)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetChangeStrategy: ",
                " CHANGING BOOKING STRATEGY"));

            xstatus = LPSXCTLGSER_SetXTVEventTempProperty(catalog_handle,program_handle,XTRUE);
            xstatus |= LPSXCTLGSER_SetXTVEventRecordResumeState(catalog_handle,program_handle,XFALSE);
            xstatus |= LPSXCTLGSER_SetXTVEventRecordProperty(catalog_handle,program_handle,XFALSE);
            xstatus |= LPSXCTLGSER_SetXTVEventRemindProperty(catalog_handle,program_handle,XFALSE);

            if ( (xstatus == XSTATUS_OK) && ((new_booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD) ||
               (new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)  ||
               (new_booking_type == XTV_BOOKING_TYPE_SERIES)||
               (new_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD)) )
            {
                /* CQ174319: only Booking upgrading is handled here so that to query for the
                    new program handle if it changes (if the reminder program is already part of review buffer) */
                xstatus = LPSXCTLGSER_SetXTVEventRecordProperty(catalog_handle, program_handle, XTRUE);
            }
        }
    }

    return xstatus;
}

/* */
static XSTATUS setXTVBookingOptionProperties(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_STATUS booking_status,
    _in_ XTV_EVENT_BOOKING_OPTION *booking_option,    _in_ LOCATOR *event_loc)
{
    XSTATUS                      xstatus                    = XSTATUS_ERROR;
    LPS_BOOKING_PURCHASE_INFO   *purchase_info              = NULL;
    STATUS              status          = ERROR;
    ULONG               expiry_dates_types = 0;
    BOOLEAN                setFED = TRUE;

    xstatus = LPSXCTLGSER_SetXTVEventDiskPartitionType(catalog_handle, program_handle,
                booking_option->event_disk_partition_type);
    /* On Resuming the record, the previous stored value in E_XCATALOG_PROP_KEEP should be retained */
    if(booking_status != XTV_BOOKING_STATUS_RESUME_RECORDING)
    {
        xstatus |= LPSXCTLGSER_SetXTVEventDiskStorageType(catalog_handle, program_handle,
                    (XBOOL)booking_option->event_disk_store_type);
    }
    xstatus |= LPSXCTLGSER_SetXTVEventBookingPriority(catalog_handle, program_handle,
                booking_option->event_booking_priority);
    xstatus |= LPSXCTLGSER_SetXTVEventBookingType(catalog_handle, program_handle,
                (XTV_BOOKING_TYPE)booking_option->event_booking_type);

    /*Setting the folder option*/
    if (booking_option->folder_id != XTAG_TAG_HANDLE_ILLEGAL)
    {
    #ifdef FEATURE_FOLDER_SUPPORT
        xstatus |= XWRAP_TAG_TagEvent(booking_option->folder_id, catalog_handle, program_handle);
    #endif
    }

    xstatus |= LPSXCTLGSER_SetXTVEventCopyProperty(catalog_handle, program_handle,
                (XBOOL) booking_option->copy_property);

    purchase_info = &(booking_option->event_ppv_data);
    if(purchase_info->ppv_type != PPV_TYPE_UNKNOWN)
    {
        xstatus = LPSXCTLGSER_SetXTVEventPPVData(catalog_handle, program_handle, purchase_info);
    }

#ifdef FEATURE_HEP_BILL_ON_VIEW
    xstatus |= LPS_API_SetXTVEventPpvAuxilaryInfo(catalog_handle, program_handle, purchase_info);
#endif

    if((XTV_BOOKING_TYPE_CONTENT_DOWNLOAD == (XTV_BOOKING_TYPE)booking_option->event_booking_type) ||
       (XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD == (XTV_BOOKING_TYPE)booking_option->event_booking_type))
    {
        xstatus |= LPSXCTLGSER_SetPDLEventProgressivePlaybackOption(catalog_handle,
                        program_handle, booking_option->progressive_playback);
    }

    /*Check for auto delete option on next boot -up*/
    if(booking_option->auto_delete == XTRUE)
    {
           xstatus |= LPSXCTLGSER_SetXTVEventAutoDeleteProperty(catalog_handle, program_handle,
                        booking_option->auto_delete);
    }

    /* Set the Final Expiration date(FED).
       Currently FED is used for subscription based PDL assets.
       For other events it is zero.*/

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setXTVBookingOptionProperties: ",
                "loc_type = %u FED = %u", event_loc->loc_type, booking_option->event_final_expiray_date));

    status = CLIENT_GetLinearEventsExpiryDateTypesSupported(&expiry_dates_types);
    if((status == OK) && (expiry_dates_types & CA_EXPIRY_DATE_TYPE_FED) && (event_loc != NULL))
    {
        /*
        * Suppose, if some projects have requirement to set FED even for linear events,
        * and if the current ongoing events saved from RB, then need to avoid setting zero FED here.
        * Because proper FED value would have set in HandleCAStatus_CA_EVENT_PURCHASE_STATUS flow.
        */
        if(event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            setFED = FALSE;
        }
    }

    if(setFED)
    {
    xstatus |= LPSXCTLGSER_SetXTVEventFinalExpirationDate(catalog_handle, program_handle,
                    booking_option->event_final_expiray_date);
    }

    /* Setting the offer type. If the offer type is 'Buy to own' the event will not be deleted from the disk
            until user initiate the deletion*/
    xstatus |= LPSXCTLGSER_SetXTVEventOfferType(catalog_handle, program_handle,
                        booking_option->offer_type);

    return xstatus;
}

static XSTATUS setXTVBookingSeriesCridInfo(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc)
{
    STATUS      status          = ERROR         ;
    XSTATUS     xstatus         = XSTATUS_ERROR ;
    CRID_INFO   crid_info       = {0}           ;

    /* Create the crid information and update the catalog property regarding crid */
    if(event_loc != NULL && program_handle != XPROGHANDLE_ILLEGAL)
    {
        status = APISchGetSeriesCridInfo(event_loc->loc.evt_ref, &crid_info);
        if(status == OK && crid_info.series_id != ILLEGAL_SERIES_ID)
        {
            xstatus = LPSXCTLGSER_SetXTVEventCridInfo(catalog_handle, program_handle, &crid_info);
        }
        else
        {
            xstatus = XSTATUS_OK;
        }
    }

    return xstatus;
}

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

static XSTATUS SetXTVEventName(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc,
   _in_ LPS_BOOKABLE_EVENT_INFO *event_info)
{
    XSTATUS     xstatus          = XSTATUS_ERROR;
    XUCHAR      *title              = NULL;
    XULONG      title_length    = 0;
    USHORT        length           = 0;
    EXTENDED_EVENT_INFO  ext_event_info = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};

     /*setting Event name. its primary property so if its fail then booking should fail*/
    if((event_info->evt_grid.event_title!= NULL))
    {
        xstatus = APIStrLen(event_info->evt_grid.event_title, &length);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventName: ",
            " length[%d]",length));

        if((length > 1)&&(xstatus == XSTATUS_OK))
        {
            title = event_info->evt_grid.event_title;
            title_length = length;
        }
        else
        {
            ext_event_info.event_title = event_title;
            ext_event_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
            ext_event_info.event_synopsis = event_synposis;
            ext_event_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;

            xstatus = LPSDVBEIM_GetExtendedEventInfo(event_loc, &ext_event_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventName: ",
                " LPSDVBEIM_GetExtendedEventInfo:xstatus:%d", xstatus));

            if((xstatus == XSTATUS_OK) && (ext_event_info.event_title_length > 0))
            {
                title = ext_event_info.event_title;
                title_length = ext_event_info.event_title_length;
                APIStrCpy(event_info->evt_grid.event_title, ext_event_info.event_title);
            }
            else
            {
                xstatus = XSTATUS_ERROR;
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_SetXTVEventName(catalog_handle, program_handle, title,
                        title_length);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventName: ",
                " LPSXCTLGSER_SetXTVEventName:: event_name : %s, title_length : %d, "
                "xstatus : %d\n", title, length, xstatus));

        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventName: ",
        " xstatus[%d]", xstatus));
    return xstatus;
}

static void SetXTVEventSynoipsis(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_loc,
    _in_ LPS_BOOKABLE_EVENT_INFO *event_info)
{
    XSTATUS     xstatus        = XSTATUS_ERROR;
    XUCHAR      *title            = NULL;
    XULONG      title_length  = 0;
    USHORT      length           = 0;
    EXTENDED_EVENT_INFO  ext_event_info = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};

    /*setting Event synopsis. its secondary property if this fails booking should not fail and
     * booking should be successful */
    if(event_info->evt_grid.synopsis!= NULL)
    {
        xstatus = APIStrLen(event_info->evt_grid.synopsis, &length);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventSynoipsis: ",
            " length[%d]", length));

        if((length > 1)&&(xstatus == XSTATUS_OK))
        {
            title = event_info->evt_grid.synopsis;
            title_length = length;
        }
        else
        {
            ext_event_info.event_title = event_title;
            ext_event_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
            ext_event_info.event_synopsis = event_synposis;
            ext_event_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;

            xstatus = LPSDVBEIM_GetExtendedEventInfo(event_loc, &ext_event_info);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventSynoipsis: ",
                "LPSDVBEIM_GetExtendedEventInfo:xstatus:%d, ",xstatus));

            if((xstatus == XSTATUS_OK) && (ext_event_info.event_synopsis_length > 0))
            {
                title = ext_event_info.event_synopsis;
                title_length = ext_event_info.event_synopsis_length;
            }
            else
            {
                xstatus = XSTATUS_ERROR;
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_SetXTVEventDescription(catalog_handle, program_handle, title,
                        title_length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"SetXTVEventSynoipsis: ",
                "LPSXCTLGSER_SetXTVEventDescription:: event_synopsis : %s, title_length : %d, "
                "xstatus : %d", title, title_length, xstatus));
        }
    }
}

static void SetXTVBookingEventInfoSecondaryProperties(_in_ XCATHANDLE catalog_handle,
                                                      _in_ XPROGHANDLE program_handle,
                                                      _in_ LOCATOR *event_loc,
                                                      _in_ LPS_BOOKABLE_EVENT_INFO *event_info)
{
    XSTATUS     xstatus             = XSTATUS_ERROR;
    STATUS      status              = ERROR;
    XUCHAR      genere              = 0;
    XUCHAR      rating              = 0;
    XUCHAR      content             = 0;
    LOCATOR xtv_event_loc = {0};
#ifdef FEATURE_EXT_EVENT_INFO
    EXTENDED_EVENT_DESCRIPTION extended_event_descr = {0};
    ULONG evt_start_time = 0;
    UBYTE *ext_evt_desc = NULL;
#endif /*FEATURE_EXT_EVENT_INFO*/
    UBYTE epg_info_data[EPGE_MAX_EPG_BIT_INFO_LENGTH+1] = {0};

    SetXTVEventSynoipsis(catalog_handle, program_handle, event_loc, event_info);

    if(event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        genere = event_info->evt_grid.user_nibble;
        rating = event_info->evt_grid.event_rating;
        content = event_info->evt_grid.event_content;

#ifdef FEATURE_EXT_EVENT_INFO
        ext_evt_desc = (UBYTE *)APIMalloc(LPS_MAX_DVB_EXEVENT_INFO_LEN);

        if (NULL != ext_evt_desc)
        {
            APINdsTimeToAnsiTimeType(&event_info->evt_grid.start_date_time, &evt_start_time);
            extended_event_descr.len = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
            extended_event_descr.descr = ext_evt_desc;
            status = LPSDVBEIM_GetExtendedEventDescription(event_loc, &(extended_event_descr.descr),
                        &(extended_event_descr.len), evt_start_time);

            if((extended_event_descr.descr != NULL)&&
               (extended_event_descr.len > 0)&&(status == OK))
            {
                LPSXCTLGSER_SetXTVExtendedEventDescription(catalog_handle, program_handle,
                    extended_event_descr.descr, extended_event_descr.len);
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVBookingEventInfoSecondaryProperties: ",
                    "No extended information for this event."));
            }
            APIFree((void *)ext_evt_desc);
        }
#endif /*FEATURE_EXT_EVENT_INFO*/
    }
    else if(event_loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
    {
        /* NVOD TS Event Recording */
    }
    else if((event_loc->loc_type == LOCATOR_TYPE_DVB_SERVICE) ||
            (event_loc->loc_type == LOCATOR_TYPE_DVB_TS_SERVICE))
    {
        /* Manual Recording */
    }

    /* Setting the EPG private data to XTV */
    if (EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
    {
        /* For IP event the epg info bit will be set in ENGAPIXTVEimBookIPEvent() */
        if ((event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)||
            (event_loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)||
            (event_loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT))
        {
            status = LPSDVBEIM_GetEPGInfoBits(event_loc,
                                            EPGE_MAX_EPG_BIT_INFO_LENGTH,
                                            epg_info_data);

            status |= LPSXCTLGSER_GetXTVEventLocator(catalog_handle,
                                            program_handle,
                                            &xtv_event_loc);
            /* if and only if getting of epg info bit and xtv locator is success
                        we need to set the epg info bit property with XTV */
            if (status == OK)
            {
                LPSXCTLGSER_SetXTVEventPrivateData(&xtv_event_loc,
                                            XTV_EPG_INFO_BIT,
                                            epg_info_data);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVBookingEventInfoSecondaryProperties: ",
                    " EPG info bit is set."));
            }
        }
    }

    xstatus |= LPSXCTLGSER_SetXTVEventRating(catalog_handle, program_handle, rating);
    xstatus |= LPSXCTLGSER_SetXTVEventGenere(catalog_handle, program_handle, genere);
    xstatus |= LPSXCTLGSER_SetXTVEventContent(catalog_handle, program_handle, content);
}


/* */
static XSTATUS setXTVBookingEventInfoProperties(_in_ XCATHANDLE catalog_handle,
                                                _in_ XPROGHANDLE program_handle,
                                                _in_ LOCATOR *event_loc,
                                                _in_ LPS_BOOKABLE_EVENT_INFO *event_info)
{
    XSTATUS       xstatus        = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_SetXTVEventScheduleInfoAvailable(catalog_handle, program_handle, XTRUE);
    /*setting Event name. its primary property so if its fail then booking should fail*/
    xstatus |= SetXTVEventName(catalog_handle, program_handle, event_loc, event_info);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setXTVBookingEventInfoProperties: ",
        "SetXTVEventName:xstatus:%d",xstatus));

    /* All these properties are secondory property so if these fails then booking should not fail
     * and booking should be successful*/
    if(xstatus == XSTATUS_OK)
    {
        SetXTVBookingEventInfoSecondaryProperties(catalog_handle, program_handle, event_loc, event_info);
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setXTVBookingEventInfoProperties: ",
            "SetXTVEventName Failed"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setXTVBookingEventInfoProperties: ",
        "xstatus:%d", xstatus));
    return xstatus;
}

static XSTATUS DoEventBooking(_in_ XCATHANDLE catalog_handle,
                              _in_ XPROGHANDLE program_handle,
                              _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                              _in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _in_out_ XTV_BOOKING_STATUS *booking_state)
{
    LOCATOR *event_loc = NULL;
    LPS_BOOKABLE_EVENT_INFO *event_info = NULL;
    DVB_SERVICE_INFO *service_info = NULL;
    EXTENDED_DVB_SERVICE_INFO *ext_service_info = NULL;
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    XPROGHANDLE new_program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DoEventBooking", "Entry"));

    event_loc = &(bookable_event->event_loc);
    event_info = &(bookable_event->event_info);
    service_info = &(bookable_event->service_info);
    ext_service_info= &(bookable_event->ext_service_info);

    booking_type = (XTV_BOOKING_TYPE)booking_option->event_booking_type;

    if (*booking_state == XTV_BOOKING_STATUS_RESUME_RECORDING  ||
        *booking_state == XTV_BOOKING_STATUS_CHANGE_STRATEGY
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		|| *booking_state == XTV_BOOKING_STATUS_CSER_BOOKED
#endif
		)
    {
        xstatus = SetChangeStrategy(catalog_handle, program_handle, *booking_state, booking_type);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "SetChangeStrategy Status = %d", xstatus));

        if(xstatus == XSTATUS_OK && *booking_state == XTV_BOOKING_STATUS_CHANGE_STRATEGY)
        {
            /* Search the catalog again, since the Upgrading the booking process may change the program handle
               if the program is already part of review buffer */
            xstatus = LPSXCTLGSER_FindEventInCatalog(LPSXCTLGSER_GetXTVHiddenCatalogHandle(),
                        prog_event_loc, &new_program_handle);

            if((xstatus == XSTATUS_OK) && (new_program_handle != XPROGHANDLE_ILLEGAL) &&
                (new_program_handle != program_handle))
            {
                /* ULive01494286  Previously on Upgrading the booking process, when the program was already part
                 of review buffer, the approach was to change the program handle, remove the reminder entry
                 permanently and during revert process create new reminder entry. But now when reminder is
                 upgraded to record, xtv will change the visibility property between reminder and record(where
                 RB is visible and reminder is invisible). Reverting changes is to change the visibility property again.
                 Hence we need to retain the original reminder program handle in case the user cancels the Upgrade, */
                LPSXCTLGSER_FinishPropertiesChangeProcess(catalog_handle, program_handle, XTRUE);
                program_handle = new_program_handle;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    "Upgrading process has changed the program handle new_program_handle = %ld ",
                    new_program_handle));
            }
        }
    }
    else
    {
        xstatus = LPSXCTLGSER_AddEventToCatalog(catalog_handle, prog_event_loc,
                    booking_type, &program_handle,&(booking_option->event_ppv_data));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "LPSXCTLGSER_AddEventToCatalog Status = %d", xstatus));

        /*check whether it has crossed the booking limit,but this is applicable only
        for Zapper boxes becauses for PVR boxes it is calculated before it self.*/
        if(xstatus == XCATALOG_ERR_DB_FULL)
        {
            *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
            xstatus = XSTATUS_ERROR;
        }
    }

    if (xstatus == XSTATUS_OK)
    {
        xstatus = setXTVBookingOptionProperties(catalog_handle, program_handle,
                    *booking_state, booking_option, event_loc);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "setXTVBookingOptionProperties Status = %d", xstatus));
    }

    if (xstatus == XSTATUS_OK)
    {
        xstatus = LPSBOOK_SetXTVBookingServiceInfoProperties(catalog_handle, program_handle,
                service_info, ext_service_info);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "LPSBOOK_SetXTVBookingServiceInfoProperties Status = %d", xstatus));
    }

    if (xstatus == XSTATUS_OK)
    {
        xstatus= setXTVBookingEventInfoProperties(catalog_handle, program_handle,
                    event_loc, event_info);
        if(xstatus  !=  XSTATUS_OK)
        {
            /* In case of failures temp items should be deleted*/
            xstatus = LPSXCTLGSER_FinishPropertiesChangeProcess(catalog_handle,program_handle, XFALSE);
            xstatus = XSTATUS_ERROR;
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "setXTVBookingEventInfoProperties Status = %d", xstatus));
    }

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    /* Set season and episode number */
    if (xstatus == XSTATUS_OK)
    {
        xstatus = LPSBOOK_SetSeasonAndEpisodeNumber(catalog_handle, program_handle, event_loc);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
                    "LPSBOOK_SetSeasonAndEpisodeNumber Status = %d",  xstatus));
    }
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

    /* CQ636515 - Setting the catalog property if EPG properties are set.*/
    if (xstatus == XSTATUS_OK)
    {
        /*need not check the return status of this API as it should not affect other functions.*/
        LPSXCTLGSER_SetXTVEventPropsUpdatedValue(catalog_handle, program_handle, XTRUE);
    }

    /* If the booking type is series then set the series crid information to catalog */
    if (xstatus == XSTATUS_OK)
    {
        xstatus= setXTVBookingSeriesCridInfo(catalog_handle, program_handle, event_loc);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "setXTVBookingSeriesCridInfo Status = %d",  xstatus));
    }

    if (xstatus == XSTATUS_OK)
    {
        if ((booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
            (booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
            (booking_option->event_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
        {
            LPSXCTLGSER_SetXTVEventReminderShownProp( catalog_handle,program_handle, (ULONG)XFALSE);
        }

        /* Get the temporary booked xtv program id */
        xstatus = LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle,
                    booked_xtv_event_loc);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoEventBooking: ",
            "LPSXCTLGSER_GetXTVEventLocator Status = %d", xstatus));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DoEventBooking", "Exit"));

    return xstatus;
}

static XSTATUS setIPBookingInfoProperties(_in_ XCATHANDLE  catalog_handle,
                                          _in_ XPROGHANDLE   program_handle,
                                          _in_ IP_EVENT*     ip_event)
{
    XSTATUS         xstatus             = XSTATUS_ERROR     ;
    STATUS          status              = ERROR     ;
    XUCHAR          *title_desc         = NULL              ;
    XULONG          title_desc_length   = 0                 ;
    LOCATOR xtv_event_loc = {0};

    xstatus = LPSXCTLGSER_SetUrl(catalog_handle, program_handle, ip_event->url);

    xstatus |= LPSXCTLGSER_SetXTVEventOecmUrl(catalog_handle, program_handle, ip_event->oecm_url);
    xstatus |= LPSXCTLGSER_SetEventDuration(catalog_handle, program_handle, ip_event->event_duration);

    xstatus |= LPSXCTLGSER_SetXTVEventRating(catalog_handle, program_handle,
                    (XUCHAR)ip_event->event_rating);

    xstatus |= LPSXCTLGSER_SetXTVEventContent(catalog_handle, program_handle,
                    (XUCHAR)ip_event->event_content);

    xstatus |= LPSXCTLGSER_SetXTVEventExpectedSize(catalog_handle,program_handle,
                    (XULONG)ip_event->event_expected_size);

     /*Set IP Event Service Type.*/
    xstatus |= LPSXCTLGSER_SetXTVEventResolutionType(catalog_handle, program_handle,
                    (XULONG)ip_event->asset_resolution_type);

    /* Set IP Event Asset content Type.*/
    xstatus |= LPSXCTLGSER_SetXTVEventContentType(catalog_handle, program_handle,
                    ip_event->event_content_type);
    xstatus |= LPSXCTLGSER_SetXTVEventGenere(catalog_handle, program_handle,
                    ip_event->event_category);
    xstatus |= LPSXCTLGSER_SetXTVEventCatchupStartTime(catalog_handle, program_handle,
                    ip_event->catchup_evt_start_time);

    if(ip_event->event_name != NULL)
    {
        title_desc = ip_event->event_name;
        APIStrLen(title_desc, (USHORT*)(&title_desc_length));

        xstatus |= LPSXCTLGSER_SetXTVEventName(catalog_handle,
                    program_handle, title_desc, title_desc_length);
    }

    if(ip_event->event_synopsis!= NULL)
    {
        title_desc = ip_event->event_synopsis;
        APIStrLen(title_desc, (USHORT*)(&title_desc_length));
        xstatus |= LPSXCTLGSER_SetXTVEventDescription(catalog_handle,
                     program_handle, title_desc, title_desc_length);
    }

#ifdef FEATURE_EXT_EVENT_INFO
    if(ip_event->ext_event_info != NULL)
    {
        title_desc = ip_event->ext_event_info ;
        APIStrLen(title_desc, (USHORT*)(&title_desc_length));
        xstatus |= LPSXCTLGSER_SetXTVExtendedEventDescription(catalog_handle, program_handle,
                       title_desc, (XUSHORT)title_desc_length);
    }
#endif /*FEATURE_EXT_EVENT_INFO*/

    /* Setting the EPG private data to XTV */
    if (EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
    {
        status = LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle, &xtv_event_loc);
        if ((status == OK)&&(ip_event->epg_info_data != NULL))
        {
            LPSXCTLGSER_SetXTVEventPrivateData(&xtv_event_loc, XTV_EPG_INFO_BIT,
                ip_event->epg_info_data);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "setIPBookingInfoProperties: ",
                "LPSXCTLGSER_SetXTVEventEPGProps: Event private data set."));
        }
    }
    title_desc = ip_event->asset_id;
    title_desc_length   = (ip_event->asset_id_len > EPGE_MAX_ASSET_ID_LENGTH) ? \
        EPGE_MAX_ASSET_ID_LENGTH : ip_event->asset_id_len;

    xstatus |= LPSXCTLGSER_SetXTVEventAssetID(catalog_handle,
                program_handle, title_desc, title_desc_length);

    title_desc = ip_event->fecm;
    title_desc_length = (ip_event->fecm_len > EPGE_MAX_FECM_LENGTH) ?\
         EPGE_MAX_FECM_LENGTH : ip_event->fecm_len;

    xstatus |= LPSXCTLGSER_SetXTVEventFECMData(catalog_handle, program_handle,
                title_desc, title_desc_length);
#ifdef FEATURE_GLOBAL_SEARCH
    LPSXCTLGSER_SetXTVEventIdentifierData(catalog_handle, program_handle,
            E_XCATALOG_PROP_CONTENT_ID, &(ip_event->evt_loc));

    LPSXCTLGSER_SetContentInstanceIdentifierData(catalog_handle, program_handle,
            E_XCATALOG_PROP_CONTENT_INSTANCE_ID, &(ip_event->evt_loc));

    LPSXCTLGSER_SetXTVEventIdentifierData(catalog_handle, program_handle,
            E_XCATALOG_PROP_GROUP_ID, &(ip_event->parent_loc));
#endif
    return xstatus;
}




static XSTATUS getIPProgramLocatorEventInfo(_in_  IP_EVENT*              ip_event,
                                            _out_ XLOCATOR_IP_PROGRAM*   ip_prog_loc)
{
   XSTATUS             xstatus             = XSTATUS_ERROR;
   IP_EVENT_LOC        ip_locator      = {0};

   if (ip_prog_loc != NULL)
   {
       ip_locator.catalogue_id         = ip_event->evt_loc.loc.ip_evt_loc.catalogue_id;
       ip_locator.programme_id         = ip_event->evt_loc.loc.ip_evt_loc.programme_id;
       ip_locator.group_programme_id   = ip_event->group_program_id;

       xstatus = APIXLocatorIPEventMake(ip_locator, ip_prog_loc);
   }

   return xstatus;

}

/* */
static XSTATUS GetSchedulerEventBookedState(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
    _in_ XTV_BOOKING_TYPE new_booking_type, _out_ XPROGHANDLE *program_handle,
    _out_ XTV_BOOKING_STATUS *booking_state, _in_ XTV_BOOKING_TYPE *old_booking_type)

{
    XSTATUS             xstatus         = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle  = XCATHANDLE_ILLEGAL    ;
    XTV_EVENT_RECORD_STATUS record_status = 0;
    XBOOL                       new_booking_rec_strategy    = TRUE;
    XBOOL                       old_booking_rec_strategy    = TRUE;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
#endif
    XULONG                xulong_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    catalog_handle = LPSXCTLGSER_GetXTVHiddenCatalogHandle();
    xstatus = LPSXCTLGSER_FindEventInCatalog(catalog_handle,prog_event_loc,program_handle);

    if ((xstatus == XSTATUS_OK) && (*program_handle != XPROGHANDLE_ILLEGAL))
    {
        if ((new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)||
            (new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
            (new_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
        {
            new_booking_rec_strategy = FALSE;
        }
        LPSXCTLGSER_GetXTVEventRecordStrategy(catalog_handle, *program_handle, &old_booking_rec_strategy);
        if (old_booking_rec_strategy == new_booking_rec_strategy)
        {
            *booking_state = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
            xstatus = XSTATUS_ERROR;
            if ((new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
                (new_booking_type == XTV_BOOKING_TYPE_SERIES) ||
                (new_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD))
            {
                xstatus = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle, *program_handle, &record_status);
                if(xstatus == XSTATUS_OK && record_status != XTV_EVENT_RECORD_STATUS_RECORD )
                {
                    /* resume record */
                    *booking_state = XTV_BOOKING_STATUS_RESUME_RECORDING;
                }
                else
                {
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                    LPSXCTLGSER_GetXTVEventBookingType(catalog_handle,*program_handle,&booking_type);
                    if(booking_type == XTV_BOOKING_TYPE_PRIME){

                         *booking_state =  XTV_BOOKING_STATUS_CSER_BOOKED;
                    }
                    else
#endif
                    {
                        xstatus = XSTATUS_ERROR;
                    }
                }
            }
        }
        else
        {
            *booking_state = XTV_BOOKING_STATUS_CHANGE_STRATEGY;
        }
        if (old_booking_type != NULL)
        {
            LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, *program_handle, &xulong_booking_type);
            *old_booking_type = (XTV_BOOKING_TYPE)xulong_booking_type;
        }
    }
    if(xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
    {
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}

/*Function to check whether booking event is current tuned live event */
static BOOLEAN IsCurrentTunedEvent(_in_ XTV_BOOKABLE_EVENT *bookable_event)
{
    LOCATOR current_live_locator = {0};
    NDS_TIME evt_time= {0};
    ULONG curr_time = 0;
    ULONG evt_start_time = 0;
    ULONG evt_end_time = 0;
    BOOLEAN is_current_event = FALSE;
    CONTEXT_ID *context_id_list = NULL;
    USHORT number_of_contexts = 0;
    STATUS status = ERROR;
    USHORT list_index = 0;

    status = LPSCONFIG_GetContextIdList(&context_id_list, &number_of_contexts);

    if (OK == status)
    {
        for (list_index = 0; (list_index < number_of_contexts); list_index++)
        {
            if (OK == LPSCONFIG_GetCurrentDecoderServiceLocator(context_id_list[list_index],
                        &current_live_locator))
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsCurrentTunedEvent: ",
                    "CurrentLiveLocator[%d:%d:%d] booking_loc[%d:%d:%d]",
                    current_live_locator.loc.srv_ref.service_id,
                    current_live_locator.loc.srv_ref.transport_stream_id,
                    current_live_locator.loc.srv_ref.original_network_id,
                    (bookable_event->service_info).serv_ref.service_id,
                    (bookable_event->service_info).serv_ref.transport_stream_id,
                    (bookable_event->service_info).serv_ref.original_network_id));

                if(TRUE == LPS_UTIL_CompareDVBServiceRef(&current_live_locator.loc.srv_ref,
                    &(bookable_event->service_info).serv_ref))
                {
                    LPS_UTIL_GetCurrentUTCTimeAsLong(&curr_time);

                    evt_time.mjd = (bookable_event->event_info).evt_grid.start_date_time.mjd;
                    evt_time.mutc =(bookable_event->event_info).evt_grid.start_date_time.mutc;

                    APINdsTimeToAnsiTimeType(&evt_time, &evt_start_time);
                    evt_end_time = evt_start_time + (bookable_event->event_info).evt_grid.event_duration;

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

static XSTATUS DoPreCheckForBookEvent (_in_  XTV_BOOKABLE_EVENT *bookable_event,
    _in_  XTV_EVENT_BOOKING_OPTION *booking_option, _out_ XTV_BOOKING_STATUS *booking_state,
    _out_ XPROGHANDLE *program_handle, _out_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
    _in_  XTV_BOOKING_TYPE *old_booking_type)
{
    XULONG total_booked_event  = 0;
    XUSHORT max_allowed_bookings= 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR        *loc                   = NULL;
    BOOLEAN        ret                     = TRUE;
    LOCATOR        service_locator= {0};

    loc = &(bookable_event->event_loc);
    LPS_UTIL_GetServiceLocatorFromEventLocator(loc,&service_locator);
    ret= LPS_API_IsHEVCBookingSupported(&service_locator);
    if (ret == TRUE)
    {
        xstatus = LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo(&(bookable_event->event_loc),
            booking_option, &(bookable_event->event_info), prog_event_loc);

       LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
            "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo Status = %d",  xstatus));

        if (xstatus == XSTATUS_OK)
        {
            /*For Cardless feature, update the booking status if current tuned event is booked for record */
            if ((CLIENT_IsXtvSupportReqInCardlessOp() == TRUE) &&\
                (booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD))
            {
                if (IsCurrentTunedEvent(bookable_event) == TRUE)
                {
                    xstatus = GetCurrentEventBookingStatus(booking_state);
                }
            }
        }

       if (xstatus == XSTATUS_OK)
       {
           xstatus = GetSchedulerEventBookedState(prog_event_loc, booking_option->event_booking_type,
                       program_handle, booking_state, old_booking_type);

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

                   xstatus = LPSSIGNUP_GetNumberOfActiveSignups(&total_booked_event);
                   if ( (xstatus == XSTATUS_OK) && (total_booked_event >= EPGE_MAX_NUM_COLLECTION_SIGNUP) )
                   {
                       LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DoPreCheckForBookEvent: ",
                           "TotalNumOfSignupBooked:EPGE_MAX_NUM_COLLECTION_SIGNUP"));

                       *booking_state = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT ;
                       xstatus = XSTATUS_ERROR;
                   }
               }
                /* Explicit check to Ensure that PPV booking reservation is available
                [Non PPV booking should not exceed the booking max allowed Non PPV booking Limit] */
                else if ( (*booking_state == XTV_BOOKING_STATUS_NONE) &&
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

static XSTATUS IsRBEventBooked(LOCATOR *rb_locator)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    XCATHANDLE      recorded_catalog_handle     = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE     program_handle          = XPROGHANDLE_ILLEGAL;

    recorded_catalog_handle = LPSXCTLGSER_GetXTVRecordedprogramCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(recorded_catalog_handle, rb_locator,
                &program_handle);

    if(xstatus == XCATALOG_WARN_DIDNT_FIND_BY_ID)
    {
        xstatus = XSTATUS_OK;
    }
    if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
    {
        xstatus = XSTATUS_ERROR;
    }

    return xstatus;
}

static XSTATUS GetCurrentEventBookingStatus(_out_ XTV_BOOKING_STATUS *booking_state)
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

/* Gets the program handle from teh dvblocator passed. Program handle
   is searched in the given catalog handle, for PDL events, catalog handle
   is ignored, instead E_XFILTER_EPG_PDL filter is used to search for
   program handle */
static XSTATUS GetProgramHandleFromDVBLocator(_in_ XCATHANDLE catalog_handle,
    _in_ LOCATOR *dvb_event_locator, _in_ ULONG start_time, _out_ XPROGHANDLE *prog_handle)
{
    XSTATUS     xstatus                 =   XSTATUS_ERROR;
    LPS_BOOKABLE_EVENT_INFO   sch_event_info    = {{0}};
    NDS_TIME                  evt_time          = {0};
#ifdef FEATURE_IP_PDL
    XCATHANDLE  booked_catalog_handle   =   XCATHANDLE_ILLEGAL;
    IP_EVENT_LOC              ip_locator        = {0};
    XLOCATOR_IP_PROGRAM       xlocator_ip_prog  = {0};
    XPROGHANDLE prog_handle_list[XCATALOG_MAX_SAME_REF_ITEMS] = {XPROGHANDLE_ILLEGAL};
    int                       num_items_found   = 0;
#endif
    XTV_PROGRAM_EVENT_LOCATOR prog_event_loc    = {{0}};
    STATUS                    status            = ERROR;
    UBYTE                     event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]  = {0};

    if (dvb_event_locator->loc_type == LOCATOR_TYPE_IP_EVENT)
    {
#ifndef FEATURE_IP_PDL
        return XSTATUS_ERROR;
#else /* FEATURE_IP_PDL */
        booked_catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();

        LPSXCTLGSER_SetXTVCatalogFilterAndSort(booked_catalog_handle, E_XFILTER_EPG_PDL, E_XSORT_NONE);

        ip_locator = dvb_event_locator->loc.ip_evt_loc;
        xstatus = APIXLocatorIPEventMake(ip_locator, &xlocator_ip_prog);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_FindAllRefEventsByIpProgramLoc(booked_catalog_handle,
                        &xlocator_ip_prog, &num_items_found, &(prog_handle_list[0]));
            *prog_handle = prog_handle_list[0];
        }
#endif /* FEATURE_IP_PDL */
    }
    else
    {
        if (start_time == 0)
        {
            /* Need to fetch the event start time from CORE. */
            sch_event_info.evt_grid_item.event_name = event_title;
            status = LPSDVBEIM_GetEventInfo(dvb_event_locator, &sch_event_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
            if (status == OK)
            {
                evt_time.mutc = sch_event_info.evt_grid_item.event_start_time;
                evt_time.mjd  = sch_event_info.evt_grid_item.event_start_day;
                APINdsTimeToAnsiTimeType(&evt_time,&prog_event_loc.xtv_event_start_time.time);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_IsEventBooked: ",
                    "LPSDVBEIM_GetEventInfo() returned status: %d", status));
            }
        }
        else
        {
            /* Event start time is already passed from caller. */
            prog_event_loc.xtv_event_start_time.time = start_time;
            status = OK;
        }

        if (status == OK)
        {
            xstatus = APIXLocatorEventMake(XTRUE, &(dvb_event_locator->loc.evt_ref),
                        &prog_event_loc.xtv_event_locator);
            if (xstatus == XSTATUS_OK)
            {
                xstatus = LPSXCTLGSER_FindEventInCatalog(catalog_handle,&prog_event_loc,prog_handle);
            }
        }
    }

    return xstatus;
}

/*Series event booking for a already booked episode*/
XSTATUS LPS_API_SeriesBookingForBookedEpisode(_in_      XTV_BOOKABLE_EVENT *bookable_event)
{
    XSTATUS xstatus =XSTATUS_ERROR;

    if(bookable_event != NULL)
    {
        LOCATOR xtv_event_locator = {0};
        XSIGNUP_ID  signup_id = 0;

        if ( XSTATUS_OK == LPS_API_GetXtvLocatorFromDvbLocator(&(bookable_event->event_loc),
                XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD, &xtv_event_locator))
        {
            LPS_API_XSignupGetSignupIdFromXtvLocator(&xtv_event_locator, &signup_id);
            xstatus = LPS_API_XSeriesMergeEventToSignup(&xtv_event_locator, &signup_id);
        }
    }

    return xstatus;
}

XSTATUS 
    LPS_API_ResumeRecording(LOCATOR *xtv_event_locator)
{
    XSTATUS         xstatus                     = XSTATUS_ERROR         ;
    XCATHANDLE      catalog_handle              = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE     program_handle              = XPROGHANDLE_ILLEGAL   ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_ResumeRecording", "Entry"));
    if(xtv_event_locator != NULL)
    {
        LPS_MUTEX_LOCK;

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_event_locator,
                                                 &program_handle);

        if (xstatus == XSTATUS_OK)
        {
            xstatus = SetChangeStrategy(catalog_handle, program_handle, 
                XTV_BOOKING_STATUS_RESUME_RECORDING, XTV_BOOKING_TYPE_MANUAL_RECORD);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetChangeStrategy: ",
                    " xstatus [%d]", xstatus));
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSXCTLGSER_FinishPropertiesChangeProcess(catalog_handle, program_handle, XTRUE);
            }
        }

        LPS_MUTEX_UNLOCK;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_ResumeRecording", "Exit"));
    return xstatus;
}

