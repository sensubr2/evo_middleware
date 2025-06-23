/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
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
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "service_api.h"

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
#include "lps_dp_xctlgser.h"
#include "lps_book.h"
#include "lps_service.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_debug.h"
#include "lps_signup.h"
#include "lps_list.h"


#include "dvr_ctlg.h"
#include "dvr_setup.h"

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#include "pscadapterinterface.h"
#include "p37_ctlg.h"
#endif

#include "lps_dp_book.h"
#include "lps_dp.h"

typedef struct
_NVRAM_NEXT_EXPIRING_EVENT
{
    NDS_TIME eventStartTime;        /*finding the experied time of event.*/
    ULONG program_id;               /* program id(xtv) */
    BOOLEAN isPPV;                  /* is event PPV then delete it from catalog but dont delete it from NVRAM as
                                        that will be used in PPV historty. */
}NVRAM_NEXT_EXPIRING_EVENT;

typedef struct _NVRAM_NEXT_REMINDER_EVENT
{
    ULONG program_id;           /* program id(xtv)  */
    NDS_TIME eventStartTime;    /* Event Start Time */
}NVRAM_NEXT_REMINDER_EVENT;

static NVRAM_NEXT_REMINDER_EVENT f_next_reminder_event = {DBP_INVALID_PROGRAM_ID,{0}};
static NVRAM_NEXT_EXPIRING_EVENT gs_next_expiring_event = {{0},DBP_INVALID_PROGRAM_ID,XFALSE};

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

#define TIME_DIFF_MAX (0x7FFFFFFF)

#define EPGE_LOCAL_XTV_BUFFER_SIZE 512

/*ULive00692598 maximum allowed auto tune programs should be equal to the
    EPGE_NV_NUM_ALLOWED_BOOKINGS */
#define MAX_ALLOWED_AUTO_TUNE_PROGRAM ( EPGE_NV_NUM_ALLOWED_BOOKINGS )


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

/* Auto tune  timer */
static XTV_EVENT_AUTO_TUNE_TIMER_INFO f_auto_tune_programs[MAX_ALLOWED_AUTO_TUNE_PROGRAM];

/* Remind Notify list */
XTV_EVENT_REMIND_NOTIFY_INFO f_remind_notify_programs[MAX_ALLOWED_REMINDERS];

UBYTE    fReminded               = FALSE;
USHORT   fPendingReminders       = 0;
USHORT   fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
UBYTE    f_rem_list_created      = FALSE;

/* Stores the last retrieved XTV event catalog data of EPG private data catalog property
    as E_XCATALOG_PROP_EPG_PRIVATE_DATA is secondary catalog property(XTV always gets from disk) */
static EPG_PRIVATE_DATA_INFO f_event_private_data_cache     = {0};

/*******************************************************************************
*                        Local Function Prototypes                            *
******************************************************************************/
static STATUS HandleXTVNotifications(_in_ void* payload, BOOLEAN is_propagate);
static void handleXTVEventRecordNotification(LOCATOR *loc, XULONG notification_reason,
    XULONG extra_data, BOOLEAN is_propagate);
static void SetDefaultExpirationDateForPush(_in_ LOCATOR *xtv_locator);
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

static void
    GetXTVEventPPVType(_out_ PPV_TYPE *ppv_type, BOOLEAN ippv, BOOLEAN oppv,BOOLEAN mppv);

static void
    GetXTVEventCaServiceData(_in_ UBYTE *ca_service_data, _out_ ULONG *account_slot_id, _out_ ULONG *ca_service_id);

static BOOLEAN
    IsCurrentlyRecording(XPROGHANDLE prog_handle, XCATHANDLE catalog);

static USHORT
    getXTVPrivateDataItemDesc(_in_ XTV_PRIVATE_DATA_ITEM_ID id, _out_ XTV_PRIVATE_DATA_ITEM_DESC **item_desc);

static void NotifyReminderToApplication(_in_ LPS_NOTIFY_REMINDER_PAYLOAD *payload);

/* Check if the event is already in auto tune program list */
static BOOLEAN
    IsEventInAutoTuneList (ULONG program_id);
#ifdef FEATURE_TARGETTED_PUSH

/* Check and update the targetted Xpush Group name based on SI language*/
static void CheckAndUpdateTargettedXpushGroupName(_in_ LOCATOR *xtv_event_loc);
#endif

/* Checks if the RB event is in the start guard time */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static XSTATUS IsRBEventInStartGuardTime(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_event_in_sgt);
#endif

static STATUS FindProgHandleByPropMatchString(_in_ XCATHANDLE cat_handle,
    _in_ UBYTE *string, _in_ ULONG xcat_property, _out_ XPROGHANDLE *prog_handle);

static XSTATUS UpdateOPPVIdentifier(_in_ ULONG prog_id);

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static void CreateLocatorParamsForPushEvent(_in_     ULONG upid,
                                                     _in_out_ LOCATOR_CREATION_PARAM *params);

static void GetPushEventLocatorFromParams(_in_out_ LOCATOR *event_loc,
                                                   _in_     LOCATOR_CREATION_PARAM *params);
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

static XSTATUS GetXTVEventStatus(_in_ ULONG prog_id, _out_ ULONG *event_status);
static XSTATUS ReminderEventHandler(void);
static XSTATUS ExpiredEventHandler(void);
static BOOLEAN isEventAlreadyInQueue(ULONG program_id,USHORT *index);
static LONG CalculateTimeDiff(_in_ NDS_TIME ref_time, _in_ NDS_TIME act_time);

extern XSTATUS CheckForBookedXTVEventExpired(_in_ ULONG program_id, _out_ XBOOL *isExpired);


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
    NDS_TIME            ncurrent_time           = {0};
    NDS_TIME            nstart_time             = {0};
    ULONG               event_start_time        = 0;
    LONG                reminder_notify_time    = 0;
    XTV_EVENT_FILTER    xtv_event_filter        = {0};
    LONG                diff_in_sec             = 0;
    ULONG               isaccepted              = FALSE;
    USHORT              remindex                = 0;
    USHORT              listsize                = 0;
    BOOLEAN             isEventStarted          = FALSE;
    BOOLEAN             tdt_acquired            = FALSE;
    XTV_EVENT_REMIND_STATUS evt_remind_status = XTV_EVENT_REMIND_STATUS_UNKNOWN;
    BOOLEAN             bat_acquired            = TRUE;
    ULONG               program_id              = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgCreateReminderListToNotify", "Entry"));

    LPS_MUTEX_LOCK;
#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_PPVR_SUPPORT) && defined (ENABLE_PPM_LOCAL_AGENT_EMD_SUPPORT)
	/* As reminder notification handling completely done by PPM, the existing LPS API calls PPM function
     * to recreate the reminder notifiaction list in PPM for the cases of 'reminder notifiaion time' changed by user,
     * BAT/TOT updates happens in backround of sytem
     */
    if (OK == PPM_LA_REMINDER_CreateReminderListToNotify())
    {
        xstatus = XSTATUS_OK;
    }

    LPS_MUTEX_UNLOCK;
    return xstatus;
#endif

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
            xstatus = XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time);
            reminder_notify_time = (reminder_notify_time + 1)/1000;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_XCtlgCreateReminderListToNotify: ",
                        "ReminderNotifyTime[%d]", reminder_notify_time));

            xtv_event_filter.xtv_evt_filter_xfilter_type    = XTV_EVENT_XFILTER_TYPE_REMIND;
            xtv_event_filter.xtv_evt_filter_xsort_type      = XTV_EVENT_XSORT_TYPE_NONE;
            xtv_event_filter.xtv_evt_filter_mask            =(XTV_EVENT_FILTER_XFILTER_MASK |
                                                                    XTV_EVENT_FILTER_XSORT_MASK);

            xtv_evt_list.xtv_event_id_list = (XPROGRAM_ID *)APIMalloc(MAX_ALLOWED_REMINDERS * sizeof(XPROGRAM_ID));
            xtv_evt_list.xtv_event_id_list_size = MAX_ALLOWED_REMINDERS;

            if (NULL != xtv_evt_list.xtv_event_id_list)
            {
            /*
             * Get the reminder event list.
             */
                xstatus = LPS_API_GetEventList( &xtv_event_filter, &xtv_evt_list );
                xstatus  = SYSTEM_STATUS_TO_XSTATUS(xstatus);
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
                    program_id = xtv_evt_list.xtv_event_id_list[remindex];
                    LPS_UTIL_GetUtcNdsCurrentTime(&ncurrent_time);
                    xstatus |= LPSDP_GetXTVEventStartTime(program_id,&event_start_time);
                    xstatus |= LPSXCTLGSER_GetXTVEventRemindStatus(program_id,&evt_remind_status);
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
                        xstatus = LPSDP_GetXTVEventReminderShownProp(program_id,&isaccepted);

                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                    "LPS_API_XCtlgCreateReminderListToNotify: ",
                                    "diff_in_sec[%d] ProgIDAdded[%d] Proghandle[%d] "
                                    "fPendingReminders[%d] isaccepted[%d] xstatus[%d]",
                                    diff_in_sec, xtv_evt_list.xtv_event_id_list[remindex],
                                        program_id, fPendingReminders, isaccepted, xstatus));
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
                                f_remind_notify_programs[fPendingReminders].xtv_prog_handle = XPROGHANDLE_ILLEGAL;
                                f_remind_notify_programs[fPendingReminders].program_id = program_id;
                                f_remind_notify_programs[fPendingReminders].valid_program   = TRUE;
                                ++fPendingReminders;

                                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                                "LPS_API_XCtlgCreateReminderListToNotify",
                                                "ReminderAdded => ProgID[%d] ProgHandle[%d] fPendingReminders[%d]",
                                                xtv_evt_list.xtv_event_id_list[remindex],
                                                            program_id,fPendingReminders ));

                            }
                            /* Adding into the Engine AutoTune Q, according to the autotune option */
                            LPSDP_SetXTVEventReminderInfo(program_id);
                        }
                    }
                    isEventStarted = FALSE;
                } /* end for loop */
            }
            UpdateNextReminderEvent();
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
    DVB_EVENT_REF evt_ref = {0};

    if ((NULL == xtv_locator) || (NULL == serv_locator))
    {
        return service_found;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetServiceLocatorFromXtvLocator", "Entry"));
    LPS_MUTEX_LOCK;

    if (xtv_locator->loc_type == LOCATOR_TYPE_XTV_EVENT)
    {
        xstatus = LPSDP_GetEventRefFromProgID(xtv_locator->loc.xtv_prog_id, &evt_ref);
        if (XSTATUS_OK == xstatus)
        {

            serv_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
            serv_locator->loc.srv_ref.service_id = evt_ref.service_id;
            serv_locator->loc.srv_ref.transport_stream_id = evt_ref.transport_stream_id;
            serv_locator->loc.srv_ref.original_network_id = evt_ref.original_network_id;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_XCtlgGetServiceLocatorFromXtvLocator: ", "xstatus[0x%x] Triplet[%d:%d:%d] ",
                            xstatus, serv_locator->loc.srv_ref.service_id,
                            serv_locator->loc.srv_ref.transport_stream_id,
                            serv_locator->loc.srv_ref.original_network_id));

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
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_EVENT_START_TIME;

    return LPS_API_DPGetCacheProperty(xtv_locator->loc.xtv_prog_id,
                                        (ULONG *)&pvr_prop_list, evt_start_time, 1);
}

XSTATUS LPS_API_XCtlgIsPPVOPPVContent(XPROGRAM_ID prog_id, XBOOL *is_ppv)
{
#define LPSDP_IS_PPV_PROP_COUNT     (3)
    XSTATUS sstatus = XSTATUS_ERROR;
    ULONG result_list[LPSDP_IS_PPV_PROP_COUNT] = {0};
    ULONG content_bit = 0;
    EMD_PLANNER_PROP pvr_prop_list[] =      {
                                                EMD_PLANNER_PROP_CONTENT_FLAG,
                                                EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
                                                EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV
                                            };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventTempProperty", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != is_ppv) && (DBP_INVALID_PROGRAM_ID != prog_id))
    {
        sstatus = LPS_API_DPGetCacheProperty(prog_id, (ULONG *)&pvr_prop_list,
            (ULONG *)&result_list[0], LPSDP_IS_PPV_PROP_COUNT);

        content_bit = result_list[0];

        if ((XSTATUS_OK == sstatus) && (content_bit & CONTENT_BIT_IS_PPV_FLAG))
        {
            *is_ppv = result_list[1] || result_list[2]; /* ippv || oppv */
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_XCtlgGetXTVEventTempProperty", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

XSTATUS LPS_API_XCtlgGetXTVPropPurchasePackets( _in_ XPROGRAM_ID prog_id,
    _out_ XDATA *property_data)
{
    ULONG       purchase_packet_valid = FALSE;
    SYSTEM_STATUS               sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP            pvr_prop_list[] =   {
                                                        EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID,
                                                        EMD_PLANNER_PROP_PURCHASE_PACKET,
                                                    };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVPropPurchasePackets", "Entry"));
    LPS_MUTEX_LOCK;

    if ((DBP_INVALID_PROGRAM_ID != prog_id) && (NULL != property_data))
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];
        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, content_request.filter_content.num_of_properties);

        /* Assign properties memory */
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &purchase_packet_valid,
            content_request.content_req_prop.num_props);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop, property_data->data,
            property_data->length, content_request.content_req_prop.num_props);

        content_result.content_res_props = &ppvr_result_prop[0];
        content_request.num_of_req_results = 1; /* one record */

        sstatus = DBP_GetContent(&content_request, &content_result);

        if (SYSTEM_STATUS_IS_OK(sstatus) && (content_result.num_of_results_filled > 0))
        {
            if (purchase_packet_valid == FALSE)
            {
                sstatus = DP_API_STATUS_NOT_OK;
            }
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVPropPurchasePackets ", "Exit"));

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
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

XSTATUS LPS_API_XCtlgGetXTVEventRecordStatus(_in_ LOCATOR *xtv_locator,
    _out_ XTV_EVENT_RECORD_STATUS *record_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_EVENT_STATUS_INFO event_status_info ={0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventRecordStatus", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != xtv_locator) && (NULL != record_status))
    {
        xstatus = LPS_API_GetXTVEventStatusInfo(xtv_locator, &event_status_info);
        if (XSTATUS_OK == xstatus)
            *record_status = event_status_info.xtv_event_record_status;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventRecordStatus ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XCtlgGetXTVLocatorFromIPLocator(_in_ LOCATOR  *ip_locator,
    _out_ LOCATOR *xtv_locator)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    IP_EVENT_LOC    ip_event_loc = {0};
    ULONG   num_items_found = 1;
    ULONG   prog_id = DBP_INVALID_PROGRAM_ID;

    if((NULL == ip_locator) || (NULL == xtv_locator))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorFromIPLocator: ",
            "returning with NULL PARAMETER"));
        return SYSTEM_STATUS_TO_XSTATUS(sstatus);
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVLocatorFromIPLocator ", "Entry"));

    LPS_MUTEX_LOCK;

    ip_event_loc.catalogue_id       = ip_locator->loc.ip_evt_loc.catalogue_id;
    ip_event_loc.programme_id       = ip_locator->loc.ip_evt_loc.programme_id;
    ip_event_loc.group_programme_id = ip_locator->loc.ip_evt_loc.group_programme_id;

    sstatus = LPSDP_FindAllRefEventsByIpProgramLoc(&ip_event_loc,
                    &num_items_found, &prog_id);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVLocatorFromIPLocator : ",
        "LPSDP_FindAllRefEventsByIpProgramLoc: sstatus[%d] num_items_found[%d]",
        sstatus, num_items_found));
    if ((DP_API_STATUS_OK == sstatus) && (num_items_found > 0))
    {
        xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
        (xtv_locator->loc).xtv_prog_id = prog_id;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPSXCTLGSER_GetXTVLocatorFromIPLocator : ",
            "prog_id[0x%x]", prog_id));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPSXCTLGSER_GetXTVLocatorFromIPLocator ", "Exit"));

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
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
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventFileName", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != xtv_loc) && (NULL != file_name) && (NULL != length))
    {
        xstatus = LPS_API_DPGetStringProperty(xtv_loc->loc.xtv_prog_id,
                    EMD_PLANNER_PROP_FILE_NAME, file_name, length);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventFileName ", "Exit"));

    return xstatus;
}


XSTATUS LPS_API_XCtlgSetXTVEventPPVType(_in_ LOCATOR *xtv_locator, _in_ PPV_TYPE ppv_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS   dp_status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT update_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY update_prop[BOOK_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPS_API_XCtlgSetXTVEventPPVType",
                    "Entry"));

    if(NULL == xtv_locator)
    {
        return xstatus;
    }

    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = xtv_locator->loc.xtv_prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    update_content_element.content_property = &update_prop[0];
    xstatus = MakeXTVEventPPVType(ppv_type,
                                  &update_content_element
                                 );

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
                     dp_status, xtv_locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "LPS_API_SetXTVEventPpvInfo",
                 "MakeXTVEventPPVType() failed, status[%u], xtv_prog_id[%u]",
                 xstatus, xtv_locator->loc.xtv_prog_id));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "LPS_API_XCtlgSetXTVEventPPVType",
                   "status = %u", xstatus));
    return xstatus;
}


XSTATUS LPS_API_XCtlgSetXTVEventFinalExpirationDate(_in_ LOCATOR *xtv_locator,
    _in_ ULONG final_expiration_date)
{
    EMD_PLANNER_PROP prop = {EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE};
    SYSTEM_STATUS    sstatus = DP_API_STATUS_NOT_OK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventFinalExpirationDate", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != xtv_locator)
    {
        sstatus = LPS_API_DPSetNumberProperties(xtv_locator->loc.xtv_prog_id, (ULONG *)&prop,
                    (ULONG *)&final_expiration_date, 1);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventFinalExpirationDate ", "Exit"));

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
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
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT result               = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[3]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE prop_val[]   = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    SYSTEM_STATUS sstatus                   = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP pvr_prop_list          = EMD_PLANNER_PROP_PROGRAMID;

    if(NULL == xtv_locator)
    {
        return DP_DB_MapSystemStatusToXstatus(sstatus);
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorByUCrid", "Entry"));
    LPS_MUTEX_LOCK;

    /* Request properties */
    request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_list;
    request.filter_content.content_property = &ppvr_property[0];
    request.num_of_req_results = 1;

    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_CRID,
        ucrid, request.filter_content.num_of_properties);
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_DISK_QUOTA_ID,
        XQUOTA_ID_NETWORK, request.filter_content.num_of_properties);
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DELETED,
        FALSE, request.filter_content.num_of_properties);

    /* Responce properties */
    result.content_res_props = &prop_val[0];

    /* Assign properties memory */
    DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &xtv_locator->loc.xtv_prog_id, request.content_req_prop.num_props);

    sstatus = DBP_GetContent(&request, &result);

    if (SYSTEM_STATUS_IS_OK(sstatus) && (result.num_of_results_filled > 0))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorByUCrid: ",
            "prog_id[0x%x]", xtv_locator->loc.xtv_prog_id));
        xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
    }
    else
    {
        sstatus = DP_API_STATUS_NOT_OK;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgGetXTVLocatorByUCrid ", "Exit"));
    return DP_DB_MapSystemStatusToXstatus(sstatus);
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
    XSTATUS sstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_TEMP_BOOKED;
    ULONG temp = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_XCtlgGetXTVEventTempProperty", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != xtv_event_loc) && (NULL != is_temp))
    {
        sstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, (ULONG *)&temp, 1);
        if (XSTATUS_OK == sstatus)
        {
            *is_temp = temp;
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_XCtlgGetXTVEventTempProperty", "Exit"));
    return sstatus;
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
    XBOOL is_engine_stat_changed = XFALSE;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    static LPS_SYSTEM_MODE last_system_stat    = LPS_SYSTEM_MODE_NONE;

    if(last_system_stat != LPSINIT_GetSystemMode())
    {
        is_engine_stat_changed = XTRUE;
    }
#endif/* FEATURE_XTV_TWO_STEP_INIT */

    if((catalog_filter != last_catalog_filter) ||(catalog_sort != last_catalog_sort) ||
        (XTRUE == is_engine_stat_changed))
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

#ifdef FEATURE_XTV_TWO_STEP_INIT
                last_system_stat = SYSTEM_GetEngineState();
#endif/* FEATURE_XTV_TWO_STEP_INIT */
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
    XULONG l_row = 0, l_id = 0;

    if(xsignup_handle != NULL)
    {
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_SIGNUP_HANDLE_ID,
                                        &l_id);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_SIGNUP_HANDLE_ROW,
                                            &l_row);
        xsignup_handle->id = (XSIGNUP_ID)l_id;
        xsignup_handle->row = (XSIGNUP_ROW)l_row;
    }

    return xstatus;
}

XSTATUS LPSDPXCTLGSER_GetXTVEventSignupHandle(_in_ const ULONG prog_id, _out_ XSIGNUP_HANDLE *xsignup_handle)
{

    SYSTEM_STATUS   sys_status                      = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[2]      = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1]    = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[2] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    ULONG signup_id                                 = 0;
    ULONG signup_row                                = 0;


    /* Initialize the filter properties */
    ppvr_property[0].pvr_property_id                 = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property[0].property_value.integer_value    = prog_id;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property  = &ppvr_property[0];

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_SIGNUP_HDL_ID, content_request.content_req_prop.num_props);
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_SIGNUP_HDL_ROW, content_request.content_req_prop.num_props);

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the result properties */
    content_result.content_res_props = &ppvr_result_prop[0];
    ppvr_result_prop[0].integer_value =&signup_id;
    ppvr_result_prop[1].integer_value =&signup_row;

    sys_status = DBP_GetContent(&content_request, &content_result);

    if (sys_status == DP_API_STATUS_OK)
    {
        *(&xsignup_handle->id)  = signup_id;
        *(&xsignup_handle->row) = signup_row;
    }
    return SYSTEM_STATUS_TO_XSTATUS(sys_status);
}

XSTATUS LPSDP_GetXTVEventCridInfo(_in_ ULONG prog_id, _out_ CRID_INFO *crid_info)
{
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    ULONG           series_id = 0;
    ULONG           upid_exp_date = 0;
    NDS_TIME        nds_time        = {0}           ;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[4] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[4] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[4] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    /* Initialize the filter properties */
    ppvr_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property[0].property_value.integer_value = prog_id;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property[0];

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_CRID, content_request.content_req_prop.num_props);
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_CRID_EXP_DATE, content_request.content_req_prop.num_props);
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_SERIES_ID, content_request.content_req_prop.num_props);

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the result properties */
    content_result.content_res_props = &ppvr_result_prop[0];
    ppvr_result_prop[0].integer_value = &(crid_info->upid);
    ppvr_result_prop[1].integer_value = &upid_exp_date;
    ppvr_result_prop[2].integer_value = &series_id;

    /* Find the Program ID by providing Locator and Start time */
    sys_status = DBP_GetContent(&content_request, &content_result);

    if (content_result.num_of_results_filled == content_request.num_of_req_results)
    {
        crid_info->series_id = (USHORT)series_id;
        APIAnsiTimeTypeToNdsTime(&upid_exp_date, &nds_time);
        crid_info->upid_exp_date = nds_time.mjd;
        sys_status = DP_API_STATUS_OK;
    }

    return SYSTEM_STATUS_TO_XSTATUS(sys_status);
}

XSTATUS LPSDP_GetSeriesID(const ULONG prog_id, _out_ XULONG *series_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_SERIES_ID;

    xstatus = LPS_API_DPGetCacheProperty(prog_id,
                                         (ULONG *)&pvr_prop_list,
                                         (ULONG *)series_id,
                                         1);
    if(XSTATUS_OK == xstatus)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_GetSeriesID: ",
                 "xtv_prog_id[%u] series_id[%u]",
                 prog_id, *series_id));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPSDP_GetSeriesID",
                 "LPS_API_DPGetCacheProperty() failed, xstatus[%d], xtv_prog_id[%u]",
                 xstatus, prog_id));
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

/* Use Get the record status LPS_UTIL_GetXTVEventRecordStatusFromParams */
XSTATUS LPSXCTLGSER_GetXTVEventRecordStatus(_in_  XCATHANDLE catalog_handle,
                                            _in_  XPROGHANDLE program_handle,
                                            _out_ XTV_EVENT_RECORD_STATUS *record_status)
{

    XSTATUS             xstatus                          = XSTATUS_ERROR;
    XRECORD_BOOKING_STATUS    xrecord_booking_status     = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XBOOL       is_failed                                = XFALSE;
    XCONTENT_STATUS   content_status                     = E_XCONTENT_STATUS_ILLEGAL;
    XULONG temp_ulong_value = 0;

    if (record_status != NULL)
    {
        *record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_IS_FAILED,
               &is_failed);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                &temp_ulong_value);
        xrecord_booking_status = (XRECORD_BOOKING_STATUS)temp_ulong_value;

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
                E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
                &temp_ulong_value);
        content_status = (XCONTENT_STATUS)temp_ulong_value;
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

/* Get the remind status */
XSTATUS LPSXCTLGSER_GetXTVEventRemindStatus(_in_ ULONG prog_id,
                                            _out_ XTV_EVENT_REMIND_STATUS *remind_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG   temp_remind_status = 0;

    LPS_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventRemindStatus", "Entry"));
    if(remind_status != NULL)
    {
        xstatus = GetXTVEventStatus(prog_id, &temp_remind_status);
    }

    if(xstatus == XSTATUS_OK)
    {
        switch(temp_remind_status)
        {
            case E_XEVENT_STAT_REMIND:
                *remind_status = XTV_EVENT_REMIND_STATUS_REMIND;
                break;

            case E_XEVENT_STAT_REMINDED:
                *remind_status = XTV_EVENT_REMIND_STATUS_REMINDED;
                break;

            default:
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventRemindStatus",
                    "Unknown Type xevent_status = %d", temp_remind_status));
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

XSTATUS LPSXCTLGSER_SetOPPVIdentifier(_in_ ULONG prog_id,
                                      _in_ USHORT length,
                                      _in_ UBYTE *content_id)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPSXCTLGSER_SetOPPVIdentifier", "Entry"));

    /* Initialize the filter properties */
    filter_content_element.content_property = &ppvr_property[0];
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,
        EMD_PLANNER_PROP_PROGRAMID, prog_id, filter_content_element.num_of_properties);

    /* Initialize/Link the set properties values */
    update_content_element.content_property = &update_prop[0];
    DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_OPPV_OPCODE,
        content_id, length, update_content_element.num_of_properties);

    sstatus = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetOPPVIdentifier ",
        "sstatus[%u]",sstatus));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPSXCTLGSER_SetOPPVIdentifier ", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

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

/* PDL Changes - END */

/* */
XSTATUS LPSXCTLGSER_GetXTVEventGenere(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *genere)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG l_temp_value = 0;

    if (genere != NULL)
    {
        /* genere has to be a XUCHAR pointer becuase for E_XCATALOG_PROP_GENRE
        property XTV will be filling the data as XUCHAR*/
        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                            E_XCATALOG_PROP_GENRE,
                                            &l_temp_value);
        *genere = (XUCHAR)l_temp_value;
    }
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
        ULONG                   xtv_prog_id = 0;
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
                xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                    E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&xtv_prog_id);
                xstatus = LPSXCTLGSER_GetXTVPropEventStatus(xtv_prog_id, (uint32_t *)&xevent_status);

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
    ULONG l_booking_type = 0;

    xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                        E_XCATALOG_PROP_BOOKING_TYPE,
                                        &l_booking_type);
    *booking_type = (F_XBOOKING_TYPE)l_booking_type;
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
    LPSXCTLGSER_GetXTVEventBookingType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *booking_type)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;
        XBOOL               is_remind           = XFALSE                    ;
        XBOOL               is_record           = XFALSE                    ;
        XBOOL               is_manual           = XFALSE                    ;
        XULONG              xbooking_type       = F_XBOOKING_TYPE_UNDEF     ;
        XBOOL               is_download         = XFALSE                    ;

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
                        *booking_type = XTV_BOOKING_TYPE_XPUSH;
                    }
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

/* CAUTION !!!!!!!!!!!! : If you are trying to use this function for interacting with
    data provider, please use the LPSXCTLGSER_MakeXTVEventBookingType function. For usage, refer its callers */
XSTATUS LPSDP_SetXTVEventBookingType(ULONG program_id,_in_ XTV_BOOKING_TYPE booking_type)
{
    XSTATUS              xstatus = XSTATUS_OK;
    SYSTEM_STATUS        status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT  filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT  update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    update_content_element.content_property = &update_prop[0];
    filter_content_element.content_property = &filter_prop[0];
    DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
              program_id, filter_content_element.num_of_properties);

    xstatus |= LPSXCTLGSER_MakeXTVEventBookingType( program_id,
                                                    booking_type,
                                                    update_content_element.content_property,
                                                    &(update_content_element.num_of_properties));

    if(xstatus == XSTATUS_OK)
    {
        status = DBP_UpdateContent(&filter_content_element,&update_content_element,1);
        xstatus = SYSTEM_STATUS_TO_XSTATUS(status);
    }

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
    LPSXCTLGSER_GetXTVEventPlannerFlagsProperty(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG  *planner_flags)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR             ;

        xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                             E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags);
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
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_AddTranscodeEventToCatalog",
                ":Failed to Lock the catalog view"));
    }
    return xstatus;
}

/* Get transcode status */
XSTATUS LPSXCTLGSER_GetXTVEventTranscodeStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ LPS_TRANSCODE_STATE *booking_status)
{
    XBOOL   is_failed = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONTENT_STATUS content_status = E_XCONTENT_STATUS_ILLEGAL;
    XTRANSCODE_BOOKING_STATUS xtranscode_booking_status = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    MEDIA_SESSION_STATE msp_session_state = E_SESSION_STATE_UNDEF;
    XULONG          l_temp_value = 0;

    if (booking_status != NULL)
    {
        *booking_status = LPS_TRANSCODE_STATE_NONE;

        xstatus = GetXTVEventBooleanProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_IS_FAILED, &is_failed);

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, &l_temp_value);
        xtranscode_booking_status = (XTRANSCODE_BOOKING_STATUS)l_temp_value;

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,&l_temp_value);
        content_status = (XCONTENT_STATUS) l_temp_value;

        xstatus |= GetXTVEventNumberProperty(catalog_handle, program_handle,
            E_XCATALOG_PROP_MSP_SESSION_STATE,&l_temp_value);
        msp_session_state = (MEDIA_SESSION_STATE) l_temp_value;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventTranscodeStatus ",
        "xstatus = [%ld],s_failed[%d],xtranscode_booking_status[%d],content_status[%d] "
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
                    *booking_status = LPS_TRANSCODE_STATE_COMPLETED;
                }
                else if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    *booking_status = LPS_TRANSCODE_STATE_PARTIAL_TRANSCODED;
                }
            }
            else
            {
                switch(msp_session_state)
                {
                    case E_SESSION_STATE_QUEUED:
                    case E_SESSION_STATE_SCHEDULED:
                        *booking_status = LPS_TRANSCODE_STATE_BOOKED;
                        break;

                    case E_SESSION_STATE_ACTIVE:
                        *booking_status = LPS_TRANSCODE_STATE_IN_PROGRESS;
                        break;

                    case E_SESSION_STATE_SUSPENDED:
                        *booking_status = LPS_TRANSCODE_STATE_SUSPENDED;
                        break;

                    default:
                        break;
                }
            }
        }
        else
        {
            *booking_status = LPS_TRANSCODE_STATE_FAILED;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventTranscodeStatus ",
        "transcode_status = %d", *booking_status));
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

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventSourceProgramID",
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

#endif /* FEATURE_SYNC_AND_GO */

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

/* Sets the auto tune timer for the reminder */
STATUS
    LPSDP_SetXTVEventReminderInfo(ULONG program_id)
{
    XSTATUS             xstatus             = XSTATUS_ERROR ;
    XULONG              event_start_time    = 0             ;
    LONG                diff                = 0             ;
    ULONG               cur_time            = 0             ;
    AUTO_TUNE_OPTION    auto_tune_option    = REMIND        ;
    USHORT              event_index         = 0             ;
    XBOOL               is_auto_tune        = XFALSE        ;
    BOOLEAN             event_exists        = FALSE;
    ULONG               booking_type        = XTV_BOOKING_TYPE_UNKNOWN;
    NVRAM_GENERAL_SETTINGS  nvramData       = {0};
    STATUS              status              = ERROR;
    XULONG is_reminder_shown = 0;

#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_PPVR_SUPPORT) && defined (ENABLE_PPM_LOCAL_AGENT_EMD_SUPPORT)
	/* As reminder notification handling completely done by PPM, so this LPS function calls PPM function
     * to set the reminder information
     */
    return PPM_LA_REMINER_SetXTVEventReminderInfo(program_id);
#endif

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_SetXTVEventReminderInfo",
        ": Proghandle[%d] ", program_id));

    status = STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        auto_tune_option = (AUTO_TUNE_OPTION)nvramData.auto_tune_option;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_SetXTVEventReminderInfo",
        ": auto_tune_option[%d] ", auto_tune_option));

    if ((status != OK) || (auto_tune_option == AUTO_TUNE))
    {
        xstatus = XSTATUS_OK;
        is_auto_tune = XTRUE;
    }
    else
    {
        xstatus = LPSDP_GetXTVEventBookingType(program_id,&booking_type);
        is_auto_tune = (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)?XTRUE:XFALSE;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_SetXTVEventReminderInfo",
        ": is_auto_tune[%d] xstatus[%d], booking_type[%d]", is_auto_tune,xstatus,booking_type));
    /*
     * If user already reminded and changing booking type to auto tune,
     * then proceed for auto tune.
     */
    xstatus |= LPSDP_GetXTVEventReminderShownProp(program_id,&is_reminder_shown);
    if(is_reminder_shown)
    {
        xstatus = XSTATUS_OK;
        is_auto_tune = XTRUE;
    }
    if ((xstatus == XSTATUS_OK) && (is_auto_tune == XTRUE))
    {
        xstatus = LPSDP_GetXTVEventStartTime(program_id,&event_start_time);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_SetXTVEventReminderInfo",
            ": xstatus[%d]",xstatus));
        if(xstatus == XSTATUS_OK)
        {
            /*
             * CQ 664637:
             * Step 1. check if the event is already in auto tune program list.
             */
            event_exists = IsEventInAutoTuneList(program_id);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_SetXTVEventReminderInfo",
                ": event_exists[%d]",event_exists));

            /*
             * Step 2. Append in the auto tune list, ONLY if the event does not exist
             */
            if (event_exists == FALSE)
            {
                for (event_index = 0; event_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; event_index++)
                {
                    if (f_auto_tune_programs[event_index].valid_program == XFALSE)
                    {
                        f_auto_tune_programs[event_index].xtv_event_locator.loc.xtv_prog_id = program_id;
                        f_auto_tune_programs[event_index].valid_program = XTRUE;
                        LPS_UTIL_GetCurrentUTCTimeAsLong(&cur_time);
                        diff = (LONG)event_start_time - (LONG)cur_time ;
                        if (diff >= 0)
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                        "LPSDP_SetXTVEventReminderInfo",":diff[%d] timer started...",diff));
                            f_auto_tune_programs[event_index].timer.delay = diff;
                            f_auto_tune_programs[event_index].timer.timer_proc = AutoTuneTimerProc;
                            LPS_TIMEUTIL_SetTimer(&f_auto_tune_programs[event_index].timer);
                        }
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                            "LPSDP_SetXTVEventReminderInfo",
                                            ": auto_tune_slot occupied[%d]", event_index ));
                        break;
                    }
                }
             }
         }
    }

    return xstatus;
}

void LPSDP_ClearAutoTuneInformation(_in_ ULONG program_id)
{
    USHORT reminder_index;

    for(reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
    {
        if((f_auto_tune_programs[reminder_index].valid_program == XTRUE) &&
            (f_auto_tune_programs[reminder_index].xtv_event_locator.loc.xtv_prog_id == program_id))
        {
            f_auto_tune_programs[reminder_index].valid_program = XFALSE;

             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_ClearAutoTuneInformation",
                                        "auto_tune_slot cleared[%d] prog_id[%d]", reminder_index,program_id));
            break;
        }
    }
}

XSTATUS
    LPSXCTLGSER_GetXTVEventPPVData(_out_ LPS_BOOKING_PURCHASE_INFO *ppv_data)
    {
        ULONG       is_charged      = FALSE;
        ULONG       ippv            = FALSE;
        ULONG       oppv            = FALSE;
        ULONG       mppv            = FALSE;
        ULONG       ca_serv_data_len= 0;
        ULONG       account_slot_id  = 0;
        UBYTE       ca_serv_data[CA_SERV_DATA_LENGTH] = {0};
        SYSTEM_STATUS               sstatus = DP_API_STATUS_NOT_OK;
        DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
        DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
        DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
        DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
        EMD_PLANNER_PROP            pvr_prop_list[] =   {
                                                            EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
                                                            EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV,
                                                            EMD_PLANNER_PROP_CONTENT_DRM_IS_MPPV,
                                                            EMD_PLANNER_PROP_EXPIRATION_TIME,
                                                            EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE,
                                                            EMD_PLANNER_PROP_PURCHASE_TAG,
                                                            EMD_PLANNER_PROP_IS_CA_VIEWED,
                                                            EMD_PLANNER_PROP_CA_SERV_DATA_LENGTH,
                                                            EMD_PLANNER_PROP_CA_SERV_DATA,
                                                            EMD_PLANNER_PROP_PRICE,
                                                        };

        if (ppv_data != NULL)
        {
            /* Initialize the request properties */
            content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

            /* Initialize the filter properties */
            ppvr_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
            ppvr_property[0].property_value.integer_value = ppv_data->xtv_event_locator.loc.xtv_prog_id;
            content_request.filter_content.num_of_properties = 1;
            content_request.filter_content.content_property = &ppvr_property[0];

            /* Assign properties memory */
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &ippv, content_request.content_req_prop.num_props);
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &oppv, content_request.content_req_prop.num_props);
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &mppv, content_request.content_req_prop.num_props);
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &(ppv_data->purchase_id_data.expiration_date),
                content_request.content_req_prop.num_props);
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &(ppv_data->final_expiration_date),
                content_request.content_req_prop.num_props);
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, (ULONG*)&(ppv_data->purchase_slot_number),
                content_request.content_req_prop.num_props);
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &is_charged, content_request.content_req_prop.num_props);
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &ca_serv_data_len, content_request.content_req_prop.num_props);
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop, &ca_serv_data, sizeof(ca_serv_data), content_request.content_req_prop.num_props);
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop, &(ppv_data->price_array), sizeof(ppv_data->price_array), content_request.content_req_prop.num_props);

            content_result.content_res_props = &ppvr_result_prop[0];
            content_request.num_of_req_results = 1; /* one record */

            sstatus = DBP_GetContent(&content_request, &content_result);

            if (SYSTEM_STATUS_IS_OK(sstatus) && (content_result.num_of_results_filled > 0))
            {
                GetXTVEventPPVType(&(ppv_data->ppv_type), ippv, oppv, mppv);
            }
            else
            {
                sstatus = DP_API_STATUS_NOT_OK;
            }
        }

        /*ULive00757165: Engine should not return the purchase data if EPG doesn't set these data*/
        if(SYSTEM_STATUS_IS_OK(sstatus) && (ppv_data->ppv_type != PPV_TYPE_UNKNOWN))
        {
            if (ppvr_result_prop[8].priv_value.size > 0)
            {
                GetXTVEventCaServiceData(&ca_serv_data[0], (ULONG *)&account_slot_id,
                                         &((ppv_data->purchase_id_extra_data).ca_service_id));
            }

            ppv_data->purchase_id_data.viewed = (is_charged == TRUE) ? TRUE : FALSE;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_GetXTVEventPPVData",
                       "is_charged[%d] ippv[%d] oppv[%d] mppv[%d] ex_d[%d] fed[%d] slot[%d] price[%s]",
                       is_charged, ippv, oppv, mppv, ppv_data->purchase_id_data.expiration_date,
                       ppv_data->final_expiration_date, ppv_data->purchase_slot_number,ppv_data->price_array));
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
        }

        return SYSTEM_STATUS_TO_XSTATUS(sstatus);
    }

XSTATUS  LPSXCTLGSER_GetXTVPropEventStatus(_in_ ULONG prog_id, _out_ uint32_t *property_value)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG l_property_value = 0;

    xstatus = GetXTVEventStatus(prog_id, &l_property_value);
    *property_value = (uint32_t)l_property_value;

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
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXCTLGSER_GetApproxFreeDiskSize: ",
                    "Failed to Lock the catalog view"));
            }
        }
        return xstatus;
    }

/* To get the item specific data from private catalog memory */
XSTATUS
    LPSXCTLGSER_GetXTVEventPrivateData(_in_ LOCATOR *xtv_locator, _in_ XTV_PRIVATE_DATA_ITEM_ID id,
        _out_ UBYTE *catalog_data, _out_ USHORT *length)
    {
        XSTATUS                     xstatus                         = XSTATUS_ERROR;
        USHORT                      item_offset                     = 0;
        USHORT                      item_size                       = 0;
        SYSTEM_STATUS               status                          = DP_API_STATUS_NOT_OK;
        ULONG                       offset                          = 0;
        UBYTE                       filter_stmt[BOOK_SQL_STR_LEN]   = {0};
        DBP_CONTENT_REQUEST         content_request                 = INITIALIZE_DBP_CONTENT_REQUEST;
        DBP_CONTENT_RESULT          content_result                  = INITIALIZE_DBP_CONTENT_RESULT;
        EMD_PLANNER_PROP            pvr_prop_id[1]                  = INITIALIZE_EMD_PLANNER_PROP;
        DBP_CONTENT_PROPERTY        ppvr_property[1]                = {INITIALIZE_DBP_CONTENT_PROPERTY};
        DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1]             = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
        DBP_CONTENT_ELEMENT         filter_content_element          = INITIALIZE_DBP_CONTENT_ELEMENT;
        XTV_PRIVATE_DATA_ITEM_DESC  *private_data_item_desc         = NULL;
        UBYTE                       catalog_buffer[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] ={0};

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
                    /* Initialize the request properties */
                    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];
                    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                        EMD_PLANNER_PROP_EPG_PRIVATE_DATA, content_request.content_req_prop.num_props);

                    /* Initialize the filter properties */
                    filter_content_element.content_property = &ppvr_property[0];
                    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,
                        EMD_PLANNER_PROP_PROGRAMID, xtv_locator->loc.xtv_prog_id,
                        filter_content_element.num_of_properties);
                    DBP_FormatContentQuery(&filter_content_element,
                                                    &filter_stmt[0]);
                    content_request.filter_str = &filter_stmt[0];

                    /* Sort as NONE and Index to begin with as Zero. */
                    content_request.num_of_req_results = 1;

                    /* Initialize the result properties */
                    content_result.content_res_props = &ppvr_result_prop[0];
                    DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                        catalog_buffer, XCATALOG_EPG_PRIVATE_DATA_MAX_LEN, offset);

                    /* Find the Program ID by providing Locator and Start time */
                    status = DBP_GetContent(&content_request, &content_result);
                    xstatus = SYSTEM_STATUS_TO_XSTATUS(status);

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

/* CAUTION!!! Use only for first time insertion of an event.
    To make the item specific data from private catalog memory.
    To update EPG INFO BITS of an existing program ID, use the fn.,
    LPSXCTLGSER_SetXTVEventPrivateData */
XSTATUS LPSXCTLGSER_MakeXTVEventPrivateData(_in_ XTV_PRIVATE_DATA_ITEM_ID id,
    _in_ UBYTE *catalog_data, _out_ UBYTE *catalog_buffer, _out_ DBP_CONTENT_ELEMENT *update_content_element)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT  item_size = 0;
    USHORT  item_offset = 0;
    XTV_PRIVATE_DATA_ITEM_DESC  *private_data_item_desc = NULL;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventPrivateData",
        " ID[%d]", id));

    item_offset = getXTVPrivateDataItemDesc(id, &private_data_item_desc);

    if(NULL != private_data_item_desc)
    {
        item_size = private_data_item_desc->item_size;

        if(item_size != 0)
        {
            if((item_offset + item_size) <= XCATALOG_EPG_PRIVATE_DATA_MAX_LEN)
            {
                /* copy the respective item data into catalog buffer.
                    Since EPG INFO BITS can be updated different data
                    corresponds to different ID, put the data of each
                    IDs in the corresponding place only */
                memcpy((catalog_buffer+item_offset),
                        catalog_data,
                        item_size);

                DBP_UPDATE_PRIV_CONTENT_PROP(update_content_element->content_property,
                    EMD_PLANNER_PROP_EPG_PRIVATE_DATA, catalog_buffer,
                    XCATALOG_EPG_PRIVATE_DATA_MAX_LEN, (update_content_element->num_of_properties));
                xstatus = XSTATUS_OK;
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,"LPSXCTLGSER_SetXTVEventPrivateData ",
                    "Private data Item description size is exceed with xtv private catalog max size"));
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventPrivateData ",
        "@ return status[%d]", xstatus));
    return xstatus;
}

/* To set store the item specific data from private catalog memory */
XSTATUS LPSXCTLGSER_SetXTVEventPrivateData( _in_ LOCATOR *xtv_locator, _in_ XTV_PRIVATE_DATA_ITEM_ID id,
    _in_ UBYTE *catalog_data)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT  item_size = 0;
    USHORT  item_offset = 0;
    USHORT  tot_offset = 0;
    UBYTE   catalog_buffer[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] = {0};
    XTV_PRIVATE_DATA_ITEM_DESC  *private_data_item_desc = NULL;

    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    ULONG               offset = 0;
    ULONG               prop_index = 0;
    UBYTE               filter_stmt[BOOK_SQL_STR_LEN] = {0};
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id[1] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT         update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY        update_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventPrivateData",
        " loc[%x] ID[%d]", xtv_locator->loc.xtv_prog_id, id));

    item_offset = getXTVPrivateDataItemDesc(id, &private_data_item_desc);

    if(NULL != private_data_item_desc)
    {
        item_size = private_data_item_desc ->item_size;

        if(item_size != 0)
        {
            if(xtv_locator->loc.xtv_prog_id == f_event_private_data_cache.program_id)
            {
                /* Get data from stored cache(f_event_private_data_cache) */
                memcpy(catalog_buffer, f_event_private_data_cache.catalog_data, XCATALOG_EPG_PRIVATE_DATA_MAX_LEN);
                xstatus = XSTATUS_OK;
            }
            else
            {
                /* Initialize the request properties */
                content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];
                DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                    EMD_PLANNER_PROP_EPG_PRIVATE_DATA, content_request.content_req_prop.num_props);

                /* Initialize the filter properties */
                filter_content_element.content_property = &ppvr_property[0];
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,
                    EMD_PLANNER_PROP_PROGRAMID, xtv_locator->loc.xtv_prog_id,
                    filter_content_element.num_of_properties);
                DBP_FormatContentQuery(&filter_content_element,
                                                &filter_stmt[0]);
                content_request.filter_str = &filter_stmt[0];

                /* Sort as NONE and Index to begin with as Zero. */
                content_request.num_of_req_results = 1;

                /* Initialize the result properties */
                content_result.content_res_props = &ppvr_result_prop[0];
                DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                    catalog_buffer, XCATALOG_EPG_PRIVATE_DATA_MAX_LEN, offset);

                /* Find the Program ID by providing Locator and Start time */
                status = DBP_GetContent(&content_request, &content_result);
                xstatus = SYSTEM_STATUS_TO_XSTATUS(status);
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

                    DBP_UPDATE_PRIV_CONTENT_PROP(update_prop,
                        EMD_PLANNER_PROP_EPG_PRIVATE_DATA, catalog_buffer,
                        XCATALOG_EPG_PRIVATE_DATA_MAX_LEN, prop_index);

                    /* Link the properties */
                    update_content_element.content_property = &update_prop[0];
                    update_content_element.num_of_properties = prop_index;

                    /* Update the content with the list of properties */
                    status = DBP_UpdateContent(&filter_content_element,
                                                     &update_content_element, 1);
                    xstatus = SYSTEM_STATUS_TO_XSTATUS(status);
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
    LPSXCTLGSER_GetXTVEventDownloadStatus(_in_ XCATHANDLE                    catalog_handle,
                                    _in_  XPROGHANDLE                    program_handle,
                                    _out_ XDOWNLOAD_BOOKING_STATUS*     download_status )
    {
        XSTATUS  xstatus = XSTATUS_ERROR;
        XULONG l_download_status = 0;

            if(download_status != NULL)
            {
                xstatus = GetXTVEventNumberProperty(catalog_handle, program_handle,
                                                    E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                                    &l_download_status);
                *download_status = (XDOWNLOAD_BOOKING_STATUS)l_download_status;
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

void LPSXCTLGSER_ClearReminderListToNotify(void)
{
#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_PPVR_SUPPORT) && defined (ENABLE_PPM_LOCAL_AGENT_EMD_SUPPORT)
	/* As reminder notification handling completely done by PPM, the existing LPS API calls PPM function
     * to reset the reminder notifiaction list in PPM
     */
    PPM_LA_REMINDER_ClearReminderListToNotify();
    return;
#endif


    f_rem_list_created = FALSE;

    /* Reset engine reminder list */
    fReminded               = FALSE;
    fPendingReminders       = 0;
    fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
    memset(&f_remind_notify_programs, 0, sizeof(XTV_EVENT_REMIND_NOTIFY_INFO)*MAX_ALLOWED_REMINDERS);
}

XSTATUS LPSXCTLGSER_UpdateReminders( void )
{
    XSTATUS     xstatus                 = XSTATUS_ERROR;
    NDS_TIME    nds_current_time = {0};
    NDS_TIME    nds_start_time = {0};
    ULONG       event_start_time        = 0;
    LONG        reminder_notify_time    = 0;
    LONG        diff_in_sec = 0;
    LONG        prev_diff_in_sec        = TIME_DIFF_MAX;
    ULONG       isaccepted              = FALSE;
    USHORT      remindex                = 0;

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
                    xstatus = LPSDP_GetXTVEventReminderShownProp(
                                    f_remind_notify_programs[remindex].program_id,
                                                                        &isaccepted);

                    if ((xstatus == XSTATUS_OK) && (isaccepted != TRUE))
                    {
                    LPS_UTIL_GetUtcNdsCurrentTime(&nds_current_time);
                    xstatus = LPSDP_GetXTVEventStartTime(
                                    f_remind_notify_programs[remindex].program_id,
                                                                    &event_start_time);

                    APIAnsiTimeTypeToNdsTime( &event_start_time, &nds_start_time);
                    APIAddSecondsToNdsTime(&nds_start_time, -reminder_notify_time);

                    diff_in_sec = LPS_TIMEUTIL_Diff(nds_current_time, nds_start_time);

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

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_UpdateReminders ",
            "fnextslotno[%d] fReminded[%d] fPendingReminders[%d] xstatus[%d]",
            fNextRemEventSlotNumber, fReminded, fPendingReminders, xstatus));



    return xstatus;
}

XSTATUS LPSXCTLGSER_NotifyReminders( void )
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LPS_NOTIFY_REMINDER_PAYLOAD payload = {{0}};

    if ((fReminded == FALSE) && (fPendingReminders > 0) && (fNextRemEventSlotNumber != INVALID_SLOT_NUMBER))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_NotifyReminders",
                            ": Before notification evID[%d] XTV REMINDER NOTIFY TYPE = %d",
                            f_remind_notify_programs[fNextRemEventSlotNumber].program_id,
                            XTV_REMINDER_NOTIFY_TYPE_REMIND));
        LPSDP_SetXTVEventReminderInfo(f_remind_notify_programs[fNextRemEventSlotNumber].program_id);
        payload.reminder_type = XTV_REMINDER_NOTIFY_TYPE_REMIND;
        payload.xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        payload.xtv_locator.loc.xtv_prog_id = f_remind_notify_programs[fNextRemEventSlotNumber].program_id;
        NotifyReminderToApplication(&payload);
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}

void LPSDP_ClearReminderInformation(ULONG program_id)
{
    USHORT rem_index;

    for (rem_index = 0; rem_index < MAX_ALLOWED_REMINDERS; ++rem_index)
    {
        if ( (f_remind_notify_programs[rem_index].valid_program == TRUE) &&
                (program_id == f_remind_notify_programs[rem_index].program_id))
        {
            /*
            * This should be reset only when a valid program is removed from the reminder list.
            */
            fReminded = FALSE;
            f_remind_notify_programs[rem_index].valid_program = FALSE;
            f_remind_notify_programs[rem_index].program_id = 0;
            --fPendingReminders;
            break;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_ClearReminderInformation()",
            " xtvprogid[%d] index[%d] valid[%d] fPendingReminders[%d] fReminded[%d]",
                    program_id, rem_index, f_remind_notify_programs[rem_index].valid_program,
                                                                fPendingReminders, fReminded));
}


XSTATUS LPSXCTLGSER_CheckForReminderNotification(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_in_ LOCATOR *loc)
{
    XSTATUS                 xstatus                 = XSTATUS_ERROR ;
    XULONG                  start_time              = 0             ;
    NDS_TIME                current_time            = {0}           ;
    NDS_TIME                event_time              = {0}           ;
    LONG                    diff_in_sec             = 0             ;
    LONG                    reminder_notify_time    = 0             ;
    DBP_NOTIFY_PL        notification_payload    = {0}           ;

    xstatus = APIGetUtcNdsCurrentTime(&current_time);
    xstatus |= LPSDP_GetXTVEventStartTime(loc->loc.xtv_prog_id,&start_time);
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

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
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
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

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

#ifdef FEATURE_USB_XTVLITE
void
    LPSXCTLGSER_HandleSynchronization(_in_ XPROGRAM_ID p_prog_id, _in_ XPROGRAM_ID x_prog_id)
    {
        USHORT      reminder_index;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_HandleSynchronization",
            " : p_prog_id[%u] x_prog_id[%u]", p_prog_id, x_prog_id));

#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_PPVR_SUPPORT) && defined (ENABLE_PPM_LOCAL_AGENT_EMD_SUPPORT)
	/* As reminder notification handling completely done by PPM, so LPS function internally calls PPM function
     * to handle DVRlite synchronization cases.
     */
    PPM_LA_REMINDER_HandleSynchronization(p_prog_id, x_prog_id);
    return;
#endif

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
#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_PPVR_SUPPORT) && defined (ENABLE_PPM_LOCAL_AGENT_EMD_SUPPORT)
	/* As reminder notification handling completely done by PPM, so LPS function internally calls PPM function
     * to resend the reminder notifiactions.
     */
    PPM_LA_REMINDER_ResendReminderNotification();
    return;
#endif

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
XSTATUS LPSXCTLGSER_PopulateXTVEventIdentifierData(_in_ XCATALOG_PROP property_name,
        _in_ LOCATOR* locator, _out_ XDATA *identifier_data)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT content_len = 0;

    if (OK == LPS_API_UTIL_GetContentReference(locator, identifier_data->data,EPGE_MAX_LOCATOR_URI_LENGTH))
    {
        APIStrLen(identifier_data->data, &content_len);
        /*APIStrLen will return length including null hence subracting 1*/
        identifier_data->length = content_len -1;
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}
#endif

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
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XSTATUS_ERROR;/* Not Supported */

    return xstatus;
}

XSTATUS LPSXCTLGSER_GetContentOffsetInfo(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle,
                        _out_ XCDATA *offset_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XSTATUS_ERROR;/* Not Supported */

    return xstatus;
}

/****************************Static Functions *************************************/

static void
    GetXTVEventPPVType(_out_ PPV_TYPE *ppv_type, BOOLEAN ippv, BOOLEAN oppv,BOOLEAN mppv)
    {
        if((ippv == TRUE) && (mppv == TRUE))
        {
            *ppv_type = PPV_TYPE_MIPPV;
        }
        else if((oppv == TRUE) && (mppv == TRUE))
        {
            *ppv_type = PPV_TYPE_MOPPV;
        }
        else if(oppv == TRUE)
        {
            *ppv_type = PPV_TYPE_OPPV;
        }
        else if(ippv == TRUE)
        {
            *ppv_type = PPV_TYPE_IPPV;
        }
        else
        {
            *ppv_type = PPV_TYPE_UNKNOWN;
        }
    }


/* Gets the CA Service Descriptor through the PSC Ca Service Data */
static void
    GetXTVEventCaServiceData(_in_ UBYTE *ca_service_data, _out_ ULONG *account_slot_id, _out_ ULONG *ca_service_id)
    {
#ifndef CPU_BIG_ENDIAN
        /* ca service descriptor : ca slot number */
        *account_slot_id = (ULONG)( ((ca_service_data[2] & 0x00FF) << 8) |
                                   (ca_service_data[3] & 0x00FF) );

        /* ca service descriptor : ca service id */
        *ca_service_id = (ULONG)(  ( (ca_service_data[4] & 0x000000FFUL) << 24) |
                                   ( (ca_service_data[5] & 0x000000FFUL) << 16) |
                                   ( (ca_service_data[6] & 0x000000FFUL) << 8)  |
                                     (ca_service_data[7] & 0x000000FFUL) );
#else
        *account_slot_id = (XULONG)(*((XUSHORT *)(ca_service_data + 2)));
        *ca_service_id = *((XULONG *)(ca_service_data + 4));
#endif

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

    LPS_NOTIFY_REMINDER_PAYLOAD payload = {{0}};

    LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
    for(reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
    {
        if(f_auto_tune_programs[reminder_index].valid_program == XTRUE)
        {
            xstatus |= LPSDP_GetXTVEventStartTime(
                            (f_auto_tune_programs[reminder_index].xtv_event_locator).loc.xtv_prog_id,
                                                                                    &event_start_time);
            if((current_time >= event_start_time) && (xstatus == XSTATUS_OK))
            {
                f_auto_tune_programs[reminder_index].valid_program = XFALSE;
                LPS_TIMEUTIL_ClearTimer(&f_auto_tune_programs[reminder_index].timer);
                payload.reminder_type = XTV_REMINDER_NOTIFY_TYPE_TUNE;
                payload.xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                payload.xtv_locator.loc.xtv_prog_id = (f_auto_tune_programs[reminder_index].xtv_event_locator).loc.xtv_prog_id;
                NotifyReminderToApplication(&payload);
           }
        }
    }
    return xstatus;
}

/* XTV Catalog Handler */
static STATUS HandleXTVNotifications(_in_ void* payload, _in_ BOOLEAN is_propagate)
{
    STATUS  status = OK;
    XSTATUS xstatus = XSTATUS_OK;
    LOCATOR loc = {0};
    XULONG  extra_data = 0;
    XULONG  pl_extra_data = 0;
    ULONG   is_saved_from_rb = FALSE;
    ULONG   is_epg_prop_updated = TRUE;
    LONG    deleted_event_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XPROGRAM_ID deleted_event_prog_id = XPROGRAM_ID_ILLEGAL;
    XTV_BOOKING_TYPE    booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    LPS_XTV_NOTIFY_PARAMS *lps_xtv_payload = (LPS_XTV_NOTIFY_PARAMS *)payload;
    DBP_NOTIFY_PL    *pl = &(lps_xtv_payload->payload.pl);
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    ULONG           offset = 0;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id[2] = {0};
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[2] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    if(pl != NULL)
    {
        loc.loc_type        = LOCATOR_TYPE_XTV_EVENT;
        loc.loc.xtv_prog_id = pl->identifier;
        extra_data          = pl->result.unsigned_val;
        pl_extra_data       = lps_xtv_payload->extra_data[0];
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
            " pl->reason %lu", pl->reason));

        if(pl->reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED)
        {
            if((pl->result).unsigned_val == XTRUE)
            {
                if(pl->db_type != PVRDB_DB_TYPE_TRANSCODE)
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
                        booking_type = deleted_event_booking_type;
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                            " E_XCATALOG_NOTIFY_PROGRAM_DELETED  %d ", loc.loc.xtv_prog_id));


                        LPSEVENT_NotifyLPSProgramEvents(&loc, pl->reason, pl_extra_data, booking_type, is_propagate);
                    }
                    else
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                            " Got the E_XCATALOG_NOTIFY_PROGRAM_DELETED notification, but not notifing to EPG. "
                            "As EPG is not interseted in RB delete notification "));
                    }
                }
                else
                {
                    /*For type transcode, no need to fetch last delete info. Set booking type as XTV_BOOKING_TYPE_TRANSCODE.*/
                    booking_type = XTV_BOOKING_TYPE_TRANSCODE;
                    LPSEVENT_NotifyLPSProgramEvents(&loc, pl->reason, pl_extra_data, booking_type, is_propagate);
                }
            }
        }/* end pl->reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED */
#ifdef E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED
        else if (pl->reason == E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED)
        {
             xstatus = LPS_API_GetXTVEventBookingType(&loc, (XTV_BOOKING_TYPE *)&booking_type);
             if(xstatus == XSTATUS_OK)
             {
                if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                   (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
                   (booking_type == XTV_BOOKING_TYPE_SERIES))
                {
                    LPSEVENT_NotifyLPSProgramEvents(&loc, pl->reason, pl_extra_data, booking_type, is_propagate);
                }
             }
        }/* end xpayload->reason == E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED */
#endif
        else if(pl->reason == E_XCATALOG_NOTIFY_PROGRAM_ADDED)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                " CATALOG NOTIFY PROG ADDED WITH LOCATOR  %d ", loc.loc.xtv_prog_id));

            if(xstatus == XSTATUS_OK)
            {
                xstatus = UpdateOPPVIdentifier(loc.loc.xtv_prog_id);

                /*
                 * CQ636515 - Check if Event properties are updated
                 * if Event properties are not updated then update the properties
                 */
                pvr_prop_id[0] = EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED;
                if (OK == LPS_API_DPGetCacheProperty(loc.loc.xtv_prog_id,
                                                    (ULONG *)&pvr_prop_id[0],
                                                    (ULONG *)&is_epg_prop_updated,
                                                    1))
                {
                    if (FALSE == is_epg_prop_updated)
                        LPS_API_DPSetXTVEventEPGProps(loc.loc.xtv_prog_id);
                }

                xstatus = LPS_API_GetXTVEventBookingType(&loc, (XTV_BOOKING_TYPE *)&booking_type);

                if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                    (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
                    (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
                {
                    LPSDP_CheckForReminderNotification(loc.loc.xtv_prog_id, &loc);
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
#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (FEATURE_UPDATE_RB_INSTANCE_ID_IN_PLANNER_DB)
                if (xstatus == XSTATUS_OK)
                {
                    /* Post Event Booked notification to PVR task to initiate image downloading */
                    PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_BOOKED_PROGRAM, (void *)&loc.loc.xtv_prog_id,
                        sizeof(loc.loc.xtv_prog_id));
                }
#endif

                /* TODO : PPVR_NEXT_SPRINT */
                /* TODO : Grace Period */
            }

            LPSEVENT_NotifyLPSProgramEvents(&loc, pl->reason, pl_extra_data, booking_type, is_propagate);
        } /* end pl->reason == E_XCATALOG_NOTIFY_PROGRAM_ADDED */
        else if(pl->reason == E_XCATALOG_NOTIFY_PROGRAM_UPDATED)
        {
            /*
             * On notifying Purchase status, Viasat EPG is hanged on PPD purchase pb
             * Since its intermittent to reproduce, temp notify to linear FED enabled project
             */
            if ((E_XCATALOG_PROP_PURCHASE_PACKETS == pl->result.unsigned_val) &&
                (OK == CLIENT_GetLinearEventsExpiryDateTypesSupported(&extra_data)))
            {
                LPSEVENT_NotifyLPSProgramEvents(&loc, pl->reason, pl_extra_data, E_XCATALOG_PROP_PURCHASE_PACKETS, is_propagate);
            }
            else if ((pl->result.unsigned_val == E_XCATALOG_PROP_SAVE_FROM_RB) ||
                     (pl->result.unsigned_val == E_XCATALOG_PROP_BOOKING_TYPE) )
            {
                /* Initialize the request properties */
                content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;
                DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                    EMD_PLANNER_PROP_SAVE_FROM_RB, content_request.content_req_prop.num_props);

                DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                    EMD_PLANNER_PROP_BOOKING_TYPE, content_request.content_req_prop.num_props);

                /* Initialize the filter properties */
                DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
                    loc.loc.xtv_prog_id, content_request.filter_content.num_of_properties);
                content_request.filter_content.content_property = &ppvr_property[0];

                /* Sort as NONE and Index to begin with as Zero. */
                content_request.num_of_req_results = 1;

                /* Initialize the result properties */
                content_result.content_res_props = &ppvr_result_prop[0];

                DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                    &is_saved_from_rb, offset);

                DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                    &booking_type, offset);

                /* Find the Program ID by providing Locator and Start time */
                sys_status = DBP_GetContent(&content_request, &content_result);
                xstatus = SYSTEM_STATUS_TO_XSTATUS(sys_status);
                if(xstatus == XSTATUS_OK)
                {
                    if(pl->result.unsigned_val == E_XCATALOG_PROP_SAVE_FROM_RB)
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
                    else if( (booking_type & DBP_BOOKING_TYPE_SERIES) == DBP_BOOKING_TYPE_SERIES )
                    {
                        LPSEVENT_NotifyLPSProgramEvents(&loc, pl->reason, pl_extra_data, XTV_BOOKING_TYPE_SERIES, is_propagate);
                    }
                    else
                    {
                        // Nothing to be done.
                    }
                }
            }
            else if ( (pl->result.unsigned_val == E_XCATALOG_PROP_KEEP) ||
                (pl->result.unsigned_val == E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS) ||
                (pl->result.unsigned_val == E_XCATALOG_PROP_IS_BEING_TRANSFERRED) ||
                (pl->result.unsigned_val == E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT) ||
#ifdef FEATURE_REMOTEDIAG_PANORAMA
                 /* client notification for Real duration update
                    from XTV is required for Panorama feature
                    to handle event logging for RB scenarios     */
                (xpayload->result.unsigned_val == E_XCATALOG_PROP_DURATION_REAL) ||
#endif
                (pl->result.unsigned_val == E_XCATALOG_PROP_IS_FAILED) )
            {
                LPSEVENT_NotifyLPSProgramEvents(&loc, pl->reason, pl_extra_data, pl->result.unsigned_val,
                    is_propagate);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                    " Got the E_XCATALOG_NOTIFY_PROGRAM_UPDATED notification, notifing to application "));
            }
        }/* end pl->reason == E_XCATALOG_NOTIFY_PROGRAM_UPDATED */
        else if ((E_XCATALOG_NOTIFY_PROGRAM_RECORD_START == pl->reason)
            || (E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP == pl->reason)
            || (E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL == pl->reason))
        {
            handleXTVEventRecordNotification(&loc, pl->reason, extra_data, is_propagate);
        }
        else if (E_XCATALOG_NOTIFY_PROGRAM_REMINDER == pl->reason)
        {
            handleXTVReminderNotification(&loc);
        }
        else if (E_XPUSH_NOTIFY_SIGNUP_UPDATED == pl->reason)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleXTVNotifications",
                            " Got the E_XPUSH_NOTIFY_SIGNUP_UPDATED for notifing group deletion to application "));
            memcpy(&loc, (LOCATOR *)(pl->result.unsigned_val), sizeof(LOCATOR));
            LPSEVENT_NotifyLPSProgramEvents(&loc,  pl->reason, pl_extra_data, booking_type, is_propagate);
        }
    }

    return status;
}

/* XTV Event record notification handler */
static void handleXTVEventRecordNotification(LOCATOR *loc, XULONG notification_reason,
    XULONG extra_data, BOOLEAN is_propagate)
{
    BOOLEAN is_push_srv = FALSE;
    ULONG booking_type = DBP_BOOKING_TYPE_UNDEF;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR push_loc = {0};
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_BOOKING_TYPE;
#ifdef PPVR_SERIES_SUPPORTED
    EMD_PLANNER_PROP pvr_series_prop_list[2] = {EMD_PLANNER_PROP_SIGNUP_HDL_ID,EMD_PLANNER_PROP_EVENT_START_TIME};
    ULONG            pvr_series_prop_val[2] = {0,0};
#endif

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "handleXTVEventRecordNotification", "Entry"));

    if ((DBP_INVALID_PROGRAM_ID != loc->loc.xtv_prog_id))
    {
        xstatus = LPS_API_DPGetCacheProperty(loc->loc.xtv_prog_id,
                    (ULONG *)&pvr_prop_list, (ULONG *)&booking_type, 1);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification :",
        "Notification Reason [%d]" "Booking Type [%d] ", notification_reason, booking_type));

/* TODO : FEATURE_RICH_METADATA_STORAGE_IN_DISK refer handleXTVEventRecordNotification */

    if((XSTATUS_OK == xstatus)&&
        ((booking_type & DBP_BOOKING_TYPE_PUSH) == DBP_BOOKING_TYPE_PUSH) &&
        ((booking_type & DBP_BOOKING_TYPE_RECURRING) == DBP_BOOKING_TYPE_RECURRING))
    {
        is_push_srv = TRUE;
    }

    /* ULive01144730 : OPPV identifier has to be set again with XTV inorder to make sure
       that XTV has the updated OPPV content identifier */
    xstatus = UpdateOPPVIdentifier(loc->loc.xtv_prog_id);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification: ",
        "UpdateOPPVIdentifier xstatus[%d]", xstatus));

    /* TODO : PPVR_NEXT_SPRINT */
    /* TODO : YTI MULTI_OFFER refer handleXTVEventRecordNotification */

    if ((notification_reason == E_XCATALOG_NOTIFY_PROGRAM_RECORD_START)&& (is_push_srv == TRUE))
    {
        push_loc.loc.xtv_prog_id = loc->loc.xtv_prog_id ;
        SetDefaultExpirationDateForPush(&push_loc);
    }
    LPSEVENT_NotifyLPSRecordEvents(loc, notification_reason, extra_data,
        is_propagate, is_push_srv);

#ifdef PPVR_SERIES_SUPPORTED
     if(E_XCATALOG_NOTIFY_PROGRAM_RECORD_START == notification_reason
        && (XSTATUS_OK == xstatus)
        && (DBP_BOOKING_TYPE_SERIES == (booking_type & DBP_BOOKING_TYPE_SERIES)))
     {
         /*Update the corresponding series 'episode start time' with this events
          *episode start time. requirement can be seen at US:119062 (ref api)*/

         xstatus = LPS_API_DPGetCacheProperty(loc->loc.xtv_prog_id,
                     (ULONG *)pvr_series_prop_list, (ULONG *)pvr_series_prop_val, 2);

         if(XSTATUS_OK == xstatus)
         {
            xstatus = LPS_API_XSignupSetPropNumber((XSIGNUP_ID)pvr_series_prop_val[0],
                XTV_COLLECTION_TYPE_SERIES, XTV_PROP_EPISODE_START_TIME, pvr_series_prop_val[1]);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "handleXTVEventRecordNotification :",
                "Updated signup [%d] with episode start time [%d]. status [%d]", pvr_series_prop_val[0], pvr_series_prop_val[1],xstatus));
         }
     }
#endif
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"handleXTVEventRecordNotification", "Exit"));
}

/* set the default expiry date if it is not already set */
static void SetDefaultExpirationDateForPush(_in_ LOCATOR *xtv_locator)
{
#define LPSDP_DEFAULT_EXP_DATE_PUSH_PROP_COUNT     (5)
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_ppv = FALSE;
    ULONG entitlement_duration = 0;
    ULONG result_list[LPSDP_DEFAULT_EXP_DATE_PUSH_PROP_COUNT] = {0};
    ULONG content_bit = 0;
    ULONG expiration_time = 0;
    ULONG start_time = 0;
    ULONG duration = 0;
    EMD_PLANNER_PROP set_prop = {EMD_PLANNER_PROP_MED};

    EMD_PLANNER_PROP pvr_prop_list[] =      {
                                                EMD_PLANNER_PROP_CONTENT_FLAG,
                                                EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
                                                EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV,
                                                EMD_PLANNER_PROP_EVENT_START_TIME,
                                                EMD_PLANNER_PROP_DURATION
                                            };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SetDefaultExpirationDateForPush", "Entry"));

    LPS_MUTEX_LOCK;

    if (DBP_INVALID_PROGRAM_ID != xtv_locator->loc.xtv_prog_id)
    {
        xstatus = LPS_API_DPGetCacheProperty(xtv_locator->loc.xtv_prog_id, (ULONG *)&pvr_prop_list,
            (ULONG *)&result_list[0], LPSDP_DEFAULT_EXP_DATE_PUSH_PROP_COUNT);

        content_bit = result_list[0];

        if ((XSTATUS_OK == xstatus) && (content_bit & CONTENT_BIT_IS_PPV_FLAG))
        {
            is_ppv = result_list[1] || result_list[2]; /* ippv || oppv */
        }
     }
    LPS_MUTEX_UNLOCK;

    if (content_bit & CONTENT_BIT_IS_PPV_FLAG)
    {
        if (FALSE == is_ppv)
        {
            entitlement_duration = CLIENT_GetDefaultPPVPushExpirationTime();

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetDefaultExpirationDateForPush :",
                "PPV event entitlement_duration:[%ld]", entitlement_duration));
       }
    }
    else
    {
        entitlement_duration = CLIENT_GetDefaultExpirationTime();
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetDefaultExpirationDateForPush :",
            " Subscription event entitlement_duration:[%ld]", entitlement_duration));
    }

    start_time = result_list[3];
    duration = result_list[4];

    /* Expiry time '0' is considered as never expires. So the same value has to be set to XTV */
    if(entitlement_duration != 0)
    {
       expiration_time = entitlement_duration + start_time + (duration/1000);
    }
    else
    {
        expiration_time = 0;
    }

    LPS_MUTEX_LOCK;

    xstatus = LPS_API_DPSetNumberProperties(xtv_locator->loc.xtv_prog_id, (ULONG *)&set_prop,
                (ULONG *)&expiration_time, 1);

    LPS_MUTEX_UNLOCK;

    if (XSTATUS_OK != xstatus)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"SetDefaultExpirationDateForPush :",
            "Failed xstatus [%d]", xstatus ));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"SetDefaultExpirationDateForPush", "Exit"));
}

#ifdef FEATURE_PPVR_SUPPORT
/*  XTV Event reminder notification handler */
void handleXTVReminderNotification(LOCATOR *loc)
{
    USHORT  rem_index = 0;
    USHORT  freeslot = INVALID_SLOT_NUMBER;
    UBYTE   is_prog_already_added = FALSE;

    if (f_rem_list_created == TRUE)
    {
        for (rem_index = 0; rem_index < MAX_ALLOWED_REMINDERS; ++rem_index)
        {
            if (f_remind_notify_programs[rem_index].valid_program == TRUE)
            {

                /*
                 * check if current program is already added
                 */
                if (f_remind_notify_programs[rem_index].program_id == loc->loc.xtv_prog_id)
                {
                    is_prog_already_added = TRUE;

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "dp_handleXTVReminderNotification",
                        "Program ALREADY added in remq=> remindex[%d] "
                        "fPendingReminders[%d] program_handle[%d] fReminded[%d]",
                            rem_index, fPendingReminders, loc->loc.xtv_prog_id, fReminded));

                    /*
                     * program is already added, further iterations are not required.
                     */
                    break;
                }
            }
            else if (freeslot == INVALID_SLOT_NUMBER)
            {

                /*
                 * free slot found.
                 */
                freeslot = rem_index;
            }
        }

        if ((is_prog_already_added == FALSE) && (freeslot != INVALID_SLOT_NUMBER))
        {
            /*program is not added yet, and free slot is available, add program to the remq*/
            f_remind_notify_programs[freeslot].program_id = loc->loc.xtv_prog_id;
            f_remind_notify_programs[freeslot].valid_program = TRUE;
            fNextRemEventSlotNumber = freeslot;
            ++fPendingReminders;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "dp_handleXTVReminderNotification",
                                    " New Program added in remq=> remindex[%d]  fPendingReminders[%d] "
                                                "program_handle[%d] fReminded[%d] freeslot[%d]", rem_index,
                                                fPendingReminders, loc->loc.xtv_prog_id, fReminded, freeslot));

        }
    }
}
#else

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
#endif

static BOOLEAN IsCurrentlyRecording(XPROGHANDLE prog_handle, XCATHANDLE catalog)
{
    BOOLEAN ret = FALSE;
    STATUS  status = XSTATUS_ERROR;
    ULONG   event_status = 0;
    XBOOL   is_rb_program = XFALSE;
    ULONG   prog_id = 0;

    /* We check if the event is part of RB.Then
       check if it's saved from RB in that case the
       event status is recording.
       If it's not a part of RB then get the PSC event status.
    */

    status = GetXTVEventNumberProperty(catalog, prog_handle,
        E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&prog_id);
    status |= GetXTVEventStatus(prog_id, &event_status);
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
                    xstatus = LPS_API_XSignupSetGroupName(signup_handle.id, collection_type, sch_event_extended_info.event_title);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "CheckAndUpdateTargettedXpushGroupName: ",
                        "LPS_API_XSignupSetGroupName for TARGETTED XPUSH,status[%u]group_name[%s]",
                        xstatus, sch_event_extended_info.event_title));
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
static BOOLEAN IsEventInAutoTuneList (ULONG program_id)
{
    BOOLEAN     event_exists    =   FALSE;
    USHORT      event_index     =   0;

    /* Search through the auto tune progam list and check if the locator already exists */
    for(event_index = 0;event_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM;event_index++)
    {
        if((f_auto_tune_programs[event_index].valid_program == XTRUE) &&
           (f_auto_tune_programs[event_index].xtv_event_locator.loc.xtv_prog_id== program_id) )
        {
           event_exists = TRUE;
        }
    }
    return event_exists;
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

static XSTATUS UpdateOPPVIdentifier(_in_ ULONG prog_id)
{
    XSTATUS             xstatus = XSTATUS_ERROR;
    STATUS              status = ERROR;
    SERVICE_REF         service_ref = {0};
    CONTENT_IDENTIFIER  content_id = {{0}};
    DVB_EVENT_REF       event_ref = {0};

    xstatus = LPSDP_GetEventRefFromProgID(prog_id, &event_ref);
    if((xstatus == XSTATUS_OK) && (event_ref.event_id != 0))
    {
        service_ref.original_network_id = event_ref.original_network_id;
        service_ref.service_id = event_ref.service_id;
        service_ref.transport_stream_id = event_ref.transport_stream_id;

        status = APISchGetContentIdentifier(event_ref.event_id,
                    service_ref, OPPV_CONTENT_IDENTIFIER, &content_id);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateOPPVIdentifier:",
            " APISchGetContentIdentifier status = %u",status));

        if(status == OK)
        {
            xstatus = LPSXCTLGSER_SetOPPVIdentifier(prog_id,
                sizeof(content_id.oppv_content_identifier), content_id.oppv_content_identifier);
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

/* check - Find callers of E_XCATALOG_PROP_EVENT_STATUS, and correct dvr lite profile in future sprints */
static XSTATUS GetXTVEventStatus(_in_ ULONG prog_id, _out_ ULONG *event_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_XTV_EVENT_STATUS;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetXTVEventDuration", "Entry"));
    LPS_MUTEX_LOCK;

    if ((DBP_INVALID_PROGRAM_ID != prog_id) && (NULL != event_status))
    {
        xstatus = LPS_API_DPGetCacheProperty(prog_id,
                    (ULONG *)&pvr_prop_list, (ULONG *)event_status, 1);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetXTVEventDuration", "Exit"));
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

XSTATUS LPS_API_XCtlgSetXTVEventExpiryDate(_in_ LOCATOR *prog_handle_loc,
    _in_ ULONG  expiration_date)
{
    EMD_PLANNER_PROP prop = {EMD_PLANNER_PROP_MED};
    SYSTEM_STATUS    sstatus = DP_API_STATUS_NOT_OK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventExpiryDate", "Entry"));
    LPS_MUTEX_LOCK;

    if (NULL != prog_handle_loc)
    {
        sstatus = LPS_API_DPSetNumberProperties(prog_handle_loc->loc.xtv_prog_id, (ULONG *)&prop,
                    (ULONG *)&expiration_date, 1);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XCtlgSetXTVEventExpiryDate ", "Exit"));

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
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

/* \brief Gives catched content basic properties from EvoDB for Numbers
 * Refer : GetContentProperties_ResultIdxMap
 */
XSTATUS LPS_API_DPGetCacheProperty(_in_ ULONG prog_id,
                                   _in_ ULONG *pvr_prop_list,
                                   _out_ ULONG *int_result_list,
                                   _in_ USHORT no_of_properties)
{
#define LPS_GET_CACHED_NUM_PROP_COUNT (20)
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT result               = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[]    = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE prop_val[LPS_GET_CACHED_NUM_PROP_COUNT]
                                            = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    SYSTEM_STATUS status                   = DP_API_STATUS_NOT_OK;
    USHORT count                            = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_DPGetCacheProperty", "Entry"));

    /* Request properties */
    req_res.request = &request;
    request.content_req_prop.num_props = no_of_properties;
    request.content_req_prop.prop_id_list = pvr_prop_list;
    request.filter_content.content_property = &ppvr_property[0];
    request.num_of_req_results = 1;

    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
        prog_id, request.filter_content.num_of_properties);

    /* Responce properties */
    req_res.result = &result;
    result.content_res_props = &prop_val[0];

    /* Assign properties memory */
    for (count = 0; count < no_of_properties; /* Incr in macro */)
    {
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &int_result_list[count], count);
    }

    status = DBP_GetContentPropertiesEx(&req_res);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_DPGetCacheProperty ", "status[%u]",status));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_DPGetCacheProperty ", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(status);
}

/*
 * Sets the DB event properties which is of type Numbers for one record
 * Max of BOOK_NO_OF_UPDATE_PROP is supported
 */
XSTATUS LPS_API_DPSetNumberProperties(_in_ ULONG prog_id,
                                      _in_ ULONG *pvr_prop_list,
                                      _in_ ULONG *int_result_list,
                                      _in_ USHORT no_of_properties)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[BOOK_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    USHORT count                = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_DPSetNumberProperties", "Entry"));

    /* Initialize the filter properties */
    filter_content_element.content_property = &ppvr_property[0];
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,
        EMD_PLANNER_PROP_PROGRAMID, prog_id, filter_content_element.num_of_properties);

    /* Initialize/Link the set properties values */
    update_content_element.content_property = &update_prop[0];
    for (count = 0; count < no_of_properties; count++)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, pvr_prop_list[count],
            int_result_list[count], update_content_element.num_of_properties);
    }

    sstatus = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_DPSetNumberProperties ", "sstatus[%u]",sstatus));
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_DPSetNumberProperties ", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

/* \brief Gives content string property from EvoDB */
XSTATUS LPS_API_DPGetStringProperty(_in_ ULONG prog_id,
                                    _in_ ULONG prop,
                                    _out_ UBYTE *str,
                                    _in_out_ USHORT *size)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[1]  = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    if ((DBP_INVALID_PROGRAM_ID != prog_id) && (NULL != str) && (NULL != size))
    {
        /* Initialize the request properties */
        pvr_prop_id[0] = prop;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

        /* Initialize the filter properties */
        ppvr_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        ppvr_property[0].property_value.integer_value = prog_id;
        content_request.filter_content.num_of_properties = 1;
        content_request.filter_content.content_property = &ppvr_property[0];
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        content_result.content_res_props = &ppvr_result_prop[0];
        DBP_UPDATE_CHAR_CONTENT_RES_PROP(content_result.content_res_props,
                        str, *size, content_request.content_req_prop.num_props);

        if ((DP_API_STATUS_OK == DBP_GetContent(&content_request, &content_result)) &&
            (content_result.num_of_results_filled > 0))
        {
            status = DP_API_STATUS_OK;
            *size = ppvr_result_prop[0].char_value.length;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetStringProperty:",
            "prop[%ul] status[0x%x]",prop, status));
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

/******************************************************************************
 *  Function Name : ReminderEventHandler
 *****************************************************************************/
 /*!
 *  \brief          Populate reminder notification list.
 *
 *  \param          void.
 *
 *  \return         XSTATUS.
 *                  XSTATUS_OK on successfull completion,XSTATUS_ERROR otherwise.
 *
 *****************************************************************************/

static XSTATUS ReminderEventHandler(void)
{
    XSTATUS  xstatus = XSTATUS_ERROR;
    NDS_TIME current_time = {0};
    NDS_TIME start_time = {0};
    LONG     reminder_notify_time = 0;
    LONG     diff_in_sec = 0;
    USHORT   freeslot = INVALID_SLOT_NUMBER;
    BOOLEAN  isEventInQ = FALSE;

    if( (f_next_reminder_event.program_id != DBP_INVALID_PROGRAM_ID ))
    {
        start_time.mjd = f_next_reminder_event.eventStartTime.mjd;
        start_time.mutc = f_next_reminder_event.eventStartTime.mutc;
        xstatus = APIGetUtcNdsCurrentTime(&current_time);
        xstatus = XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time);

        if(xstatus == XSTATUS_OK)
        {
            /*
             * Calculate the time when reminder notification needs to be sent
             */
            reminder_notify_time = (reminder_notify_time + 1)/1000;
            xstatus = APIAddSecondsToNdsTime(&start_time, - reminder_notify_time);
            if(xstatus == XSTATUS_OK)
            {
                /*
                 * Calculate the difference between time to notify and the cureent time
                 */
                diff_in_sec = CalculateTimeDiff(current_time, start_time);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                "ReminderEventHandler","ReminderEventHandler:program_id=%d, diff_in_sec=%ld\n",
                                                        f_next_reminder_event.program_id,diff_in_sec));
                /*
                 * Check, if its time to send the reminder notification
                 * for this event (if the difference in seconds becomes positive)
                */
                if(diff_in_sec >= 0)
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                    "ReminderEventHandler","ReminderEventHandler:added into notify program id=%d \n",
                                                                        f_next_reminder_event.program_id));

                    isEventInQ = isEventAlreadyInQueue(f_next_reminder_event.program_id,&freeslot);
                    if ((FALSE == isEventInQ) && (INVALID_SLOT_NUMBER != freeslot))
                    {
                        f_remind_notify_programs[freeslot].xtv_prog_handle = XPROGHANDLE_ILLEGAL;
                        f_remind_notify_programs[freeslot].program_id = f_next_reminder_event.program_id;
                        f_remind_notify_programs[freeslot].valid_program   = TRUE;
                        fNextRemEventSlotNumber = freeslot;
                        ++fPendingReminders;

                        /*
                         * Refresh Next Remind Event
                         */
                        f_next_reminder_event.program_id = DBP_INVALID_PROGRAM_ID;
                        f_next_reminder_event.eventStartTime.mjd = 0;
                        f_next_reminder_event.eventStartTime.mutc = 0;
                    }
                }
            }
        }
    }
    return XSTATUS_OK;
}

/******************************************************************************
 *  Function Name : UpdateNextReminderEvent
 *****************************************************************************/
 /*!
 *  \brief          Select next reminder event to notify.
 *
 *  \param          void.
 *
 *  \return         void.
 *
 *****************************************************************************/

void UpdateNextReminderEvent(void)
{
    ULONG       program_id=DBP_INVALID_PROGRAM_ID;
    USHORT      found_index=0;
    BOOLEAN     isEventInQ=FALSE;
    NDS_TIME    nstart_time={0};
    ULONG       event_start_time=0;

#if defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && defined (FEATURE_PPVR_SUPPORT) && defined (ENABLE_PPM_LOCAL_AGENT_EMD_SUPPORT)
	/* As reminder notification handling completely done by PPM, this LPS function internally calls PPM function
     * to update the next reminder event to be notified
     */
    PPM_LA_REMINDER_UpdateNextReminderEvent();
    return;
#endif

    LPSDP_GetFirstValidReminder(&program_id);
    if( program_id != DBP_INVALID_PROGRAM_ID && (f_next_reminder_event.program_id != program_id))
    {
        LPSDP_GetXTVEventStartTime(program_id,&event_start_time);
        APIAnsiTimeTypeToNdsTime( &event_start_time, &nstart_time);
        isEventInQ = isEventAlreadyInQueue(program_id, &found_index);
        if(!isEventInQ)
        {
            f_next_reminder_event.eventStartTime = nstart_time;
            f_next_reminder_event.program_id = program_id;
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "UpdateNextReminderEvent"," :nstart_time[%d:%d] program_id[%d] isEventInQ[%d]",
                        nstart_time.mjd, nstart_time.mutc, program_id, isEventInQ));
    }
    else
    {
        f_next_reminder_event.program_id = program_id; /* Updating after event expired */
    }

    program_id = DBP_INVALID_PROGRAM_ID;
    LPSDP_GetFirstExpiredEvent(&program_id);
    gs_next_expiring_event.program_id = program_id;
}


/******************************************************************************
 *  Function Name : EventExpiryHandler
 *****************************************************************************/
 /*!
 *  \brief          Expiry even handler.
 *
 *  \param          void.
 *
 *  \return         XSTATUS.
 *                  XSTATUS_OK on successfull completion,XSTATUS_ERROR otherwise.
 *
 *****************************************************************************/
static XSTATUS ExpiredEventHandler(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG program_id=DBP_INVALID_PROGRAM_ID;

    if(DBP_INVALID_PROGRAM_ID != gs_next_expiring_event.program_id)
    {
        /* Query the database to check if the reminder with the specified program id expired. */
        /* If so ,delete the entry from the database. */

        xstatus = LPSDP_GetExpiredReminderEvent(&program_id);
        if (program_id != DBP_INVALID_PROGRAM_ID)
        {
            (void)DBP_DeleteContent(gs_next_expiring_event.program_id);
            gs_next_expiring_event.program_id = 0;
            UpdateNextReminderEvent();
        }
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}


/******************************************************************************
 *  Function Name : CalculateTimeDiff
 *****************************************************************************/
 /*!
 *  \brief          Calculate time difference.
 *
 *  \param          void.
 *
 *  \return         LONG.
 *                  return time difference.
 *
 *****************************************************************************/
static LONG CalculateTimeDiff(_in_ NDS_TIME ref_time, _in_ NDS_TIME act_time)
{
    LONG    difference=0;
    ULONG   time_ansi_1=0;
    ULONG   time_ansi_2=0;

    APINdsTimeToAnsiTimeType(&ref_time, &time_ansi_1);
    APINdsTimeToAnsiTimeType(&act_time, &time_ansi_2);

    /*
     * calculation of difference done in two steps to force conversion from
     */

    difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

    return difference;

}
/******************************************************************************
 *  Function Name : isEventAlreadyInQueue
 *****************************************************************************/
 /*!
 *  \brief          Checks whether given program is already added into Q or not.
 *
 *  \param          ULONG - program_id.
 *
 *  \return         BOOLEAN.
 *                      TRUE if it is present in Q, FALSE otherwise.
 *
 *****************************************************************************/

static BOOLEAN isEventAlreadyInQueue(ULONG program_id,USHORT *freeslot)
{
    USHORT  remindex=0;
    BOOLEAN isInQ=FALSE;

    *freeslot = INVALID_SLOT_NUMBER;
    for (remindex = 0; remindex < MAX_ALLOWED_REMINDERS; ++remindex)
    {
        if (f_remind_notify_programs[remindex].valid_program == TRUE)
        {
            /*
             * check if current program is already added
             */
            if (f_remind_notify_programs[remindex].program_id == program_id)
            {
                isInQ = TRUE;
                break;
            }
        }
        else if (INVALID_SLOT_NUMBER == *freeslot)
        {
            *freeslot = remindex;
        }
    }
    return isInQ;
}

/******************************************************************************
 *  Function Name : LPSDP_SecondHandler
 *****************************************************************************/
 /*!
 *  \brief          Second handler. Called on every second.
 *
 *  \param          void.
 *
 *  \return         XSTATUS.
 *                      returns STATUS_CONTINUE always.
 *
 *****************************************************************************/


XSTATUS LPSDP_SecondHandler()
{
    ReminderEventHandler();
    ExpiredEventHandler();
    return STATUS_CONTINUE;
}

/* */
XSTATUS LPSXCTLGSER_GetXTVEventRating(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *rating)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    printf("%s : %s : %d : DP : NOT SUPPORTED\n", __FILE__, __FUNCTION__, __LINE__);
    /* Not supported via this, rather use LPSDP_GetPropertyUpdatingEPGEventProp */
    return xstatus;
}

/*Get event service type from the program handler */
XSTATUS LPSXCTLGSER_GetXTVEventDVBServiceType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle,_out_ SERVICE_TYPE *dvb_service_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    printf("%s : %s : %d : DP : NOT SUPPORTED\n", __FILE__, __FUNCTION__, __LINE__);
    /* Not supported via this, rather use LPSDP_GetPropertyUpdatingEPGEventProp */
    return xstatus;
}


BOOLEAN LPS_API_XCtlgIsCurrentlyPTRecordingStopped(_in_ LOCATOR *xtv_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    printf("%s : %s : %d : DP : NOT SUPPORTED\n", __FILE__, __FUNCTION__, __LINE__);
    /* Not supported */
    return FALSE;

}



