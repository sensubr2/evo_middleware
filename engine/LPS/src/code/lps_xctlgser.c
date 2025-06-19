/*******************************************************************************
 *            Copyright (c) 2019       : Synamedia                             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in Synamedia                       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_xctlgser.c
 *  \brief LPS CATALOG SERVICE
 *
 *  This module is responsible for providing the services of xcatalog to clients
 *
 *  \see lps_xctlgser.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "time.h"

#include "xtv1_037.h"
#include "xsignup.h"
#include "ctlg_msp.h"

/* MSP Headers */
#include "mspif.h"

#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apicontext.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "content_util.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* internal module headers */
#include "xwrap_ctlg.h"
#include "xwrap_setup.h"
#include "lpsapi_init.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_rcm.h"
#include "lpsapi_event.h"
#include "lpsapi_series.h"
#include "lpsapi_corestubs.h"
#include "lpsapi_util.h"

#include "lps_util.h"
#include "lps_init.h"
#include "lps_event.h"
#include "lps_manrec.h"
#include "lps_xctlgser.h"
#include "lps_book.h"
#include "lps_service.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_debug.h"
#include "lps_signup.h"

#include "dvr_ctlg.h"
#include "dvr_setup.h"

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#include "pscadapterinterface.h"
#include "p37_ctlg.h"
#endif

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "service_api.h"
#endif

/*******************************************************************************
*                               Defines                                       *
******************************************************************************/

/*ULive00692598 maximum allowed reminders should be equal to the
    EPGE_NV_NUM_ALLOWED_BOOKINGS */
#define MAX_ALLOWED_REMINDERS ( EPGE_NV_NUM_ALLOWED_BOOKINGS )
#define INVALID_CARD_SLOT_NUMBER (0xFFFFFFFF)
#define CA_SERV_DATA_LENGTH (8)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_TAG (0x21)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH (6)
#define DEFAULT_MED_VALUE	(0)

#define TIME_DIFF_MAX (0x7FFFFFFF)

#define EPGE_LOCAL_XTV_BUFFER_SIZE 512

/* Size is mapped from MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN defined in config */
#ifdef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
#define MAX_GROUP_ID_STRING_LENGTH ( MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN )
#else
#define MAX_GROUP_ID_STRING_LENGTH  74
#endif

/*ULive00692598 maximum allowed auto tune programs should be equal to the
    EPGE_NV_NUM_ALLOWED_BOOKINGS */
#define MAX_ALLOWED_AUTO_TUNE_PROGRAM ( EPGE_NV_NUM_ALLOWED_BOOKINGS )

/* 5th bit in XTV record replay descriptor(size 8bits) is catch up bit */
#define CATCH_UP_BIT_MASK  0x10

/* 7th bit in XTV record replay descriptor(size 8bits) is restart bit */
#define RESTART_BIT_MASK  0x40

#define XCATLOG_PROPERTY_FROM_CONTENT_TYPE(content_type) \
    (content_type == CONTENT_TYPE_TRAILERS) ? E_XCATALOG_PROP_IS_TRAILER :\
    ((content_type == CONTENT_TYPE_HELP_VIDEO) ? E_XCATALOG_PROP_HELP_VIDEO :\
    ((content_type == CONTENT_TYPE_MARKETING_VIDEO) ? \
        E_XCATALOG_PROP_IS_MARKETING_VIDEO : XCATALOG_PROP_ILLEGAL))

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

typedef struct _EPG_PRIVATE_DATA_INFO
{
    XPROGRAM_ID program_id;
    UBYTE       catalog_data[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN];
}EPG_PRIVATE_DATA_INFO;

/*******************************************************************************
*                            Static Variables                                 *
******************************************************************************/

/* XTV EPG private data memory description */
static XTV_PRIVATE_DATA_ITEM_DESC f_xtv_private_catalog_item_desc[] =
    {
        {XTV_BISS_CONFIG,MAX_CATALOG_BISS_CONFIG_LENGTH},
        {XTV_EPG_INFO_BIT,EPGE_MAX_EPG_BIT_INFO_LENGTH},
        {XTV_EPG_PURCHASE_FAIL_INFO,EPGE_MAX_EPG_PURCHASE_FAIL_INFO_LEN}
    };

/* XTV Event Generic buffers (Title, Synposis, etc) */
static XUCHAR f_xtv_buffer[EPGE_LOCAL_XTV_BUFFER_SIZE];

/* XTV Catalog Handlers to represent the various XTV Scheduler view */

/* XTV catalog handler for retrieve the items from General XTV Scheduler view */
static XCATHANDLE f_general_cat_handle = XCATHANDLE_ILLEGAL;

/* XTV catalog handler for retrieve the items from XTV Scheduler view after applying filter*/
static XCATHANDLE f_filter_cat_handle = XCATHANDLE_ILLEGAL;

/* XTV catalog handler for retrieve the items from Review buffer XTV Scheduler view*/
static XCATHANDLE f_review_buffer_cat_handle = XCATHANDLE_ILLEGAL;

/* XTV catalog handler for retrieve the items with E_XFILTER_BOOKED_CURR_RECORDING
    filter to XTV Scheduler view*/
static XCATHANDLE f_booked_programs_cat_handle = XCATHANDLE_ILLEGAL;

/* XTV catalog handler for retrieve the items with RECORDED filter from XTV Scheduler view*/
static XCATHANDLE f_recorded_programs_cat_handle = XCATHANDLE_ILLEGAL;

/* XTV catalog handler for retrieve the items with HIDDEN filter from XTV Scheduler view*/
static XCATHANDLE f_hidden_cat_handle = XCATHANDLE_ILLEGAL;

/* XTV catalog handler for retrieve the items with E_XFILTER_BOOKED_CURR_RECORDING
    filter to XTV Scheduler view*/
static XCATHANDLE f_downloaded_programs_cat_handle = XCATHANDLE_ILLEGAL;

/* Auto tune  timer */
static XTV_EVENT_AUTO_TUNE_TIMER_INFO f_auto_tune_programs[MAX_ALLOWED_AUTO_TUNE_PROGRAM];

/* Remind Notify list */
static XTV_EVENT_REMIND_NOTIFY_INFO f_remind_notify_programs[MAX_ALLOWED_REMINDERS];

static UBYTE    fReminded               = FALSE;
static USHORT   fPendingReminders       = 0;
static USHORT   fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
static UBYTE    f_rem_list_created      = FALSE;

/* Stores the last retrieved XTV event catalog data of EPG private data catalog property
    as E_XCATALOG_PROP_EPG_PRIVATE_DATA is secondary catalog property(XTV always gets from disk) */
static EPG_PRIVATE_DATA_INFO f_event_private_data_cache     = {0};

#ifdef FEATURE_USB_XTVLITE
static BOOLEAN f_is_engine_state_changed = FALSE;
#endif /* FEATURE_USB_XTVLITE */

/*******************************************************************************
*                        Local Function Prototypes                            *
******************************************************************************/
static STATUS HandleXTVNotifications(_in_ void* payload, BOOLEAN is_propagate);
static void handleXTVEventRecordNotification(LOCATOR *loc, XULONG notification_reason,
    XULONG extra_data, BOOLEAN is_propagate);

static void handleXTVReminderNotification(LOCATOR *loc);
static STATUS AutoTuneTimerProc (_in_ TIMEUTIL_TIMER *timer);
static XSTATUS SetXTVEventStringTypeProperty(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XCATALOG_PROP property_name,
    _in_ XUCHAR *property_string);

static XSTATUS GetXTVEventStringTypeProperty(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XCATALOG_PROP property_name,
    _out_ XUCHAR *property_string, _out_ XUSHORT *property_string_length);

static XSTATUS GetXTVEventDataProperty(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XCATALOG_PROP property_name,
    _out_ XDATA *property_data);

static XSTATUS SetXTVEventMaximumEntitlementDate(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ ULONG entitlement_duration);

static XSTATUS SetXTVEventBooleanProperty(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XCATALOG_PROP property_name,
    _in_ XBOOL property_value);

static XSTATUS
    GetXTVEventBooleanProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _out_ XBOOL *property_value);

static XSTATUS
    SetXTVEventNumberProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _in_ XULONG property_value);

static XSTATUS
    OpenXTVCatalog(_in_out_ XCATHANDLE *catalog_handle, _in_ XCLIENT_ID catalog_client_id,
        _in_ XUCHAR *catalog_name, _in_ XFILTER_FUNC_TYPE catalog_filter,
        _in_ XSORT_FUNC_TYPE catalog_sort);

static XSTATUS
    CloseXTVCatalog(_in_out_ XCATHANDLE *catalog_handle);

static XSTATUS
    GetXTVEventNumberProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _out_ XULONG *property_value);

static XSTATUS
    SetXTVEventDataProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _in_ XDATA *property_data);

static XSTATUS
    GetXTVEventPPVType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ PPV_TYPE *ppv_type);

static XSTATUS
    SetXTVEventPPVType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ PPV_TYPE ppv_type);

static XSTATUS
    SetXTVEventCaServiceData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ ULONG acount_slot_id, _in_ ULONG ca_service_id);

static XSTATUS
    GetXTVEventCaServiceData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ ULONG *acount_slot_id, _in_ ULONG *ca_service_id);

static void SetDefaultExpirationDateForPush(_in_ LOCATOR *xtv_locator);

static BOOLEAN
    IsCurrentlyRecording(XPROGHANDLE prog_handle, XCATHANDLE catalog);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
static BOOLEAN
    IsCurrentlyPTRecordingStopped(XPROGHANDLE prog_handle, XCATHANDLE catalog);
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

static XSTATUS
    SetXTVEventOPPVData(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ LPS_BOOKING_PURCHASE_INFO *ppv_data);

static XSTATUS
    SetXTVEventIPPVData(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ LPS_BOOKING_PURCHASE_INFO *ppv_data);

static void
    SetXTVEventContentInfo(_in_ LOCATOR *evt_loc,_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle);

static USHORT
    getXTVPrivateDataItemDesc(_in_ XTV_PRIVATE_DATA_ITEM_ID id, _out_ XTV_PRIVATE_DATA_ITEM_DESC **item_desc);

static void NotifyReminderToApplication(_in_ LPS_NOTIFY_REMINDER_PAYLOAD *payload);

static XSTATUS CheckAndUpdateEPGEventProperties(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle);

#ifdef FEATURE_HEP_BILL_ON_VIEW
static XSTATUS SetRentalExpiryForGroupContent(_in_ XULONG offer_id, _in_ XULONG rental_expiry_date);
#endif

/* Check if the event is already in auto tune program list */
static BOOLEAN
    IsEventInAutoTuneList (_in_ LOCATOR *xtv_event_loc);
#ifdef FEATURE_TARGETTED_PUSH

/* Check and update the targetted Xpush Group name based on SI language*/
static void CheckAndUpdateTargettedXpushGroupName(_in_ LOCATOR *xtv_event_loc);
#endif

/* Checks the PPV type and update the grace period accordingly */
static XSTATUS CheckAndUpdateGracePeriod(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ LOCATOR *xtv_locator);

/* Checks if the RB event is in the start guard time */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static XSTATUS IsRBEventInStartGuardTime(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_event_in_sgt);
#endif

static STATUS FindProgHandleByPropMatchString(_in_ XCATHANDLE cat_handle,
    _in_ UBYTE *string, _in_ ULONG xcat_property, _out_ XPROGHANDLE *prog_handle);

static XSTATUS UpdateOPPVIdentifier(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle);

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static void CreateLocatorParamsForPushEvent(_in_     ULONG upid,
                                                     _in_out_ LOCATOR_CREATION_PARAM *params);

static void GetPushEventLocatorFromParams(_in_out_ LOCATOR *event_loc,
                                                   _in_     LOCATOR_CREATION_PARAM *params);
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_USB_XTVLITE
static BOOLEAN IsEngineStateChanged(void);
#endif /* FEATURE_USB_XTVLITE */

static XSTATUS CreateContentIdentifier(_in_ UBYTE *content_id, _in_ UBYTE *content_instance_id,
                                        _in_ ULONG length, _out_ UBYTE *content_identifier);

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
static XSTATUS FillContentIdentifierFromCataLog(_in_ XCATHANDLE catalog_handle,
                                            _in_ XPROGHANDLE program_handle, _out_ LOCATOR *ip_event_locator);
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
/*******************************************************************************
*                  Public Function Definitions                                *
******************************************************************************/

XSTATUS LPS_API_XCtlgUpdateXtvEventFullyViewedStatus(_in_ XPROGRAM_ID prog_id ,
     _in_ BOOLEAN fully_viewed_status)
{
    XSTATUS                  xstatus                = XSTATUS_ERROR;
    XCATHANDLE               catalog_handle         = XCATHANDLE_ILLEGAL;
    XPROGHANDLE              program_handle         = XPROGHANDLE_ILLEGAL;
    LOCATOR                  xtv_event_locator      = {0};
    XTV_EVENT_RECORD_STATUS  record_status          = XTV_EVENT_RECORD_STATUS_UNKNOWN;
    XBOOL                    is_download            = XFALSE;
    XDOWNLOAD_BOOKING_STATUS download_status        = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xtv_event_locator.loc.xtv_prog_id = (ULONG)prog_id;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus ",
        " fully_viewed_status=%d, catalog_handle=%d prog_id=%d",
        fully_viewed_status, catalog_handle, prog_id));

    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &xtv_event_locator,
                &program_handle);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus: ",
        "LPSXCTLGSER_GetXTVEventProgramHandler program_handle=%d, xstatus=%d",
        program_handle, xstatus));

    /* Here, Fully viewed status is set based on the contents(VOD/RECORDED) it
     * recieves. If the content got is VOD contents then read the download status
     * and update the Fully viewed status accordingly. Otherwise read the
     * recorded status of RECORDED content and update the Fully viewed status */
    if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
    {
        if(fully_viewed_status == TRUE)
        {
            /* FullyViewedStatusproperty of XDOWNLOAD Event is updated,only if
             * the download is not going on */
            xstatus = LPSXCTLGSER_IsDownloadEvent(catalog_handle, program_handle,
                        &is_download);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus: ",
                "LPSXCTLGSER_IsDownloadEvent is_download=%d,xstatus=%d",
                is_download, xstatus));

            if((xstatus == XSTATUS_OK) && (is_download == TRUE))
            {
                xstatus = LPSXCTLGSER_GetXTVEventDownloadStatus(catalog_handle,
                            program_handle, &download_status);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus: ",
                    "LPSXCTLGSER_GetXTVEventDownloadStatus download_status=%d, xstatus=%d",
                    download_status,xstatus));

                if ((xstatus == XSTATUS_OK) &&
                    ((download_status == E_XDOWNLOAD_BOOKING_STATUS_ENDED) ||
                    (download_status == E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED)))
                {
                    xstatus = LPSXCTLGSER_SetXTVEventFullyViewedStatus(catalog_handle,
                                program_handle, TRUE);

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus: ",
                        "LPSXCTLGSER_SetXTVEventFullyViewedStatus xstatus=%d", xstatus));
                }
            }
            else
            {
                /* FullyViewedStatusproperty of XTVEVENT is updated,only if the
                 * recording is not going on*/
                xstatus = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle,
                            program_handle, &record_status);
                if( (xstatus == XSTATUS_OK)
                    && (record_status != XTV_EVENT_RECORD_STATUS_RECORDING)
                    && (record_status != XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING) )
                {
                    xstatus = LPSXCTLGSER_SetXTVEventFullyViewedStatus(catalog_handle,
                                program_handle, TRUE);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus: ",
                        " fully_viewed_status= %d,xstatus=%d",fully_viewed_status,xstatus));
                }
            }
        }
        else
        {
            xstatus = LPSXCTLGSER_SetXTVEventFullyViewedStatus(catalog_handle,
                        program_handle, FALSE);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus :",
                "fully_viewed_status= %d,xstatus=%d",fully_viewed_status,xstatus));
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgUpdateXtvEventFullyViewedStatus ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgCreateReminderListToNotify(void)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XTV_EVENT_LIST      xtv_evt_list            = {0};
    XTV_EVENT_FILTER    xtv_event_filter        = {0};
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         temp_prog_handle       = XPROGHANDLE_ILLEGAL;
    LOCATOR             loc                     = {0};
    NDS_TIME            ncurrent_time           = {0};
    NDS_TIME            nstart_time             = {0};
    ULONG               event_start_time        = 0;
    LONG                reminder_notify_time    = 0;
    LONG                diff_in_sec             = 0;
    ULONG               isaccepted              = FALSE;
    USHORT              remindex                = 0;
    USHORT              listsize                = 0;
    BOOLEAN             isEventStarted          = FALSE;
    BOOLEAN             tdt_acquired            = FALSE;
    XTV_EVENT_REMIND_STATUS evt_remind_status = XTV_EVENT_REMIND_STATUS_UNKNOWN;
    BOOLEAN             bat_acquired            = TRUE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgCreateReminderListToNotify", "Entry"));

    LPS_MUTEX_LOCK;

    tdt_acquired = LPSCONFIG_GetTDTAvailabilityStatus();

    /* ULive00692186 : list should be created once Engine received the BAT and
     * TDT notification. And this condition is not applicable for the projects,
     * for which the BAT notification is not mandatory */
    if (CLIENT_IsBATServicesSubsetOfOtherNetwork() == FALSE)
    {
        LPSSERVICE_GetSITableLoadStatus(BAT, &bat_acquired);
    }

    if(tdt_acquired == TRUE && f_rem_list_created == FALSE && bat_acquired == TRUE)
    {
        catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
        if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
        {
            xtv_event_filter.xtv_evt_filter_xfilter_type    = XTV_EVENT_XFILTER_TYPE_REMIND;
            xtv_event_filter.xtv_evt_filter_xsort_type      = XTV_EVENT_XSORT_TYPE_NONE;
            xtv_event_filter.xtv_evt_filter_mask            =
                        (XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK);

            xstatus = XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time);
            reminder_notify_time = (reminder_notify_time + 1)/1000;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XCtlgCreateReminderListToNotify: ",
                "ReminderNotifyTime[%d]", reminder_notify_time));

            xtv_evt_list.xtv_event_id_list = (XPROGRAM_ID *)APIMalloc(MAX_ALLOWED_REMINDERS * sizeof(XPROGRAM_ID));
            xtv_evt_list.xtv_event_id_list_size = MAX_ALLOWED_REMINDERS;

            if (NULL != xtv_evt_list.xtv_event_id_list)
            {
                /* Get the reminder event list from xtv */
                xstatus = LPS_API_GetEventList( &xtv_event_filter, &xtv_evt_list );
            }
            else
            {
                xstatus = XSTATUS_ERROR;
            }

            if(xstatus == XSTATUS_ERROR )
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                    "LPS_API_XCtlgCreateReminderListToNotify: ",
                    "Failed to Get the reminder event list from xtv"));
            }

            if(xstatus != XSTATUS_ERROR)
            {
                if(xtv_evt_list.xtv_event_id_list_size > MAX_ALLOWED_REMINDERS)
                {
                    listsize = MAX_ALLOWED_REMINDERS;
                }
                else
                {
                    listsize = xtv_evt_list.xtv_event_id_list_size;
                }

                for(remindex = 0; remindex < listsize; ++remindex)
                {
                    loc.loc_type        = LOCATOR_TYPE_XTV_EVENT;
                    loc.loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[remindex];

                    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                &loc, &temp_prog_handle);

                    LPS_UTIL_GetUtcNdsCurrentTime(&ncurrent_time);

                    xstatus |= LPSXCTLGSER_GetXTVEventStartTime(catalog_handle,
                                temp_prog_handle, &event_start_time);

                    xstatus |= LPSXCTLGSER_GetXTVEventRemindStatus(catalog_handle,
                                temp_prog_handle, &evt_remind_status);

                    APIAnsiTimeTypeToNdsTime( &event_start_time, &nstart_time);

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_XCtlgCreateReminderListToNotify: ",
                        "currenTime[0x%x:0x%x] evtStartTime[0x%x:0x%x] remindStatus[%d]",
                        ncurrent_time.mjd, ncurrent_time.mutc, nstart_time.mjd, nstart_time.mutc,
                        evt_remind_status));

                    if (LPS_TIMEUTIL_Diff(ncurrent_time, nstart_time) < 0)
                    {
                        APIAddSecondsToNdsTime(&nstart_time, -reminder_notify_time);

                        diff_in_sec = LPS_TIMEUTIL_Diff(ncurrent_time, nstart_time);

                        xstatus = LPSXCTLGSER_GetXTVEventReminderShownProp( catalog_handle,
                                temp_prog_handle, &isaccepted);

                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_XCtlgCreateReminderListToNotify: ",
                            "diff_in_sec[%d] ProgIDAdded[%d] Proghandle[%d] "
                            "fPendingReminders[%d] isaccepted[%d] xstatus[%d]",
                            diff_in_sec, xtv_evt_list.xtv_event_id_list[remindex],
                            temp_prog_handle, fPendingReminders, isaccepted, xstatus));
                    }
                    else
                    {
                        xstatus = XSTATUS_OK;
                        isEventStarted = TRUE;
                    }

                    if(xstatus == XSTATUS_OK)
                    {
                        /* check whether event falls on rem notifying time or is it
                         * already reminded and not accepted if sent earlier, then
                         * add it to engine list */
                        if((!isEventStarted) && ((diff_in_sec >= 0) ||
                            (XTV_EVENT_REMIND_STATUS_REMINDED == evt_remind_status)))
                        {
                            /* Adding into Engine Reminder Q, if not accepted */
                            if(isaccepted != TRUE)
                            {
                                f_remind_notify_programs[fPendingReminders].xtv_prog_handle = temp_prog_handle;
                                f_remind_notify_programs[fPendingReminders].valid_program   = TRUE;
                                ++fPendingReminders;

                                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                        "LPS_API_XCtlgCreateReminderListToNotify",
                                        "ReminderAdded => ProgID[%d] ProgHandle[%d] fPendingReminders[%d]",
                                        xtv_evt_list.xtv_event_id_list[remindex],
                                        temp_prog_handle,
                                        fPendingReminders ));

                            }
                            /* Adding into the Engine AutoTune Q, according to the autotune option */
                            LPSXCTLGSER_SetXTVEventReminderInfo(catalog_handle,temp_prog_handle, &loc);
                        }
                    }
                    isEventStarted = FALSE;
                } /* end for loop */

            }

            LPSXCTLGSER_UpdateReminders();
            if(xtv_evt_list.xtv_event_id_list != NULL)
            {
                APIFree(xtv_evt_list.xtv_event_id_list);
            }
            f_rem_list_created = TRUE;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XCtlgCreateReminderListToNotify",
                "f_rem_list_created [%d] xstatus[%d] fPendingReminders[%d]",
                f_rem_list_created, xstatus, fPendingReminders));

            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
       }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgCreateReminderListToNotify ", "Exit"));

    return xstatus;
}

BOOLEAN LPS_API_XCtlgGetServiceLocatorFromXtvLocator(_in_ LOCATOR *xtv_locator,
    _out_ LOCATOR *serv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN service_found = FALSE;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    LOCATOR evt_locator = {0};

    if ((NULL == xtv_locator) || (NULL == serv_locator))
    {
        return service_found;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetServiceLocatorFromXtvLocator", "Entry"));
    LPS_MUTEX_LOCK;

    if (xtv_locator->loc_type == LOCATOR_TYPE_XTV_EVENT)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator,
            &program_handle);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventSchedulerLocator(catalog_handle,
                program_handle, &evt_locator);
        }

        serv_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
        serv_locator->loc.srv_ref.service_id = evt_locator.loc.evt_ref.service_id;
        serv_locator->loc.srv_ref.transport_stream_id = evt_locator.loc.evt_ref.transport_stream_id;
        serv_locator->loc.srv_ref.original_network_id = evt_locator.loc.evt_ref.original_network_id;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XCtlgGetServiceLocatorFromXtvLocator: ", "xstatus[0x%x] Tripplet[%d:%d:%d] ",
            xstatus, serv_locator->loc.srv_ref.service_id,
            serv_locator->loc.srv_ref.transport_stream_id,
            serv_locator->loc.srv_ref.original_network_id));

        if (xstatus == XSTATUS_OK)
        {
            service_found = LPSSERVICE_IsServiceAvailable(serv_locator);
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XCtlgGetServiceLocatorFromXtvLocator: ",
            "Loc Type[%d] is not supported here", xtv_locator->loc_type));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetServiceLocatorFromXtvLocator ", "Exit"));

    return service_found;
}

XSTATUS LPS_API_XCtlgGetXTVEventStartTime(LOCATOR *xtv_locator,
    _out_ XULONG *evt_start_time)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventStartTime", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != xtv_locator)&(NULL != evt_start_time))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler (catalog_handle, xtv_locator,
                    &program_handle);
        xstatus  |= LPSXCTLGSER_GetXTVEventStartTime(catalog_handle,program_handle,
                    evt_start_time);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventStartTime ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgSetXTVEventExpiryDate(_in_ LOCATOR *prog_handle_loc,
    _in_ ULONG  expiration_date)
{
    XSTATUS xstatus=XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventExpiryDate", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != prog_handle_loc)
    {
        catalog_handle = f_general_cat_handle;
        xstatus=LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, prog_handle_loc,
                    &program_handle);
        if(xstatus == XSTATUS_OK)
        {
         xstatus=SetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_MED, expiration_date);
        }

        if(program_handle != XPROGHANDLE_ILLEGAL)
        {
         LPSXCTLGSER_FreeXTVEventProgramHandler(catalog_handle,&program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventExpiryDate ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgSetXTVEventExpiryDateForRB(_in_ LOCATOR *prog_handle_loc,
    _in_ ULONG  expiration_date)
{
    XSTATUS xstatus=XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventExpiryDateForRB", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != prog_handle_loc)
    {
        catalog_handle = f_review_buffer_cat_handle;
        xstatus=LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, prog_handle_loc,
                    &program_handle);
        if(xstatus == XSTATUS_OK)
        {
         xstatus=SetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_MED, expiration_date);
        }

        if(program_handle != XPROGHANDLE_ILLEGAL)
        {
         LPSXCTLGSER_FreeXTVEventProgramHandler(catalog_handle,&program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventExpiryDateForRB ", "Exit"));

    return xstatus;

}

XSTATUS LPS_API_XCtlgIsPPVOPPVContent(XPROGRAM_ID prog_id, XBOOL *is_ppv)
{
    XSTATUS             xstatus             =   XSTATUS_ERROR;
    XCATHANDLE          cat_handle          =   XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle         =   XPROGHANDLE_ILLEGAL;
    XULONG              content_bit         =    0;
    LOCATOR             xtv_loc;

    if (NULL == is_ppv)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgIsPPVOPPVContent", "Entry"));
    LPS_MUTEX_LOCK;

    /* This will be set only when the particular prog with prog_id is a PPV event. */
    *is_ppv = XFALSE;

    cat_handle=LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xtv_loc.loc.xtv_prog_id =prog_id;
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(cat_handle, &xtv_loc, &prog_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus |= GetXTVEventNumberProperty(cat_handle, prog_handle,
                        E_XCATALOG_PROP_FLAGS, (XULONG*) &content_bit);
        if ((XSTATUS_OK == xstatus) && (content_bit & CONTENT_BIT_IS_PPV_FLAG ))
        {
            xstatus = GetXTVEventBooleanProperty ( cat_handle, prog_handle,
                        E_XCATALOG_PROP_IPPV, is_ppv);
            if (XFALSE == *is_ppv)
            {
                xstatus |= GetXTVEventBooleanProperty ( cat_handle, prog_handle,
                            E_XCATALOG_PROP_OPPV, is_ppv);
            }
        }
    }
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgIsPPVOPPVContent ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgGetXTVPropPurchasePackets( _in_ XPROGRAM_ID prog_id,
    _out_ XDATA *property_data)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL purchase_packet_valid = XFALSE;
    LOCATOR xtv_loc;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVPropPurchasePackets", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle=LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xtv_loc.loc.xtv_prog_id =prog_id;
    if (xtv_loc.loc.xtv_prog_id != XPROGRAM_ID_ILLEGAL)
    {
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, &xtv_loc,
                    &program_handle);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if (xstatus == XSTATUS_OK)
            {
                GetXTVEventBooleanProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &purchase_packet_valid);

                if (purchase_packet_valid == XTRUE && property_data != NULL)
                {
                    xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_PURCHASE_PACKETS, (XDATA *)property_data);
                }
                else
                {
                    xstatus = XSTATUS_ERROR;

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_XCtlgGetXTVPropPurchasePackets",
                        " purchase_packet_valid = %d", purchase_packet_valid));
                }
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVPropPurchasePackets ", "Exit"));

    return xstatus;
}

BOOLEAN LPS_API_XCtlgIsCurrentlyRecording(_in_ LOCATOR *xtv_loc)
{
    BOOLEAN is_rec =FALSE;
    XSTATUS xstatus=XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgIsCurrentlyRecording", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != xtv_loc)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_loc,
            &program_handle);

        is_rec = IsCurrentlyRecording(program_handle, catalog_handle);

        if(program_handle != XPROGHANDLE_ILLEGAL)
        {
            LPSXCTLGSER_FreeXTVEventProgramHandler(catalog_handle, &program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgIsCurrentlyRecording ", "Exit"));

    return is_rec;
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
BOOLEAN LPS_API_XCtlgIsCurrentlyPTRecordingStopped(_in_ LOCATOR *xtv_loc)
{
    BOOLEAN is_rec =FALSE;
    XSTATUS xstatus=XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgIsCurrentlyPTRecordingStopped", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != xtv_loc)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_loc,
            &program_handle);

        is_rec = IsCurrentlyPTRecordingStopped(program_handle, catalog_handle);

        if(program_handle != XPROGHANDLE_ILLEGAL)
        {
            LPSXCTLGSER_FreeXTVEventProgramHandler(catalog_handle, &program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgIsCurrentlyPTRecordingStopped ", "Exit"));

    return is_rec;
}
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

XSTATUS LPS_API_XCtlgGetXTVEventRecordStatus(_in_ LOCATOR *xtv_locator,
    _out_ XTV_EVENT_RECORD_STATUS *record_status)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventRecordStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != xtv_locator) && (NULL != record_status))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
            xtv_locator, &program_handle);

        if (XSTATUS_OK == xstatus)
        {
            xstatus = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle,
                program_handle, record_status);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventRecordStatus ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgGetXTVLocatorFromIPLocator(_in_ LOCATOR  *ip_locator,
    _out_ LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    IP_EVENT_LOC ip_event_loc = {0};
    int num_items_found = 0;
    XLOCATOR_IP_PROGRAM ip_prog_loc = {0};
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle_list[XCATALOG_MAX_SAME_REF_ITEMS] = {XPROGHANDLE_ILLEGAL};

    if((NULL == ip_locator) || (NULL == xtv_locator))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorFromIPLocator: ",
            "returning with NULL PARAMETER"));
        return xstatus;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVLocatorFromIPLocator ", "Entry"));

    LPS_MUTEX_LOCK;

    ip_event_loc.catalogue_id       = ip_locator->loc.ip_evt_loc.catalogue_id;
    ip_event_loc.programme_id       = ip_locator->loc.ip_evt_loc.programme_id;
    ip_event_loc.group_programme_id = ip_locator->loc.ip_evt_loc.group_programme_id;

    xstatus = APIXLocatorIPEventMake(ip_event_loc, &ip_prog_loc);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVLocatorFromIPLocator: ",
        "APIXLocatorIPEventMake xstatus[%d]",xstatus));

    if (xstatus == XSTATUS_OK)
    {
        cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_FindAllRefEventsByIpProgramLoc(cat_handle,
                    &ip_prog_loc, &num_items_found, prog_handle_list);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSXCTLGSER_GetXTVLocatorFromIPLocator : ",
            "LPSXCTLGSER_FindAllRefEventsByIpProgramLoc: xstatus[%d] num_items_found[%d]",
            xstatus, num_items_found));
    }

    if ((xstatus == XSTATUS_OK) && (num_items_found != 0))
    {
        xstatus = LPSXCTLGSER_GetXTVEventLocator(cat_handle,
                         prog_handle_list[0], xtv_locator);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSXCTLGSER_GetXTVLocatorFromIPLocator : ",
            "LPSXCTLGSER_GetXTVEventLocator: xstatus[%d]",xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVLocatorFromIPLocator ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgGetXTVLocatorFromFileName(_in_ UBYTE *file_name,
    _in_ USHORT folder_name_length, _out_ LOCATOR *xtv_loc)
{
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorFromFileName", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != file_name) && (NULL != xtv_loc))
    {
        cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVLocatorFromFileName(cat_handle,
            file_name, folder_name_length, xtv_loc);
    }

   LPS_MUTEX_UNLOCK;
   LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorFromFileName ", "Exit"));

   return xstatus;
}

XSTATUS LPS_API_XCtlgGetXTVEventFileName(_in_ LOCATOR *xtv_loc, _out_ XUCHAR *file_name,
    _in_out_ XUSHORT *length)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventFileName", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != xtv_loc) && (NULL != file_name) && (NULL != length))
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_loc, &program_handle);

        if(XPROGHANDLE_ILLEGAL != program_handle)
        {
            xstatus = LPSXCTLGSER_GetXTVEventFileName(catalog_handle, program_handle,
                file_name, length);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventFileName ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgSetXTVEventPPVType(_in_ LOCATOR *xtv_locator, _in_ PPV_TYPE ppv_type)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL == xtv_locator)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventPPVType", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator,
                &program_handle);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = SetXTVEventPPVType(catalog_handle, program_handle, ppv_type);

        if(program_handle!= XPROGHANDLE_ILLEGAL)
        {
            LPSXCTLGSER_FreeXTVEventProgramHandler(catalog_handle, &program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventPPVType ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgSetXTVEventFinalExpirationDate(_in_ LOCATOR *xtv_locator,
    _in_ ULONG final_expiration_date)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL == xtv_locator)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventFinalExpirationDate", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = f_general_cat_handle;
    xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator,
                &program_handle);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPSXCTLGSER_SetXTVEventFinalExpirationDate(catalog_handle,
            program_handle, final_expiration_date);

        if(program_handle!= XPROGHANDLE_ILLEGAL)
        {
            LPSXCTLGSER_FreeXTVEventProgramHandler(catalog_handle, &program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventFinalExpirationDate ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB(_in_ LOCATOR *xtv_locator,
    _in_ ULONG final_expiration_date)
{
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL == xtv_locator)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = f_review_buffer_cat_handle;
    xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator,
                &program_handle);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPSXCTLGSER_SetXTVEventFinalExpirationDate(catalog_handle,
            program_handle, final_expiration_date);

        if(program_handle!= XPROGHANDLE_ILLEGAL)
        {
            LPSXCTLGSER_FreeXTVEventProgramHandler(catalog_handle, &program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgDeleteAllItemsByFilterData(_in_ XULONG filter_data,
    _in_ XFILTER_FUNC_TYPE catalog_filter, _in_ XSORT_FUNC_TYPE catalog_sort)
{
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS status = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgDeleteAllItemsByFilterData", "Entry"));
    LPS_MUTEX_LOCK;

    cat_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();

    status = LPSXCTLGSER_SetFilterData(cat_handle,filter_data);
    status |= LPSXCTLGSER_SetXTVCatalogFilterAndSort(cat_handle, catalog_filter,
                catalog_sort);

    if(status == XSTATUS_OK)
    {
        status =LPSXCTLGSER_XTVCatalogDeleteAllItems(cat_handle);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgDeleteAllItemsByFilterData ", "Exit"));

    return status;
}

/* Get the Estimated Free Disk size in Kilo bytes(KB)  */
XSTATUS LPS_API_XCtlgGetApproxFreeDiskSize(_in_ XLONG xfilter_type,
    _in_ XBOOL add_deleted, _in_ XBOOL remove_booked, _out_ XULONG *disk_size)
{
    XSTATUS status = XSTATUS_PARAM_ERROR;
    XCATHANDLE cat_handle = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetApproxFreeDiskSize", "Entry"));
    LPS_MUTEX_LOCK;

    if(disk_size != NULL)
    {
        if(xfilter_type == E_XFILTER_NONE)
        {
            cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        }
        else if(xfilter_type == E_XFILTER_BOOKED_CURR_RECORDING)
        {
            cat_handle = LPSXCTLGSER_GetXTVBookedprogramCatalogHandle();
        }
        else
        {
            cat_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
            LPSXCTLGSER_SetXTVCatalogFilterAndSort(cat_handle,
                (XFILTER_FUNC_TYPE)xfilter_type, E_XSORT_NONE);
        }
        status = LPSXCTLGSER_GetApproxFreeDiskSize(cat_handle , add_deleted ,
                    remove_booked, disk_size);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetApproxFreeDiskSize ", "Exit"));

    return status;
}

/* Get the Estimated Disk Duration of booked programs in seconds  */
XSTATUS LPS_API_XCtlgGetApproxEstimatedDiskDuration(_out_ XLONG *disk_duration)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;
    XCATHANDLE cat_handle = 0;
    XPROGHANDLE xtv_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE xtv_next_prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG event_duration = 0;
    XLONG duration = 0;
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

    if (NULL == disk_duration)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetApproxEstimatedDiskDuration", "Entry"));
    LPS_MUTEX_LOCK;

    /* Using the already opened catalog for Booked programs */
    cat_handle = LPSXCTLGSER_GetXTVBookedprogramCatalogHandle();
    xstatus = LPSXCTLGSER_OpenXTVEventList(cat_handle, E_XSORT_NONE, &xtv_prog_handle);

    while((xstatus == XSTATUS_OK) && (xtv_prog_handle != XPROGHANDLE_ILLEGAL))
    {
        xstatus = LPSXCTLGSER_GetXTVEventRecordStatus(cat_handle, xtv_prog_handle,
                    &record_status);

        if(xstatus == XSTATUS_OK  && record_status == XTV_EVENT_RECORD_STATUS_RECORD)
        {
            xstatus = LPSXCTLGSER_GetXTVEventDuration(cat_handle, xtv_prog_handle,
                    &event_duration);
            if (xstatus == XSTATUS_OK)
            {
                duration += event_duration;
            }
        }

        xstatus = LPSXCTLGSER_GetXTVEventListNextProgramHandler(cat_handle,
                    xtv_prog_handle, &xtv_next_prog_handle);
        if((xstatus != XSTATUS_OK) || (xtv_next_prog_handle == XPROGHANDLE_ILLEGAL))
        {
            break;
        }

        xtv_prog_handle = xtv_next_prog_handle;
        xtv_next_prog_handle = XPROGHANDLE_ILLEGAL;
    }

    /*xtv returns duration in milliseconds, So convert milliseconds to seconds*/
    *disk_duration = duration / MILI_PER_SEC;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XCtlgGetApproxEstimatedDiskDuration :",
        " Total duration = %ld", *disk_duration ));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetApproxEstimatedDiskDuration ", "Exit"));

    return XSTATUS_OK;
}

#ifdef FEATURE_XPUSH
XSTATUS LPS_API_XCtlgGetXTVLocatorByUCrid(_in_ ULONG ucrid, _out_ LOCATOR *xtv_locator)
{
    CRID_INFO crid_info = {0};
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL ;
    XULONG event_list_size = 0;
    ULONG event_list_counter = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN ucrid_found = FALSE;

    if(NULL == xtv_locator)
    {
        return xstatus;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorByUCrid", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
    xstatus = LPSXCTLGSER_SetXTVCatalogFilterAndSort(catalog_handle,
                E_XFILTER_ALL_BY_QUOTA, E_XSORT_SIGNUP_HANDLE);

    if(xstatus == XSTATUS_OK)
    {
        xstatus =LPSXCTLGSER_SetFilterData(catalog_handle, XQUOTA_ID_NETWORK);
        if(xstatus == XSTATUS_OK)
        {
            xstatus= LPSXCTLGSER_GetXTVEventListSize(catalog_handle, &event_list_size);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XCtlgGetXTVLocatorByUCrid: ",
                "LPSXCTLGSER_GetXTVEventListSize  xstatus =%d event_list_size =%d",
                xstatus, event_list_size));
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XCtlgGetXTVLocatorByUCrid: ",
                "LPSXCTLGSER_SetFilterData failed"));
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XCtlgGetXTVLocatorByUCrid: ",
            "LPSXCTLGSER_SetXTVCatalogFilterAndSort failed"));
    }

    for(event_list_counter = 0; event_list_counter < event_list_size && xstatus == XSTATUS_OK;
            event_list_counter++)
    {
        xstatus = LPSXCTLGSER_GetXTVEventListIndexedProgramHandler(catalog_handle,
                    event_list_counter, &program_handle);
        if((xstatus == XSTATUS_OK) && (program_handle != XPROGHANDLE_ILLEGAL))
        {
            xstatus = LPSXCTLGSER_GetXTVEventCridInfo(catalog_handle,program_handle,
                        &crid_info);
            if(xstatus == XSTATUS_OK && crid_info.upid == ucrid)
            {
                ucrid_found = TRUE;
                LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle, xtv_locator);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XCtlgGetXTVLocatorByUCrid: ", "ucrid found "));
                break;
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XCtlgGetXTVLocatorByUCrid: ", "LPSXCTLGSER_GetXTVEventCridInfo failed"));
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorByUCrid: ",
                "LPSXCTLGSER_GetXTVEventListIndexedProgramHandler failed"));
        }
    }

    if (FALSE == ucrid_found)
    {
        xstatus = XSTATUS_ERROR;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorByUCrid ", "Exit"));
    return xstatus;
}
#endif /* FEATURE_XPUSH */

XSTATUS LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus(
                                _in_ XPROGRAM_ID prog_id,
                                _in_ XBOOL is_playback_recommended)
{
    XSTATUS xstatus = XSTATUS_ERROR;
#ifdef FEATURE_IP_PDL
    LOCATOR     xtv_loc;
    XCATHANDLE         catalog_handle      = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE       program_handle      = XPROGHANDLE_ILLEGAL   ;

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus ", "Entry"));

    catalog_handle=LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xtv_loc.loc.xtv_prog_id = prog_id;
    xtv_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, &xtv_loc,
                &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_PLAYBACK_RECOMMENDED, is_playback_recommended);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus: ",
        "status[%d] prog_id[0x%x], is_playback_recommended[%d]", xstatus, prog_id,is_playback_recommended));


    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus ", "Exit"));

    LPS_MUTEX_UNLOCK;
#endif/*FEATURE_IP_PDL*/
    return xstatus;
}

XSTATUS LPS_API_XCtlgGetXTVEventTempProperty(_in_ LOCATOR *xtv_event_loc,
    _out_ XBOOL *is_temp)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XCtlgGetXTVEventTempProperty ", "Entry"));

    if ((xtv_event_loc != NULL) && (is_temp != NULL))
    {
        catalog_handle=LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle,
            xtv_event_loc, &program_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventTempProperty(catalog_handle,
                program_handle, is_temp);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XCtlgGetXTVEventTempProperty: ",
            "status[%d] is_temp[%d]", xstatus, *is_temp));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XCtlgGetXTVEventTempProperty ", "Exit"));
    LPS_MUTEX_UNLOCK;

    return xstatus;
}


/* Function to initialize unitialized global variables */
void LPSXCTLGSER_InitGlobals(void)
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPSXCTLGSER_InitGlobals ", "Entry"));

    memset( f_xtv_buffer, 0, EPGE_LOCAL_XTV_BUFFER_SIZE * sizeof(XUCHAR));
    memset( f_auto_tune_programs, 0,
            MAX_ALLOWED_AUTO_TUNE_PROGRAM * sizeof(XTV_EVENT_AUTO_TUNE_TIMER_INFO));
    memset( f_remind_notify_programs, 0,
            MAX_ALLOWED_REMINDERS * sizeof(XTV_EVENT_REMIND_NOTIFY_INFO));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPSXCTLGSER_InitGlobals ", "Exit"));
}

XSTATUS LPSXCTLGSER_CloseAllCatalogs(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_CloseXTVGeneralCatalog();
    xstatus |= LPSXCTLGSER_CloseXTVFilterCatalog();
    xstatus |= LPSXCTLGSER_CloseXTVReviewBufferCatalog();
    xstatus |= LPSXCTLGSER_CloseXTVBookedprogramCatalog();
    xstatus |= LPSXCTLGSER_CloseXTVRecordedprogramCatalog();
    xstatus |= LPSXCTLGSER_CloseXTVHiddenCatalog();

    return xstatus;
}


XSTATUS LPSXCTLGSER_OpenGeneralCatalogs(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_OpenXTVGeneralCatalog();
    xstatus |= LPSXCTLGSER_OpenXTVFilterCatalog();
    xstatus |= LPSXCTLGSER_OpenXTVBookedprogramCatalog();
    xstatus |= LPSXCTLGSER_OpenXTVHiddenCatalog();

    return xstatus;
}

XSTATUS LPSXCTLGSER_OpenPVRCatalogs(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_OpenXTVReviewBufferCatalog();
    xstatus |= LPSXCTLGSER_OpenXTVRecordedprogramCatalog();

    return xstatus;
}


/* General XTV catalog view */
/* Open the unfiltered general catalog view*/
XSTATUS LPSXCTLGSER_OpenXTVGeneralCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;

    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = OpenXTVCatalog(&f_general_cat_handle, lps_xtv_client_id,
                    (XUCHAR *)XTV_SIM_CATALOG_GENERAL, E_XFILTER_NONE, E_XSORT_TIME);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_OpenXTVGeneralCatalog: ",
            "Failed to Get the application client ID from cache"));
    }

    return xstatus;
}

/* Get the unfiltered general catalog handler */
XCATHANDLE LPSXCTLGSER_GetXTVGeneralCatalogHandle(void)
{
    return f_general_cat_handle;
}

/* Close the unfiltered general catalog view */
XSTATUS LPSXCTLGSER_CloseXTVGeneralCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_general_cat_handle);
    return xstatus;
}

/* Open the filterable XTV catalog view */
XSTATUS LPSXCTLGSER_OpenXTVFilterCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;

    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = OpenXTVCatalog(&f_filter_cat_handle, lps_xtv_client_id,
                    (XUCHAR *)XTV_SIM_CATALOG_FILTER, E_XFILTER_NONE, E_XSORT_TIME);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_OpenXTVFilterCatalog: ",
            "Failed to Get the application client ID from cache"));
    }
    return xstatus;
}

/* Get the filtered catalog handler */
XCATHANDLE LPSXCTLGSER_GetXTVFilterCatalogHandle(void)
{
    return f_filter_cat_handle;
}

/* Close the filtered catalog view */
XSTATUS LPSXCTLGSER_CloseXTVFilterCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_filter_cat_handle);
    return xstatus;
}

/* Open the review Buffer XTV catalog view */
XSTATUS LPSXCTLGSER_OpenXTVReviewBufferCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;

    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = OpenXTVCatalog(&f_review_buffer_cat_handle, lps_xtv_client_id,
                    (XUCHAR *)XTV_SIM_CATALOG_REVIEW_BUFFER,
                    E_XFILTER_REVIEW_BUFFER_BODY_ONLY, E_XSORT_TIME);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_OpenXTVReviewBufferCatalog: ",
            "Failed to Get the application client ID from cache"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_OpenXTVReviewBufferCatalog: ",
        "status[%d] RBcatalog[0x%x]", xstatus, f_review_buffer_cat_handle));

    return xstatus;
}

/* Open the Review Buffer catalog handler */
XCATHANDLE LPSXCTLGSER_GetXTVReviewBufferCatalogHandle(void)
{
    return f_review_buffer_cat_handle;
}

/* Close the review buffer catalog view */
XSTATUS LPSXCTLGSER_CloseXTVReviewBufferCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_review_buffer_cat_handle);
    return xstatus;
}


/* Open the booked program XTV catalog view handler */
XSTATUS LPSXCTLGSER_OpenXTVBookedprogramCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;

    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = OpenXTVCatalog(&f_booked_programs_cat_handle, lps_xtv_client_id,
                     (XUCHAR *)XTV_SIM_CATALOG_BOOKED_PROGRAMS,
                     E_XFILTER_BOOKED_CURR_RECORDING, E_XSORT_TIME);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "LPSXCTLGSER_OpenXTVBookedprogramCatalog: ",
            "Failed to Get the application client ID from cache"));
    }
    return xstatus;
}

/* Get the booked program catalog view handler */
XCATHANDLE LPSXCTLGSER_GetXTVBookedprogramCatalogHandle(void)
{
    return f_booked_programs_cat_handle;
}

/* Close thebooked program catalog view handler */
XSTATUS LPSXCTLGSER_CloseXTVBookedprogramCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_booked_programs_cat_handle);
    return xstatus;
}

/* Open the Recorded program catalog view handler */
XSTATUS LPSXCTLGSER_OpenXTVRecordedprogramCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XFILTER_FUNC_TYPE filter_type = E_XFILTER_RECORDED;
    XSORT_FUNC_TYPE sort_type = E_XSORT_TIME;

    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);
    if (xstatus == XSTATUS_OK)
    {
        CLIENT_GetStaticRecordedProgramCatalogInfo(&filter_type, &sort_type);
        xstatus = OpenXTVCatalog(&f_recorded_programs_cat_handle, lps_xtv_client_id,
                     (XUCHAR *)XTV_SIM_CATALOG_RECORDED, filter_type, sort_type);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "LPSXCTLGSER_OpenXTVRecordedprogramCatalog: ",
            "Failed to Get the application client ID from cache"));
    }
    return xstatus;
}

/* Get the Recorded program catalog view handler */
XCATHANDLE LPSXCTLGSER_GetXTVRecordedprogramCatalogHandle(void)
{
    return f_recorded_programs_cat_handle;
}

/* Close the Recorded program catalog view handler */
XSTATUS LPSXCTLGSER_CloseXTVRecordedprogramCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_recorded_programs_cat_handle);
    return xstatus;
}


/* Open the hidden XTV catalog view handler */
XSTATUS LPSXCTLGSER_OpenXTVHiddenCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;

    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = OpenXTVCatalog(&f_hidden_cat_handle, lps_xtv_client_id,
                     (XUCHAR *)XTV_SIM_CATALOG_HIDDEN, E_XFILTER_HIDDEN, E_XSORT_NONE);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_OpenXTVHiddenCatalog: ",
            "Failed to Get the application client ID from cache"));
    }
    return xstatus;
}

/* Get the hidden program catalog handler */
XCATHANDLE LPSXCTLGSER_GetXTVHiddenCatalogHandle(void)
{
    return f_hidden_cat_handle;
}

/* Close the review buffer catalog view */
XSTATUS LPSXCTLGSER_CloseXTVHiddenCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_hidden_cat_handle);
    return xstatus;
}

/* Open the downloaded program XTV catalog view handler */
XSTATUS LPSXCTLGSER_OpenXTVDownloadedprogramCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;

    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = OpenXTVCatalog(&f_downloaded_programs_cat_handle, lps_xtv_client_id,
                     (XUCHAR *)XTV_SIM_CATALOG_DOWNLOADED,
                     E_XFILTER_DOWNLOADED_REGULAR_EVENTS, E_XSORT_NONE);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "LPSXCTLGSER_OpenXTVDownloadedprogramCatalog: ",
            "Failed to Get the application client ID from cache"));
    }
    return xstatus;
}


/* Get the downloaded program catalog view handler */
XCATHANDLE LPSXCTLGSER_GetXTVDownloadedprogramCatalogHandle(void)
{
    return f_downloaded_programs_cat_handle;
}

/* Close the downloaded program catalog view handler */
XSTATUS LPSXCTLGSER_CloseXTVDownloadedprogramCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = CloseXTVCatalog(&f_downloaded_programs_cat_handle);
    return xstatus;
}


/* Basic catalog view operations */
/* Lock the catalog view */
XSTATUS LPSXCTLGSER_LockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

#ifdef PSC_LOCK_SUPPORT
    xstatus = XWRAP_CATALOG_Lock(catlog_handle);
#else
    xstatus = XSTATUS_OK;
#endif

    return xstatus;
}

/* unlock the catalog view */
XSTATUS LPSXCTLGSER_UnLockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

#ifdef PSC_LOCK_SUPPORT
    xstatus = XWRAP_CATALOG_Unlock(catlog_handle);
#else
    xstatus = XSTATUS_OK;
#endif

    return xstatus;
}

/* Set the client id for the catalog view so that any updates w.r.t to the client
 * will be notified
 */
XSTATUS LPSXCTLGSER_SetXTVCatalogClientId(_in_ XCATHANDLE catlog_handle,
    _in_ XCLIENT_ID catalog_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = XWRAP_CATALOG_SetClient(catlog_handle, catalog_client_id);
        LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "LPSXCTLGSER_SetXTVCatalogClientId :", "Failed to Lock the catalog view"));
    }
    return xstatus;
}

/* Get the catalog view client id */
XSTATUS LPSXCTLGSER_GetXTVCatalogClientId(_in_ XCATHANDLE catlog_handle,
        _in_out_ XCLIENT_ID *catalog_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(catalog_client_id != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_GetClient(catlog_handle, catalog_client_id);
            LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_GetXTVCatalogClientId: ", "Failed to Lock the catalog view"));
        }
    }
    return xstatus;
}

/* Set the catalog xfilter extra data which needs to applied eg. filter quota*/
XSTATUS LPSXCTLGSER_SetFilterData(_in_ XCATHANDLE cat_handle, _in_ XULONG data)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_LockXTVCatalog(cat_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = XWRAP_CATALOG_SetFilterData(cat_handle, data);
        LPSXCTLGSER_UnLockXTVCatalog(cat_handle);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_SetFilterData ",
            "[XWRAP_CATALOG_SetFilterData]:xstatus =%d", xstatus));
    }
    return xstatus;
}

/* Set the catalog xfilter and xsort to the filter catalog view */
XSTATUS LPSXCTLGSER_SetXTVCatalogFilterAndSort(_in_ XCATHANDLE catlog_handle,
    _in_ XFILTER_FUNC_TYPE catalog_filter, _in_ XSORT_FUNC_TYPE catalog_sort)
{
    XSTATUS xstatus = XSTATUS_OK;
    static XFILTER_FUNC_TYPE last_catalog_filter = E_XFILTER_NONE;
    /* Used this sort type while opening the Filtered catalog */
    static XSORT_FUNC_TYPE last_catalog_sort   = E_XSORT_TIME;
#ifdef FEATURE_USB_XTVLITE
    XBOOL is_engine_stat_changed = XFALSE;

    is_engine_stat_changed = IsEngineStateChanged();
#endif/* FEATURE_USB_XTVLITE */

    if ((catalog_filter != last_catalog_filter) ||(catalog_sort != last_catalog_sort)
#ifdef FEATURE_USB_XTVLITE
        || (XTRUE == is_engine_stat_changed)
#endif/* FEATURE_USB_XTVLITE */
        )
    {
        /* Assuming always the catalog handle is for the Filtered catalog */
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_FilterSortType(catlog_handle, catalog_filter,
                        catalog_sort);

            if(xstatus == XSTATUS_OK)
            {
                last_catalog_filter = catalog_filter;
                last_catalog_sort = catalog_sort;

#ifdef FEATURE_USB_XTVLITE
                /* ULive02067676 - Reset the engine system state change to FALSE to avoid applying filter with XTV everytime */
                LPSXCTLGSER_SetEngineStateChange(FALSE);
#endif/* FEATURE_USB_XTVLITE */
            }

            LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_SetXTVCatalogFilterAndSort :",
                "Failed to Lock the catalog view"));
        }
    }

    return xstatus;
}

/* Delete all items from the view */
XSTATUS LPSXCTLGSER_XTVCatalogDeleteAllItems(_in_ XCATHANDLE catlog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = XWRAP_CATALOG_DeleteAll(catlog_handle);
        LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "LPSXCTLGSER_XTVCatalogDeleteAllItems :", "Failed to Lock the catalog view"));
    }
    return xstatus;
}

/* Event list retrieval from the XTV Scheduler */
/* open the catalog view from the list generation as per the sort requested by the client */
XSTATUS LPSXCTLGSER_OpenXTVEventList(_in_ XCATHANDLE catalog_handle,
    _in_ XSORT_FUNC_TYPE event_list_sort_type, _out_ XPROGHANDLE *program_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(program_handle != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_FindFirstType(catalog_handle, event_list_sort_type,
                        program_handle);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_OpenXTVEventList:",
                "Failed to Lock the catalog view"));
        }
  }
    return xstatus;
}

/* Get the List size from the catalog view */
XSTATUS LPSXCTLGSER_GetXTVEventListSize(_in_ XCATHANDLE catlog_handle,
    _out_ XULONG *event_list_size)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(event_list_size != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_GetNumItems(catlog_handle, event_list_size);

            LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_GetXTVEventListSize :", "Failed to Lock the catalog view"));
        }
    }
    return xstatus;
}

/* Get the program handler from the list index */
XSTATUS LPSXCTLGSER_GetXTVEventListIndexedProgramHandler(_in_ XCATHANDLE catlog_handle,
    _in_ XULONG event_list_index, _out_ XPROGHANDLE *program_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(program_handle != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_GetItem(catlog_handle, program_handle,
                        event_list_index);
              LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_GetXTVEventListIndexedProgramHandler :",
                "Failed to Lock the catalog view"));
        }
    }
    return xstatus;
}

/* Get the next program handler from the list using current program handler */
XSTATUS LPSXCTLGSER_GetXTVEventListNextProgramHandler(_in_ XCATHANDLE catlog_handle,
    _in_ XPROGHANDLE current_program_handle, _out_ XPROGHANDLE *next_program_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(next_program_handle != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            /* Get Next program handle by using E_XSORT_NONE as existing sort type is untouched */
            xstatus = XWRAP_CATALOG_FindNextType(catlog_handle, E_XSORT_NONE,
                current_program_handle, next_program_handle);
            LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
             LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventListNextProgramHandler",
                ":Failed to Lock the catalog view"));
        }
    }
    return xstatus;
}

/* Get the previous program handler from the list using current program handler */
XSTATUS LPSXCTLGSER_GetXTVEventListPreviousProgramHandler(_in_ XCATHANDLE catlog_handle,
    _in_ XPROGHANDLE current_program_handle, _out_ XPROGHANDLE *previous_program_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(previous_program_handle != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            /* Get Next program handle by using E_XSORT_NONE as existing sort type is untouched */
            xstatus = XWRAP_CATALOG_FindPrevType(catlog_handle, E_XSORT_NONE,
                        current_program_handle, previous_program_handle);
            LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
             LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_GetXTVEventListPreviousProgramHandler :",
                "Failed to Lock the catalog view"));
        }
    }
    return xstatus;
}

/* Get the program handler from the list using program id */
XSTATUS LPSXCTLGSER_GetXTVEventProgramHandler(_in_ XCATHANDLE catlog_handle,
    _in_ LOCATOR *event_locator, _out_ XPROGHANDLE *program_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(program_handle != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_FindById(catlog_handle, program_handle,
                        (event_locator->loc).xtv_prog_id);
            LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_GetXTVEventProgramHandler :", "Failed to Lock the catalog view"));
        }
    }

    return xstatus;
}

/* Free the program handler */
XSTATUS LPSXCTLGSER_FreeXTVEventProgramHandler(_in_ XCATHANDLE catlog_handle,
    _in_out_ XPROGHANDLE *program_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(program_handle != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catlog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_FreeProgramHandle(catlog_handle, *program_handle);
            LPSXCTLGSER_UnLockXTVCatalog(catlog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_FreeXTVEventProgramHandler :", "Failed to Lock the catalog view"));
        }
    }
    return xstatus;
}

/* XTV Scheduler Event properties */
/* Get the Event ID from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventLocator(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(xtv_locator != NULL)
    {
        xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&((xtv_locator->loc).xtv_prog_id));
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetXTVEventSignupHandle(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XSIGNUP_HANDLE *xsignup_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(xsignup_handle != NULL)
    {
        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_SIGNUP_HANDLE_ID,
                                        (XULONG)xsignup_handle->id);

        xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_SIGNUP_HANDLE_ROW,
                                        (XULONG)xsignup_handle->row);
    }

    return xstatus;
}

/* Get the index of the program in the given catalog */
XSTATUS LPSXCTLGSER_GetIndexFromProgramHandle(XCATHANDLE catalog_handle,
    XPROGHANDLE prog_handle, XULONG *prog_index )
{
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE next_program_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_OK;
    XULONG sim_index = 0;

    if(prog_index != NULL)
    {
        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_GetItem(catalog_handle, &program_handle, sim_index);
            while(xstatus == XSTATUS_OK)
            {
                if(prog_handle == program_handle)
                {
                    *prog_index = sim_index;
                    break;
                }

                sim_index ++;
                /* Get Next program handle by using E_XSORT_NONE as existing sort type is untouched */
                xstatus = XWRAP_CATALOG_FindNextType(catalog_handle, E_XSORT_NONE,
                    program_handle, &next_program_handle);

                XWRAP_CATALOG_FreeProgramHandle(catalog_handle, program_handle);

                program_handle = next_program_handle;
            }
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_GetIndexFromProgramHandle: ", "Failed to Lock the catalog view"));
        }
    }

    return xstatus;
}


XSTATUS LPSXCTLGSER_GetXTVEventSignupHandle(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XSIGNUP_HANDLE *xsignup_handle)
{
    XSTATUS  xstatus = XSTATUS_ERROR;

    if(xsignup_handle != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_SIGNUP_HANDLE_ID,
                                        (XULONG*)(&xsignup_handle->id));

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_SIGNUP_HANDLE_ROW,
                                            (XULONG*)(&xsignup_handle->row));
    }

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ CRID_INFO *crid_info)
{
    XSTATUS     xstatus         = XSTATUS_ERROR ;
    NDS_TIME    nds_time        = {0}           ;
    XULONG      ansi_exp_time   = 0             ;
    ULONG       series_id       = 0             ;

    if((program_handle != XPROGHANDLE_ILLEGAL) && (crid_info != NULL))
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_UCRID, &(crid_info->upid));

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_UCRID_EXPIRY_DATE, &ansi_exp_time);
        APIAnsiTimeTypeToNdsTime(&ansi_exp_time, &nds_time);
        crid_info->upid_exp_date = nds_time.mjd;

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_SERIES_ID, &series_id);
        crid_info->series_id = (USHORT)series_id;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventCridInfo :",
            " crid_info->upid_exp_date = [%ul],crid_info->series_id = [%ul]",
           crid_info->upid_exp_date, crid_info->series_id));

        /*xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_SERIES_EXPIRY_DATE, &ansi_exp_time);
        ansi_exp_time = 0;
        APIAnsiTimeTypeToNdsTime(&ansi_exp_time, &nds_time);
        crid_info->series_exp_date = nds_time.mjd;
        APPENGINE_DebugMessage("Series Exp for the is %ld", crid_info->series_exp_date);
        APPENGINE_DebugMessage("Status for this is %d", xstatus);*/
    }

    return xstatus;
}

XSTATUS LPSXCTLGSER_SetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ CRID_INFO *crid_info)
{
    XSTATUS     xstatus         = XSTATUS_ERROR ;
    NDS_TIME    nds_time        = {0}           ;
    XULONG      ansi_exp_time   = 0             ;

    if((program_handle != XPROGHANDLE_ILLEGAL) && (crid_info != NULL))
    {
        if(crid_info->series_id != ILLEGAL_SERIES_ID)
        {
            xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                            E_XCATALOG_PROP_UCRID, crid_info->upid);

            nds_time.mjd  = crid_info->upid_exp_date;
            nds_time.mutc = 0;
            APINdsTimeToAnsiTimeType(&nds_time, &ansi_exp_time);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventCridInfo :",
                "nds_time.mjd = [%ul],nds_time.mutc = [%ul]", nds_time.mjd, nds_time.mutc));

            xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,
                            E_XCATALOG_PROP_UCRID_EXPIRY_DATE, ansi_exp_time);

            xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,
                            E_XCATALOG_PROP_SERIES_ID, crid_info->series_id);

            /* E_XCATALOG_PROP_SERIES_EXPIRY_DATE filter is not working */
            /*nds_time.mjd  = crid_info->series_exp_date;
            nds_time.mutc = 0;
            APINdsTimeToAnsiTimeType(&nds_time, &ansi_exp_time);
            xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,
                            E_XCATALOG_PROP_SERIES_EXPIRY_DATE, ansi_exp_time);
            APPENGINE_DebugMessage("Series Exp for the is %ld", ansi_exp_time);
            APPENGINE_DebugMessage("Status for this is %d", xstatus);*/
        }
    }

    return xstatus;
}

/* Get the Scheduler Event Locator from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventSchedulerLocator(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ LOCATOR *scheduler_event_locator)
{
    XSTATUS             xstatus             = XSTATUS_ERROR ;
    XLOCATOR_EVENT      xlocator_event      = {0}           ;
    XDATA               xlocator_data       = {0}           ;
    XBOOL               is_valid            = XTRUE         ;
    EPG_SERVICE_INFO serv_info = {{0}};
    LOCATOR service_loc = {0};

    if (scheduler_event_locator != NULL)
    {
        xlocator_data.data = (XUCHAR *)&xlocator_event;
        xlocator_data.length = sizeof(XLOCATOR_EVENT);

        xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                                          E_XCATALOG_PROP_LOCATOR_EVENT,
                                          &xlocator_data);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = APIXLocatorEventRead(&xlocator_event, &is_valid,
                                           &((scheduler_event_locator->loc).evt_ref));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPSXCTLGSER_GetXTVEventSchedulerLocator :", "Failed to XTV Event Data Property"));
        }
        if (xstatus == XSTATUS_OK)
        {
            scheduler_event_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;

            service_loc.loc.srv_ref.original_network_id =
                scheduler_event_locator->loc.evt_ref.original_network_id;
            service_loc.loc.srv_ref.transport_stream_id =
                scheduler_event_locator->loc.evt_ref.transport_stream_id;
            service_loc.loc.srv_ref.service_id =
                scheduler_event_locator->loc.evt_ref.service_id;

            /* Update event cache type and index from service information */
            if (OK == LPSSERVICE_GetEPGServiceInfoFromServiceLocator(
                        &service_loc, &serv_info))
            {
                scheduler_event_locator->extra_info.cache_info =
                                serv_info.serv_locator.extra_info.cache_info;
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSXCTLGSER_GetXTVEventSchedulerLocator :", " cache_type = %u",
            scheduler_event_locator->extra_info.cache_info.cache_type));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVEventSchedulerLocator :", "xstatus = %u", xstatus));
    return xstatus;
}

/* Get the Scheduler Event start time from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventStartTime(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *start_time)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_START_TIME,
                                        start_time);
    return xstatus;
}

/* Get the Scheduler Event duration from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventDuration(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *duration)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_DURATION,
                                        duration);
    return xstatus;
}

/* Get the Scheduler Event duration from the program handler */
XSTATUS LPSXCTLGSER_SetEventDuration(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XULONG duration)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                    program_handle,
                                    E_XCATALOG_PROP_DURATION,
                                    duration);
    return xstatus;
}

/* Get the Scheduler Event service name from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventServiceName(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XUCHAR * service_name,
        _in_out_ XUSHORT *length)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;
    XUSHORT             size                = 0                     ;

    if((length != NULL) && (service_name != NULL))
    {
        /*CQ636515 - Check if Event properties are updated */
        CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
        xstatus = GetXTVEventStringTypeProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_CHANNEL_NAME, f_xtv_buffer, &size);
    }

    if(xstatus == XSTATUS_OK)
    {
        if(*length > size)
        {
            *length = size;
        }
        APIStrnCpy((UBYTE *)service_name, (const UBYTE *)f_xtv_buffer, *length);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventServiceName : ",
            "Failed to service name from the program handler"));
    }
    return xstatus;
}

/* Get the File name from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventFileName(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XUCHAR *file_name,
    _in_out_ XUSHORT *length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT size = 0;

    if ((NULL == length) || (NULL == file_name))
    {
        return XSTATUS_INVALID_PARAMS;
    }

    xstatus = GetXTVEventStringTypeProperty(
        catalog_handle, program_handle, E_XCATALOG_PROP_FILE_NAME,
        f_xtv_buffer, &size);

    if(xstatus == XSTATUS_OK)
    {
        if(*length > size)
        {
            *length = size;
        }
        APIStrnCpy((UBYTE *)file_name, (const UBYTE *)f_xtv_buffer, *length);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventFileName : ",
            "Failed to get file from the program handler"));
    }
    return xstatus;
}

/* Set the Scheduler Event service name from the program handler */
XSTATUS LPSXCTLGSER_SetXTVEventServiceName(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XUCHAR * service_name,
    _in_ XULONG length)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;

    if((service_name != NULL) && (length > 0))
    {
        if(length > MW_MAX_EVENT_NAME)
        {
            /*The program's channel name allowed max size = #MW_MAX_EVENT_NAME in CATALOG.*/
            length = MW_MAX_EVENT_NAME;
        }
        APIStrnCpy((UBYTE *)f_xtv_buffer, (const UBYTE *)service_name, (USHORT)length);

        xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_CHANNEL_NAME,
                                                f_xtv_buffer);
    }
    return xstatus;
}

/* Get the Scheduler Event service channel number from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventServiceChannelNumber(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ SERVICE_CHANNEL_NUM * channel_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /*CQ636515 - Check if Event properties are updated */
    CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
    /* channel_number has to be a USHORT pointer becuase for E_XCATALOG_PROP_LOGICAL_CHANNEL
    property XTV will be filling the data as USHORT*/
    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_LOGICAL_CHANNEL,
                                        (XULONG *)channel_number);
    return xstatus;
}

/* Set the Scheduler Event service channel number from the program handler */
XSTATUS LPSXCTLGSER_SetXTVEventServiceChannelNumber(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ SERVICE_CHANNEL_NUM channel_number)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;

    xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_LOGICAL_CHANNEL,
                                        channel_number);

    return xstatus;
}

/* Set service genre details for recording event*/
XSTATUS LPSXCTLGSER_SetXTVEventServiceGenre(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ DVB_SERVICE_GENRE_INFO *service_genre)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XDATA xservice_genre = {0};
    XDVB_SERVICE_GENRE_INFO *ret_genre;
    int i;
    if(NULL == service_genre)
        return XSTATUS_PARAM_ERROR;

    ret_genre = (XDVB_SERVICE_GENRE_INFO *)APIMalloc(sizeof(XDVB_SERVICE_GENRE_INFO));

    for(i=0;i<service_genre->genre_list_size;i++){
        ret_genre->genre_list[i] = service_genre->genre_list[i];
    }
    ret_genre->genre_list_size = service_genre->genre_list_size;

    xservice_genre.data = (XUCHAR *)ret_genre;
    xservice_genre.length = sizeof(XDVB_SERVICE_GENRE_INFO);
    xstatus = SetXTVEventDataProperty(catalog_handle,program_handle,
                                        E_XCATALOG_PROP_SERVICE_GENRE,
                                        (XDATA*)&xservice_genre);
    APIFree(ret_genre);
    return xstatus;
}

static XSTATUS LPSXCTLSER_SetXTVEventServiceGenreFromSI(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_locator ={0};
    EPG_SERVICE_INFO serv_info = {{0}};
    XDVB_SERVICE_GENRE_INFO *ret_service_genre;
    SERVICE_CHANNEL_NUM channel_number;
    XDATA xservice_genre = {0};
    BOOLEAN SDBM_Status = FALSE;
    int i;
    ret_service_genre=(XDVB_SERVICE_GENRE_INFO *)APIMalloc(sizeof(XDVB_SERVICE_GENRE_INFO));

    xstatus = LPSXCTLGSER_GetXTVEventServiceChannelNumber(catalog_handle,program_handle, &channel_number );

    xstatus = LPSSERVICE_GetServiceLocatorFromActualChannelNumber(channel_number, &xtv_locator, FALSE);

    if (xstatus == XSTATUS_OK){
        SDBM_Status = LPSSERVICE_IsServiceAvailable(&xtv_locator);
    }

    if (TRUE == SDBM_Status){
        xstatus = LPSSERVICE_GetEPGServiceInfoFromServiceLocator(&xtv_locator, &serv_info);
    }
    if ((XSTATUS_OK == xstatus) && (TRUE == SDBM_Status)){
        ret_service_genre->genre_list_size = serv_info.service_genre.genre_list_size;
        for(i=0;i<serv_info.service_genre.genre_list_size;i++){
            ret_service_genre->genre_list[i] = serv_info.service_genre.genre_list[i];
        }

        xservice_genre.data = (XUCHAR *)ret_service_genre;
        xservice_genre.length = sizeof(XDVB_SERVICE_GENRE_INFO);
        xstatus = SetXTVEventDataProperty(catalog_handle,program_handle,
                                        E_XCATALOG_PROP_SERVICE_GENRE,
                                        (XDATA*)&xservice_genre);
    }
    APIFree(ret_service_genre);
    return xstatus;

}

/*Read service genre details for recorded content. If it is not present, then read from SI data and set it*/
XSTATUS LPSXCTLGSER_GetXTVEventServiceGenre(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ DVB_SERVICE_GENRE_INFO *service_genre)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XDATA xservice_genre = {0};
    XDVB_SERVICE_GENRE_INFO *ret_service_genre;
    int i;

    ret_service_genre=(XDVB_SERVICE_GENRE_INFO *)APIMalloc(sizeof(XDVB_SERVICE_GENRE_INFO));
    xservice_genre.data = (XUCHAR *)ret_service_genre;
    xservice_genre.length = sizeof(XDVB_SERVICE_GENRE_INFO);

    xstatus = GetXTVEventDataProperty(catalog_handle,program_handle,
                                        E_XCATALOG_PROP_SERVICE_GENRE,
                                        (XDATA*)&xservice_genre);
    /*
        * This is done for setting the service genre values for already recorded content.
        * While playing back if service genre details is not set, then read it from SDBM and set the value
        * If this value has to be added in bootup, during xcatalog init, SI data will not be present
        */
    if(0 == ret_service_genre->genre_list_size){
        LPSXCTLSER_SetXTVEventServiceGenreFromSI(catalog_handle,program_handle);
        xstatus = GetXTVEventDataProperty(catalog_handle,program_handle,
                                        E_XCATALOG_PROP_SERVICE_GENRE,
                                        (XDATA*)&xservice_genre);
    }

    for(i=0;i<BYTES_SERVICE_GENRE_LEN;i++){
        service_genre->genre_list[i] = ret_service_genre->genre_list[i];
    }

    service_genre->genre_list_size = ret_service_genre->genre_list_size;
    APIFree(ret_service_genre);
    return xstatus;
}

/* Set the Event resolution [SD/HD/3D] type from the program handler */
XSTATUS LPSXCTLGSER_SetXTVEventResolutionType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XULONG  xresolution_type)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;
    xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, xresolution_type);

    return xstatus;
}

/* Get the event resolution Type [SD/HD/3D] from the program handler*/
XSTATUS LPSXCTLGSER_GetXTVEventResolutionType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *xresolution_type)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;

    /*CQ636515 - Check if Event properties are updated */
    CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, xresolution_type);

    return xstatus;

}

/*Set event service type from the program handler */
 XSTATUS LPSXCTLGSER_SetXTVEventServiceType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XUSHORT  xservice_type)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XBOOL               xradio_status       = XFALSE;

    if(xservice_type == SRVC_TYPE_DIGITAL_RADIO ||\
        xservice_type == SRVC_TYPE_FM_RADIO )
    {
        xradio_status   = XTRUE;
    }

    xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_RADIO_SERVICE, xradio_status);

    return xstatus;
}

 /*Get event service type from the program handler */
 XSTATUS LPSXCTLGSER_GetXTVEventServiceType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XSHORT  *xservice_type)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XBOOL xradio_status     = XFALSE;

    if (NULL != xservice_type)
    {
        /*CQ636515 - Check if Event properties are updated */
        CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
        xstatus = GetXTVEventBooleanProperty(catalog_handle,program_handle,
                E_XCATALOG_PROP_RADIO_SERVICE, &xradio_status);
        *xservice_type = (XSHORT)((xradio_status == XTRUE) ? SRVC_TYPE_DIGITAL_RADIO : SRVC_TYPE_DIGITAL_TV);
    }

    return xstatus;
 }

/*Set DVB service type for the program handler */
XSTATUS LPSXCTLGSER_SetXTVEventDVBServiceType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle,_in_ SERVICE_TYPE dvb_service_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_SERVICE_TYPE, (XULONG)dvb_service_type);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_SetXTVEventDVBServiceType :", " return status %d",xstatus));
    return xstatus;
}

/*Get event service type from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventDVBServiceType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle,_out_ SERVICE_TYPE *dvb_service_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xcat_dvb_service_type = SRVC_TYPE_NDS_ALL_TYPES;

    if (NULL != dvb_service_type)
    {
        /*CQ636515 - Check if Event properties are updated */
        CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
        xstatus = GetXTVEventNumberProperty(catalog_handle,program_handle,
            E_XCATALOG_PROP_SERVICE_TYPE, &xcat_dvb_service_type);

        if (XSTATUS_OK == xstatus)
        {
            *dvb_service_type = (SERVICE_TYPE)xcat_dvb_service_type;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSXCTLGSER_GetXTVEventDVBServiceType: ", "dvb_service_type %d",
            *dvb_service_type));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVEventDVBServiceType :", "return status %d",xstatus));
    return xstatus;
}

/* Set/Modify the event content for a PDL event */
XSTATUS LPSXCTLGSER_UpdateXTVEventContentType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ UBYTE  content_type)
{
    XSTATUS xstatus                 = XSTATUS_ERROR;
#ifdef FEATURE_IP_PDL
    XCATALOG_PROP   property_name   = XCATALOG_PROP_ILLEGAL;
    XBOOL           is_auto_delete  = XTRUE;
    UBYTE           stored_type     = 0;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_UpdateXTVEventContentType : ",
        "Input :catalog_handle[%u] program_handle[%u] content_type [%d]",
        catalog_handle, program_handle, content_type));

    xstatus = LPSXCTLGSER_GetXTVEventContentType(catalog_handle,
                                        program_handle, &stored_type);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSXCTLGSER_UpdateXTVEventContentType: ",
                "xstatus[%d] stored_type[%d]", xstatus, stored_type));
    if ((XSTATUS_OK == xstatus) && (stored_type != content_type))
    {
        /* Reset the stored temp property [Trailer/Help/Marketing Video] value */
        property_name = XCATLOG_PROPERTY_FROM_CONTENT_TYPE(stored_type);
        if (XCATALOG_PROP_ILLEGAL != property_name)
        {
            xstatus = SetXTVEventBooleanProperty(catalog_handle,
                            program_handle, property_name, XFALSE);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPSXCTLGSER_UpdateXTVEventContentType: ",
                    "SetXTVEventBooleanProperty: xstatus[%d] property_name[%d] Reset",
                    xstatus, property_name));
        }

        /* Set the new [Trailer/Help/Marketing Video] value */
        property_name = XCATLOG_PROPERTY_FROM_CONTENT_TYPE(content_type);
        if (XCATALOG_PROP_ILLEGAL != property_name)
        {
            xstatus = SetXTVEventBooleanProperty(catalog_handle,
                            program_handle, property_name, XTRUE);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPSXCTLGSER_UpdateXTVEventContentType: ",
                    "SetXTVEventBooleanProperty: xstatus[%d] property_name[%d] Set",
                    xstatus, property_name));
        }

        /* Reset Auto delete property when content type changed to
         * CONTENT_TYPE_NONE from any valid/temp content type
         *
         * Set Auto delete property when content type changed to
         * any valid/temp from CONTENT_TYPE_NONE
         */
        if ((CONTENT_TYPE_NONE != stored_type) &&
            ((CONTENT_TYPE_MOVIE == content_type) || (CONTENT_TYPE_NONE == content_type)))
        {
            is_auto_delete = XFALSE;
        }
        xstatus = LPSXCTLGSER_SetXTVEventAutoDeleteProperty(
                                catalog_handle, program_handle, is_auto_delete);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSXCTLGSER_UpdateXTVEventContentType: ",
                "LPSXCTLGSER_SetXTVEventAutoDeleteProperty: xstatus[%d] "
                "is_auto_delete[%d]", xstatus, is_auto_delete));
    }
#endif
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_UpdateXTVEventContentType: ", "status[%d]", xstatus));
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetXTVEventContentType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ UBYTE  content_type)
{
    XSTATUS xstatus         = XSTATUS_ERROR;
#ifdef FEATURE_IP_PDL
    XBOOL   xcontent_status = XFALSE        ;

   LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventContentType : ",
        "Input :catalog_handle[%u] program_handle[%u] content_type [%d]",
        catalog_handle, program_handle, content_type));

    switch(content_type)
    {
        case CONTENT_TYPE_MARKETING_VIDEO:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSXCTLGSER_SetXTVEventContentType : ", "Case: CONTENT_TYPE_MARKETING_VIDEO"));
            xcontent_status = XTRUE;
            xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                E_XCATALOG_PROP_IS_MARKETING_VIDEO, xcontent_status);
            break;

        case CONTENT_TYPE_TRAILERS:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSXCTLGSER_SetXTVEventContentType : ", "Case: CONTENT_TYPE_TRAILERS"));
            xcontent_status = XTRUE;
            xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                E_XCATALOG_PROP_IS_TRAILER, xcontent_status);
            break;

        case CONTENT_TYPE_HELP_VIDEO:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSXCTLGSER_SetXTVEventContentType : ", "Case: CONTENT_TYPE_HELP_VIDEO"));
            xcontent_status = XTRUE;
            xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_HELP_VIDEO, xcontent_status);
            break;

        default:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSXCTLGSER_SetXTVEventContentType : ", "Case :default"));
            xstatus = XSTATUS_OK;
            break;
    }
#endif
     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_SetXTVEventContentType ", "return status [%d] ", xstatus));
    return xstatus;
}

/* Get the content Type [help/trailer/marketing video] from the program handler*/
XSTATUS LPSXCTLGSER_GetXTVEventContentType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ UBYTE *content_type)
{
    XSTATUS xstatus         = XSTATUS_ERROR;
#ifdef FEATURE_IP_PDL
    XBOOL   xcontent_status  = XFALSE      ;
      /*Check for content type trailer*/

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVEventContentType : ", "Input :catalog_handle[%u] "
        "program_handle[%u] ", catalog_handle, program_handle));

    xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                  E_XCATALOG_PROP_IS_TRAILER, &xcontent_status);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVEventContentType : ", "GetXTVEventBooleanProperty : "
        "returned :xstatus[%d] xcontent_status[%d] for E_XCATALOG_PROP_IS_TRAILER",
        xstatus, xcontent_status));

    if((xstatus == XSTATUS_OK) && ( xcontent_status == XTRUE))
    {
        *content_type = CONTENT_TYPE_TRAILERS;
    }
    else    /*Check for content type marketing video*/
    {
        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                              E_XCATALOG_PROP_IS_MARKETING_VIDEO, &xcontent_status);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventContentType : ",
            " GetXTVEventBooleanProperty : returned :xstatus[%d] xcontent_status[%d] "
            "for E_XCATALOG_PROP_IS_MARKETING_VIDEO", xstatus, xcontent_status));

        if((xstatus == XSTATUS_OK) && ( xcontent_status == XTRUE))
        {
            *content_type = CONTENT_TYPE_MARKETING_VIDEO;
        }
        else /*Check for content type help video*/
        {
            xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                  E_XCATALOG_PROP_HELP_VIDEO, &xcontent_status);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventContentType : ",
                " GetXTVEventBooleanProperty : returned :xstatus[%d] xcontent_status[%d] "
                "for E_XCATALOG_PROP_HELP_VIDEO", xstatus, xcontent_status));

            if((xstatus == XSTATUS_OK) && ( xcontent_status == XTRUE))
            {
                *content_type = CONTENT_TYPE_HELP_VIDEO;
            }
            else
            {
                *content_type = CONTENT_TYPE_NONE;
                xstatus = XSTATUS_OK;
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_GetXTVEventContentType :",
        " Output :content_type[%d] ", *content_type));
#endif
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_GetXTVEventContentType",
        " return status[%d] ", xstatus));

    return xstatus;
}

/* Get the xtv event status */
XSTATUS LPSXCTLGSER_GetXTVEventStatus(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _out_ XTV_EVENT_STATUS *event_status)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR         ;
        XBOOL               cancel_status           = XFALSE                ;
        XBOOL               sem_disappeared_status  = XFALSE                ;
        XULONG              booking_type            = 0;

        if(event_status != NULL)
        {
            xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                 E_XCATALOG_PROP_CANCELLED,
                                                 &cancel_status);

            xstatus |= GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                  E_XCATALOG_PROP_DISAPPEARED,
                                                  &sem_disappeared_status);
        }

        if(xstatus == XSTATUS_OK)
        {
            if(cancel_status == XTRUE)
            {
                *event_status = XTV_EVENT_STATUS_CANCELED;
            }
            else if(sem_disappeared_status == XTRUE)
            {
                *event_status = XTV_EVENT_STATUS_DISAPPEARED;
            }
            else
            {
                xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle,
                                                        &booking_type);
                if((xstatus == XSTATUS_OK) && (booking_type == XTV_BOOKING_TYPE_LIVE))
                {
                    *event_status = XTV_EVENT_STATUS_LIVE;
                }
                else
                {
                    *event_status = XTV_EVENT_STATUS_BOOKED;
                }
            }
        }
        return xstatus;
    }

/* Get the record status */
XSTATUS LPSXCTLGSER_GetXTVEventRecordStatus(_in_  XCATHANDLE catalog_handle,
                                            _in_  XPROGHANDLE program_handle,
                                            _out_ XTV_EVENT_RECORD_STATUS *record_status)
{

    XSTATUS             xstatus                          = XSTATUS_ERROR;
    XRECORD_BOOKING_STATUS    xrecord_booking_status     = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XBOOL       is_failed                                = XFALSE;
    XCONTENT_STATUS   content_status                     = E_XCONTENT_STATUS_ILLEGAL;
#ifdef DAI_BDL_DELIVERY
    XBOOL       is_bdl                                   = XFALSE;
#endif

    if (record_status != NULL)
    {
        *record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_IS_FAILED,
               &is_failed);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                (XULONG*)&xrecord_booking_status);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
                (XULONG*)&content_status);
    }

    if (xstatus == XSTATUS_OK)
    {
        if (is_failed == XFALSE)
        {
            switch(xrecord_booking_status)
            {
                case E_XRECORD_BOOKING_STATUS_TO_RECORD:
                case E_XRECORD_BOOKING_STATUS_STARTING_RECORD:

                    if (content_status == E_XCONTENT_STATUS_NO_CONTENT)
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_RECORD;
                    }
                    else if (content_status == E_XCONTENT_STATUS_ALL)
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
                    }
                    else if (content_status == E_XCONTENT_STATUS_PARTIAL)
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
                    }
                    break;

                case E_XRECORD_BOOKING_STATUS_RECORDING:
                case E_XRECORD_BOOKING_STATUS_ENDING_RECORD:

                    if (content_status == E_XCONTENT_STATUS_ALL)
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_RECORDING;
                    }
                    else  if (content_status == E_XCONTENT_STATUS_PARTIAL)
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING;
                    }
                    break;

                case E_XRECORD_BOOKING_STATUS_ENDED:

                    if (content_status == E_XCONTENT_STATUS_ALL)
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
                    }
                    else  if (content_status == E_XCONTENT_STATUS_PARTIAL)
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
                    }
                    break;

#ifdef DAI_BDL_DELIVERY
                case E_XRECORD_BOOKING_STATUS_SUSPENDED:
                    /* Only for suspended BDL assets set the record status as partial recorded */
                    xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);

                    if ((content_status == E_XCONTENT_STATUS_CORRUPTED) && (is_bdl == XTRUE) )
                    {
                        *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
                    }
                    break;
#endif

                default:
                    LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventRecordStatus",
                        "Unknown Type xrecord_booking_status = %d", xrecord_booking_status));
                    break;
            }
        }
        else
        {
            if ((xrecord_booking_status == E_XRECORD_BOOKING_STATUS_TO_RECORD)        ||
                (xrecord_booking_status == E_XRECORD_BOOKING_STATUS_STARTING_RECORD)  ||
                (xrecord_booking_status == E_XRECORD_BOOKING_STATUS_ENDED))
            {
                if (content_status == E_XCONTENT_STATUS_NO_CONTENT)
                {
                    *record_status = XTV_EVENT_RECORD_STATUS_FAILED;
                }
            }
        }
    }

    return xstatus;
}

/* Get the record reason */
XSTATUS LPSXCTLGSER_GetXTVEventRecordStatusReason(_in_ XCATHANDLE catalog_handle,
                                                  _in_ XPROGHANDLE program_handle,
                                                  _out_ XRECORD_REASON *record_status_reason)
{
    XSTATUS             xstatus             = XSTATUS_ERROR             ;

    if(record_status_reason != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_RECORD_REASON,
                                            (XULONG*)record_status_reason);
    }
     return xstatus;
}

/* Get the record reason */
XSTATUS LPSXCTLGSER_GetXTVEventRecordStrategy(_in_ XCATHANDLE catalog_handle,
                                              _in_ XPROGHANDLE program_handle,
                                              _out_ XBOOL *record_strategy)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    if (record_strategy != NULL)
    {
        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                         E_XCATALOG_PROP_STRATEGY_RECORD,
                                         record_strategy);
    }
    return xstatus;
}


/* Get the remind status */
XSTATUS LPSXCTLGSER_GetXTVEventRemindStatus(_in_ XCATHANDLE catalog_handle,
                                            _in_ XPROGHANDLE program_handle,
                                            _out_ XTV_EVENT_REMIND_STATUS *remind_status)
{
    XSTATUS             xstatus             = XSTATUS_ERROR             ;
    XEVENT_STATUS       xevent_status       = E_XEVENT_STAT_ILLEGAL     ;

    if(remind_status != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_EVENT_STATUS,
                                            (XULONG*)&xevent_status);
    }
    if(xstatus == XSTATUS_OK)
    {
        switch(xevent_status)
        {
            case E_XEVENT_STAT_REMIND:
                *remind_status = XTV_EVENT_REMIND_STATUS_REMIND;
                break;

            case E_XEVENT_STAT_REMINDED:
                *remind_status = XTV_EVENT_REMIND_STATUS_REMINDED;
                break;

            default:
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventRemindStatus",
                    "Unknown Type xevent_status = %d",xevent_status));
                break;

        }
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetOPPVIdentifier(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_ USHORT length,
                                      _out_ UBYTE *content_id)
{
    XSTATUS xstatus = XSTATUS_ERROR ;
    XDATA property_data = {0} ;

    if((content_id != NULL) && (length > 0))
    {
        property_data.data = content_id;
        property_data.length = length;

        xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_OPPV_OPCODE, &property_data);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetOPPVIdentifier(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_ USHORT length,
                                      _in_ UBYTE *content_id)
{
    XSTATUS xstatus = XSTATUS_ERROR ;
    XDATA property_data = {0} ;

    if((content_id != NULL) && (length > 0))
    {
        property_data.data = content_id;
        property_data.length = length;

        xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                       E_XCATALOG_PROP_OPPV_OPCODE, &property_data);
    }
    return xstatus;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW

XSTATUS LPSXCTLGSER_SetXTVEventOfferID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ ULONG offer_id)
{
    XSTATUS status = XSTATUS_ERROR;

    status = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                    E_XCATALOG_PROP_OFFER_ID, offer_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventOfferID",
            ":offer_id = %d, status = %d", offer_id, status));
    return status;
}

XSTATUS LPSXCTLGSER_GetXTVEventOfferID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ ULONG *offer_id)
{
    XSTATUS status = XSTATUS_ERROR;

    if (offer_id != NULL)
    {
        status = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                    E_XCATALOG_PROP_OFFER_ID, (XULONG*)offer_id);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventOfferID",
            ":offer_id = %d, status = %d", *offer_id, status));
    }
    return status;
}

XSTATUS LPSXCTLGSER_SetXTVEventReportedViewedProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    XSTATUS status = XSTATUS_ERROR;
    XDATA view_report = {0};

    if (reported_viewed != NULL)
    {
        view_report.data = (XUCHAR *)reported_viewed;
        view_report.length = sizeof(XTV_EVENT_REPORTED_VIEWED_INFO);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventReportedViewedProperty:",
             " Report status = %d,ProgID = %d, OfferID = %d, PaddingBytes = %d",
             reported_viewed->report_status, reported_viewed->prog_id,
             reported_viewed->offer_id, reported_viewed->padding_bytes));

        status = SetXTVEventDataProperty(catalog_handle, program_handle,
                         E_XCATALOG_PROP_VIEWED_STATUS, (XDATA*)&view_report);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventReportedViewedProperty:",
        "return status = %d", status));

    return status;
}

XSTATUS LPSXCTLGSER_GetXTVEventReportedViewedProperty(
        _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    XSTATUS status = XSTATUS_ERROR;
    XDATA report_data = {0};

    if (reported_viewed != NULL)
    {
        report_data.data = (XUCHAR *)reported_viewed;
        report_data.length = sizeof(XTV_EVENT_REPORTED_VIEWED_INFO);

        status = GetXTVEventDataProperty(catalog_handle, program_handle,
                            E_XCATALOG_PROP_VIEWED_STATUS, (XDATA*)&report_data);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventReportedViewedProperty:",
                " report status = %lu, prog_id = %lu, offer_id = %lu", reported_viewed->report_status,
                reported_viewed->prog_id, reported_viewed->offer_id));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventReportedViewedProperty:",
             " return status = %d", status));
    return status;
}

XSTATUS LPSXCTLGSER_SetXTVEventIsHEP(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ BOOLEAN is_hep)
{
    XSTATUS status = XSTATUS_ERROR;
    XBOOL is_hep_event = XFALSE;

    if (is_hep == TRUE)
    {
        is_hep_event = XTRUE;
    }

    status = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                    E_XCATALOG_PROP_HEP_PURCHASED, is_hep_event);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventIsHEP",
            ":is_hep= %d, status = %d", is_hep, status));
    return status;
}

XSTATUS LPSXCTLGSER_GetXTVEventIsHEP(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ BOOLEAN *is_hep)
{
    XSTATUS status = XSTATUS_ERROR;
    XBOOL is_hep_event = XFALSE;

    if (is_hep != NULL)
    {
        status = GetXTVEventBooleanProperty(catalog_handle, program_handle, E_XCATALOG_PROP_HEP_PURCHASED, &is_hep_event);

        if (is_hep_event == XTRUE)
        {
            *is_hep = TRUE;
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventIsHEP",
           ":is_hep = %d", *is_hep));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventIsHEP",
            ":status = %d", status));
    return status;
}


/*API to get Group ID string of event*/

XSTATUS LPSXCTLGSER_GetEventGroupID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_out_ XUCHAR * group_program_id)
{
    XSTATUS     xstatus                                 = XSTATUS_ERROR;
    XULONG     group_data_length                       = 0;
    XDATA       group_data       = {0};

    if ((program_handle != XPROGHANDLE_ILLEGAL )&&(catalog_handle != XCATHANDLE_ILLEGAL ))
    {
        group_data.data = group_program_id;
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_GROUP_ID_LENGTH, &group_data_length);
        if ((xstatus == XSTATUS_OK) && (group_data_length != 0))
        {
            group_data.length = (XUSHORT)group_data_length;
            xstatus = GetXTVEventDataProperty(catalog_handle,program_handle,
                                                E_XCATALOG_PROP_GROUP_ID, (XDATA*)&group_data);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetEventGroupID",
    " status [%d], group_data_length [%d]",xstatus, group_data_length));
    return xstatus;
}

/*API to set expiry dates for all the events having same offer id*/

static XSTATUS SetRentalExpiryForGroupContent(_in_ XULONG offer_id,_in_ XULONG rental_expiry_date)
{
    XSTATUS             xstatus                         = XSTATUS_ERROR;
    XCATHANDLE          catalog_handle                  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         temp_prog_handle                = XPROGHANDLE_ILLEGAL;
    XTV_EVENT_FILTER    xtv_evt_filter                  = {0};
    XTV_EVENT_LIST      xtv_evt_list                    = {0};
    USHORT              event_list_size                 = 0;
    USHORT              cat_index                       = 0;
    LOCATOR             loc                             = {0};

    if ((offer_id != 0)&&(rental_expiry_date != 0))
    {
        do
        {
            catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
            if (catalog_handle == XCATHANDLE_ILLEGAL)
            {
                LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent: ",
                                     "LPSXCTLGSER_GetXTVFilterCatalogHandle Failed, status [%d]",xstatus));
                break;
            }

            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if (xstatus != XSTATUS_OK)
            {
                LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent: ",
                                     "LPSXCTLGSER_LockXTVCatalog Failed, status [%d]",xstatus));
                break;
            }

            xstatus = LPSXCTLGSER_SetFilterData(catalog_handle, offer_id);
            if (xstatus != XSTATUS_OK)
            {
                LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent: ",
                                    "LPSXCTLGSER_SetFilterData Failed, status [%d]",xstatus));
                break;
            }

            xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_OFFER_ID;
            xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_NONE;
            xtv_evt_filter.xtv_evt_filter_data = offer_id;
            xtv_evt_filter.xtv_evt_filter_mask =(XTV_EVENT_FILTER_XFILTER_MASK
                                    | XTV_EVENT_FILTER_XSORT_MASK | XTV_EVENT_FILTER_DATA_MASK);

            xstatus = LPS_API_GetActualEventListSize(&xtv_evt_filter, &event_list_size);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent: ",
                                    "LPS_API_GetActualEventListSize Failed, status [%d] or List is empty",xstatus));

        }while(0);

        if ((xstatus == XSTATUS_OK) && (event_list_size != 0))
        {
            xtv_evt_list.xtv_event_id_list = (XPROGRAM_ID *)APIMalloc(event_list_size * sizeof(XPROGRAM_ID));
            xtv_evt_list.xtv_event_id_list_size = event_list_size;

            if (NULL != xtv_evt_list.xtv_event_id_list)
            {
                xstatus = LPS_API_GetEventList( &xtv_evt_filter, &xtv_evt_list );
                if (xstatus == XSTATUS_OK)
                {
                    for(cat_index = 0; cat_index < xtv_evt_list.xtv_event_id_list_size; cat_index++)
                    {
                        loc.loc_type = LOCATOR_TYPE_IP_EVENT;
                        loc.loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[cat_index];

                        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                                                            &loc, &temp_prog_handle);

                        if ((xstatus != XSTATUS_OK)||(temp_prog_handle == XPROGHANDLE_ILLEGAL))
                        {
                            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent: ",
                                                                    "status [%d]",xstatus));
                            break;
                        }

                        xstatus = LPSXCTLGSER_SetXTVEventFinalExpirationDate(catalog_handle,
                                                                            temp_prog_handle, rental_expiry_date);

                        if (xstatus != XSTATUS_OK)
                        {
                            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent: ",
                                                                "status [%d]",xstatus));
                            break;
                        }
                    } /* end for loop */
                }
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent: ",
                                                    "Memory allocation for program id failed"));
                xstatus = XSTATUS_ERROR;
            }
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetRentalExpiryForGroupContent",
                                                                " status [%d]",xstatus));

        if(xtv_evt_list.xtv_event_id_list != NULL)
        {
            APIFree(xtv_evt_list.xtv_event_id_list);
        }
        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }
    return xstatus;
}

 /*API to set rental expiry dates for all the events both individual and group events*/

 XSTATUS
    LPSXCTLGSER_SetXTVEventRentalExpiryDate(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XULONG offer_id,_in_ XULONG rental_expiry_date)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE group_program_id[MAX_GROUP_ID_STRING_LENGTH] ={0};

    xstatus = LPSXCTLGSER_GetEventGroupID(catalog_handle, program_handle,group_program_id);

    if (xstatus == XSTATUS_OK)
    {
        if (group_program_id[0] == '\0')
        {
            /*Setting rental expiry date for individual event*/
            xstatus == LPSXCTLGSER_SetXTVEventFinalExpirationDate(catalog_handle, program_handle,rental_expiry_date);
            if (xstatus != XSTATUS_OK)
            {
                LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventRentalExpiryDate",
                    "LPSXCTLGSER_SetXTVEventFinalExpirationDate Failed , status [%d]",xstatus));
            }
        }
        else
        {
            /*Setting rental expiry date for group events*/
            xstatus == SetRentalExpiryForGroupContent(offer_id,rental_expiry_date);
            if (xstatus != XSTATUS_OK)
            {
                LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventRentalExpiryDate",
                    "SetRentalExpiryForGroupContent Failed , status [%d]",xstatus));
            }
        }
     }
    return xstatus;
}


#endif /* FEATURE_HEP_BILL_ON_VIEW */

/* Get the event name */
XSTATUS
    LPSXCTLGSER_GetXTVEventName(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _out_ XUCHAR *event_name, _in_out_ XUSHORT *length)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;
        XUSHORT             event_name_length   = 0                     ;

        if((event_name != NULL) && (length != NULL))
        {
            memset( f_xtv_buffer, 0, EPGE_LOCAL_XTV_BUFFER_SIZE * sizeof(XUCHAR));

            xstatus = GetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_EVENT_NAME,
                                                    f_xtv_buffer,
                                                    &event_name_length);
        }

        if(xstatus == XSTATUS_OK)
        {
            if(*length > event_name_length)
            {
                *length = event_name_length;
            }
            APIStrnCpy((UBYTE *)event_name, (const UBYTE *)f_xtv_buffer, *length);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventName",
                " event_name = %s",event_name));
        }
        return xstatus;
    }

/* Set the event name */
XSTATUS
    LPSXCTLGSER_SetXTVEventName(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XUCHAR *event_name, _in_ XULONG length)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if((event_name != NULL) && (length > 0))
        {
            if(length > MW_MAX_EVENT_NAME)
            {
                length = MW_MAX_EVENT_NAME;
            }
            APIStrnCpy((UBYTE *)f_xtv_buffer, (const UBYTE *)event_name, (USHORT)length);

            xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_EVENT_NAME,
                                                    f_xtv_buffer);
        }
        return xstatus;
    }

/* PDL Changes */
/* Set the url */
XSTATUS
    LPSXCTLGSER_SetUrl(_in_ XCATHANDLE       catalog_handle,
                        _in_ XPROGHANDLE    program_handle,
                        _in_ XUCHAR*        url)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR         ;


        if(url != NULL)
        {
            xstatus = SetXTVEventStringTypeProperty(catalog_handle,
                                               program_handle,
                                               E_XCATALOG_PROP_CONTENT_SRC_URL,
                                               url);
        }
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetXTVEventPrice(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _out_ XUCHAR *price, _in_out_ XUSHORT *length)
    {
        XSTATUS    xstatus = XSTATUS_ERROR;
        XUSHORT    price_length = 0;

        if((price != NULL) && (length != NULL))
        {
            xstatus = GetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_PRICE_STR,
                                                    price,
                                                    &price_length);
        }

        if(xstatus == XSTATUS_OK)
        {
            *length = price_length;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventPrice",
                "price_length[%d] price[%s]", price_length,  price));
        }

        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetXTVEventPrice(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle, _in_ XUCHAR* price)
    {
        XSTATUS    xstatus = XSTATUS_ERROR;

        if(price != NULL)
        {
            xstatus = SetXTVEventStringTypeProperty(catalog_handle,
                                               program_handle,
                                               E_XCATALOG_PROP_PRICE_STR,
                                               price);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventPrice:",
            "xstatus = %d", xstatus));

        return xstatus;
    }

XSTATUS
LPSXCTLGSER_SetXTVEventOecmUrl(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle, _in_ XUCHAR *oecm_url)
{
        XSTATUS xstatus = XSTATUS_ERROR;

        if (oecm_url != NULL)
        {
            xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_CONTENT_OECM_URL, oecm_url);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventOecmUrl",
            ": xstatus = %d", xstatus));

        return xstatus;
}

XSTATUS
    LPSXCTLGSER_GetUrl(_in_ XCATHANDLE       catalog_handle,
                          _in_ XPROGHANDLE      program_handle,
                          _out_ XUCHAR*     url,
                          _out_ XUSHORT*        length)
    {
        XSTATUS             xstatus     = XSTATUS_ERROR;
        XUSHORT            url_length       = 0;


        if((url != NULL) && (length != NULL))
        {
            xstatus = GetXTVEventStringTypeProperty(catalog_handle,
                                               program_handle,
                                               E_XCATALOG_PROP_CONTENT_SRC_URL,
                                               url,
                                               &url_length);
            if(xstatus == XSTATUS_OK)
            {
                *length = url_length;
            }
        }
        return xstatus;
    }

/* PDL Changes - END */

/* Get the event description */
XSTATUS
    LPSXCTLGSER_GetXTVEventDescription(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XUCHAR * event_description,
        _out_ XUSHORT * length)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;
        XUSHORT             event_desc_length   = 0                     ;

        if((event_description != NULL) && (length != NULL))
        {
            xstatus = GetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_EXT_EVENT_DESCR,
                                                    f_xtv_buffer,
                                                    &event_desc_length);
        }

        if(xstatus == XSTATUS_OK)
        {
            if(*length > event_desc_length)
            {
                *length = event_desc_length;
            }
            APIStrnCpy((UBYTE *)event_description, (const UBYTE *)f_xtv_buffer,
                       *length);
        }
        return xstatus;
    }

/* Set event description */
XSTATUS
    LPSXCTLGSER_SetXTVEventDescription(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR * event_description,
        _in_ XULONG length)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if((event_description != NULL) && (length > 0))
        {
            if(length > MW_MAX_EVENT_SYNOPSIS)
            {
                length = MW_MAX_EVENT_SYNOPSIS;
            }
            APIStrnCpy((UBYTE *)f_xtv_buffer, (const UBYTE *)event_description,
                        (USHORT)length);
            xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_EXT_EVENT_DESCR,
                                                    f_xtv_buffer);
        }
        return xstatus;
    }

#ifdef FEATURE_EXT_EVENT_INFO
/* Get event Extended description */
XSTATUS
    LPSXCTLGSER_GetXTVExtendedEventDescription(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XUCHAR *extended_event_descr,
        _in_out_ XUSHORT *length)
        {
            XSTATUS             xstatus             = XSTATUS_ERROR         ;
            XDATA   xdata = {0};

        if((extended_event_descr != NULL) && (length != NULL))
        {
            xdata.data = extended_event_descr;
            xdata.length=*length;
            xstatus = GetXTVEventDataProperty(catalog_handle,
                                            program_handle,
                                            E_XCATALOG_PROP_EXTENDED_EVENT_INFO,
                                            &xdata);
            if (xstatus == OK)
            {
                *length=xdata.length;
                if(*length>EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN)
                {
                    *length= EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
                }
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVExtendedEventDescription",
                    ": Failed to get extended synopsis from catalog!!!!!!!!"));
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVExtendedEventDescription",
                ": Invalid parameter passed!!!!!!!!"));
        }
        return xstatus;
        }


/* Set event Extended description */
XSTATUS
    LPSXCTLGSER_SetXTVExtendedEventDescription(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR * extended_event_descr,
        _in_ XUSHORT length)
        {
            XSTATUS         xstatus = XSTATUS_ERROR         ;
            XDATA   xdata = {0};

            if((extended_event_descr != NULL) && (length > 0))
            {
                if(length > EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN)
                {
                    length = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
                }

            xdata.data= extended_event_descr;
            xdata.length= length;
            xstatus = SetXTVEventDataProperty(catalog_handle,
                                            program_handle,
                                            E_XCATALOG_PROP_EXTENDED_EVENT_INFO,
                                            &xdata);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_SetXTVExtendedEventDescription",
                ": Invalid parameter passed!!!!!!!!"));
        }
        return xstatus;
        }

#endif /*FEATURE_EXT_EVENT_INFO*/


/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventDisplayInfoDescription(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XUCHAR * event_display_info,
        _in_out_ XUSHORT * length)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR         ;
        XUSHORT             event_desc_info_length  = 0                     ;

        if((event_display_info != NULL) && (length != NULL))
        {
            xstatus = GetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_INFO_NAME,
                                                    f_xtv_buffer,
                                                    &event_desc_info_length);
        }

        if(xstatus == XSTATUS_OK)
        {
            if(*length > event_desc_info_length)
            {
                *length = event_desc_info_length;
            }
            APIStrnCpy((UBYTE *)event_display_info, (const UBYTE *)f_xtv_buffer,
                       *length);
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventDisplayInfoDescription(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *event_display_info,
        _in_ XULONG length)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if((event_display_info != NULL) && (length > 0))
        {
            if(length > MW_MAX_EVENT_SYNOPSIS)
            {
                length = MW_MAX_EVENT_SYNOPSIS;
            }
            APIStrnCpy((UBYTE *)f_xtv_buffer, (const UBYTE *)event_display_info,
                        (USHORT)length);

            xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_INFO_NAME,
                                                    f_xtv_buffer);
        }
        return xstatus;
    }

/* */
XSTATUS LPSXCTLGSER_GetXTVEventRating(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *rating)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT event_rating = 0;

    if (rating != NULL)
    {
        /*CQ636515 - Check if Event properties are updated */
        CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
        /* event_rating has to be a XUCHAR pointer becuase for E_XCATALOG_PROP_RATING
        property XTV will be filling the data as XUCHAR*/
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_RATING,
                                            (XULONG *)&event_rating);
    }
    if (xstatus == XSTATUS_OK)
    {
        *rating = (XUCHAR)(event_rating & 0x00FF);
    }
    return xstatus;
}

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventRating(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR rating)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_RATING,
                                            (XULONG)rating);
        return xstatus;
    }

/* */
XSTATUS LPSXCTLGSER_GetXTVEventGenere(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *genere)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (genere != NULL)
    {
        /* genere has to be a XUCHAR pointer becuase for E_XCATALOG_PROP_GENRE
        property XTV will be filling the data as XUCHAR*/
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_GENRE,
                                            (XULONG *)genere);
    }
    return xstatus;
}

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventGenere(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR genere)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        /* The catalog E_XCATALOG_PROP_GENRE only holds subgenre value also */
        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_GENRE,
                                            (XULONG)genere);
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetXTVEventCatchupStartTime(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *catchup_evt_start_time)
    {
       XSTATUS             xstatus             = XSTATUS_ERROR;

        if (catchup_evt_start_time != NULL)
        {
            xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME,
                                                catchup_evt_start_time);
        }
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetXTVEventCatchupStartTime(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG catchup_evt_start_time)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        /* The catalog E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME holds catchup broadcast event start time */
        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME,
                                            catchup_evt_start_time);
        return xstatus;
    }


/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventContent(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *content)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;
        XULONG              event_content       = 0                     ;

        if(content != NULL)
        {
            xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_FLAGS,
                                                &event_content);
            *content = (XUCHAR)(event_content & 0x000000FF);
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventContent(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR content)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_FLAGS,
                                            (XULONG)content);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventRecordStartTime(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *record_start_time)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if(record_start_time != NULL)
        {
            xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_RECORD_TIME,
                                                record_start_time);
        }
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetXTVEventBookingTime(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *booking_time)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if(booking_time != NULL)
        {
            xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                              E_XCATALOG_PROP_BOOKING_TIME, booking_time);
        }

        return xstatus;
    }

/*While booking of manual recurrance booking once record
  (ENGAPIXtvManRecBookOnceManualRecord) engine needs to get the UTC offset from
  Core and need to set with XTV */
XSTATUS LPSXCTLGSER_SetXTVEventBookingTimeOffset(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XLONG booking_time_offset)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XLONG booking_offset = INVALID_UTC_BOOKING_TIME_OFFSET;

    /* XTV expects offset in mili seconds */
    booking_offset = (booking_time_offset == INVALID_UTC_BOOKING_TIME_OFFSET) ?
        booking_time_offset : (booking_time_offset * NUMBER_OF_MILLISECONDS_PER_SEC);

    xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME,
                                       (XULONG)booking_offset);
    return xstatus;
}

/* ULive00669646 : API to get the current event record start offset
    including the guard time in the current xconnection record file */
XSTATUS LPSXCTLGSER_GetXTVEventRecordStartGuardTimeOffset(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *event_record_start_gt_offset)
{
    XSTATUS xstatus = XSTATUS_ERROR ;

    if(event_record_start_gt_offset != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_RECORD_START_GT_OFFSET,
                                            event_record_start_gt_offset);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventBookingTimeOffset(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XLONG *booking_time_offset)
{
    XSTATUS xstatus = XSTATUS_ERROR ;

    if (booking_time_offset != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                          E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME ,(XULONG*)booking_time_offset);

        /* XTV gives offset in mili seconds */
        *booking_time_offset = (*booking_time_offset == INVALID_UTC_BOOKING_TIME_OFFSET) ?
            *booking_time_offset : (*booking_time_offset / NUMBER_OF_MILLISECONDS_PER_SEC);
    }

    return xstatus;
}

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventRecordDuration(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *record_duration)
    {
        XSTATUS                 xstatus                      = XSTATUS_ERROR;
        XDURATION               xduration                    = 0;
        XEVENT_STATUS           xevent_status                = E_XEVENT_STAT_ILLEGAL;
        XDOWNLOAD_BOOKING_STATUS download_status             = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
        BOOLEAN                  is_current                  = FALSE;
        XBOOL                    is_download                 = XFALSE;
        XBOOL                   is_rb_program                = XFALSE;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        XULONG                  event_record_start_gt_offset = 0;
        XLONG                   rec_duration                 = 0;
        XULONG                  prog_index                   = 0;
        XPVR_XCON_INFO          xconn_info                   = {0};
        XCONNECTION             rb_xconn                     = XCONNECTION_INVALID;
        XBOOL                   is_event_in_sgt              = XFALSE;
#endif

        LPSXCTLGSER_IsDownloadEvent(catalog_handle, program_handle, &is_download);
        if(record_duration != NULL)
        {
            /* Modified for PDL, to get download duration */
            if(is_download == FALSE)
            {
                    xstatus = LPSXCTLGSER_GetXTVPropEventStatus(catalog_handle, program_handle,
                        (XULONG *)&xevent_status);

                is_current = ((xevent_status == E_XEVENT_STAT_PARTIAL_RECORDING) ||
                              (xevent_status == E_XEVENT_STAT_RECORDING));
            }
            else
            {
                xstatus = LPSXCTLGSER_GetXTVEventDownloadStatus(catalog_handle, program_handle, &download_status);
                is_current = ((download_status == E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING) ||
                               (download_status == E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD));
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            *record_duration = 0;

            if(is_current == TRUE)
            {
                xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
                if(xstatus == XSTATUS_OK)
                {
                    xstatus = XWRAP_CATALOG_GetRealDuration(catalog_handle, program_handle, &xduration);
                    LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
                    xstatus |= LPSXCTLGSER_GetXTVEventReviewBufferInfo(catalog_handle, program_handle, &is_rb_program);
                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventRecordDuration",
                        ":Failed to Lock the catalog view"));
                }
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                if ((xstatus == XSTATUS_OK) && (is_rb_program == XTRUE))
                {
                    /* The Real Duration contains duration from Start of RB point, NOT from the start cut point */
                    xstatus = LPSXCTLGSER_GetIndexFromProgramHandle(f_review_buffer_cat_handle,program_handle,&prog_index);

                    /* ULive00891974 : If status is not OK, event is not found in RB catalog.
                       So check if event is in start guard time */
                    if((xstatus != XSTATUS_OK))
                    {
                        xstatus = IsRBEventInStartGuardTime(catalog_handle, program_handle, &is_event_in_sgt);
                    }

                    if((xstatus == XSTATUS_OK) && ((prog_index != 0) || (is_event_in_sgt == XTRUE)))
                    {
                        /* If RB event is not the first item */
                        /* ULive00669646 : Get the record start guard time offset of current
                                event in the current record Xcon file */
                        xstatus = LPSXCTLGSER_GetXTVEventRecordStartGuardTimeOffset(catalog_handle,
                                                                  program_handle, &event_record_start_gt_offset);

                        if(xstatus == XSTATUS_OK)
                        {
                            /* ULive00669646 : Obtain the difference of total record duration & current
                             event guard time record start offset with in xconnection record file*/
                            rec_duration = xduration - event_record_start_gt_offset;

                            /* Update the record duration here */
                            xduration = rec_duration;
                        }
                    }
                    else
                    {
                        /* If Event is the first RB event */
                        rb_xconn = LPSCONFIG_GetRBXconnection();
                        if (XCONNECTION_INVALID != rb_xconn)
                        {
                            xstatus = XPVR_GetXconnInfo(rb_xconn, &xconn_info);
                            if (XSTATUS_OK == xstatus)
                            {
                                xduration -= xconn_info.file_cut_position;
                            }
                        }
                    }
                }
#endif
            }
            else
            {
                xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                            E_XCATALOG_PROP_DURATION_REAL, (ULONG*)&xduration);
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            *record_duration = xduration;
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventBookingPriority(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *booking_priority)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_PRIORITY,
                                            booking_priority);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventBookingPriority(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG booking_priority)
    {
        XSTATUS             xstatus             = XSTATUS_OK         ;
        XSTATUS             temp_xstatus        = XSTATUS_ERROR         ;
        XULONG              ulong_value         = XFALSE                ;

        temp_xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_PRIORITY, &ulong_value);
        /* Avoid the duplication of setting the same value in catalog property */
        if(temp_xstatus != XSTATUS_OK || ulong_value != booking_priority)
        {
            xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_PRIORITY,
                                                booking_priority);
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventDiskPartitionType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *disk_partition_type)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_DISK_QUOTA_ID,
                                            disk_partition_type);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventDiskPartitionType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG disk_partition_type)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if(disk_partition_type == XQUOTA_ID_USER)
        {
            xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_DISK_QUOTA_ID,
                                                disk_partition_type);
        }
        return xstatus;
    }

XSTATUS LPSXCTLGSER_SetXTVEventBookingTypeProperty(_in_ XCATHANDLE catalog_handle,
                                              _in_ XPROGHANDLE program_handle,
                                              _in_ F_XBOOKING_TYPE booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_BOOKING_TYPE,
                                        booking_type);
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventBookingTypeProperty(_in_ XCATHANDLE catalog_handle,
                                              _in_ XPROGHANDLE program_handle,
                                              _in_ F_XBOOKING_TYPE *booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_BOOKING_TYPE,
                                        (XULONG*)booking_type);
    return xstatus;
}

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventRecordedDiskSpace(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *recorded_disk_space)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_PROGRAM_SIZE_KB,
                                            recorded_disk_space);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventEstimatedDiskSpace(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *estimated_disk_space)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        /* Latish - Removed the check for Record status, as for PDL events it gave
           Illegal record booking status */
        if(estimated_disk_space != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_GetProgramSize(catalog_handle, program_handle,
                                                  estimated_disk_space);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventEstimatedDiskSpace",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventDiskStorageType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *disk_storing_type)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_KEEP,
                                             disk_storing_type);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventDiskStorageType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL disk_storing_type)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_KEEP,
                                             disk_storing_type);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventViewedStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *viewed_status)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_VIEWED,
                                             viewed_status);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventViewedStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL viewed_status)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_VIEWED,
                                             viewed_status);
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetXTVEventFullyViewedStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL fully_viewed_status)
    {
        XSTATUS     xstatus =   XSTATUS_ERROR;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle ,
                                            E_XCATALOG_PROP_IS_FULLY_VIEWED,
                                            fully_viewed_status);
        return xstatus;

    }

XSTATUS
    LPSXCTLGSER_GetXTVEventFullyViewedStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL *fully_viewed_status)
    {
        XSTATUS     xstatus =   XSTATUS_ERROR;
        if(fully_viewed_status != NULL)
        {
            xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle ,
                                                E_XCATALOG_PROP_IS_FULLY_VIEWED,
                                                fully_viewed_status);
        }
        return xstatus;
    }
/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventPlayBackStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *play_back_status)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_PLAYING,
                                             play_back_status);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventPlayBackPosition(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *play_back_position)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_LAST_POSITION,
                                            play_back_position);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventPlayBackPosition(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG play_back_position)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_LAST_POSITION,
                                            play_back_position);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventBookingType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *booking_type)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;
        XBOOL               is_remind           = XFALSE                    ;
        XBOOL               is_record           = XFALSE                    ;
        XBOOL               is_manual           = XFALSE                    ;
        XULONG              xbooking_type       = F_XBOOKING_TYPE_UNDEF     ;
        XBOOL               is_download         = XFALSE                    ;
#ifdef DAI_BDL_DELIVERY
        XBOOL               is_bdl              = XFALSE;
#endif

        *booking_type = XTV_BOOKING_TYPE_UNKNOWN;
        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_STRATEGY_RECORD, &is_record);

        /* TODO_Ramaraj : Collection booking */
        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_BOOKING_TYPE, &xbooking_type);

        xstatus |= GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                              E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);

        xstatus |= GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                              E_XCATALOG_PROP_MANUAL_RECORD, &is_manual);

#ifdef FEATURE_IP_PDL
        xstatus |= GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &is_download);
#endif /* FEATURE_IP_PDL */

        if((xstatus == XSTATUS_OK) &&
            (xbooking_type & F_XBOOKING_TYPE_TRANSCODE) == F_XBOOKING_TYPE_TRANSCODE)
        {
            *booking_type = XTV_BOOKING_TYPE_TRANSCODE;
        }

        else
        {
            /* Record Booking */
            if((xstatus == XSTATUS_OK) && (is_record == XTRUE))
            {
                if(is_manual == XTRUE)
                {
                    *booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
                }
                else
                {
                    if((xbooking_type & F_XBOOKING_TYPE_SERIES) == F_XBOOKING_TYPE_SERIES &&
                        (xbooking_type & F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING)
                    {
                        *booking_type = XTV_BOOKING_TYPE_SERIES;
                    }
#ifdef FEATURE_REMOTE_BOOKING
                    /* F_XBOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
                    else if((xbooking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK)
                    {
                        *booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD;
                    }
#endif /* FEATURE_REMOTE_BOOKING */
                    else if((xbooking_type & F_XBOOKING_TYPE_EXPLICIT) == F_XBOOKING_TYPE_EXPLICIT)
                    {
                        *booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
                    }
                    else if((xbooking_type & F_XBOOKING_TYPE_PUSH) == F_XBOOKING_TYPE_PUSH)
                    {
#ifdef DAI_BDL_DELIVERY
                        xstatus |= GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);
                        if(is_bdl == XTRUE)
                        {
                            *booking_type = XTV_BOOKING_TYPE_XPUSH_BDL;
                        }
                        else
#endif /* DAI_BDL_DELIVERY */
                        {
                            *booking_type = XTV_BOOKING_TYPE_XPUSH;
                        }
                    }
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                    else if((xbooking_type & F_XBOOKING_TYPE_CSER) == F_XBOOKING_TYPE_CSER)
                    {
                        /* Booking type of CSER */
                        *booking_type = XTV_BOOKING_TYPE_PRIME;
                    }
#endif
                    else
                    {
                        xstatus = XSTATUS_OK;
                    }
                }
            }

            /* Remind Booking */
            if((xstatus == XSTATUS_OK) && (is_remind == XTRUE))
            {
                xstatus = LPSXCTLGSER_GetXTVEventReminderType(catalog_handle, program_handle,
                                                         &is_remind);
                if(xstatus == XSTATUS_OK)
                {
                    *booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
                    if(is_remind == XTRUE)
                    {
                        *booking_type = XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND;
                    }
#ifdef FEATURE_REMOTE_BOOKING
                    if((xbooking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK)
                    {
                        *booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND;
                    }
#endif /* FEATURE_REMOTE_BOOKING */
                }
            }

            if((xstatus == XSTATUS_OK) && (is_download == XTRUE))
            {
                if ((xbooking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK)
                {
                    *booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD;
                }
                else
                {
                    *booking_type = XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;
                }
            }
        }
        return xstatus;
    }
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
XSTATUS
    LPSXCTLGSER_ClearXTVEventToCSERBooking(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_TYPE booking_type)
{
    XSTATUS    xstatus = XSTATUS_OK;
    XULONG     ulong_value = XFALSE;
    XULONG     planner_flags;
    XULONG     xbooking_type = F_XBOOKING_TYPE_UNDEF;

    if (booking_type == XTV_BOOKING_TYPE_SERIES)
    {
        xbooking_type = (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES);
    }
#ifdef FEATURE_REMOTE_BOOKING
    else if((booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
    {
        /* F_XBOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
        xbooking_type = F_XBOOKING_TYPE_REMBOOK;
    }
#endif /* FEATURE_REMOTE_BOOKING */
    else
    {
        xbooking_type = F_XBOOKING_TYPE_EXPLICIT;
    }

    xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle, E_XCATALOG_PROP_BOOKING_TYPE, &ulong_value);
    ulong_value = ulong_value & ~xbooking_type;
    xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle, E_XCATALOG_PROP_BOOKING_TYPE, ulong_value);
    xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
    planner_flags = planner_flags & ~F_XPLANNER_FLAGS_PLANNER;
    xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle, E_XCATALOG_PROP_PLANNER_FLAGS,planner_flags);
    xstatus |= SetXTVEventBooleanProperty (catalog_handle,program_handle, E_XCATALOG_PROP_IS_RECORD_LED_ON, XTRUE);
    xstatus |= XCATALOG_SetPropBool (catalog_handle, program_handle, E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT, XTRUE);
    xstatus |= XCATALOG_SetPTExpirationTime(catalog_handle, program_handle);

    return xstatus;
}
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventBookingType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_TYPE booking_type)
    {
        XSTATUS             xstatus             = XSTATUS_OK             ;
        XBOOL               is_remind           = XFALSE                    ;
        XBOOL               is_record           = XFALSE                    ;
        XBOOL               is_auto_tune        = XFALSE                    ;
        XULONG              xbooking_type       = F_XBOOKING_TYPE_UNDEF     ;
        XBOOL               bool_value          = XFALSE                    ;
        XSTATUS             temp_xstatus        = XSTATUS_ERROR             ;
        XULONG              ulong_value         = XFALSE                    ;
        XSTATUS		    stat 		= X_OK;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
			XULONG planner_flags;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

        if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)
            ||(booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
        {
            is_remind = XTRUE;
        }
        else if(booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)
        {
            is_remind = XTRUE;
            is_auto_tune = XTRUE;
        }
        else if( (booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD) ||
                 (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)  ||
                 (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
                 (booking_type == XTV_BOOKING_TYPE_SERIES) )
        {
            is_record = XTRUE;
        }

        temp_xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_STRATEGY_RECORD, &bool_value);
        /* Avoid the duplication of setting the same value in catalog property */
        if(temp_xstatus != XSTATUS_OK || bool_value != is_record)
        {
            xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                 E_XCATALOG_PROP_STRATEGY_RECORD, is_record);
        }

        temp_xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_STRATEGY_REMIND, &bool_value);
        /* Avoid the duplication of setting the same value in catalog property */
        if(temp_xstatus != XSTATUS_OK || bool_value != is_remind)
        {
            xstatus |= SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                  E_XCATALOG_PROP_STRATEGY_REMIND, is_remind);
        }

        if(is_remind == XTRUE)
        {
            xstatus |= LPSXCTLGSER_SetXTVEventReminderType(catalog_handle, program_handle,
                                                      is_auto_tune);
        }

        temp_xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                                     E_XCATALOG_PROP_BOOKING_TYPE, &ulong_value);
        /* CQ#275003 - convert the engine booking type to XTV booking type */
        if (booking_type == XTV_BOOKING_TYPE_SERIES)
        {
            xbooking_type = (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES);
        }
#ifdef FEATURE_REMOTE_BOOKING
        else if((booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
                (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)||
                (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
        {
            /* F_XBOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
            xbooking_type = F_XBOOKING_TYPE_REMBOOK;
        }
#endif /* FEATURE_REMOTE_BOOKING */
        else
        {
            xbooking_type = F_XBOOKING_TYPE_EXPLICIT;
        }

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
			xstatus |= LPSXCTLGSER_GetXTVEventPlannerFlagsProperty (catalog_handle, program_handle, &planner_flags);

			if((ulong_value & F_XBOOKING_TYPE_CSER) != 0)
			{
				ulong_value = ulong_value | xbooking_type;

				xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,
																 E_XCATALOG_PROP_BOOKING_TYPE, ulong_value);

				xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,
																 E_XCATALOG_PROP_PLANNER_FLAGS, (planner_flags | F_XPLANNER_FLAGS_PLANNER));

				xstatus |= SetXTVEventBooleanProperty (catalog_handle,
																	program_handle,
																	E_XCATALOG_PROP_IS_RECORD_LED_ON,
																	XTRUE);
    	   xstatus |= XCATALOG_SetPropBool (catalog_handle, program_handle, E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT, XFALSE);

xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,																 E_XCATALOG_PROP_MED, XCATALOG_EXP_DATE_DEFAULT);
			}
			else
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
			{
				/* Avoid the duplication of setting the same value in catalog property */
				if(temp_xstatus != XSTATUS_OK || ulong_value != xbooking_type)
				{
					 xstatus |= SetXTVEventNumberProperty(catalog_handle, program_handle,
																	  E_XCATALOG_PROP_BOOKING_TYPE, xbooking_type);
				}
			}

        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventRecordProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL is_record)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_STRATEGY_RECORD, is_record);

        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventRemindProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL is_remind)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_STRATEGY_REMIND, is_remind);

        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventRemindProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_remind)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_STRATEGY_REMIND, is_remind);
        return xstatus;
    }

XSTATUS LPSXCTLGSER_GetXTVEventTempProperty(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_temp)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
        E_XCATALOG_PROP_TEMP, is_temp);

    return xstatus;
}

XSTATUS
    LPSXCTLGSER_SetXTVEventTempProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL is_temp)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_TEMP, is_temp);

        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventRecordResumeState(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL record_resumed)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_STRATEGY_RESUME,
                                             record_resumed);
        return xstatus;

    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventRecordResumeState(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL *record_resumed)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_STRATEGY_RESUME,
                                             record_resumed);
        return xstatus;

    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventCopyProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL program_to_copy)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_COPY,
                                             program_to_copy);
        return xstatus;

    }

/* Set the UCRID property with XTV */
XSTATUS
    LPSXCTLGSER_SetXTVEventUcridProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG ucrid)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_UCRID,
                                             (XULONG)ucrid);
        return xstatus;

    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventCopyProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL *program_to_copy)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_COPY,
                                             program_to_copy);
        return xstatus;

    }


/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventPlannerFlagsProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG  planner_flags)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventPlannerFlagsProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG  *planner_flags)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventCopiedStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL *program_copied)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_COPIED,
                                             program_copied);
        return xstatus;

    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventScheduleInfoAvailable(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *schedule_info_available)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,
                                             schedule_info_available);
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventScheduleInfoAvailable(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL schedule_info_available)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,
                                             schedule_info_available);
        return xstatus;
    }

/* XTV Scheduler Event properties: Book Marks  */
/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventTotalBookMarks(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *total_book_marks)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if(total_book_marks != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_SkipPointGetNum(catalog_handle, program_handle,
                                                   total_book_marks);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventTotalBookMarks",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventBookMark(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XULONG book_mark_index,  _out_ XDURATION *book_mark_duration)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        if(book_mark_duration != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_SkipPointGet(catalog_handle, program_handle,
                                                book_mark_index, book_mark_duration);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventBookMark",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventNextBookMark(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_out_ XDURATION *book_mark_duration, _out_ XULONG *book_mark_index)
    {
        XSTATUS             xstatus                         = XSTATUS_ERROR         ;
        XDURATION           exact_book_mark_duration        = 0                     ;

        if((book_mark_duration != NULL) && (book_mark_index != NULL))
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_SkipPointGetNext(catalog_handle, program_handle,
                                                    *book_mark_duration, &exact_book_mark_duration,
                                                    (XLONG*)book_mark_index);
                if (xstatus == XSTATUS_OK)
                {
                    *book_mark_duration = exact_book_mark_duration;
                }
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventNextBookMark",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventPreviousBookMark(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_out_ XDURATION *book_mark_duration, _out_ XULONG *book_mark_index)
    {
        XSTATUS             xstatus                         = XSTATUS_ERROR         ;
        XDURATION           exact_book_mark_duration        = 0                     ;

        if((book_mark_duration != NULL) && (book_mark_index != NULL))
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_SkipPointGetPrevious(catalog_handle, program_handle,
                                                        *book_mark_duration, &exact_book_mark_duration,
                                                        (XLONG*)book_mark_index);
                if (xstatus == XSTATUS_OK)
                {
                    *book_mark_duration = exact_book_mark_duration;
                }
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventPreviousBookMark",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }


/* */
XSTATUS
    LPSXCTLGSER_SetXTVEventBookMark(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XDURATION book_mark_duration)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_SkipPointAdd(catalog_handle, program_handle,
                                            book_mark_duration);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventBookMark",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_ClearXTVEventBookMark(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XULONG bookmark_index)
    {
        XSTATUS             xstatus                         = XSTATUS_ERROR         ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_SkipPointRemove(catalog_handle, program_handle,
                                               bookmark_index);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_ClearXTVEventBookMark",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_StartPropertiesChangeProcess(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_StartProcess(catalog_handle, program_handle);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_StartPropertiesChangeProcess",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_FinishPropertiesChangeProcess(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XBOOL commit_changes)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_FinishProcess(catalog_handle, program_handle, commit_changes);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_FinishPropertiesChangeProcess",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }

/* */
XSTATUS LPSXCTLGSER_AddEventToCatalog(_in_ XCATHANDLE catalog_handle, _in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
    _in_ XTV_BOOKING_TYPE booking_type, _out_ XPROGHANDLE *program_handle,LPS_BOOKING_PURCHASE_INFO *purchaseInf)
{
    XSTATUS             xstatus             = XSTATUS_ERROR             ;
    XBOOKING_STRATEGY   xbooking_type       = F_XBOOKING_STRATEGY_NONE  ;

    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = XSTATUS_ERROR;
        if( (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
            (booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
            (booking_type == XTV_BOOKING_TYPE_SERIES) ||
            (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
        {
            switch(booking_type)
            {
            case XTV_BOOKING_TYPE_SCHEDULE_RECORD:
            case XTV_BOOKING_TYPE_SERIES:
            case XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD:
                xbooking_type = F_XBOOKING_STRATEGY_RECORD;
                break;
            default:
                xbooking_type = F_XBOOKING_STRATEGY_REMIND;
            }
/* In case of Zapper this call will go to PSC Lite where XWRAP_CATALOG_AddItem requires an extra
* paramenter LPS_BOOKING_PURCHASE_INFO *purchaseInf */
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
                xstatus = XWRAP_CATALOG_AddItem( catalog_handle, program_handle,
                                            &(event_program_loc->xtv_event_locator),
                                            &(event_program_loc->xtv_event_start_time),
                                            event_program_loc->xtv_event_duration,
                                xbooking_type,
                                purchaseInf->nvram_slot_number);
#else
            xstatus = XWRAP_CATALOG_AddItem( catalog_handle, program_handle,
                                        &(event_program_loc->xtv_event_locator),
                                        &(event_program_loc->xtv_event_start_time),
                                        event_program_loc->xtv_event_duration,
                                        xbooking_type);
#endif
        }
        else if(booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD)
        {
            xbooking_type = F_XBOOKING_STRATEGY_RECORD;
            /* */
            xstatus = XWRAP_CATALOG_AddManualItem( catalog_handle, program_handle,
                                              &(event_program_loc->xtv_event_locator),
                                              &(event_program_loc->xtv_event_start_time),
                                              event_program_loc->xtv_event_duration,
                                              xbooking_type, E_XRECORD_MAN_FREQUENCY_ONCE);
        }

        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SetXTVEventStringTypeProperty",
            ":Failed to Lock the catalog view"));
    }
    return xstatus;
}

/* PDL Changes */
XSTATUS
    LPSXCTLGSER_AddIPEventToCatalog (_in_ XCATHANDLE catalog_handle,
                                             _in_ XLOCATOR_IP_PROGRAM *ip_program_loc,
                                             _in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params,
                                             _out_ XPROGHANDLE *program_handle)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus =  XWRAP_CATALOG_AddIpProgramItem (catalog_handle,
                                             program_handle,
                                             ip_program_loc,
                                             pBooking_params );
        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
     }
     else
     {
           LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_AddIPEventToCatalog",
                ":Failed to Lock the catalog view"));
     }
    return xstatus;
}

/* PDL Changes - END */

#ifdef FEATURE_SYNC_AND_GO
/* Adding a transcode booking in catalog */
XSTATUS LPSXCTLGSER_AddTranscodeEventToCatalog (_in_ XCATHANDLE catalog_handle,
                                                _in_ XULONG source_prog_id,
                                                _in_ XULONG transcode_profile_id,
                                                _out_ XPROGHANDLE* program_handle)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);

    if(xstatus == XSTATUS_OK)
    {

        xstatus =  XWRAP_CATALOG_AddTranscodeItem (catalog_handle,
                                                        source_prog_id,
                                                        transcode_profile_id,
                                                        program_handle );

        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCTLGSER_AddTranscodeEventToCatalog ",
            "xstatus[%d],transcode_profile_id[%ld] ",xstatus, transcode_profile_id));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_AddIPEventToCatalog",
                ":Failed to Lock the catalog view"));
    }
    return xstatus;
}

/* Get transcode status */
XSTATUS LPSXCTLGSER_GetXTVEventTranscodeStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ LPS_TRANSCODE_STATE *transcode_status)
{
    XBOOL   is_failed = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONTENT_STATUS content_status = E_XCONTENT_STATUS_ILLEGAL;
    XTRANSCODE_BOOKING_STATUS xtranscode_booking_status = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    MEDIA_SESSION_STATE msp_session_state = E_SESSION_STATE_UNDEF;

    if (transcode_status != NULL)
    {
        *transcode_status = LPS_TRANSCODE_STATE_NONE;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_IS_FAILED, &is_failed);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,(XULONG*)&xtranscode_booking_status);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,(XULONG*)&content_status);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_MSP_SESSION_STATE,(XULONG*)&msp_session_state);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventTranscodeStatus ",
        "xstatus = [%ld],is_failed[%d],xtranscode_booking_status[%d],content_status[%d] "
        "msp_session_state[%d]", xstatus, is_failed, xtranscode_booking_status, content_status,
        msp_session_state));

    if (xstatus == XSTATUS_OK)
    {
        if (is_failed == XFALSE)
        {
            if (xtranscode_booking_status == E_XTRANSCODE_BOOKING_STATUS_ENDED)
            {
                if (content_status == E_XCONTENT_STATUS_ALL)
                {
                    *transcode_status = LPS_TRANSCODE_STATE_COMPLETED;
                }
                else if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    *transcode_status = LPS_TRANSCODE_STATE_PARTIAL_TRANSCODED;
                }
            }
            else
            {
                switch(msp_session_state)
                {
                    case E_SESSION_STATE_QUEUED:
                    case E_SESSION_STATE_SCHEDULED:
                        *transcode_status = LPS_TRANSCODE_STATE_BOOKED;
                        break;

                    case E_SESSION_STATE_ACTIVE:
                        *transcode_status = LPS_TRANSCODE_STATE_IN_PROGRESS;
                        break;

                    case E_SESSION_STATE_SUSPENDED:
                        *transcode_status = LPS_TRANSCODE_STATE_SUSPENDED;
                        break;

                    default:
                        break;
                }
            }
        }
        else
        {
            *transcode_status = LPS_TRANSCODE_STATE_FAILED;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventTranscodeStatus ",
        "transcode_status = %d", *transcode_status));
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetTranscodedLocators(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ USHORT *no_of_locators,
    _out_ XPROGHANDLE *prog_handle_list)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);

    if(xstatus == XSTATUS_OK)
    {
        xstatus =  XWRAP_CATALOG_FindAllTranscodeBookings(catalog_handle,
                                                        program_handle,
                                                        (int *)no_of_locators,
                                                        prog_handle_list);

        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCTLGSER_GetTranscodedLocators ",
            "xstatus[%d],no_of_items[%ld] ",xstatus, no_of_locators));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetTranscodedLocators",
                ":Failed to Lock the catalog view"));
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventTransferStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ LPS_TRANSFER_STATE *transfer_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_transferring = XFALSE;
    XULONG transfer_count = 0;

    *transfer_status = LPS_TRANSFER_STATE_NONE;

    xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
        E_XCATALOG_PROP_IS_BEING_TRANSFERRED , &is_transferring);

    if ( (xstatus == XSTATUS_OK) && (is_transferring == XTRUE) )
    {
        *transfer_status = LPS_TRANSFER_STATE_IN_PROGRESS;
    }
    else
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT, &transfer_count);

        if ( (xstatus == XSTATUS_OK) && (transfer_count > 0) )
        {
            *transfer_status = LPS_TRANSFER_STATE_COMPLETED;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventTransferStatus ",
        "transfer_status = %d", *transfer_status));

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventSourceProgramID(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE transcode_program_handle,
    _out_ XPROGRAM_ID *record_program_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (record_program_id == NULL)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventSourceProgramID",
            " Invalid Params"));
        return xstatus;
    }

    xstatus = GetXTVEventNumberProperty(catalog_handle, transcode_program_handle,
        E_XCATALOG_PROP_SOURCE_PROG_ID, record_program_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventSourceProgramID ",
        "GetXTVEventNumberProperty xstatus = %d, record_program_id = %d", xstatus, *record_program_id));

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXtvTranscodeEventProfileId(_in_ XCATHANDLE catalog_handle,
        XPROGHANDLE program_handle, _out_ XLONG *profile_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,
                                        (XULONG*)profile_id);
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventTranscodeBookingStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *transcode_booking_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (transcode_booking_status != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, transcode_booking_status);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventTranscodeBookingStatus ",
            "transcode_booking_status = %d", *transcode_booking_status));
    }
    return xstatus;
}
#endif /* FEATURE_SYNC_AND_GO */

XSTATUS
    LPSXCTLGSER_AddReviewBufferEventToCatalog(_in_ XCATHANDLE catalog_handle, _in_ LOCATOR *rb_event_loc,
        _out_ XPROGHANDLE *program_handle)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;
        XPROGHANDLE         rb_program_handle   = XPROGHANDLE_ILLEGAL       ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, rb_event_loc, &rb_program_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_AddItemFromRB(catalog_handle, rb_program_handle, program_handle);
            }
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_AddReviewBufferEventToCatalog",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }


/* */
XSTATUS
    LPSXCTLGSER_DeleteXTVEventFromCatalog(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_CommitDeleteItem(catalog_handle, program_handle);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_DeleteXTVEventFromCatalog",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_CancelXTVEventFromCatalog(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XULONG cancel_reason)
    {
        XSTATUS         xstatus                 = XSTATUS_ERROR             ;

         xstatus = LPSXCTLGSER_StopXTVEventRecordingFromCatalog(catalog_handle, program_handle,
                                                              cancel_reason);
          if(xstatus == XSTATUS_OK)
          {
              xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                       E_XCATALOG_PROP_CANCELLED, XTRUE);
          }

        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_StopXTVEventRecordingFromCatalog(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XULONG stop_reason)
    {
        XSTATUS         xstatus                 = XSTATUS_ERROR             ;
        LOCATOR         xtv_locator             = {0}                       ;

        xstatus = LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle, &xtv_locator);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XPVR_StopCurrentRecording((xtv_locator.loc).xtv_prog_id);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_StopXTVEventRecordingFromCatalog",
                ":Failed to Get XTVEvent Locator"));
        }
        if((xstatus == XSTATUS_OK) && (stop_reason == XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_CONFLICT))
        {
           xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                               E_XCATALOG_PROP_RECORD_REASON,
                                               E_XREC_WARN_REASON_CONFLICT);
        }
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetMatchingEventListFromCatalog(_in_ XCATHANDLE catalog_handle,
        _in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
        _out_ XPROGHANDLE *program_handle_list, _in_out_ XULONG *program_handle_list_size)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        return xstatus;
    }

/* */
XSTATUS
    LPSXCTLGSER_GetXTVEventReminderType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *reminder_type)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR             ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle, E_XCATALOG_PROP_AUTO_TUNE, reminder_type);

        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetXTVEventReminderType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL reminder_type)
    {
        XSTATUS     xstatus                 = XSTATUS_ERROR             ;

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle, E_XCATALOG_PROP_AUTO_TUNE, reminder_type);

        return xstatus;
    }


XSTATUS
    LPSXCTLGSER_GetXTVEventEITRecordStartOffset(_in_ XCATHANDLE catalog_handle,
        XPROGHANDLE program_handle, _out_ XLONG *record_offset)
    {
        XSTATUS     xstatus                 = XSTATUS_ERROR             ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_EIT_START_OFFSET,
                                            (XULONG*)record_offset);
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetXTVEventEITRecordEndOffset(_in_ XCATHANDLE catalog_handle,
        XPROGHANDLE program_handle, _out_ XLONG *record_offset)
    {
        XSTATUS     xstatus                 = XSTATUS_ERROR             ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_EIT_END_OFFSET,
                                            (XULONG*)record_offset);
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetXTVEventReviewBufferInfo(_in_ XCATHANDLE catalog_handle,
        XPROGHANDLE program_handle, _out_ XBOOL *rb_event)
    {
        XSTATUS     xstatus                 = XSTATUS_ERROR             ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_REVIEW_BUFFER,
                                            rb_event);
        return xstatus;
    }

#if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER))
XSTATUS
    LPSXCTLGSER_GetXTVEventRemotePlaySessionCount(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *remote_session_count)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                   E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,
                                   remote_session_count);
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetXTVEventRemotePlaySessionCount(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG remote_session_count)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                 E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,
                                 remote_session_count);
        return xstatus;
    }
#endif /* #if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER)) */

XSTATUS
    LPSXCTLGSER_GetXTVProgramHandleFromFilename(_in_ XCATHANDLE catalog_handle,
         _in_ XUCHAR *file_name, _out_ XPROGHANDLE *program_handle,
        _out_ XULONG *no_of_items_found)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CATALOG_FindByFileNameAll (catalog_handle, file_name,
                           no_of_items_found, program_handle);

    return xstatus;
}

XSTATUS
    LPSXCTLGSER_GetXTVEventReviewBufferBookingInfo(_in_ XCATHANDLE catalog_handle,
        XPROGHANDLE program_handle, _out_ REVIEW_BUFFER_EVENT_BOOKING_INFO *booked_rb_event_info)
    {
        XSTATUS     xstatus                 = XSTATUS_ERROR             ;

        if(booked_rb_event_info != NULL)
        {
            xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                 E_XCATALOG_PROP_SAVE_FROM_RB,
                                                 &(booked_rb_event_info->booked_rb_event));
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT,
                                                (XULONG*) &(booked_rb_event_info->booked_rb_event_state));
        }
        return xstatus;
    }

/* Sets the auto tune timer for the reminder */
STATUS
    LPSXCTLGSER_SetXTVEventReminderInfo(_in_ XCATHANDLE catalog_handle,
       _in_ XPROGHANDLE program_handle,_in_ LOCATOR *event_locator)
{
    XSTATUS             xstatus             = XSTATUS_ERROR ;
    XULONG              event_start_time    = 0             ;
    LONG                diff                = 0             ;
    ULONG               cur_time            = 0             ;
    AUTO_TUNE_OPTION    auto_tune_option    = REMIND        ;
    USHORT              event_index         = 0             ;
    XBOOL               is_auto_tune        = XFALSE        ;
    BOOLEAN             event_exists        = FALSE;
    NVRAM_GENERAL_SETTINGS  nvramData       = {0};
    STATUS              status              = ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventReminderInfo",
        ": Proghandle[%d] ", program_handle));

    status = STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        auto_tune_option = (AUTO_TUNE_OPTION)nvramData.auto_tune_option;
    }

    if ((status != OK) || (auto_tune_option == AUTO_TUNE))
    {
        xstatus = XSTATUS_OK;
        is_auto_tune = XTRUE;
    }
    else
    {
        xstatus = LPSXCTLGSER_GetXTVEventReminderType(catalog_handle, program_handle,
                    &is_auto_tune);
    }

    if ((xstatus == XSTATUS_OK) && (is_auto_tune == XTRUE))
    {
        xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle,
                    &event_start_time);
        if(xstatus == XSTATUS_OK)
        {
            /* CQ 664637: Step 1. check if the event is already in auto tune program list.  */
            event_exists = IsEventInAutoTuneList (event_locator);

            /* Step 2. Append in the auto tune list, ONLY if the event does not exist */
            if (event_exists == FALSE)
            {
                for (event_index = 0; event_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; event_index++)
                {
                    if (f_auto_tune_programs[event_index].valid_program == XFALSE)
                    {
                        f_auto_tune_programs[event_index].xtv_event_locator = *event_locator;
                        f_auto_tune_programs[event_index].valid_program = XTRUE;
                        LPS_UTIL_GetCurrentUTCTimeAsLong(&cur_time);
                        diff = (LONG)event_start_time - (LONG)cur_time ;
                        if (diff >= 0)
                        {
                            f_auto_tune_programs[event_index].timer.delay = diff;
                            f_auto_tune_programs[event_index].timer.timer_proc = AutoTuneTimerProc;
                            LPS_TIMEUTIL_SetTimer(&f_auto_tune_programs[event_index].timer);
                        }
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventReminderInfo",
                            ": auto_tune_slot occupied[%d]", event_index ));
                        break;
                    }
                }
             }
         }
    }

    return xstatus;
}

void LPSXCTLGSER_ClearAutoTuneInformation(_in_ LOCATOR *xtv_event_locator)
{
    USHORT reminder_index;

    for(reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
    {
        if((f_auto_tune_programs[reminder_index].valid_program == XTRUE) &&
            ((f_auto_tune_programs[reminder_index].xtv_event_locator).loc.xtv_prog_id ==
             xtv_event_locator->loc.xtv_prog_id))
        {
            f_auto_tune_programs[reminder_index].valid_program = XFALSE;

             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_ClearAutoTuneInformation",
                        "auto_tune_slot cleared[%d] prog_id[%d]", reminder_index,
                         (f_auto_tune_programs[reminder_index].xtv_event_locator).loc.xtv_prog_id));
            break;
        }
    }
}

XSTATUS
    LPSXCTLGSER_GetXTVEventPPVData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ LPS_BOOKING_PURCHASE_INFO *ppv_data)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR          ;
        XUSHORT     price_str_len   = EPGE_MAX_PRICE_STRING_LENGTH;
        XBOOL       is_charged      = XFALSE                 ;

        if(ppv_data != NULL)
        {
            xstatus = GetXTVEventPPVType(catalog_handle, program_handle, &(ppv_data->ppv_type));
        }

        /*ULive00757165: Engine should not return the purchase data if EPG doesn't set these data*/

        if((xstatus == XSTATUS_OK) &&(ppv_data->ppv_type != PPV_TYPE_UNKNOWN))
        {
            (ppv_data->purchase_id_data).viewed = XFALSE;

            GetXTVEventCaServiceData(catalog_handle, program_handle, (ULONG *)&(ppv_data->purchase_slot_number),
                                     &((ppv_data->purchase_id_extra_data).ca_service_id));


            GetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                          E_XCATALOG_PROP_PRICE_STR,
                                          ppv_data->price_array,
                                          &price_str_len);

            GetXTVEventNumberProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_EXPIRATION_TIME,
                                      &((ppv_data->purchase_id_data).expiration_date));

            LPSXCTLGSER_GetXTVEventFinalExpirationDate(catalog_handle, program_handle,
                                                  &(ppv_data->final_expiration_date));

            GetXTVEventNumberProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_PURCHASE_TAG,
                                      (ULONG*)&(ppv_data->purchase_slot_number));

            /*
                Should not get the E_XCATALOG_PROP_RENTAL_PERIOD in expiration date field.
                The property is not used. Expiration date should be got from
                E_XCATALOG_PROP_EXPIRATION_TIME property only.
            */

            /*
            GetXTVEventNumberProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_RENTAL_PERIOD,
                                      &((ppv_data->purchase_id_data).expiration_date));
            */
            GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_CA_VIEWED,
                                      &is_charged);
            if(is_charged == XTRUE)
            {
                (ppv_data->purchase_id_data).viewed = XTRUE;
            }

        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }

        return xstatus;
    }

 XSTATUS
    LPSXCTLGSER_SetXTVEventPPVData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ LPS_BOOKING_PURCHASE_INFO *ppv_data)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR         ;

        if((ppv_data != NULL) && (ppv_data->ppv_type != PPV_TYPE_UNKNOWN))
        {
            if((ppv_data->ppv_type == PPV_TYPE_OPPV) ||
               (ppv_data->ppv_type == PPV_TYPE_MOPPV))
            {
                xstatus = SetXTVEventOPPVData(catalog_handle, program_handle, ppv_data);
            }
            else
            {
                xstatus = SetXTVEventIPPVData(catalog_handle, program_handle, ppv_data);
            }

            SetXTVEventPPVType(catalog_handle, program_handle, ppv_data->ppv_type);
        }

        return xstatus;
    }

XSTATUS  LPSXCTLGSER_GetXTVPropEventStatus(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *property_value)

{
     XSTATUS status =XSTATUS_ERROR;

     status = GetXTVEventNumberProperty( catalog_handle,program_handle,E_XCATALOG_PROP_EVENT_STATUS, property_value);

     return status;

}

XSTATUS
    LPSXCTLGSER_GetXTVPropCancelled(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_cancelled)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_CANCELLED,
                                             is_cancelled);
        return xstatus;
    }

XSTATUS
LPSXCTLGSER_GetXTVPropLocaterEvent( _in_ XPROGRAM_ID prog_id,_out_ XDATA *property_data)
{
    XSTATUS         xstatus =XSTATUS_ERROR;
    LOCATOR     xtv_loc;
    XCATHANDLE         catalog_handle      = XCATHANDLE_ILLEGAL    ;
       XPROGHANDLE       program_handle      = XPROGHANDLE_ILLEGAL   ;

    catalog_handle=LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    xtv_loc.loc.xtv_prog_id =prog_id;
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, &xtv_loc,
                &program_handle);
    if(xstatus ==XSTATUS_OK)
    {
        xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_LOCATOR_EVENT, (XDATA *)property_data);
    }

    return xstatus;
}
XSTATUS
LPSXCTLGSER_GetXprogID(_in_ XCONNECTION xconn, _out_ XPROGRAM_ID *xprog_id)
{
    XSTATUS xstatus=XSTATUS_ERROR;
    xstatus=XPVR_GetProgramId(xconn,xprog_id);
    return xstatus;
}
XSTATUS
LPSXCTLGSER_GETXTVProgramInfo(XPROGRAM_ID prog_id ,XPVR_PROGRAM_INFO *xpvr_program_info)
{
    XSTATUS xstatus =XSTATUS_ERROR;
    xstatus = XPVR_GetProgramInfo(prog_id, xpvr_program_info);
    return xstatus;

}

/* Latish - PDL Scrambled changes */

XSTATUS
    LPSXCTLGSER_SetXTVEventAssetID(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_ XUCHAR* asset_id,
                                      _in_ XULONG asset_id_len)
        {
            XSTATUS     xstatus             = XSTATUS_OK;
        XDATA       asset_id_data   = {0};

        if(asset_id != NULL && asset_id_len != 0)
        {
            asset_id_data.data = asset_id;

            if(asset_id_len > EPGE_MAX_ASSET_ID_LENGTH)
            {
                asset_id_data.length = EPGE_MAX_ASSET_ID_LENGTH;
            }
            else
            {
                asset_id_data.length = asset_id_len;
            }

            xstatus = SetXTVEventDataProperty(catalog_handle,
                                              program_handle,
                                              E_XCATALOG_PROP_XTV_S_ASSET_ID,
                                              &asset_id_data);

            if(xstatus == XSTATUS_OK)
                {
                        xstatus = SetXTVEventNumberProperty(catalog_handle,
                                    program_handle, E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH,
                                    asset_id_len);
                }
        }

        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetXTVEventFECMData(_in_ XCATHANDLE catalog_handle,
                                         _in_ XPROGHANDLE program_handle,
                                         _in_ XUCHAR* fecm,
                                         _in_ XULONG fecm_len)
        {
            XSTATUS     xstatus         = XSTATUS_ERROR;
        XDATA       fecm_data   = {0};

        if(fecm != NULL && fecm_len != 0)
        {
            fecm_data.data = fecm;

            if(fecm_len > EPGE_MAX_FECM_LENGTH)
            {
                fecm_data.length = EPGE_MAX_FECM_LENGTH;
            }
            else
            {
                fecm_data.length = fecm_len;
            }

            xstatus = SetXTVEventDataProperty(catalog_handle,
                                              program_handle,
                                              E_XCATALOG_PROP_PURCHASE_PACKETS,
                                              &fecm_data);
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = SetXTVEventBooleanProperty(catalog_handle,
                                                program_handle,
                                                E_XCATALOG_PROP_PURCHASE_PACKET_VALID,
                                                XTRUE);
            }
        else
        {
            xstatus = SetXTVEventBooleanProperty(catalog_handle,
                                                program_handle,
                                                E_XCATALOG_PROP_PURCHASE_PACKET_VALID,
                                                XFALSE);
        }

        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetPDLEventProgressivePlaybackOption(_in_ XCATHANDLE     catalog_handle,
                                                _in_ XPROGHANDLE    program_handle,
                                                _out_ XBOOL*        progressive_playback_allowed)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        if(progressive_playback_allowed != NULL)
        {

            xstatus = GetXTVEventBooleanProperty(catalog_handle,
                                                     program_handle,
                                                     E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED,
                                                     progressive_playback_allowed);
        }

        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetPDLEventProgressivePlaybackOption(_in_ XCATHANDLE     catalog_handle,
                                                _in_ XPROGHANDLE    program_handle,
                                                _in_ XBOOL          progressive_playback_allowed)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = SetXTVEventBooleanProperty(catalog_handle,
                                                program_handle,
                                                E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED,
                                                progressive_playback_allowed);
        return xstatus;
    }

/* Latish - PDL Scrambled changes  - END */


XSTATUS
    LPSXCTLGSER_FindEventInCatalog(_in_ XCATHANDLE catalog_handle,
        _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc, _out_ XPROGHANDLE *program_handle)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR;

        if(prog_event_loc != NULL && program_handle != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if (xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_FindByRef(catalog_handle, program_handle,
                                          &(prog_event_loc->xtv_event_locator),
                                          &(prog_event_loc->xtv_event_start_time));

                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_FindEventInCatalog",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_FindAllRefEventsInCatalog(_in_ XCATHANDLE catalog_handle, _in_ XLOCATOR_EVENT *xtv_event_locator,
        _in_ XTIME *event_time,_in_out_ int *num_items_found,_out_ XPROGHANDLE *program_handle_list)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR;

        if(xtv_event_locator != NULL && program_handle_list != NULL && event_time != NULL && num_items_found != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if (xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_FindByRefAll(catalog_handle,xtv_event_locator,
                                        event_time,num_items_found,program_handle_list);

                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_FindAllRefEventsInCatalog",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_FindAllRefEventsByIpProgramLoc(_in_ XCATHANDLE catalog_handle,
        _in_ XLOCATOR_IP_PROGRAM *xlocator_ip_prog,
        _in_out_ int *num_items_found,_out_ XPROGHANDLE *program_handle_list)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR;

        if(xlocator_ip_prog != NULL && program_handle_list != NULL && num_items_found != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if (xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_FindByIpProgramLoc(catalog_handle,xlocator_ip_prog,
                                        num_items_found,program_handle_list);

                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_FindAllRefEventsByIpProgramLoc",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetApproxFreeDiskSize(_in_ XCATHANDLE catalog_handle,_in_ XBOOL add_deleted,
        _in_ XBOOL remove_booked, _out_ XULONG *disk_size)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR;

        if(disk_size != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if (xstatus == XSTATUS_OK)
            {
           xstatus = XWRAP_CATALOG_ApproxedFreeDisk(catalog_handle ,add_deleted ,remove_booked,disk_size);

                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_FindAllRefEventsByIpProgramLoc",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* To get the item specific data from private catalog memory */
XSTATUS
    LPSXCTLGSER_GetXTVEventPrivateData(_in_ LOCATOR *xtv_locator, _in_ XTV_PRIVATE_DATA_ITEM_ID id,
        _out_ UBYTE *catalog_data, _out_ USHORT *length)
    {
        XSTATUS         xstatus             = XSTATUS_ERROR;
        XDATA           property_data       = {0};
        XCATHANDLE      catalog_handle      = 0;
        XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL;
        USHORT          item_offset         = 0;
        USHORT          item_size           = 0;

        XTV_PRIVATE_DATA_ITEM_DESC      *private_data_item_desc = NULL;
        UBYTE                           catalog_buffer[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] ={0};

        if(xtv_locator != NULL && catalog_data != NULL)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventPrivateData",
                " loc[%x] ID[%d]", xtv_locator->loc.xtv_prog_id, id));

            item_offset = getXTVPrivateDataItemDesc(id, &private_data_item_desc);

            if(NULL != private_data_item_desc)
            {
                item_size    = private_data_item_desc ->item_size;

                if(xtv_locator->loc.xtv_prog_id == f_event_private_data_cache.program_id)
                {
                    /* Get data from stored cache(f_event_private_data_cache) */
                    memcpy(catalog_buffer, f_event_private_data_cache.catalog_data, XCATALOG_EPG_PRIVATE_DATA_MAX_LEN);
                    xstatus = XSTATUS_OK;
                }
                else
                {
                    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
                    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,xtv_locator,&program_handle);

                    if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
                    {
                        property_data.data      = (XUCHAR *)catalog_buffer;
                        property_data.length    = XCATALOG_EPG_PRIVATE_DATA_MAX_LEN;
                        xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                                  E_XCATALOG_PROP_EPG_PRIVATE_DATA, &property_data);
                    }

                    if(xstatus == XSTATUS_OK)
                    {
                        /* Cache the data */
                        f_event_private_data_cache.program_id = xtv_locator->loc.xtv_prog_id;
                        memcpy(f_event_private_data_cache.catalog_data,catalog_buffer, XCATALOG_EPG_PRIVATE_DATA_MAX_LEN);
                    }
                }

                if ((item_offset < XCATALOG_EPG_PRIVATE_DATA_MAX_LEN)
                    && ((item_offset + item_size) < XCATALOG_EPG_PRIVATE_DATA_MAX_LEN))
                {
                    /* extract the respective item data from catalog buffer */
                    memcpy(catalog_data,
                        (catalog_buffer + item_offset),
                        item_size);
                    *length     = item_size;
                }
            }
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventPrivateData ",
            "@ return status[%d]", xstatus));
        return xstatus;
    }

/* To set store the item specific data from private catalog memory */
XSTATUS
    LPSXCTLGSER_SetXTVEventPrivateData( _in_ LOCATOR *xtv_locator, _in_ XTV_PRIVATE_DATA_ITEM_ID id,
        _in_ UBYTE *catalog_data)
    {
        XSTATUS         xstatus             = XSTATUS_ERROR;
        XDATA           property_data       = {0};
        XCATHANDLE      catalog_handle      = 0;
        XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL;
        USHORT          item_size       = 0;
        USHORT          item_offset     = 0;
        USHORT          tot_offset      = 0;

        UBYTE                           catalog_buffer[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] ={0};
        XTV_PRIVATE_DATA_ITEM_DESC      *private_data_item_desc = NULL;

        if(xtv_locator != NULL && catalog_data != NULL)
        {
            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,xtv_locator,&program_handle);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventPrivateData",
            " loc[%x] ID[%d]", xtv_locator->loc.xtv_prog_id, id));

        item_offset = getXTVPrivateDataItemDesc(id, &private_data_item_desc);

        if(NULL != private_data_item_desc)
        {
            item_size = private_data_item_desc ->item_size;

            if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL && item_size != 0)
            {
                if(xtv_locator->loc.xtv_prog_id == f_event_private_data_cache.program_id)
                {
                    /* Get data from stored cache(f_event_private_data_cache) */
                    memcpy(catalog_buffer, f_event_private_data_cache.catalog_data, XCATALOG_EPG_PRIVATE_DATA_MAX_LEN);
                    xstatus = XSTATUS_OK;
                }
                else
                {
                    property_data.data = (XUCHAR *)catalog_buffer;
                    property_data.length = XCATALOG_EPG_PRIVATE_DATA_MAX_LEN;

                    xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                              E_XCATALOG_PROP_EPG_PRIVATE_DATA, &property_data);
                }

                if(xstatus == XSTATUS_OK)
                {
                    tot_offset = item_offset + item_size;

                    if(tot_offset <= XCATALOG_EPG_PRIVATE_DATA_MAX_LEN)
                    {
                        /* copy the respective item data into catalog buffer */
                        memcpy((catalog_buffer+item_offset),
                                catalog_data,
                                item_size);

                        property_data.data      = (XUCHAR *)catalog_buffer;
                        property_data.length    = XCATALOG_EPG_PRIVATE_DATA_MAX_LEN;

                        xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_EPG_PRIVATE_DATA, &property_data);

                        if(xstatus == XSTATUS_OK && xtv_locator->loc.xtv_prog_id == f_event_private_data_cache.program_id)
                        {
                            /* Update the cache the data */
                            memcpy(f_event_private_data_cache.catalog_data,catalog_buffer,XCATALOG_EPG_PRIVATE_DATA_MAX_LEN);
                        }
                    }
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,"LPSXCTLGSER_SetXTVEventPrivateData ",
                            "Private data Item description size is exceed with xtv private catalog max size"));
                    }
                }
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventPrivateData ",
            "@ return status[%d]", xstatus));
        return xstatus;
    }

#ifdef FEATURE_MULTI_OFFER
XSTATUS
    LPSXCTLGSER_GetMultiOfferMetaData(_in_ LOCATOR* loc, _out_ XDATA *property_data )
{
    XCATHANDLE          catalog_handle              = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE         program_handle              = XPROGHANDLE_ILLEGAL   ;
    XSTATUS             xstatus = XSTATUS_ERROR;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, loc, &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = GetXTVEventDataProperty(catalog_handle, program_handle, E_XCATALOG_PROP_MULTI_OFFER_METADATA,
                    property_data);
    }
    return xstatus;
}
#endif /* FEATURE_MULTI_OFFER */

XSTATUS
    LPSXCTLGSER_GetXTVEventContentStatus(_in_ XCATHANDLE         catalog_handle,
                                                 _in_ XPROGHANDLE       program_handle,
                                                 _out_ XCONTENT_STATUS* content_status )
    {
        XSTATUS  xstatus = XSTATUS_ERROR;

            if(content_status != NULL)
            {
                xstatus = GetXTVEventNumberProperty(catalog_handle,
                                                    program_handle,
                                                    E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
                                                    (XULONG*)(content_status));
            }
            return xstatus;
    }



XSTATUS
    LPSXCTLGSER_GetXTVEventDownloadStatus(_in_ XCATHANDLE                    catalog_handle,
                                    _in_  XPROGHANDLE                    program_handle,
                                    _out_ XDOWNLOAD_BOOKING_STATUS*     download_status )
    {
        XSTATUS  xstatus = XSTATUS_ERROR;

            if(download_status != NULL)
            {
                xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                    (XULONG*)(download_status));
            }

            return xstatus;
    }

 XSTATUS
    LPSXCTLGSER_IsDownloadEvent(_in_  XCATHANDLE     catalog_handle,
                           _in_  XPROGHANDLE    program_handle,
                           _out_ XBOOL*         is_download)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        if(is_download != NULL)
        {
#ifdef FEATURE_IP_PDL
               xstatus = GetXTVEventBooleanProperty(catalog_handle,
                                                    program_handle,
                                                    E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,
                                                    is_download);
#endif /* FEATURE_IP_PDL */
        }

        return xstatus;
    }



XSTATUS
    LPSXCTLGSER_SetXTVEventExpectedSize(_in_  XCATHANDLE     catalog_handle,
                                            _in_  XPROGHANDLE   program_handle,
                                            _in_  XULONG            expected_size)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

#ifdef FEATURE_IP_PDL
        xstatus = SetXTVEventNumberProperty(catalog_handle,
                                            program_handle,
                                            E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,
                                            expected_size);
#endif /* FEATURE_IP_PDL */

        return xstatus;
    }

void LPSXCTLGSER_ClearReminderListToNotify(void)
{
    f_rem_list_created = FALSE;

    /* Reset engine reminder list */
    fReminded               = FALSE;
    fPendingReminders       = 0;
    fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
    memset(&f_remind_notify_programs, 0, sizeof(XTV_EVENT_REMIND_NOTIFY_INFO)*MAX_ALLOWED_REMINDERS);
}

XSTATUS
    LPSXCTLGSER_GetXTVEventReminderShownProp(    _in_ XCATHANDLE catalog_handle,
                                                        _in_ XPROGHANDLE program_handle,
                                                        _out_ XULONG *val)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        if (val != NULL)
        {
            xstatus = GetXTVEventNumberProperty(
                                        catalog_handle,
                                        program_handle,
                                        (XCATALOG_PROP)E_XCATALOG_PROP_REMINDER_SHOWN,
                                        val);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCTLGSER_GetXTVEventReminderShownProp ",
            "status[%d] val[%d] prog_handle[%d]",xstatus, *val, program_handle));

        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_SetXTVEventReminderShownProp(    _in_ XCATHANDLE catalog_handle,
                                                        _in_ XPROGHANDLE program_handle,
                                                        _in_ XULONG val)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = SetXTVEventNumberProperty(
                            catalog_handle,
                            program_handle,
                            (XCATALOG_PROP)E_XCATALOG_PROP_REMINDER_SHOWN,
                            val);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCTLGSER_SetXTVEventReminderShownProp ",
            "status[%d] val[%d] prog_handle[%d]",xstatus, val, program_handle));

        return xstatus;
    }

/*Set the XTV auto delet option on next boot-up*/
XSTATUS
    LPSXCTLGSER_SetXTVEventAutoDeleteProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XBOOL is_auto_delete)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;
    #ifdef FEATURE_IP_PDL
        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_DELETE_ON_BOOTUP ,
                                             is_auto_delete);
    #endif
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_UpdateReminders( void )
    {
        XSTATUS     xstatus                 = XSTATUS_ERROR;
        NDS_TIME    ncurrent_time           = {0};
        NDS_TIME    nstart_time             = {0};
        ULONG       event_start_time        = 0;
        LONG        reminder_notify_time    = 0;
        LONG        diff_in_sec;
        LONG        prev_diff_in_sec        = TIME_DIFF_MAX;
        ULONG       isaccepted              = FALSE;
        USHORT      remindex                = 0;
        XCATHANDLE  catalog_handle;

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
        {
        if ((fReminded == FALSE) && (fPendingReminders > 0))
        {
            fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
            xstatus = XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time);
            if (xstatus != XSTATUS_ERROR)
            {
                reminder_notify_time = (reminder_notify_time + 1)/1000;

                for (remindex = 0; remindex < MAX_ALLOWED_REMINDERS; ++remindex)
                {
                    if ( f_remind_notify_programs[remindex].valid_program == TRUE )
                    {
                        xstatus = LPSXCTLGSER_GetXTVEventReminderShownProp(catalog_handle,
                            f_remind_notify_programs[remindex].xtv_prog_handle, &isaccepted);

                        if ((xstatus == XSTATUS_OK) && (isaccepted != TRUE))
                        {
                            LPS_UTIL_GetUtcNdsCurrentTime(&ncurrent_time);
                            xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle,
                                f_remind_notify_programs[remindex].xtv_prog_handle, &event_start_time);

                            APIAnsiTimeTypeToNdsTime( &event_start_time, &nstart_time);
                            APIAddSecondsToNdsTime(&nstart_time, -reminder_notify_time);

                            diff_in_sec = LPS_TIMEUTIL_Diff(ncurrent_time, nstart_time);

                            if((xstatus == XSTATUS_OK) && (diff_in_sec >= 0) && ( prev_diff_in_sec > diff_in_sec ))
                            {
                                fNextRemEventSlotNumber = remindex;
                                prev_diff_in_sec = diff_in_sec;
                            }
                        }
                    }
                }
                if (fNextRemEventSlotNumber == INVALID_SLOT_NUMBER)
                {
                    --fPendingReminders;
                    xstatus = XSTATUS_ERROR;
                }
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_UpdateReminders",
                    ":Failed to Returns the time before an event start"));
            }
        }

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventReminderShownProp ",
                "fnextslotno[%d] fReminded[%d] fPendingReminders[%d] xstatus[%d]",
                fNextRemEventSlotNumber, fReminded, fPendingReminders, xstatus));

            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_NotifyReminders( void )
    {
        XSTATUS                         xstatus                 = XSTATUS_ERROR ;
        XCATHANDLE                      catalog_handle          = XCATHANDLE_ILLEGAL;
        XPROGHANDLE                     program_handle          = XPROGHANDLE_ILLEGAL;
        LOCATOR                         xtvlocator              = {0};
        LPS_NOTIFY_REMINDER_PAYLOAD payload = {{0}};

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
        {
        if ((fReminded == FALSE) && (fPendingReminders > 0) && (fNextRemEventSlotNumber != INVALID_SLOT_NUMBER))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_NotifyReminders",
                ": Before notification evID[%d] XTV REMINDER NOTIFY TYPE = %d",
                f_remind_notify_programs[fNextRemEventSlotNumber].xtv_prog_handle,
                XTV_REMINDER_NOTIFY_TYPE_REMIND));

            program_handle = f_remind_notify_programs[fNextRemEventSlotNumber].xtv_prog_handle;

            xstatus = LPSXCTLGSER_GetXTVEventLocator( catalog_handle, program_handle, &xtvlocator);

            if (xstatus == XSTATUS_OK)
            {
                LPSXCTLGSER_SetXTVEventReminderInfo(catalog_handle, program_handle, &xtvlocator);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_NotifyReminders",
                    ":Failed to Get XTVEvent Locator"));
            }

            payload.reminder_type = XTV_REMINDER_NOTIFY_TYPE_REMIND;
            payload.xtv_locator = xtvlocator;

            NotifyReminderToApplication(&payload);
            }

            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        return xstatus;
    }

void
    LPSXCTLGSER_ClearReminderInformation( _in_ XPROGHANDLE xtv_prog_handle)
    {
        USHORT remindex;

        for ( remindex = 0; remindex < MAX_ALLOWED_REMINDERS; ++remindex )
        {
            if ((f_remind_notify_programs[remindex].valid_program == TRUE) &&
                (xtv_prog_handle == f_remind_notify_programs[remindex].xtv_prog_handle))
            {
                /* This should be reset only when a valid program is removed from the reminder list. */
                fReminded = FALSE;
                f_remind_notify_programs[remindex].valid_program = FALSE;
                --fPendingReminders;

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCTLGSER_ClearReminderInformation()",
                        "Removed xtvprogid[%d] index[%d] valid[%d] fPendingReminders[%d] fReminded[%d]",
                        xtv_prog_handle, remindex, f_remind_notify_programs[remindex].valid_program,
                        fPendingReminders, fReminded));

                break;
            }
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_ClearReminderInformation()",
            " xtvprogid[%d] index[%d] valid[%d] fPendingReminders[%d] fReminded[%d]",
            xtv_prog_handle, remindex, f_remind_notify_programs[remindex].valid_program,
            fPendingReminders, fReminded));
    }


XSTATUS
    LPSXCTLGSER_CheckForReminderNotification(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_in_ LOCATOR *loc)
    {
        XSTATUS                 xstatus                 = XSTATUS_ERROR ;
        XULONG                  start_time              = 0             ;
        NDS_TIME                current_time            = {0}           ;
        NDS_TIME                event_time              = {0}           ;
        LONG                    diff_in_sec             = 0             ;
        LONG                    reminder_notify_time    = 0             ;
        XCLIENT_notifyParams    notification_payload    = {0}           ;

        xstatus = APIGetUtcNdsCurrentTime(&current_time);
        xstatus |= LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle, &start_time);
        APIAnsiTimeTypeToNdsTime(&start_time, &event_time);

        /* Check if the event is NOT already started. An PPV event can be booked after the event start time,
        but the reminder notification should not be notified */
        if ((xstatus == XSTATUS_OK) && (LPS_TIMEUTIL_Diff(current_time, event_time) <= 0))
        {
            xstatus = XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time);
            if(xstatus == XSTATUS_OK)
            {
                reminder_notify_time = (reminder_notify_time + 1)/1000;
                xstatus = APIAddSecondsToNdsTime(&event_time, -reminder_notify_time);
            }

            if(xstatus == XSTATUS_OK)
            {
                diff_in_sec = LPS_TIMEUTIL_Diff(current_time, event_time);
                if(diff_in_sec > 0 )
                {
                    /* This is a workaround bcoz PSC is not posting the NotifyRemind event for the
                       event booked after Remind notify time & with in start time. */
                    notification_payload.identifier = loc->loc.xtv_prog_id;
                    notification_payload.reason = E_XCATALOG_NOTIFY_PROGRAM_REMINDER;
                    LPSEVENT_NotifyXTVReminderToApp(&notification_payload);
                }
            }
        }

        return xstatus;
    }

/* Initialise the xtv event private data item order with respect to client specific */
STATUS LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder(void)
{
    STATUS          status                  = ERROR;
    USHORT          num_of_items            = 0;
    USHORT          local_index             = 0;
    USHORT          *client_item_id_order   = NULL;

    XTV_PRIVATE_DATA_ITEM_DESC  *client_xtv_private_evt_item_desc   = NULL;
    XTV_PRIVATE_DATA_ITEM_DESC  *xtv_private_evt_item_desc          = NULL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder ", "Entry"));

    status = CLIENT_GetXTVEventPrivateDataItemOrder(&num_of_items,&client_item_id_order);

    if (status != ERROR && client_item_id_order != NULL)
    {
        client_xtv_private_evt_item_desc = (XTV_PRIVATE_DATA_ITEM_DESC*)APIMalloc(num_of_items *
                                                (sizeof(XTV_PRIVATE_DATA_ITEM_DESC)));

        if (NULL != client_xtv_private_evt_item_desc)
        {
            for (local_index = 0; local_index < num_of_items; ++local_index)
            {
                getXTVPrivateDataItemDesc((XTV_PRIVATE_DATA_ITEM_ID)client_item_id_order[local_index],
                                        &xtv_private_evt_item_desc);

                if (NULL != xtv_private_evt_item_desc)
                {
                    client_xtv_private_evt_item_desc[local_index] = *xtv_private_evt_item_desc;
                }
                else
                {
                    status = ERROR;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder()",
                        "In valid item has configured"));
                    /* In this case, will take the default item order */
                    break;
                }
            }

            for (local_index = 0; local_index < num_of_items; ++local_index)
            {
                f_xtv_private_catalog_item_desc[local_index] = client_xtv_private_evt_item_desc[local_index];
            }
            APIFree(client_xtv_private_evt_item_desc);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder",
        ": Return status[%d]",status));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder ","Exit"));

    return status;
}

#ifdef FEATURE_IP_PDL
/* Get the IP Event Locator from the program and catalog handle */
XSTATUS
    LPSXCTLGSER_GetIPEventLocator(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ LOCATOR *ip_event_locator)
    {
        XSTATUS                 xstatus         = XSTATUS_ERROR ;
        XLOCATOR_IP_PROGRAM     ip_prog_loc     = {0}           ;
        XDATA                   xlocator_data   = {0}           ;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_GetIPEventLocator ",
            ": Input :catalog_handle[%u] program_handle[%u] ", catalog_handle, program_handle));

        if(ip_event_locator != NULL)
        {
            xlocator_data.data = (XUCHAR *)&ip_prog_loc;
            xlocator_data.length = sizeof(XLOCATOR_IP_PROGRAM);

            xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                                              E_XCATALOG_PROP_LOCATOR_IP_PROGRAM,
                                              (XDATA*)&xlocator_data);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_GetIPEventLocator ",
                " GetXTVEventDataProperty returned status [%d] ", xstatus));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetIPEventLocator",
                ": ip_event_locator is NULL"));
        }

        if(xstatus == XSTATUS_OK)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_GetIPEventLocator ",
                " Calling APIXLocatorIPProgramRead "));

            xstatus = APIXLocatorIPProgramRead(&ip_prog_loc, &((ip_event_locator->loc).ip_evt_loc));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_GetIPEventLocator ",
                " APIXLocatorIPProgramRead returned status[%d] Out Params : catalogue_id[%d] "
                "programme_id[%u] group_programme_id[%u]", xstatus,
                ip_event_locator->loc.ip_evt_loc.catalogue_id,              \
                ip_event_locator->loc.ip_evt_loc.programme_id,              \
                ip_event_locator->loc.ip_evt_loc.group_programme_id));

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
#ifndef FEATURE_EVO12_TO_TWILITE_MIGRATION
            if(xstatus == XSTATUS_OK)
            {
                xstatus = FillContentIdentifierFromCataLog(catalog_handle, program_handle, ip_event_locator);
            }
#endif /* FEATURE_EVO12_TO_TWILITE_MIGRATION */
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetIPEventLocator ",
                ":Failed to get XTV Event Data Property"));
        }

        if(xstatus == XSTATUS_OK)
        {
                ip_event_locator->loc_type = LOCATOR_TYPE_IP_EVENT;
                ip_event_locator->origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetIPEventLocator ",
        " return status [%d]",xstatus));

    return xstatus;
}

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
static XSTATUS FillContentIdentifierFromCataLog(_in_ XCATHANDLE catalog_handle,
                                            _in_ XPROGHANDLE program_handle, _out_ LOCATOR *ip_event_locator)
{
    XSTATUS xstatus = XSTATUS_OK;
    UBYTE content_id[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    UBYTE  content_instance_id[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    XDATA xlocator_data = {0};

    xlocator_data.data = content_id;
    xlocator_data.length = EPGE_MAX_LOCATOR_URI_LENGTH;

    GetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_CONTENT_ID,
                                      &xlocator_data);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " FillContentIdentifierFromCataLog ",
                    " E_XCATALOG_PROP_CONTENT_ID Length[%d] Data[%s] ", xlocator_data.length,
                    xlocator_data.data));

    xlocator_data.data = content_instance_id;
    xlocator_data.length = EPGE_MAX_LOCATOR_URI_LENGTH;

    GetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_CONTENT_INSTANCE_ID,
                                      (XDATA*)&xlocator_data);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " FillContentIdentifierFromCataLog ",
                    " E_XCATALOG_PROP_CONTENT_INSTANCE_ID Length[%d] Data[%s] ", xlocator_data.length,
                    xlocator_data.data));

    xstatus = CreateContentIdentifier(content_id, content_instance_id,
                    EPGE_MAX_LOCATOR_URI_LENGTH, &ip_event_locator->content_identifier[0]);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " FillContentIdentifierFromCataLog ",
                    " content_identifier[%s] ", ip_event_locator->content_identifier));

    return xstatus;

}

static XSTATUS CreateContentIdentifier(_in_ UBYTE *content_id, _in_ UBYTE *content_instance_id, _in_ ULONG length, _out_ UBYTE *content_identifier)
{
    XSTATUS xstatus = XSTATUS_OK;
    STATUS status = OK;
    CU_CONTENT_REFERENCE content_ref = {0};
    void *content_data = NULL;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetIPEventLocator ",
                            " content_id[%s] content_instance_id[%s] ", content_id, content_instance_id));
    content_ref.content_id = content_id;

    if(content_instance_id[0] != 0)
    {
        content_ref.content_instance_id = content_instance_id;
    }
    else
    {
        content_ref.content_instance_id = content_id;
    }

    content_data = &content_ref;

    status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                    CU_CONTENT_TYPE_VOD, content_data, content_identifier,
                    EPGE_MAX_LOCATOR_URI_LENGTH);
    if(OK != status)
    {
        xstatus = ERROR;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetIPEventLocator ",
                            "content_identifier[%s] ", content_identifier));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetIPEventLocator ",
        " return xstatus[0x%X] status[0x%X]",xstatus, status));

    return xstatus;
}
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
#endif /*FEATURE_IP_PDL */

XSTATUS
    LPSXCTLGSER_SetXTVEventOfferType(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_ ULONG offer_type)
{
    XSTATUS xstatus = XSTATUS_OK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventOfferType ",
        " offer_type = %ld",offer_type));

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_PURCHASED_OFFER_TYPE,
                                        offer_type);
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventOfferType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *xoffer_type)
{
    XSTATUS             xstatus             = XSTATUS_ERROR         ;
    *xoffer_type                            = 0UL;

    /*CQ636515 - Check if Event properties are updated */
    CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_PURCHASED_OFFER_TYPE, xoffer_type);
    return xstatus;
}

XSTATUS
    LPSXCTLGSER_GetXTVEventEncryptionType(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _out_ XULONG *encrytion_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    *encrytion_type = 0UL;

    xstatus = GetXTVEventNumberProperty(catalog_handle,program_handle,
                    E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,encrytion_type);

    return xstatus;
}

XSTATUS
    LPSXCTLGSER_SetXTVEventFinalExpirationDate(_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_ ULONG final_expiration_date)
    {
        XSTATUS xstatus = XSTATUS_OK;
#ifdef  E_XCATALOG_PROP_FED
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventFinalExpirationDate ",
            " final_expiration_date = %ld",final_expiration_date));

        xstatus = SetXTVEventNumberProperty(catalog_handle,
                                            program_handle,
                                            E_XCATALOG_PROP_FED,
                                            final_expiration_date);
#endif
        return xstatus;

    }

XSTATUS
    LPSXCTLGSER_GetXTVEventFinalExpirationDate(_in_ XCATHANDLE catalog_handle,
                                        _in_ XPROGHANDLE program_handle,
                                        _out_ ULONG *final_expiration_date)
    {
        XSTATUS xstatus = XSTATUS_OK;

#ifdef  E_XCATALOG_PROP_FED
        xstatus = GetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_FED,
                                        final_expiration_date);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventFinalExpirationDate ",
            " final_expiration_date = %ld", *final_expiration_date));
#endif
        return xstatus;

    }

/* ULive00972402 : This function should not be used to set the expiration time as this property
   E_XCATALOG_PROP_EXPIRATION_TIME is made as Read only. Instead use MED or FED */
XSTATUS
    LPSXCTLGSER_SetXTVEventExpirationDate(_in_ XCATHANDLE catalog_handle,
                                        _in_ XPROGHANDLE program_handle,
                                        _in_ XULONG expiration_date)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_EXPIRATION_TIME,
                                        expiration_date);
        return xstatus;
    }

/* Set the E_XCATALOG_PROP_GP_CORRECTION property with IPPV / OPPV grace
period in milli second according to the ppv_type */
XSTATUS
    LPSXCTLGSER_SetXTVEventPPVGracePeriod(_in_ XCATHANDLE catalog_handle,
                                        _in_ XPROGHANDLE program_handle,
                                        _in_ PPV_TYPE ppv_type)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        ULONG ippv_grace_period = 0;
        ULONG oppv_grace_period = 0;
#ifdef FEATURE_IP_PDL
        XULONG booking_type = XTV_BOOKING_TYPE_UNKNOWN;
#endif

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_SetXTVEventPPVGracePeriod  ",
            ": Input : catalog_handle [%d], program_handle[%u], ppv_type[%u]",
            catalog_handle, program_handle, ppv_type));

        xstatus = CLIENT_GetGracePeriodDuration(&ippv_grace_period, &oppv_grace_period);

        if(xstatus == OK)
        {
            if(ppv_type == PPV_TYPE_IPPV)
            {

#ifdef FEATURE_IP_PDL
                LPSXCTLGSER_GetXTVEventBookingType(catalog_handle,
                                                program_handle, &booking_type);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_SetXTVEventPPVGracePeriod  ",
                    ": ippv_grace_period = %lu, booking_type = %u", ippv_grace_period, booking_type));

                if((booking_type == XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) ||
                   (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
                {
                    /* CQ1106154 & CQ990678- ippv_grace_period is set to Zero as IPPV PDL
                    events getting deleted before the end of rental period & User
                    is not able to download "IPPV viewed & deleted asset"if validity
                    period left is less than 6Hrs for a 24Hrs rental asset.
                    So with ippv_grace_period Zero both CA expiry and deletion expiry
                    will be set to same value for PDL IPPV events*/
                    ippv_grace_period = 0;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_SetXTVEventPPVGracePeriod  ",
                        ": Overriden ippv_grace_period to Zero for PDL IPPV event"));
                }
#endif

                xstatus = SetXTVEventNumberProperty(catalog_handle,
                                                program_handle,
                                                E_XCATALOG_PROP_GP_CORRECTION,
                                                ippv_grace_period);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_SetXTVEventPPVGracePeriod  ",
                    ": setting ippv_grace_period[%ld]", ippv_grace_period));
            }
            else if(ppv_type == PPV_TYPE_OPPV)
            {
                xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                            E_XCATALOG_PROP_GP_CORRECTION, oppv_grace_period);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_SetXTVEventPPVGracePeriod  ",
                    ": setting oppv_grace_period[%ld]", oppv_grace_period));
            }
            else
            {
                xstatus = XSTATUS_ERROR;
            }
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_SetXTVEventPPVGracePeriod  ",
            ": xstatus [%d]", xstatus));
        return xstatus;
    }

XSTATUS
    LPSXCTLGSER_GetXTVEventExpirationDate(_in_ XCATHANDLE catalog_handle,
                                        _in_ XPROGHANDLE program_handle,
                                        _out_ XULONG* expiration_date)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_EXPIRATION_TIME, expiration_date);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventExpirationDate  ",
            "expiration_date =%ld",*expiration_date));
        return xstatus;
    }


#ifdef FEATURE_XTV_TWO_STEP_INIT
XSTATUS LPSXCTLGSER_GetCACompatibility(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL* is_ca_compatible)
{
    XSTATUS     xstatus     = XSTATUS_ERROR ;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_GetCACompatibility  ",
        ": Input : catalog_handle [%d], program_handle[%u]", catalog_handle, program_handle));

    if((program_handle != XPROGHANDLE_ILLEGAL) && (is_ca_compatible != NULL))
    {
        xstatus = XWRAP_CATALOG_IsCACompatible(catalog_handle, program_handle, is_ca_compatible);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "XWRAP_CATALOG_IsCACompatible  ",
            ": returned :  is_ca_compatible [%d], status [%d]", *is_ca_compatible, xstatus));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetCACompatibility ",
            ": catalog_handle/program_handle is ILLEGAL or is_ca_compatible is NULL"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetCACompatibility  ",
        " return : status [%d]", xstatus));
    return xstatus;
}
#endif/* FEATURE_XTV_TWO_STEP_INIT */

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
XSTATUS
    LPSXCTLGSER_GetXTVEventRMDPropsUpdatedValue (_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *are_rmd_props_updated)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    if (are_rmd_props_updated != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_IS_RMD_PROPS_UPDATED,
                                            are_rmd_props_updated);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventRMDPropsUpdatedValue  ",
            ": are_rmd_props_updated [0x%x] status = [%d]", *are_rmd_props_updated, xstatus));
    }
    return xstatus;
}

XSTATUS
    LPSXCTLGSER_SetXTVEventRMDPropsUpdatedValue(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle, _in_ XULONG are_rmd_props_updated)
{
    XSTATUS xstatus =  XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_IS_RMD_PROPS_UPDATED, are_rmd_props_updated);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventRMDPropsUpdatedValue  ",
        ": are_rmd_props_updated [0x%x] status = [%d]", are_rmd_props_updated, xstatus));
    return xstatus;
}

#endif//...#if.(defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD) ends

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK

/* number data */
XSTATUS LPSXCTLGSER_SetEventEpisodeNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG episode_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_EPISODE_NUMBER,
                                        episode_number);
    return xstatus;
}

/*Get event episode for the program handler */
XSTATUS LPSXCTLGSER_GetEventEpisodeNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *episode_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((program_handle != XPROGHANDLE_ILLEGAL) && (episode_number != NULL))
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle,
                                            program_handle,
                                            E_XCATALOG_PROP_EPISODE_NUMBER,
                                            episode_number);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetEventEpisodeNumber :", " return status [%d]",xstatus));
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventSeasonNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG season_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_SEASON_NUMBER,
                                        season_number);
    return xstatus;
}

/*Get event season number for the program handler */
XSTATUS LPSXCTLGSER_GetEventSeasonNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *season_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((program_handle != XPROGHANDLE_ILLEGAL) && (season_number != NULL))
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle,
                                            program_handle,
                                            E_XCATALOG_PROP_SEASON_NUMBER,
                                            season_number);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetEventSeasonNumber :", " return status [%d]",xstatus));
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventAudioFormat(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG audio_format)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_AUDIO_FORMAT,
                                        audio_format);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventAspectRatio(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG aspect_rato)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_ASPECT_RATIO,
                                        aspect_rato);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventStarRating(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG star_rating)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_STAR_RATING,
                                        star_rating);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventYearOfRelease(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG  year_release)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                        program_handle,
                                        E_XCATALOG_PROP_YEAR_OF_RELEASE,
                                        year_release);
    return xstatus;
}

/* string tpye of data */

XSTATUS LPSXCTLGSER_SetEventCountryOfRelease(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *country_of_release,
        _in_ XULONG length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((country_of_release != NULL) && (length > 0))
    {
        xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_COUNTRY_OF_RELEASE,
                                                country_of_release);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventMarketingMsg(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *marketing_msg,
        _in_ XULONG length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((marketing_msg != NULL) && (length > 0))
    {
        xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_MARKET_MESSAGE,
                                                marketing_msg);
    }
    return xstatus;
}

/* xdata type data*/
XSTATUS LPSXCTLGSER_SetEventImageData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;
    XDATA      image_data                         = {0};

    image_data.data    = (XUCHAR *)data_desc;
    image_data.length  = (XUSHORT)length;

    xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_MEDIA_POSTER,
                                      &image_data);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetEventImageData",
        " status [%d]",xstatus));

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetEventImageData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XDATA * image_data)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;

    xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_MEDIA_POSTER,
                                      image_data);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetEventImageData",
        " status [%d]",xstatus));
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventAudioLangList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;
    XDATA      audio_lang_data                         = {0};

    audio_lang_data.data    = (XUCHAR *)data_desc;
    audio_lang_data.length  = (XUSHORT)length;

    xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_AUDIO_LANGUAGE,
                                      &audio_lang_data);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventSubTitleLangList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;
    XDATA      subtitle_lang_data                         = {0};

    subtitle_lang_data.data    = (XUCHAR *)data_desc;
    subtitle_lang_data.length  = (XUSHORT)length;

    xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_SUBTITLE_LANGUAGE,
                                      &subtitle_lang_data);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventCriticsReviewList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;
    XDATA      critics_review_data                         = {0};

    critics_review_data.data    = (XUCHAR *)data_desc;
    critics_review_data.length  = (XUSHORT)length;

    xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_CRITIC_REVIEW,
                                      &critics_review_data);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventAwardList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;
    XDATA      award_data                         = {0};

    award_data.data    = (XUCHAR *)data_desc;
    award_data.length  = (XUSHORT)length;

    xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_AWARD_INFO, &award_data);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventKeywordTagList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;
    XDATA      keyword_tag_data                         = {0};

    keyword_tag_data.data    = (XUCHAR *)data_desc;
    keyword_tag_data.length  = (XUSHORT)length;

    xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_KEYWORD_TAG, &keyword_tag_data);
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventCreditList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_OK;
    XDATA      credit_info_data                         = {0};

    credit_info_data.data    = (XUCHAR *)data_desc;
    credit_info_data.length  = (XUSHORT)length;

    xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                      E_XCATALOG_PROP_CREDIT_INFO, &credit_info_data);
    return xstatus;
}
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
XSTATUS LPSXCTLGSER_SetEventGroupType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG group_type)
{
    XSTATUS     xstatus                                 = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                    program_handle,
                                    E_XCATALOG_PROP_GROUP_TYPE,
                                    group_type);

    return xstatus;
}

XSTATUS LPSXCTLGSER_SetParentEventGroupType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG group_type)
{
    XSTATUS     xstatus                                 = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                    program_handle,
                                    E_XCATALOG_PROP_PARENT_GROUP_TYPE,
                                    group_type);

    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventSeriesID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG series_id)
{
    XSTATUS     xstatus                                 = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle,
                                    program_handle,
                                    E_XCATALOG_PROP_SERIES_ID,
                                    series_id);

    return xstatus;
}

/* string tpye of data */
XSTATUS LPSXCTLGSER_SetEventGroupID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_id,
        _in_ XULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_ERROR;
    XDATA group_data = {0};

    if ((group_id != NULL) && (length > 0))
    {
        /*APIStrLen will return length including null hence subracting 1*/
        group_data.data = (XUCHAR *)group_id;
        group_data.length = length -1;

        xstatus = SetXTVEventDataProperty(catalog_handle, program_handle, E_XCATALOG_PROP_GROUP_ID, &group_data);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetParentEventGroupID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_id,
        _in_ XULONG length)
{
    XSTATUS     xstatus                                 = XSTATUS_ERROR;
    XDATA group_data = {0};

    if ((group_id != NULL) && (length > 0))
    {
        /*APIStrLen will return length including null hence subracting 1*/
        group_data.data = (XUCHAR *)group_id;
        group_data.length = length -1;

        xstatus = SetXTVEventDataProperty(catalog_handle, program_handle, E_XCATALOG_PROP_PARENT_GROUP_ID, &group_data);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetEventGroupTitle(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_title,
        _in_ XULONG length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((group_title != NULL) && (length > 0))
    {
        xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_GROUP_TITLE,
                                                group_title);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetParentEventGroupTitle(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_title,
        _in_ XULONG length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((group_title != NULL) && (length > 0))
    {
        xstatus = SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_PARENT_GROUP_TITLE,
                                                group_title);
    }
    return xstatus;
}
#endif /* FEATURE_GROUP_PROP_IN_HDD */


/*This property is to check whether XTV Event Propertis are updated. */
XSTATUS
    LPSXCTLGSER_GetXTVEventPropsUpdatedValue (_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_epg_props_updated)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        if (is_epg_props_updated != NULL)
        {
            xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED,
                                                is_epg_props_updated);
        }
        return xstatus;
    }

/* Set this property when XTV Event Propertis are updated. */
XSTATUS
    LPSXCTLGSER_SetXTVEventPropsUpdatedValue (_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle, _in_ XBOOL  is_epg_props_updated)
    {
        XSTATUS xstatus =  XSTATUS_ERROR;
        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED, is_epg_props_updated);

        return xstatus;
    }

/*Update XTV Event Properties */
XSTATUS
    LPSXCTLGSER_SetXTVEventEPGProps(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle)
    {
        XSTATUS  xstatus = XSTATUS_ERROR;
        STATUS   status =  ERROR;
        LOCATOR event_locator = {0};
        LOCATOR service_locator = {0};
        EXTENDED_EVENT_INFO evt_ext_info = {0};
        EXTENDED_DVB_SERVICE_INFO ext_service_info = {0};
        EPG_SERVICE_INFO serv_info = {{0}};
        XSTREAM_DEFINITION_TYPE xservice_type = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
        XULONG xbooking_type = F_XBOOKING_TYPE_UNDEF;
        UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
        UBYTE epg_info_data[EPGE_MAX_EPG_BIT_INFO_LENGTH+1] = {0};
        LOCATOR xtv_event_loc = {0};
        XBOOL is_service_info_available = XTRUE;
        UBYTE event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};
        UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
        SERVICE_REF serv_ref = {0};


        xstatus = LPSXCTLGSER_GetXTVEventSchedulerLocator(catalog_handle, program_handle, &event_locator);
        if(xstatus == XSTATUS_OK)
        {
            service_locator.loc_type  = LOCATOR_TYPE_DVB_SERVICE;
            service_locator.loc.srv_ref.service_id = event_locator.loc.evt_ref.service_id;
            service_locator.loc.srv_ref.original_network_id = event_locator.loc.evt_ref.original_network_id;
            service_locator.loc.srv_ref.transport_stream_id = event_locator.loc.evt_ref.transport_stream_id;
            service_locator.extra_info.cache_info.cache_type = event_locator.extra_info.cache_info.cache_type;
            service_locator.extra_info.cache_info.cache_index = event_locator.extra_info.cache_info.cache_index;

            xstatus |= LPSSERVICE_GetEPGServiceInfoFromServiceLocator(
                        &service_locator, &serv_info);

            if(XSTATUS_OK != xstatus)
            {
                is_service_info_available = XFALSE;
            }

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps ",
                "is_service_info_available = %d", is_service_info_available));

            xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle, E_XCATALOG_PROP_BOOKING_TYPE,
                        &xbooking_type);

            /*if any of SDBM_API_GetEPGServiceInfoFromServiceLocator or GetXTVEventNumberProperty fails we should not
             * set any other property here.*/
            if (xstatus == XSTATUS_OK)
            {
                /*Only for TBR need to set the event service name and event service num. not for XPUSH or SERIES LINK */
                if  (((xbooking_type &  F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING) &&
                    (((xbooking_type & F_XBOOKING_TYPE_PUSH ) != F_XBOOKING_TYPE_PUSH)  &&
                    ((xbooking_type & F_XBOOKING_TYPE_SERIES) !=  F_XBOOKING_TYPE_SERIES)))
                {

                    /*set service channel number.*/
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps ",
                        ": Event Service channel Number for TBR."));

                   /*ULive00677442 need not check the return status of this API as we will always update the
                                   eventpropsUpdatedValue.*/
                    LPSXCTLGSER_SetXTVEventServiceChannelNumber(catalog_handle,program_handle, serv_info.pseudo_ch);

                    ext_service_info.title = srv_title;
                    ext_service_info.title_length = MAX_DVB_TITLE;
                    /*set service channel name*/
                    xstatus = LPSSERVICE_GetDVBServiceExtendedInfo(
                                &service_locator, &ext_service_info);
                    if (xstatus == XSTATUS_OK)
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                            ": Event Service Name for TBR."));

                        /*ULive00677442 need not check the return status of this API as we will always update the
                                        eventpropsUpdatedValue.*/
                        LPSXCTLGSER_SetXTVEventServiceName(catalog_handle, program_handle, ext_service_info.title,
                            ext_service_info.title_length);
                    }
                }
                else /*if not a TBR*/
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                        ": set content info."));
                    /* Setting content bit */
                    SetXTVEventContentInfo(&event_locator,catalog_handle,program_handle);

                    /*Set event rating.*/

                    evt_ext_info.event_title = event_title;
                    evt_ext_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
                    evt_ext_info.event_synopsis = event_synposis;
                    evt_ext_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;
                    xstatus = LPSDVBEIM_GetExtendedEventInfo(&event_locator,  &evt_ext_info);

                    if(xstatus == XSTATUS_OK)
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                            ": set Event Rating."));
                      /*ULive00677442 need not check the return status of this API as we will always update the
                                       eventpropsUpdatedValue.*/
                        LPSXCTLGSER_SetXTVEventRating(catalog_handle, program_handle, evt_ext_info.event_rating);
                    }

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
                    /* Set season and episode number */
                    if (xstatus == XSTATUS_OK)
                    {
                        xstatus = LPSBOOK_SetSeasonAndEpisodeNumber(catalog_handle, program_handle, &event_locator);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps: ",
                                    "LPSBOOK_SetSeasonAndEpisodeNumber Status = %d",  xstatus));
                    }
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
                }

                /* Setting the EPG private data to XTV */
                if (EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
                {
                    status = LPSDVBEIM_GetEPGInfoBits(&event_locator,
                                EPGE_MAX_EPG_BIT_INFO_LENGTH, epg_info_data);

                    status |= LPSXCTLGSER_GetXTVEventLocator(catalog_handle,
                                                    program_handle,
                                                    &xtv_event_loc);

                    /* if and only if getting of epg info bit and xtv locator is success
                    we need to set the epg info bit property with XTV */
                    if (status == OK)
                    {
                        LPSXCTLGSER_SetXTVEventPrivateData(&xtv_event_loc,
                                                XTV_EPG_INFO_BIT,epg_info_data);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                            ": Event private data set."));
                    }
                }
                /*Set resolution type.*/
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                    ": Event Resolution Type."));
               serv_ref.service_id = event_locator.loc.evt_ref.service_id;
            	serv_ref.original_network_id = event_locator.loc.evt_ref.original_network_id;
            	serv_ref.transport_stream_id = event_locator.loc.evt_ref.transport_stream_id;

		LPSBOOK_GetXTVServiceResolutionTypeFromDVBService(&serv_ref,serv_info.serv_type,&xservice_type);

                /*ULive00677442 need not check the return status of this API as we will always update the
                              eventpropsUpdatedValue.*/
                LPSXCTLGSER_SetXTVEventResolutionType(catalog_handle , program_handle, (XULONG)xservice_type);

                /* Set service type, if radio service. */
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                    ": Event Service Type."));

                LPSXCTLGSER_SetXTVEventServiceType(catalog_handle, program_handle, (XUSHORT)serv_info.serv_type);
                /* To set the DVB service type value */
                LPSXCTLGSER_SetXTVEventDVBServiceType(catalog_handle, program_handle, serv_info.serv_type);
            }

            /* ULive00957013: Don't call LPSXCTLGSER_SetXTVEventPropsUpdatedValue()
             * if service information is not avaiable for a TBR */
            if ((!is_service_info_available) &&
                    (((xbooking_type &  F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING) &&
                    (((xbooking_type & F_XBOOKING_TYPE_PUSH ) != F_XBOOKING_TYPE_PUSH)  &&
                    ((xbooking_type & F_XBOOKING_TYPE_SERIES) !=  F_XBOOKING_TYPE_SERIES))))
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                    ": Service info unavailable; Not setting the properties for a TBR event!"));
            }
            else
            {
                 /*ULive00677442 need not check the status before updating the eventpropsUpdatedValue,
                       we will always update it first time only*/
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGProps",
                    ": Event properties updated successfully. Setting the catalog property."));

                xstatus = LPSXCTLGSER_SetXTVEventPropsUpdatedValue(catalog_handle, program_handle, XTRUE);
            }
        }

        return  xstatus;
    }

XSTATUS LPSXCTLGSER_GetNextRecordingInfo(_in_ XCATHANDLE catalog_handle,
                    _out_ XPROGRAM_ID *next_prog_id, _out_ XTIME *next_trigger_time)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((next_prog_id != NULL) && (next_trigger_time != NULL))
    {
        xstatus = XSCHED_GetNextRecordingInfo(catalog_handle, next_prog_id, next_trigger_time);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetNextRecordingInfo",
            "  return : time [%u]", next_trigger_time->time));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetNextRecordingInfo",
        "return : status [%d]", xstatus));

    return xstatus;
}

#if (defined FEATURE_USB_XTVLITE) || (defined FEATURE_DAI_ZAPPER)
void
    LPSXCTLGSER_HandleSynchronization(_in_ XPROGRAM_ID p_prog_id, _in_ XPROGRAM_ID x_prog_id)
    {
        USHORT      reminder_index;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_HandleSynchronization",
            " : p_prog_id[%u] x_prog_id[%u]", p_prog_id, x_prog_id));

        /*
         * Update the PCATALOG prog_id with the XCATALOG prog_id vice versa for the autotune timer
         */
        for(reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
        {
            if ((f_auto_tune_programs[reminder_index].valid_program == XTRUE) &&
                (p_prog_id == (f_auto_tune_programs[reminder_index].xtv_event_locator).loc.xtv_prog_id))
            {
                (f_auto_tune_programs[reminder_index].xtv_event_locator).loc.xtv_prog_id = x_prog_id;

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXCTLGSER_HandleSynchronization",
                    ": Index[%d] prev prog_id[%u] new prog_id[%u] ", reminder_index, p_prog_id,
                     (f_auto_tune_programs[reminder_index].xtv_event_locator).loc.xtv_prog_id));

                break;
            }
        }
    }

void LPSXCTLGSER_ResendReminderNotification(void)
{
   /* CQ:ULive00863575 - Resend reminder notification from Catalog on change of Engine System State. This
     * case will reach, after receiving notification user go for Safe Removal or Dynamic connection of HDD
     */
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_ResendReminderNotification()",
        " : fReminded[%d]", fReminded));

    if(TRUE == fReminded)
    {
        LPSXCTLGSER_ClearReminderListToNotify();
        LPS_API_XCtlgCreateReminderListToNotify();
    }
}
#endif /* FEATURE_USB_XTVLITE */


#ifdef FEATURE_HDD_EXTENDER_SUPPORT
XSTATUS LPSXCTLGSER_GetXTVEventStorageLocation(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XTV_EVENT_STORAGE_LOCATION *location)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATALOG_CONTENT_MOVE_STATE move_state = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_CONTENT_MOVE_STATE, (XULONG *)&move_state);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventStorageLocation",
        "GetXTVEventNumberProperty status = %d, move_state = %d", xstatus, move_state));

    if(xstatus == XSTATUS_OK)
    {
        if(move_state == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE)
        {
            *location = EXTERNAL_DISK;
        }
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVContentAvailableStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *content_status)
{
    XSTATUS xstatus = XSTATUS_ERROR ;

    xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                         E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,
                                         content_status);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVContentAvailableStatus",
                            "return xstatus:[%d], content_status:[%d]", xstatus, *content_status));
    return xstatus;
}
#endif

XSTATUS LPSXCTLGSER_IsIPPVBooking(_in_  XCATHANDLE catalog_handle,
                                            _in_  XPROGHANDLE program_handle,
                                            _out_ XBOOL *is_ippv)
{
    XSTATUS     xstatus = XSTATUS_ERROR;

    xstatus = GetXTVEventBooleanProperty(catalog_handle,program_handle,E_XCATALOG_PROP_IPPV,is_ippv);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_IsIPPVBooking",
        "GetXTVEventBooleanProperty xstatus = %d, is_ippv = %d", xstatus, *is_ippv));

    return xstatus;
}



XSTATUS LPSXCTLGSER_GetXTVLocatorFromFileName(_in_ XCATHANDLE cat_handle,
    _in_ UBYTE *file_name, _in_ USHORT folder_name_length, _out_ LOCATOR *xtv_loc)
{
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL == file_name) ||
        (NULL == xtv_loc) ||
        XFILE_NAME_MAX_LEN < folder_name_length)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVLocatorFromFileName",
            ": Received Invalid Params"));

        return XSTATUS_INVALID_PARAMS;
    }

    xstatus = FindProgHandleByPropMatchString(cat_handle, file_name,
        E_XCATALOG_PROP_FILE_NAME, &prog_handle);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPSXCTLGSER_GetXTVEventLocator(cat_handle, prog_handle, xtv_loc);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVLocatorFromFileName",
        ": returned status[%lu]", xstatus));
    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventCatchUpInfo(_in_ XCATHANDLE cat_handle,
    _in_ XPROGHANDLE program_handle, _out_ BOOLEAN *is_catch_up_available)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUCHAR prop_val = 0;

    if (is_catch_up_available != NULL)
    {
        xstatus = GetXTVEventNumberProperty(cat_handle, program_handle,
                    E_XCATALOG_PROP_RECORD_REPLAY_DESC, (XULONG*)&prop_val);

        if (xstatus == XSTATUS_OK)
        {
            if ((prop_val & CATCH_UP_BIT_MASK) == CATCH_UP_BIT_MASK)
            {
                *is_catch_up_available = TRUE;
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventCatchUpInfo",
        ": returned status[%lu]", xstatus));

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventRestartInfo(_in_ XCATHANDLE cat_handle,
    _in_ XPROGHANDLE program_handle, _out_ BOOLEAN *is_restartable)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUCHAR prop_val = 0;

    if (is_restartable != NULL)
    {
        xstatus = GetXTVEventNumberProperty(cat_handle, program_handle,
                    E_XCATALOG_PROP_RECORD_REPLAY_DESC, (XULONG*)&prop_val);

        if (xstatus == XSTATUS_OK)
        {
            if ((prop_val & RESTART_BIT_MASK) == RESTART_BIT_MASK)
            {
                *is_restartable = TRUE;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventRestartInfo",
        ": returned status[%lu]", xstatus));

    return xstatus;
}


STATUS LPSXCTLGSER_HandleXTVNotifications(_in_ void* payload, _in_ BOOLEAN is_propagate)
{
    STATUS status = OK;
    status = HandleXTVNotifications(payload, is_propagate);
    return status;
}

XSTATUS LPSXCTLGSER_GetSignupHandle(_in_ LOCATOR *xtv_evt_locator, _out_ XSIGNUP_HANDLE *xsignup_handle)
{
    XCATHANDLE      catalog_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     program_handle      = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL != xsignup_handle)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_evt_locator, &program_handle);

        if((xstatus == XSTATUS_OK) && (program_handle != XPROGHANDLE_ILLEGAL))
        {
            xstatus = LPSXCTLGSER_GetXTVEventSignupHandle(catalog_handle, program_handle, xsignup_handle);
        }
    }

    return xstatus;
}

#ifdef FEATURE_GLOBAL_SEARCH
XSTATUS LPSXCTLGSER_SetXTVEventIdentifierData(_in_ XCATHANDLE cat_handle,
    _in_ XPROGHANDLE program_handle, _in_ XCATALOG_PROP property_name,_in_ LOCATOR* locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XDATA identifier_data = {0};
    XUSHORT content_len = 0;
    UBYTE content_ref[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};

    if (OK == LPS_API_UTIL_GetContentReference(locator, content_ref,EPGE_MAX_LOCATOR_URI_LENGTH))
    {
        APIStrLen(content_ref, &content_len);

        /*APIStrLen will return length including null hence subracting 1*/
        identifier_data.data = content_ref;
        identifier_data.length = content_len -1;

        xstatus = SetXTVEventDataProperty(cat_handle, program_handle, property_name, &identifier_data);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetContentInstanceIdentifierData(_in_ XCATHANDLE cat_handle,
    _in_ XPROGHANDLE program_handle, _in_ XCATALOG_PROP property_name,_in_ LOCATOR* locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XDATA identifier_data = {0};
    XUSHORT content_len = 0;
    UBYTE content_ref[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    CU_GET_CONTENT_REF_TYPE content_ref_type = CU_GET_REF_TYPE_INVALID;

    switch(property_name)
    {
        case E_XCATALOG_PROP_CONTENT_INSTANCE_ID:
            content_ref_type = CU_GET_REF_TYPE_CONTENT_INST_ID;
        break;

        default:
            content_ref_type = CU_GET_REF_TYPE_INVALID;
        break;
    }

    if (OK == LPS_API_UTIL_GetContentInstanceReference(locator, content_ref_type, EPGE_MAX_LOCATOR_URI_LENGTH, content_ref))
    {
        APIStrLen(content_ref, &content_len);

        /*APIStrLen will return length including null hence subracting 1*/
        identifier_data.data = content_ref;
        identifier_data.length = content_len - 1;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetContentInstanceIdentifierData ",
                            "Length =%ld Data=%s",identifier_data.length, identifier_data.data));

        xstatus = SetXTVEventDataProperty(cat_handle, program_handle, property_name, &identifier_data);
    }

    return xstatus;
}

#endif

XSTATUS LPSXCTLGSER_GetClientBits(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ CLIENT_BIT_MASK *client_bit_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG client_bit = 0;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_CLIENT_BITS, &client_bit);
    if (xstatus == OK)
    {
        *client_bit_mask = (CLIENT_BIT_MASK)client_bit;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetClientBits  ",
        "client_bit_mask =%ld",*client_bit_mask));
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetClientBits(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ CLIENT_BIT_MASK client_bit_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
        E_XCATALOG_PROP_CLIENT_BITS, client_bit_mask);
    return xstatus;
}

#ifdef FEATURE_USB_XTVLITE
void LPSXCTLGSER_SetEngineStateChange(BOOLEAN state_change)
{
    f_is_engine_state_changed = state_change;
}
#endif /* FEATURE_USB_XTVLITE */

XSTATUS LPSXCTLGSER_GetSeriesID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *series_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (series_id != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_SERIES_ID, series_id);
    }
    return xstatus;
}

XSTATUS LPSXCTLGSER_SetContentOffsetInfo(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle,
                        _in_ XCDATA *offset_info)
{
    XSTATUS    xstatus = XSTATUS_ERROR;

    if(NULL != offset_info)
    {
        xstatus = SetXTVEventDataProperty(catalog_handle,
                                          program_handle,
                                          E_XCATALOG_PROP_CONTENT_SKIP_OFFSETS,
                                          offset_info);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetContentOffsetInfo:",
        "xstatus = %d", xstatus));

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetContentOffsetInfo(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle,
                        _out_ XCDATA *offset_info)
{
    XSTATUS    xstatus = XSTATUS_ERROR;

    if(NULL != offset_info)
    {
        xstatus = GetXTVEventDataProperty(catalog_handle,
                                          program_handle,
                                          E_XCATALOG_PROP_CONTENT_SKIP_OFFSETS,
                                          offset_info);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetContentOffsetInfo:",
        "xstatus = %d", xstatus));

    return xstatus;
}

XSTATUS LPSXCTLGSER_SetXTVEventArchiveProperty (_in_ XCATHANDLE catalog_handle,
                    _in_ XPROGHANDLE program_handle, _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS xstatus =  XSTATUS_ERROR;

    if (XTV_EVENT_CANCEL_OPTION_ARCHIVE_STREAM_CONTENT == cancel_option)
    {
        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_ARCHIVE_CONTENT, (XULONG)E_XARCHIVE_STATE_TO_SAVE);
    }
    else
    {
        xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_ARCHIVE_CONTENT, (XULONG)E_XARCHIVE_STATE_UNDEF);
    }

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetXTVEventArchiveProperty (_in_ XCATHANDLE catalog_handle,
                    _in_ XPROGHANDLE program_handle, _out_ XULONG *disk_archived_property)
{
    XSTATUS xstatus =  XSTATUS_ERROR;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_ARCHIVE_CONTENT,
                                        disk_archived_property);
    return xstatus;
}

/****************************Static Functions *************************************/

/* CQ-636515 This function will check and update if event properties are not updated*/
static XSTATUS CheckAndUpdateEPGEventProperties(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        XBOOL is_epg_props_updated = XFALSE;

        /* Check if Event properties are updated */
        xstatus = LPSXCTLGSER_GetXTVEventPropsUpdatedValue(catalog_handle, program_handle, &is_epg_props_updated);
        if (XFALSE == is_epg_props_updated)
        {
            if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
            {
                /*if Event properties are not updated then update the properties.*/
                xstatus = LPSXCTLGSER_SetXTVEventEPGProps(catalog_handle, program_handle);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "CheckAndUpdateEPGEventProperties ", "xstatus %d", xstatus));
        return xstatus;
    }

static XSTATUS
    GetXTVEventPPVType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ PPV_TYPE *ppv_type)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR ;
        XBOOL       ippv        = XFALSE        ;
        XBOOL       oppv        = XFALSE        ;
        XBOOL       mppv        = XFALSE        ;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_IPPV, &ippv);
        xstatus |= GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                              E_XCATALOG_PROP_OPPV, &oppv);
        xstatus |= GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                              E_XCATALOG_PROP_MULTI_PART, &mppv);

        if(xstatus == XSTATUS_OK)
        {
            if((ippv == XTRUE) && (mppv == XTRUE))
            {
                *ppv_type = PPV_TYPE_MIPPV;
            }
            else if((oppv == XTRUE) && (mppv == XTRUE))
            {
                *ppv_type = PPV_TYPE_MOPPV;
            }
            else if(oppv == XTRUE)
            {
                *ppv_type = PPV_TYPE_OPPV;
            }
            else if(ippv == XTRUE)
            {
                *ppv_type = PPV_TYPE_IPPV;
            }
            else
            {
                *ppv_type = PPV_TYPE_UNKNOWN;
            }
        }

        return xstatus;
    }

static XSTATUS
    SetXTVEventPPVType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ PPV_TYPE ppv_type)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR ;
        XBOOL       ippv        = XFALSE        ;
        XBOOL       oppv        = XFALSE        ;
        XBOOL       mppv        = XFALSE        ;

        switch(ppv_type)
        {
            case PPV_TYPE_IPPV:
                ippv = XTRUE;
                break;

            case PPV_TYPE_OPPV:
                oppv = XTRUE;
                break;

            case PPV_TYPE_MIPPV:
                ippv = XTRUE;
                mppv = XTRUE;
                break;

            case PPV_TYPE_MOPPV:
                oppv = XTRUE;
                mppv = XTRUE;
                break;

            default :
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SetXTVEventPPVType",
                    "Unknown Type record_status_reason = %d", ppv_type));
                break;
        }

        xstatus = SetXTVEventBooleanProperty(catalog_handle, program_handle, E_XCATALOG_PROP_IPPV, ippv);
        xstatus |= SetXTVEventBooleanProperty(catalog_handle, program_handle, E_XCATALOG_PROP_OPPV, oppv);

        if((xstatus == XSTATUS_OK) && (mppv == XTRUE))
        {
            /*xstatus = XCATALOG_SetMultiEventPPV(catalog_handle, program_handle,
                                                PPV_GRACE_PERIOD_EXPIRY_TIME_CORRECTION);*/
        }

        return xstatus;
    }

/* Sets the CA Service Descriptor through the PSC Ca Service Data */
static XSTATUS
    SetXTVEventCaServiceData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ ULONG acount_slot_id, _in_ ULONG ca_service_id)
    {
        XSTATUS     xstatus                                 = XSTATUS_OK;
        XUCHAR      ca_service_data[CA_SERV_DATA_LENGTH]    = {0};
        XCDATA      ca_service_info                         = {0};

        ca_service_info.data    = ca_service_data       ;
        ca_service_info.length  = CA_SERV_DATA_LENGTH   ;

        ca_service_data[0] = IPPV_RECORD_HANDLE_DESCRIPTOR_TAG;
        ca_service_data[1] = IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH;


#ifndef CPU_BIG_ENDIAN
            /* ca service descriptor : ca slot number */
            ca_service_data[2] = (XUCHAR) ((acount_slot_id & 0x0000FF00UL) >> 8);
            ca_service_data[3] = (XUCHAR) (acount_slot_id & 0x000000FFUL);

            /* ca service descriptor : ca service id */
            ca_service_data[4] =
                (XUCHAR) ((ca_service_id & 0xFF000000UL) >> 24);
            ca_service_data[5] =
                (XUCHAR) ((ca_service_id & 0x00FF0000UL) >> 16);
            ca_service_data[6] =
                (XUCHAR) ((ca_service_id  & 0x0000FF00UL) >> 8);
            ca_service_data[7] =
                (XUCHAR) (ca_service_id  & 0x000000FFUL );
    #else
            *((XUSHORT *)(ca_service_data + 2)) = (XUSHORT) acount_slot_id;
            *((XULONG *)(ca_service_data + 4)) = ca_service_id;
    #endif


        xstatus = SetXTVEventDataProperty(catalog_handle, program_handle,
                                          E_XCATALOG_PROP_CA_SERV_DATA, (XDATA *)&ca_service_info);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = SetXTVEventNumberProperty(catalog_handle, program_handle,
                                                E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, CA_SERV_DATA_LENGTH);
        }

        return xstatus;
    }


/* Gets the CA Service Descriptor through the PSC Ca Service Data */
static XSTATUS
    GetXTVEventCaServiceData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ ULONG *acount_slot_id, _in_ ULONG *ca_service_id)
    {
        XSTATUS     xstatus                                 = XSTATUS_OK;
        XUCHAR      ca_service_data[CA_SERV_DATA_LENGTH]    = {0}       ;
        XCDATA      ca_service_info                         = {0}       ;
        XULONG      length                                  = 0         ;


        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, &length);

        if(xstatus == XSTATUS_OK)
        {

            if(length > CA_SERV_DATA_LENGTH)
            {
                ca_service_info.length  = CA_SERV_DATA_LENGTH;
            }
            else
            {
                ca_service_info.length = (USHORT)length;
            }
            ca_service_info.data    = ca_service_data;

            xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                                              E_XCATALOG_PROP_CA_SERV_DATA, (XDATA *)&ca_service_info);
        }

        if(xstatus == XSTATUS_OK)
        {
    #ifndef CPU_BIG_ENDIAN
                /* ca service descriptor : ca slot number */
                *acount_slot_id = (ULONG)( ((ca_service_data[2] & 0x00FF) << 8) |
                                           (ca_service_data[3] & 0x00FF) );

                /* ca service descriptor : ca service id */
                *ca_service_id = (ULONG)(  ( (ca_service_data[4] & 0x000000FFUL) << 24) |
                                           ( (ca_service_data[5] & 0x000000FFUL) << 16) |
                                           ( (ca_service_data[6] & 0x000000FFUL) << 8)  |
                                             (ca_service_data[7] & 0x000000FFUL) );
        #else
                *acount_slot_id = (XULONG)(*((XUSHORT *)(ca_service_data + 2)));
                *ca_service_id = *((XULONG *)(ca_service_data + 4));
        #endif

        }

        return xstatus;
    }

/* Open a catalog view based on given filter and sort type for the client */
static XSTATUS
    OpenXTVCatalog(_in_out_ XCATHANDLE *catalog_handle, _in_ XCLIENT_ID catalog_client_id,
        _in_ XUCHAR *catalog_name, _in_ XFILTER_FUNC_TYPE catalog_filter,
        _in_ XSORT_FUNC_TYPE catalog_sort)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        if((catalog_handle != NULL) && (*catalog_handle == XCATHANDLE_ILLEGAL))
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(XCATHANDLE_ILLEGAL);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_Open (catalog_handle, catalog_name);
                if(xstatus == XSTATUS_OK)
                {
                    xstatus = LPSXCTLGSER_SetXTVCatalogClientId(*catalog_handle, catalog_client_id);
                    xstatus |= XWRAP_CATALOG_FilterSortType(*catalog_handle, catalog_filter,
                                                                  catalog_sort);
                }
                LPSXCTLGSER_UnLockXTVCatalog(XCATHANDLE_ILLEGAL);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "OpenXTVCatalog",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Close a opened catalog view of the client */
static XSTATUS
    CloseXTVCatalog(_in_out_ XCATHANDLE *catalog_handle)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        if((catalog_handle != NULL) && (*catalog_handle != XCATHANDLE_ILLEGAL))
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(XCATHANDLE_ILLEGAL);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_Close(*catalog_handle);
                if(xstatus == XSTATUS_OK)
                {
                    *catalog_handle = XCATHANDLE_ILLEGAL;
                }
                LPSXCTLGSER_UnLockXTVCatalog(XCATHANDLE_ILLEGAL);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CloseXTVCatalog",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Gets the XTV Scheduler event properties which is of type Number */
static XSTATUS
    GetXTVEventNumberProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _out_ XULONG *property_value)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        if(property_value != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_GetPropNumber(catalog_handle, program_handle, property_name,
                                                 property_value);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetXTVEventNumberProperty",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Sets the XTV Scheduler event properties which is of type Number */
static XSTATUS
    SetXTVEventNumberProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _in_ XULONG property_value)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_SetPropNumber(catalog_handle, program_handle, property_name,
                                             property_value);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SetXTVEventNumberProperty",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }

/* Gets the XTV Scheduler event properties which is of type Boolean */
static XSTATUS
    GetXTVEventBooleanProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _out_ XBOOL *property_value)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        if(property_value != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_GetPropBool(catalog_handle, program_handle, property_name,
                                               property_value);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetXTVEventBooleanProperty",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Sets the XTV Scheduler event properties which is of type Boolean */
static XSTATUS
    SetXTVEventBooleanProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _in_ XBOOL property_value)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_CATALOG_SetPropBool(catalog_handle, program_handle, property_name,
                                           property_value);
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SetXTVEventBooleanProperty",
                ":Failed to Lock the catalog view"));
        }
        return xstatus;
    }

/* Gets the XTV Scheduler event properties which is of type Data */
static XSTATUS GetXTVEventDataProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _out_ XDATA *property_data)
    {
        XSTATUS xstatus = XSTATUS_ERROR ;

        if(property_data != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_GetPropData(catalog_handle, program_handle, property_name,
                                               property_data);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetXTVEventDataProperty",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Sets the XTV Scheduler event properties which is of type Data */
static XSTATUS
    SetXTVEventDataProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _in_ XDATA *property_data)
    {
        XSTATUS xstatus = XSTATUS_ERROR ;

        if(property_data != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_SetPropData(catalog_handle, program_handle, property_name,
                                               (XCDATA *)property_data);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SetXTVEventDataProperty",
                    " :Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Gets the XTV Scheduler event properties which is of type String */
static XSTATUS
    GetXTVEventStringTypeProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _out_ XUCHAR *property_string,
        _out_ XUSHORT *property_string_length)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        if((property_string != NULL) && (property_string_length != NULL))
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_GetPropString(catalog_handle, program_handle, property_name,
                                                 property_string);
                if (xstatus == XSTATUS_OK)
                {
                    *property_string_length = 0;
                    APIStrLen(property_string, property_string_length);

                    /** Fix added as part of ULive01922415.
                     *  While setting the event description with XTV, Engine makes
                     *  sure that only MW_MAX_EVENT_SYNOPSIS bytes of data(including the
                     *  DVB prefix and the null termination character) is set with XTV.
                     *  Now a problem occurs when the event description exceeds
                     *  MW_MAX_EVENT_SYNOPSIS.
                     *  As Engine truncates the data to 250 bytes there will be a loss
                     *  of one byte of the 2 bytes used to represent a unicode character.
                     *  Also if the string is unicode encoded, the length of the event
                     *  description should be odd(including the DVB encoding prefix of
                     *  1 byte and 2 bytes of null termination).
                     *  Now after truncating the data to 250 bytes, Engine uses
                     *  APIStrnCpy to copy the event descripion into f_xtv_buffer.
                     *  As the last 2 indexes that is index 248 and 249 should be null
                     *  terminated, APIStrnCpy will append '\0' at the indexes 248 and
                     *  249(Note: Due to truncation 249th index has the first byte of
                     *  the 2 bytes used to represent a unicode char and the 248th index
                     *  contains the 2nd byte of the 2 bytes). Hence the actual data
                     *  that is set with XTV is upto the 247th index location.
                     *
                     * |<---unicode char----->|<---unicode char---->|<--unicode char
                     * |    245        246    |    247        248   |   249
                     * |  1st byte  2nd byte  | 1st byte  2nd byte  | 1st byte
                     *
                     *  After retrieving the event description(actual data upto 247th index)
                     *  APIStrnLen is used to determine the string length. For a unicode
                     *  encoded string APIStrnLen skips the first byte and then keeps
                     *  checking the next 2 bytes in pairs untill both the pairs are
                     *  null termination to determine the string length. Now when the
                     *  247th index is reached it finds that the same is non zero and
                     *  hence increments the index further by 2 that is the length is
                     *  now 149, upon checking for the next pair it finds that both are
                     *  zero and hence exits the loop but also increments the length
                     *  by 2 to include the null termination. Hence the resultant
                     *  property_string_length will be 251.
                     *  Hence the check added below to handle this edge case.
                     *  We will be overriding the 247th location with a '\0', as it
                     *  contains insufficient data caused due to the truncation. Else
                     *  when this data is interpreted by application to display will
                     *  result in a junk character.
                     */
                    if ((property_string[0] == DVB_UNICODE_PRE) &&
                        (*property_string_length > MW_MAX_EVENT_SYNOPSIS))
                    {
                        property_string[MW_MAX_EVENT_SYNOPSIS - 3] = '\0';
                    }
                }
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetXTVEventStringTypeProperty",
                    " :Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Gets the XTV Scheduler event properties which is of type String */
static XSTATUS
    SetXTVEventStringTypeProperty(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _in_ XCATALOG_PROP property_name, _in_ XUCHAR *property_string)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR         ;

        if(property_string != NULL)
        {
            xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_CATALOG_SetPropString(catalog_handle, program_handle, property_name,
                                                 property_string);
                LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SetXTVEventStringTypeProperty",
                    ":Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* Auto tune timer callback procedure */
static STATUS
AutoTuneTimerProc (_in_ TIMEUTIL_TIMER *timer)
{
    XSTATUS     xstatus             = XSTATUS_OK    ;
    XULONG      current_time        = 0;
    XULONG      event_start_time    = 0;
    USHORT      reminder_index      = 0;
    XCATHANDLE catalog_handle       = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle      = XPROGHANDLE_ILLEGAL;

    LPS_NOTIFY_REMINDER_PAYLOAD payload = {{0}};

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);

    for(reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
    {
        if(f_auto_tune_programs[reminder_index].valid_program == XTRUE)
        {
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                    &f_auto_tune_programs[reminder_index].xtv_event_locator, &program_handle);

            xstatus |= LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle, &event_start_time);

            if((current_time >= event_start_time) && (xstatus == XSTATUS_OK))
            {
                f_auto_tune_programs[reminder_index].valid_program = XFALSE;
                LPS_TIMEUTIL_ClearTimer(&f_auto_tune_programs[reminder_index].timer);
                payload.reminder_type = XTV_REMINDER_NOTIFY_TYPE_TUNE;
                payload.xtv_locator = f_auto_tune_programs[reminder_index].xtv_event_locator;

                NotifyReminderToApplication(&payload);
            }
        }
    }

    return xstatus;
}

/* XTV Catalog Handler */
static STATUS HandleXTVNotifications(_in_ void* payload, _in_ BOOLEAN is_propagate)
{
    STATUS status = OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XNOTIFY_PAYLOAD *xpayload = NULL;
    LOCATOR loc = {0};
    XULONG extra_data = 0;
    XULONG  pl_extra_data = 0;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XBOOL is_saved_from_rb = FALSE;
    LONG deleted_event_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XPROGRAM_ID deleted_event_prog_id = XPROGRAM_ID_ILLEGAL;
    LPS_XTV_NOTIFY_PARAMS *lps_xtv_payload = NULL;
    XULONG xulong_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    if(payload != NULL)
    {
        lps_xtv_payload = (LPS_XTV_NOTIFY_PARAMS *)payload;
        xpayload            = &(lps_xtv_payload->payload.xtv_payload);
        loc.loc_type        = LOCATOR_TYPE_XTV_EVENT;
        loc.loc.xtv_prog_id = xpayload->identifier;
        extra_data          = xpayload->result.unsigned_val;
        pl_extra_data       = lps_xtv_payload->extra_data[0];

        if(xpayload->reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED)
        {
            if((xpayload->result).unsigned_val == XTRUE)
            {
                LPSEVENT_GetXTVLastDeletedEventInfo(&deleted_event_prog_id, &deleted_event_booking_type);
                if(loc.loc.xtv_prog_id == deleted_event_prog_id)
                {
                    booking_type = deleted_event_booking_type;
                    /* There was a conditional check not to notify EPG whenever an XPUSH event is deleted,
                       it will be notified only when we play back an XPUSH event as it can be deleted by EMM at
                       any time. But TataSky needs to notify whenever it gets deleted as given in ULive00623462 and
                       ULive00636983. Hence that conditional check is removed */
                }
                /* No need to notify EPG, when deleted event booking type is UNKNOWN (on RB delete notification) */
                if(deleted_event_booking_type != XTV_BOOKING_TYPE_UNKNOWN)
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                        " E_XCATALOG_NOTIFY_PROGRAM_DELETED  %d ", loc.loc.xtv_prog_id));

                    LPSEVENT_NotifyLPSProgramEvents(&loc, xpayload->reason, pl_extra_data, booking_type, is_propagate);
                    /* [JIRA] (STB-1250) Canceling/ Deleting of an series from guide is not dynamically happening.
                     * late xconn_disconnected notification from XTV, SL icon alone for the current highlighted
                     * event is not dismissing dynamically.
                     */
                    LPSEVENT_ResetDeleteNotifiedToEPGFlag();
                }
                else
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                        " Got the E_XCATALOG_NOTIFY_PROGRAM_DELETED notification, but not notifing to EPG. "
                        "As EPG is not interseted in RB delete notification "));
                }
            }
        }/* end xpayload->reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED */
#ifdef E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED
        else if (xpayload->reason == E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED)
        {
            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &loc,&program_handle);
            if (xstatus == XSTATUS_OK)
            {
                xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, &xulong_booking_type);
                booking_type = (XTV_BOOKING_TYPE)xulong_booking_type;

                if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                   (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
                   (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
                   (booking_type == XTV_BOOKING_TYPE_SERIES))
                {
                    LPSEVENT_NotifyLPSProgramEvents(&loc, xpayload->reason, pl_extra_data, booking_type, is_propagate);
                }
            }
        }/* end xpayload->reason == E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED */
#endif
        else if(xpayload->reason == E_XCATALOG_NOTIFY_PROGRAM_ADDED)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                " CATALOG NOTIFY PROG ADDED WITH LOCATOR  %d ", loc.loc.xtv_prog_id));

            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &loc,&program_handle);

            if (xstatus == XSTATUS_OK)
            {
                xstatus = UpdateOPPVIdentifier(catalog_handle, program_handle);
                /*CQ636515 - Check if Event properties are updated */
                CheckAndUpdateEPGEventProperties(catalog_handle, program_handle);
                xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, &xulong_booking_type);
                booking_type = (XTV_BOOKING_TYPE)xulong_booking_type;

                if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                    (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
                    (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
                {
                    LPSXCTLGSER_CheckForReminderNotification(catalog_handle,program_handle,&loc);
                }
#ifdef FEATURE_TARGETTED_PUSH
                else if ((PUSH_GROUP_NAME_SOURCE_SI == CLIENT_GetTargetedPushGroupNameSource()) &&
                (booking_type == XTV_BOOKING_TYPE_XPUSH))
                {
                    /*Below fix is to resolve the issue(CQ#ULive00789468)In Arabic EPG,Xpush screen,
                      Genre names are in English, though transmission has Arabic strings,
                      When a new event gets added to catalog,engine checks the group name
                      already in the catalog,If it has a leading "0",engine picks
                      the group name from current SI tables and sets it in signup data base.
                      This is only applicable for Tagetted xpush */
                    CheckAndUpdateTargettedXpushGroupName(&loc);
                }
#endif
                CheckAndUpdateGracePeriod(catalog_handle, program_handle,&loc);

				/* ULive02392379: Notify only if it is a Valid catalog Entry */
            	LPSEVENT_NotifyLPSProgramEvents(&loc, xpayload->reason, pl_extra_data, booking_type, is_propagate);

            }

        } /* end xpayload->reason == E_XCATALOG_NOTIFY_PROGRAM_ADDED */
        else if(xpayload->reason == E_XCATALOG_NOTIFY_PROGRAM_UPDATED)
        {
            if (E_XCATALOG_PROP_PURCHASE_PACKETS == xpayload->result.unsigned_val)
            {
                LPSEVENT_NotifyLPSProgramEvents(&loc, xpayload->reason, pl_extra_data, E_XCATALOG_PROP_PURCHASE_PACKETS, is_propagate);
            }
            else if (xpayload->result.unsigned_val == E_XCATALOG_PROP_SAVE_FROM_RB)
            {
                catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
                xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &loc,
                                                                &program_handle);
                if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
                {
                    xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                                     E_XCATALOG_PROP_SAVE_FROM_RB,&is_saved_from_rb);
                    if(xstatus == XSTATUS_OK)
                    {
                        if(is_saved_from_rb == TRUE)
                        {
                            handleXTVEventRecordNotification(&loc, E_XCATALOG_NOTIFY_PROGRAM_RECORD_START,
                                extra_data, is_propagate);
                        }
                        else
                        {
                            handleXTVEventRecordNotification(&loc, E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP,
                                extra_data, is_propagate);
                        }
                    }
                }
            }
            else if ( (xpayload->result.unsigned_val == E_XCATALOG_PROP_KEEP) ||
                (xpayload->result.unsigned_val == E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS) ||
                (xpayload->result.unsigned_val == E_XCATALOG_PROP_IS_BEING_TRANSFERRED) ||
                (xpayload->result.unsigned_val == E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT) ||
                (xpayload->result.unsigned_val == E_XCATALOG_PROP_ARCHIVE_CONTENT) ||
#ifdef FEATURE_REMOTEDIAG_PANORAMA
                 /* client notification for Real duration update
                    from XTV is required for Panorama feature
                    to handle event logging for RB scenarios     */
                (xpayload->result.unsigned_val == E_XCATALOG_PROP_DURATION_REAL) ||
#endif
                (xpayload->result.unsigned_val == E_XCATALOG_PROP_IS_FAILED) )
            {
                LPSEVENT_NotifyLPSProgramEvents(&loc, xpayload->reason, pl_extra_data, xpayload->result.unsigned_val,
                    is_propagate);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                    " Got the E_XCATALOG_NOTIFY_PROGRAM_UPDATED notification, notifing to application "));
            }
            else if (xpayload->result.unsigned_val == E_XCATALOG_PROP_BOOKING_TYPE)
            {
                catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
                xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &loc,&program_handle);
                if (xstatus == XSTATUS_OK)
                {
                    xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle,(XULONG*)&booking_type);
                    if((booking_type == XTV_BOOKING_TYPE_SERIES) )
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                            " Got the E_XCATALOG_NOTIFY_PROGRAM_UPDATED for E_XCATALOG_PROP_BOOKING_TYPE, notifing booking_type to application "));
                        LPSEVENT_NotifyLPSProgramEvents(&loc, xpayload->reason, pl_extra_data, booking_type, is_propagate);
                    }
                }
            }
        }/* end xpayload->reason == E_XCATALOG_NOTIFY_PROGRAM_UPDATED */
        else if ((E_XCATALOG_NOTIFY_PROGRAM_RECORD_START == xpayload->reason)
            || (E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP == xpayload->reason)
            || (E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL == xpayload->reason))
        {
            handleXTVEventRecordNotification(&loc, xpayload->reason, extra_data, is_propagate);
        }
        else if (E_XCATALOG_NOTIFY_PROGRAM_REMINDER == xpayload->reason)
        {
            handleXTVReminderNotification(&loc);
        }
        else if (E_XPUSH_NOTIFY_SIGNUP_UPDATED == xpayload->reason)
        {
            memcpy(&loc, (LOCATOR *)(xpayload->result.unsigned_val), sizeof(LOCATOR));
            LPSEVENT_NotifyLPSProgramEvents(&loc, xpayload->reason, pl_extra_data, booking_type, is_propagate);
        }
    }

    return status;
}

/* XTV Event record notification handler */
static void handleXTVEventRecordNotification(LOCATOR *loc, XULONG notification_reason,
    XULONG extra_data, BOOLEAN is_propagate)
{
    XCATHANDLE            catalog_handle              = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE           program_handle              = XPROGHANDLE_ILLEGAL   ;
    LOCATOR               push_loc                    = {0};
    BOOLEAN               is_push_srv                 = FALSE;
    XSTATUS               xstatus                     = XSTATUS_ERROR;
    XULONG                xbooking_type               = F_XBOOKING_TYPE_UNDEF;
    SERVICE_CHANNEL_NUM   channel_number              = ILLEGAL_CHANNEL_NUMBER;

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    XSTATUS               rmdstatus                     = XSTATUS_ERROR;
    LOCATOR               event_loc                   = {0};
    XULONG                are_rmd_props_updated       =  0;
    CRID_INFO             crid_info                   = {0};
    LOCATOR_CREATION_PARAM   params                   = {0};
    LPS_DR_REQUEST_PARAMS metadata_req_params = {0};
#endif

#ifdef FEATURE_MULTI_OFFER
    XBOOL               is_ppv              = XFALSE;
    XBOOL               valid_event_id      =   XFALSE;
    DVB_EVENT_REF       ev_ref              =   {0};
    USHORT              num_of_offers       = 0;
    PPV_MULTIOFFER_INFO multi_offer_info[EPGE_PPV_MAX_NUMBER_OF_OFFERS];
    STATUS              multi_offer_status = ERROR;
    USHORT              multi_offer_index  = 0;
    UBYTE               offer_ca_reference_size     = 0;
    XDATA               xdata_offer_ca_reference        =   {0};
    UBYTE               offer_ca_reference_collection[MAX_SIZE_MULTI_OFFER_METADATA] = {0};
    UBYTE               xdata_offer_ca_reference_size   = 0;
    XLOCATOR_EVENT      xlocator_event      = {0}           ;
    XDATA               xlocator_data       = {0}           ;
    UBYTE               len_index              = 0;
    UBYTE               data_index              = 0;
    UBYTE               size_count              = 0;
    GCA_STATUS          ca_status   = GCA_NOT_AVAILABLE;
#endif /* FEATURE_MULTI_OFFER */

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, loc, &program_handle);
    xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_BOOKING_TYPE, &xbooking_type);


#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        /* Check for only xpush events,if data is not pushed on disk for the event ,
            we will try to push it again */
        if (((xbooking_type & F_XBOOKING_TYPE_PUSH) == F_XBOOKING_TYPE_PUSH) &&
            (notification_reason == E_XCATALOG_NOTIFY_PROGRAM_RECORD_START))
            {
                /* Check if the properties for the event are already saved on disk */
                rmdstatus = LPSXCTLGSER_GetXTVEventRMDPropsUpdatedValue(catalog_handle, program_handle,
                                &are_rmd_props_updated);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification",
                    "xstatus = %d are_rmd_props_updated = %d", rmdstatus, are_rmd_props_updated));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification",
                    "xbooking_type = 0x%x",(xbooking_type & F_XBOOKING_TYPE_PUSH)));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification",
                    "notification_type = 0x%x",notification_reason));

                if ((are_rmd_props_updated & XTV_RMD_PROPS_ALL) == XTV_RMD_PROPS_NONE)
                {
                    rmdstatus |= LPSXCTLGSER_GetXTVEventCridInfo(catalog_handle, program_handle, &crid_info);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification",
                        "LPSXCTLGSER_GetXTVEventCridInfo: crid_info.upid [%d]", crid_info.upid));

                     if (rmdstatus == XSTATUS_OK)
                        {
                            CreateLocatorParamsForPushEvent(crid_info.upid,&params);
                            GetPushEventLocatorFromParams(&event_loc,&params);
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification",
                                "Content identifier = [%s]", event_loc.content_identifier));

                            /* Create DR request to fetch properties from MDM and save it on disk */
                            rmdstatus |= XTVEIM_RequestMetadata(&event_loc, loc, &metadata_req_params);
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification",
                                "XTVEIM_RequestMetadata: xstatus[%d]", xstatus));
                        }
                }
            }
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

    if((xstatus == XSTATUS_OK) &&
        ((xbooking_type & F_XBOOKING_TYPE_PUSH) == F_XBOOKING_TYPE_PUSH) &&
        ((xbooking_type & F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING))
    {
        is_push_srv = TRUE;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)&channel_number);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification",
            "[IEX]-EPGE-XPVR-NOTIFY-Notification type: XPUSH recording notification type: %d, "
            "channel: %d, Notification Reason: %d", notification_reason, channel_number,
            extra_data));
    }

    /* ULive01144730 : OPPV identifier has to be set again with XTV inorder to make sure
       that XTV has the updated OPPV content identifier */
    xstatus = UpdateOPPVIdentifier(catalog_handle, program_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification: ",
        "UpdateOPPVIdentifier xstatus[%d]", xstatus));

    if(notification_reason == E_XCATALOG_NOTIFY_PROGRAM_RECORD_START)
    {
        /***********************
        * This piece of code is only for Multi Offer Purchase from Disk.
        * We also need to handle offer Expiry Date. using API CA Event Enquiry.
        *
        * ******************Starting multioffer code from here **************
        ****************************/
#ifdef FEATURE_MULTI_OFFER
        LPS_API_IsPPVContent(loc, &is_ppv);
        if(XTRUE == is_ppv)
        {
            ca_status = APICaEventEnquiry(&ev_ref);

            xlocator_data.data = (XUCHAR *)&xlocator_event;
            xlocator_data.length = sizeof(XLOCATOR_EVENT);

            xstatus = GetXTVEventDataProperty(catalog_handle, program_handle,
                          E_XCATALOG_PROP_LOCATOR_EVENT, &xlocator_data);

            APIXLocatorEventRead(&xlocator_event,&valid_event_id,&ev_ref);
            multi_offer_status = APIGetNumberOfOffers(&ev_ref, &num_of_offers);


            if(multi_offer_status == OK && num_of_offers > 0)
            {
                multi_offer_status = APIGetOffers(&ev_ref, &num_of_offers, multi_offer_info);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification: ",
                    "Got the multi offers to be added num_of_offers=%d, multi_offer_status=%d",
                    num_of_offers, multi_offer_status));

                if(multi_offer_status == OK)
                {
                    /**
                    *Here we are creating a buffer to be be writtent o XTV property for MULTI_OFFER_METADATA
                    *The logic is:
                    * Add the first byte always as the "length of the offer_ca_reference"
                    * Then, add the actual data itself
                    * This will work in a loop for all the offers available for this event
                    * For example:
                    * ----------------------------------------------------------
                    * | 3 | 51 | 57 | 48 | 4 | 56 | 59 | 48 | 52 | 2 | 53 | 54 |
                    * ----------------------------------------------------------
                    * where value 3, 4, 2 signify the length of the data in the next bytes
                    *
                    */
                    for(multi_offer_index = 0; multi_offer_index < num_of_offers; multi_offer_index++)
                    {
                        offer_ca_reference_size = multi_offer_info[multi_offer_index].ca_offer_reference[0];
                        offer_ca_reference_collection[len_index] = offer_ca_reference_size;
                        len_index++;

                        for(data_index = len_index,size_count = 1;
                            size_count <= offer_ca_reference_size;
                            data_index++,size_count++)
                        {
                            offer_ca_reference_collection[data_index] =
                                multi_offer_info[multi_offer_index].ca_offer_reference[size_count];
                            len_index++;
                        }

                        offer_ca_reference_size++;
                        xdata_offer_ca_reference_size =
                            xdata_offer_ca_reference_size + offer_ca_reference_size;
                    }
                    xdata_offer_ca_reference.data   = offer_ca_reference_collection;
                    xdata_offer_ca_reference.length= xdata_offer_ca_reference_size;
                    SetXTVEventDataProperty(catalog_handle, program_handle,
                        E_XCATALOG_PROP_MULTI_OFFER_METADATA, &xdata_offer_ca_reference);

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification: ",
                        "multi offer metadata set successfully"));
                }
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification: ",
                    "WARNING : multi_offer_status=%d , num_of_offers = %d",
                    multi_offer_status, num_of_offers));
            }
        }

#endif /* FEATURE_MULTI_OFFER */
        /*************
        **** End of Multi offer purchase from disk temporary code. Please fix this
        **** area ASAP.
        *****************/
        if(is_push_srv == TRUE)
        {
            push_loc.loc.xtv_prog_id    = loc->loc.xtv_prog_id ;
            SetDefaultExpirationDateForPush(&push_loc);
        }
    }

    LPSEVENT_NotifyLPSRecordEvents(loc, notification_reason, extra_data,
        is_propagate, is_push_srv);
}

/*  XTV Event reminder notification handler */
static void handleXTVReminderNotification(LOCATOR *loc)
{
    USHORT              remindex                = 0;
    USHORT              freeslot                = INVALID_SLOT_NUMBER;
    UBYTE               is_prog_already_added   = FALSE;
    XSTATUS             xstatus             = XSTATUS_ERROR         ;
    XCATHANDLE          catalog_handle;
    XPROGHANDLE         program_handle;

    if (f_rem_list_created == TRUE)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
        {
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, loc,
                        &program_handle);

            if (xstatus == XSTATUS_OK)
            {
                for (remindex = 0; remindex < MAX_ALLOWED_REMINDERS; ++remindex)
                {
                    if (f_remind_notify_programs[remindex].valid_program == TRUE)
                    {

                        /*check if current program is already added*/
                        if (f_remind_notify_programs[remindex].xtv_prog_handle == program_handle)
                        {
                            is_prog_already_added = TRUE;

                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                "handleXTVReminderNotification",
                                "Program ALREADY added in remq=> remindex[%d] "
                                "fPendingReminders[%d] program_handle[%d] fReminded[%d]",
                                remindex, fPendingReminders, program_handle, fReminded));

                            /*program is already added, further iterations are not required.*/
                            break;
                        }
                    }
                    else if (freeslot == INVALID_SLOT_NUMBER)
                    {

                        /*free slot found.*/
                        freeslot = remindex;
                    }
                }
            }

            if ((is_prog_already_added == FALSE) && (freeslot != INVALID_SLOT_NUMBER))
            {
                /*program is not added yet, and free slot is available, add program to the remq*/
                f_remind_notify_programs[freeslot].xtv_prog_handle = program_handle;
                f_remind_notify_programs[freeslot].valid_program = TRUE;
                ++fPendingReminders;

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVReminderNotification",
                    " New Program added in remq=> remindex[%d]  fPendingReminders[%d] "
                    "program_handle[%d] fReminded[%d] freeslot[%d]", remindex,
                    fPendingReminders, program_handle, fReminded, freeslot));

            }
            LPSXCTLGSER_UpdateReminders();
            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
    }
}

/* set the default expiry date if it is not already set */
static void SetDefaultExpirationDateForPush(_in_ LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_ippv = XFALSE;
    XBOOL is_oppv = XFALSE;
    XULONG entitlement_duration = 0;
    XULONG content_bit = 0;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL    ;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL   ;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator,
                &program_handle);
    xstatus |= GetXTVEventNumberProperty (catalog_handle, program_handle,
                E_XCATALOG_PROP_FLAGS, &content_bit);

    if (xstatus == OK)
    {
        if (content_bit & CONTENT_BIT_IS_PPV_FLAG)
        {
            xstatus = GetXTVEventBooleanProperty (catalog_handle, program_handle,
                        E_XCATALOG_PROP_IPPV, &is_ippv);
            xstatus |= GetXTVEventBooleanProperty (catalog_handle, program_handle,
                        E_XCATALOG_PROP_OPPV, &is_oppv);
            /* Not already purchased via IPPV or OPPV, set a default expiration from
             * the events end time.*/
            if ((xstatus == XSTATUS_OK) && (XFALSE == is_ippv) && (XFALSE == is_oppv))
            {
                entitlement_duration = CLIENT_GetDefaultPPVPushExpirationTime();

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetDefaultExpirationDateForPush :",
                    "PPV event entitlement_duration:[%ld]", entitlement_duration));

                xstatus = SetXTVEventMaximumEntitlementDate(catalog_handle, program_handle,
                            entitlement_duration);
            }
        }
        else
        {
            entitlement_duration = CLIENT_GetDefaultExpirationTime();
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetDefaultExpirationDateForPush :",
                " Subscription event entitlement_duration:[%ld]", entitlement_duration));

            xstatus = SetXTVEventMaximumEntitlementDate(catalog_handle, program_handle,
                        entitlement_duration);
        }
    }
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
static BOOLEAN IsCurrentlyPTRecordingStopped(XPROGHANDLE prog_handle, XCATHANDLE catalog)
{
    BOOLEAN                 ret = FALSE;
    STATUS                  status = XSTATUS_ERROR;
    ULONG                   event_status = 0;
    XBOOL                   is_rec_stop = XFALSE;

    status = GetXTVEventNumberProperty(catalog, prog_handle,
                E_XCATALOG_PROP_EVENT_STATUS, &(event_status));

    if(event_status == E_XEVENT_STAT_PARTIAL_RECORDING ||
        event_status == E_XEVENT_STAT_RECORDING)
    {
        status = XCATALOG_GetPropBool(catalog, prog_handle, E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT,&is_rec_stop);

        if((status == XSTATUS_OK) && (is_rec_stop == XTRUE))
        {
            ret = TRUE;
        }
    }

    return ret;
}
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

static BOOLEAN IsCurrentlyRecording(XPROGHANDLE prog_handle, XCATHANDLE catalog)
{
    BOOLEAN                 ret = FALSE;
    STATUS                  status = XSTATUS_ERROR;
    ULONG                   event_status = 0;
    XBOOL                   is_rb_program = XFALSE;

    /* We check if the event is part of RB.Then
       check if it's saved from RB in that case the
       event status is recording.
       If it's not a part of RB then get the PSC event status.
    */

    status = GetXTVEventNumberProperty(catalog, prog_handle,
                E_XCATALOG_PROP_EVENT_STATUS, &(event_status));
    if(event_status == E_XEVENT_STAT_PARTIAL_RECORDING ||
        event_status == E_XEVENT_STAT_RECORDING)
    {
        status = GetXTVEventBooleanProperty(catalog, prog_handle,
                    E_XCATALOG_PROP_REVIEW_BUFFER, &is_rb_program);
        if (is_rb_program == XTRUE)
        {
            status = GetXTVEventBooleanProperty(catalog, prog_handle,
                        E_XCATALOG_PROP_SAVE_FROM_RB, &is_rb_program);
            if((status == XSTATUS_OK) && (is_rb_program == XTRUE))
            {
                ret = TRUE;
            }
        }
        else
        {
            ret = TRUE;
        }
    }
    return ret;
}

#ifdef FEATURE_TARGETTED_PUSH
/* Check and update the targetted Xpush Group name based on SI language*/
static void CheckAndUpdateTargettedXpushGroupName(_in_ LOCATOR *xtv_event_loc)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    EXTENDED_EVENT_INFO sch_event_extended_info = {0};
    LOCATOR dvb_event_loc                       = {0};
    XTV_COLLECTION_TYPE collection_type         = XTV_COLLECTION_TYPE_NONE;
    XSIGNUP_HANDLE      signup_handle           = XSIGNUP_ILLEGAL_HANDLE;
    UBYTE group_name[MAX_SERIES_EVENT_NAME]     = {0};
    UBYTE event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};

    if (xtv_event_loc != NULL)
    {
        collection_type = XTV_COLLECTION_TYPE_XPUSH;
        xstatus = LPS_API_XSignupGetSignupHandleFromXtvLocator(xtv_event_loc, &collection_type,
                                                                                   &signup_handle);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAndUpdateTargettedXpushGroupName: ",
            " status = %u",xstatus));

        if ((xstatus == XSTATUS_OK)&& (signup_handle.id != XSIGNUP_ILLEGAL_ID))
        {
            xstatus = LPS_API_XSignupGetGroupName(signup_handle.id, collection_type, group_name);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "CheckAndUpdateTargettedXpushGroupName: ", " status = %u",xstatus));
            if (*group_name == 0)
            {
                sch_event_extended_info.event_title = group_name;
                sch_event_extended_info.event_title_length = MAX_SERIES_EVENT_NAME;
                sch_event_extended_info.event_synopsis = event_synposis;
                sch_event_extended_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;

                xstatus = LPS_API_GetXTVEventSchedulerEventLocator(xtv_event_loc, &dvb_event_loc);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAndUpdateTargettedXpushGroupName: ",
                    " *group_name == 0, hence get info from ExtendedEventInfo, LPS_API_GetXTVEventSchedulerEventLocator xstatus=%d, xstatus"));
                if (LPSDVBEIM_GetExtendedEventInfo(&dvb_event_loc, &sch_event_extended_info) == OK)
                {
                    xstatus = LPS_API_XSignupSetGroupName(signup_handle.id, collection_type, group_name);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "CheckAndUpdateTargettedXpushGroupName: ",
                        "LPS_API_XSignupSetGroupName for TARGETTED XPUSH,status[%u]group_name[%s]",
                        xstatus, group_name));
                }
            }
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "CheckAndUpdateTargettedXpushGroupName: ", "Invalid Event locator"));
    }
}
#endif

/* Set the MED property with XTV */
static XSTATUS SetXTVEventMaximumEntitlementDate( _in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ ULONG entitlement_duration)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG start_time = 0;
    XULONG duration = 0;
    XULONG expiration_time = 0;

    xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle, &start_time);
    xstatus |= LPSXCTLGSER_GetXTVEventDuration(catalog_handle, program_handle, &duration);

    if (xstatus == OK)
    {
        /* Expiry time '0' is considered as never expires. So the same value has to be set to XTV */
        if(entitlement_duration != 0)
        {
           expiration_time = entitlement_duration + start_time + (duration/1000);
        }
        else
        {
            expiration_time = 0;
        }
        xstatus = SetXTVEventNumberProperty (catalog_handle, program_handle,
                        E_XCATALOG_PROP_MED, expiration_time);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SetXTVEventMaximumEntitlementDate :", " xstatus:[%d]", xstatus));
    return xstatus;
}

/* Set Purchase information for Xtv Event of OPPV Type.*/
static XSTATUS SetXTVEventOPPVData(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ LPS_BOOKING_PURCHASE_INFO *ppv_data)
{
    ULONG       expiration_duration = 0;
    XSTATUS     xstatus             = XSTATUS_ERROR;
    ULONG       start_time          = 0;
    XBOOL       is_charged          = XFALSE;
    LOCATOR   evt_locator = {0};
    UBYTE price[EPGE_MAX_PRICE_STRING_LENGTH + 1] = {0};
    ULONG price_info_length = EPGE_MAX_PRICE_STRING_LENGTH;
    EVENT_PRICE_INFO price_info = {0};
    ULONG med_time = 0;

    if ((ppv_data->purchase_id_data).expiration_date == 0)
    {
        /* CQ Fix CSCuy78260:[HDPVR]CR335, Event is not getting deleted as per the Rental */
        GetXTVEventNumberProperty(catalog_handle,program_handle,E_XCATALOG_PROP_MED,&med_time);
        if (DEFAULT_MED_VALUE == med_time)
        {
            expiration_duration = CLIENT_GetDefaultPPVExpirationDuration() * 3600; /* seconds */
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventOPPVData  ",
				"expiration duration from client = [%ld]", expiration_duration));

        if (0 == expiration_duration) /* Expiration duration 0 means no expiry */
        {
            SetXTVEventNumberProperty(catalog_handle, program_handle, E_XCATALOG_PROP_MED, 0);
        }
        else
        {
            xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle,
                        program_handle, &start_time);
            if(xstatus == XSTATUS_OK)
            {
                SetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_MED, (start_time + expiration_duration));
                }
            }
        }
        else
        {
            xstatus = XSTATUS_OK;
        }
    }
    else
    {

        if((ppv_data->purchase_id_data).viewed == XTRUE)
        {
            is_charged = XTRUE;
        }

        SetXTVEventStringTypeProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_PRICE_STR, ppv_data->price_array);

        SetXTVEventBooleanProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_CA_VIEWED, is_charged);

        SetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_MED, (ppv_data->purchase_id_data).expiration_date);

        if(ppv_data->rental_duration > 0){
            SetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_RENTAL_PERIOD, (ppv_data->rental_duration/MILI_PER_SEC));
        }

        xstatus = XSTATUS_OK;
    }

    /* Bharti has a requirement of displaying the price infirmation for an OPPV event which
     * is received from APIGetOPPVEventPriceInfo(). So, Engine will internally set the
     * E_XCATALOG_PROP_PRICE_STR property if application doesn't give the price string.
     * The same can be queried by application when display through
     * XTVEvent.getPurchaseInfo().getPriceString().
     */
    if ((XSTATUS_OK == xstatus) && (ppv_data->price_array[0] == '\0'))
    {
        if (XSTATUS_OK == LPSXCTLGSER_GetXTVEventSchedulerLocator(catalog_handle,
                            program_handle, &evt_locator))
        {
            price_info.price = price;
            price_info.price_info_length = &price_info_length;

            if (OK == APIGetOPPVEventPriceInfo(&(evt_locator.loc.evt_ref), &price_info))
            {
                 SetXTVEventStringTypeProperty(catalog_handle, program_handle,
                      E_XCATALOG_PROP_PRICE_STR, price_info.price);
            }
        }
    }
    return xstatus;
}

/* Set Purchase information for Xtv Event of IPPV Type.Need not to set
   the Expiration Duration, it will done by XTV internally.*/
static XSTATUS SetXTVEventIPPVData(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ LPS_BOOKING_PURCHASE_INFO *ppv_data)
{
    XBOOL is_charged = XFALSE;

    if((ppv_data->purchase_id_data).viewed == XTRUE)
    {
        is_charged = XTRUE;
    }

    SetXTVEventStringTypeProperty(catalog_handle, program_handle,
        E_XCATALOG_PROP_PRICE_STR, ppv_data->price_array);

    if(ppv_data->purchase_slot_number != (TAG)INVALID_CARD_SLOT_NUMBER)
    {
    SetXTVEventNumberProperty(catalog_handle, program_handle,
        E_XCATALOG_PROP_PURCHASE_TAG, (ULONG)(ppv_data->purchase_slot_number));

    SetXTVEventCaServiceData(catalog_handle, program_handle,
        (ULONG)(ppv_data->purchase_slot_number),
        (ppv_data->purchase_id_extra_data).ca_service_id);
    }

    SetXTVEventBooleanProperty(catalog_handle, program_handle,
        E_XCATALOG_PROP_CA_VIEWED, is_charged);

    LPSXCTLGSER_SetXTVEventPPVGracePeriod(catalog_handle, program_handle, PPV_TYPE_IPPV);

    return OK;
}

static void SetXTVEventContentInfo(_in_ LOCATOR *evt_loc,
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle)
{
    XSTATUS                         xstatus             = XSTATUS_ERROR;
    STATUS                          status              = ERROR;
    LPS_BOOKABLE_EVENT_INFO         sch_evt             = {{0}};
    UBYTE    event_name[EPGE_NV_MAX_EVENT_NAME_SIZE +1] = {0};
    LOCATOR                         push_loc            = {0};

    xstatus = LPS_API_GetXTVEventSchedulerEventLocator(evt_loc, &push_loc);

    if(xstatus == XSTATUS_OK)
    {
        sch_evt.evt_grid_item.event_name = event_name;
        status = LPSDVBEIM_GetEventInfo(&push_loc, &sch_evt, EPGE_NV_MAX_EVENT_NAME_SIZE +1);

        if(status == OK)
        {
            xstatus = LPSXCTLGSER_SetXTVEventContent(catalog_handle, program_handle,
                (XUCHAR)(sch_evt.evt_grid_item.event_content));
        }
    }
}

/* This API will return the item offset and give the item description in _out_ parameter */
static USHORT getXTVPrivateDataItemDesc(_in_ XTV_PRIVATE_DATA_ITEM_ID id,
    _out_ XTV_PRIVATE_DATA_ITEM_DESC **item_desc)
{
    UBYTE       tot_num_elements    = 0;
    UBYTE       loop_cnt            = 0;
    USHORT      item_offset         = 0;

    tot_num_elements = NELEMENTS(f_xtv_private_catalog_item_desc);

    if (NULL != item_desc)
    {
        for (loop_cnt = 0; loop_cnt < tot_num_elements; ++loop_cnt)
        {
            if (f_xtv_private_catalog_item_desc[loop_cnt].item_id == id)
            {
                *item_desc = &f_xtv_private_catalog_item_desc[loop_cnt];
                break;
            }
            item_offset += f_xtv_private_catalog_item_desc[loop_cnt].item_size;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getXTVPrivateDataItemDesc ",
        "@ return ID[%d] offset[%d]", id, item_offset ));

    return item_offset;
}

static void NotifyReminderToApplication(_in_ LPS_NOTIFY_REMINDER_PAYLOAD *payload)
{
    /* f-Remind set to TRUE by default for normal reminder
     * and in case of service of that reminder is not present hen it will be reset
     * from Appengine
     */
    if (XTV_REMINDER_NOTIFY_TYPE_REMIND == payload->reminder_type)
    {
        fReminded = TRUE;
    }

    LPSEVENT_NotifyReminderToApplication(payload);
}

/* Check if the event is already in auto tune program list */
static BOOLEAN IsEventInAutoTuneList (_in_ LOCATOR *xtv_event_loc)
{
    BOOLEAN     event_exists    =   FALSE;
    STATUS      status          =   ERROR;
    USHORT      event_index     =   0;

    /* Search through the auto tune progam list and check if the locator already exists */
    for(event_index = 0;event_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM;event_index++)
    {
        if(f_auto_tune_programs[event_index].valid_program == XTRUE)
        {
            status = LPS_UTIL_EqualLocator(xtv_event_loc,
                        &f_auto_tune_programs[event_index].xtv_event_locator,
                        &event_exists);

            if((status == OK) && (event_exists == TRUE))
            {
                /* Event already exists in the list */
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsEventInAutoTuneList: ",
                    "event already exists at slot [%d]",event_index ));
                break;
            }
        }
    }
    return event_exists;
}

static XSTATUS CheckAndUpdateGracePeriod(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ LOCATOR *xtv_locator)
{
    PPV_TYPE ppv_type = PPV_TYPE_UNKNOWN;
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_ppv = XFALSE;

    if ((xtv_locator != NULL) && (program_handle != XPROGHANDLE_ILLEGAL))
    {
        LPS_API_IsPPVContent(xtv_locator, &is_ppv);
        if (XTRUE == is_ppv)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAndUpdateGracePeriod: ",
                "program_handle: [%d]", program_handle));
            GetXTVEventPPVType(catalog_handle,program_handle,&ppv_type);

            if (ppv_type == PPV_TYPE_MIPPV)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAndUpdateGracePeriod: ",
                    "Changing MIPPV to IPPV"));
                ppv_type = PPV_TYPE_IPPV;
            }
            else if (ppv_type != PPV_TYPE_IPPV)
            {
                ppv_type = PPV_TYPE_OPPV;
            }

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckAndUpdateGracePeriod: ",
                "grace period ppv_type:[%d]",ppv_type));

            /* Setting the GP of the event to client specified
               value. All Xpush events will be set with OOPV GP
               and when it is purchased by IPPV GP will be updted
               with proper value */
            xstatus = LPSXCTLGSER_SetXTVEventPPVGracePeriod(catalog_handle,
                        program_handle, ppv_type);
        }
    }
    return xstatus;
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
XSTATUS IsRBEventInStartGuardTime(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_event_in_sgt)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    STATUS              status              = ERROR;
    XULONG              start_time          = 0;
    XULONG              current_time        = 0;
    XLONG          record_start_guard_time = 0;

    status = LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRBEventInStartGuardTime :",
        " Current UTC time : %ld", current_time));

    if (status == OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle, &start_time);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRBEventInStartGuardTime : ",
        "Scheduled start time : %ld", start_time));

    xstatus |= XSETUP_GetStartRecordGuardTime((XDURATION *)&record_start_guard_time);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRBEventInStartGuardTime :",
        "START_EXTENSION: XTVCONTROL_GetRecordGuardTime xtstaus = %u", xstatus));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRBEventInStartGuardTime :",
        "START_EXTENSION: XTVCONTROL_GetRecordGuardTime record_start_guard_time = %ld",
        record_start_guard_time));

    if (xstatus == XSTATUS_OK)
    {
        if ((current_time  > (start_time - record_start_guard_time)) &&
            (current_time < start_time))
        {
            *is_event_in_sgt = XTRUE;
        }
        else
        {
            *is_event_in_sgt = XFALSE;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRBEventInStartGuardTime : ",
        "is_event_in_sgt : %d xstatus : %d", *is_event_in_sgt, xstatus));

    return xstatus;
}
#endif

static STATUS FindProgHandleByPropMatchString(_in_ XCATHANDLE cat_handle,
    _in_ UBYTE *string, _in_ ULONG xcat_property, _out_ XPROGHANDLE *prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATALOG_STRING_SEARCH_RESULT match_result =
        E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH;

    xstatus = LPSXCTLGSER_LockXTVCatalog(cat_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = XWRAP_CATALOG_FindByPropMatchString(
            cat_handle,
            prog_handle,
            &match_result,
            xcat_property,
            string,
            XPROGHANDLE_ILLEGAL,
            F_XCATALOG_SUBSTRING_SEARCH_NONE);

        LPSXCTLGSER_UnLockXTVCatalog(cat_handle);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "FindProgHandleByPropMatchString: ", "Failed to Lock the catalog view"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindProgHandleByPropMatchString: ",
        "returned xstatus[%lu]", xstatus));
    return xstatus;
}

static XSTATUS UpdateOPPVIdentifier(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    STATUS              status              = ERROR;
    SERVICE_REF         service_ref         = {0};
    CONTENT_IDENTIFIER  content_id          = {{0}};
    LOCATOR             event_locator       = {0};

    xstatus = LPSXCTLGSER_GetXTVEventSchedulerLocator(catalog_handle, program_handle,
                &event_locator);

    if((xstatus == XSTATUS_OK) && (event_locator.loc.evt_ref.event_id != 0))
    {
        service_ref.original_network_id = event_locator.loc.evt_ref.original_network_id;
        service_ref.service_id = event_locator.loc.evt_ref.service_id;
        service_ref.transport_stream_id = event_locator.loc.evt_ref.transport_stream_id;

        status = APISchGetContentIdentifier(event_locator.loc.evt_ref.event_id,
                    service_ref, OPPV_CONTENT_IDENTIFIER, &content_id);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateOPPVIdentifier:",
            " APISchGetContentIdentifier status = %u",status));

        if(status == OK)
        {
            xstatus = LPSXCTLGSER_SetOPPVIdentifier(catalog_handle, program_handle,
                sizeof(content_id.oppv_content_identifier), content_id.oppv_content_identifier );
        }
    }
    return xstatus;
}

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static void CreateLocatorParamsForPushEvent(_in_ ULONG upid,_in_out_ LOCATOR_CREATION_PARAM *params)
{
    params->loc_type = LOCATOR_TYPE_LINK_EVENT;
    params->origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
    params->upid = upid;
    /* upid would be held as Other Identifier in content_identifier. It would a string in format "upid~<UPID>". */
    sprintf(params->other_identifier,"%s%u", CONTENT_OTHER_ID_UPID_PREFIX, upid);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CreateLocatorParamsForPushEvent"," UPID = [%d]",upid));
}

static void GetPushEventLocatorFromParams(_in_out_ LOCATOR *event_loc,
                                          _in_     LOCATOR_CREATION_PARAM *params)
{
    event_loc->loc_type = LOCATOR_TYPE_LINK_EVENT;
    event_loc->origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
    /* Get the content_identifier from params */
    ENGAPIAppBaseGetContentIdentifierFromLocatorParam(params , event_loc->content_identifier);
}
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_USB_XTVLITE
static BOOLEAN IsEngineStateChanged(void)
{
    return f_is_engine_state_changed;
}
#endif /* FEATURE_USB_XTVLITE */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
XSTATUS LPSXCTLGSER_GetXEventLoc(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle, _out_ XLOCATOR_EVENT *event_Ref)
{
    XSTATUS             xstatus             = XSTATUS_ERROR             ;
    XPROGHANDLE         rb_program_handle   = XPROGHANDLE_ILLEGAL       ;
    xstatus = LPSXCTLGSER_LockXTVCatalog(catalog_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = XWRAP_CATALOG_GetEventRef (catalog_handle, program_handle, event_Ref);
        LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetEventRef",
            ":Failed to get EventRef "));
    }
    return xstatus;
}
#endif

