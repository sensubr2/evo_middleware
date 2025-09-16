/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_la_reminder.c
 *       Author       : ChinnuR,
 *       Created      : 19/10/2014 12:24:20 PM
 *       Originated   :
 *       Description  : Reminder Notification handling
 *
 *******************************************************************************/
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "device.h"
#include "time.h"
#include "xtv1_037.h"

/* cmcf includes */
#include "diag_log.h"

#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apirtc.h"
#include "apisienq.h"
#include "system_common.h"
#include "locator.h"
#include "service_common.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"

#include "lpsapi_common.h"
#include "lpsapi_list.h"
#include "lpsapi_util.h"
#include "lps_config.h"
#include "lps_util.h"
#include "xwrap_setup.h"
#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_task.h"
#include "ppm_dp.h"
#include "ppm_la_reminder.h"
#include "ppm_util.h"


/*ULive00692598 maximum allowed auto tune programs should be equal to the
    EPGE_NV_NUM_ALLOWED_BOOKINGS */
#define MAX_ALLOWED_AUTO_TUNE_PROGRAM ( EPGE_NV_NUM_ALLOWED_BOOKINGS )

/*ULive00692598 maximum allowed reminders should be equal to the
    EPGE_NV_NUM_ALLOWED_BOOKINGS */
#define MAX_ALLOWED_REMINDERS ( EPGE_NV_NUM_ALLOWED_BOOKINGS )

#define TIME_DIFF_MAX (0x7FFFFFFF)

#define XSTATUS_TO_PPM_INT_STATUS(_X_) \
            (XSTATUS_OK == _X_) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK

typedef struct _AUTO_TUNE_TIMER_INFO
{
    ULONG prog_id;
    TIMEUTIL_TIMER timer;
    BOOLEAN valid_program;
}AUTO_TUNE_TIMER_INFO;

typedef struct _REMIND_NOTIFY_INFO
{
    ULONG program_id;
    UBYTE valid_program;
}REMIND_NOTIFY_INFO;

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
static NVRAM_NEXT_EXPIRING_EVENT gs_next_expiring_event = {{0},DBP_INVALID_PROGRAM_ID,FALSE};

/* Auto tune  timer */
static AUTO_TUNE_TIMER_INFO f_auto_tune_programs[MAX_ALLOWED_AUTO_TUNE_PROGRAM] = {{0}};

/* Remind Notify list */
static REMIND_NOTIFY_INFO f_ppm_remind_notify_programs[MAX_ALLOWED_REMINDERS] = {{0}};

static UBYTE    fReminded               = FALSE;
static USHORT   fPendingReminders       = 0;
static USHORT   fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
static UBYTE    f_rem_list_created      = FALSE;

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static PPM_INT_STATUS SetXTVEventReminderInfo(ULONG program_id,
    PPM_REMINDER_CONTENT_BASIC_PROPS *rem_basic_props);

static STATUS AutoTuneTimerProc(TIMEUTIL_TIMER *timer);

static PPM_INT_STATUS ReminderEventHandler(void);

static PPM_INT_STATUS ExpiredEventHandler(void);

static LONG CalculateTimeDiff(NDS_TIME ref_time, NDS_TIME act_time);

static BOOLEAN IsEventInAutoTuneList (ULONG program_id);

static void NotifyReminderToApplication(ULONG prog_id,
    PPM_API_REMINDER_NOTIFICATION_TYPE rem_type);

/*******************************************************************************
*                        External Function Definition                          *
*******************************************************************************/

PPM_INT_STATUS PPM_LA_REMINDER_CreateReminderListToNotify(void)
{
    PPM_REMINDER_CONTENT_BASIC_PROPS rem_basic_props = {0};

    XTV_EVENT_LIST      xtv_evt_list            = {0};
    NDS_TIME            ncurrent_time           = {0};
    NDS_TIME            nstart_time             = {0};
    LONG                reminder_notify_time    = 0;
    XTV_EVENT_FILTER    xtv_event_filter        = {0};
    LONG                diff_in_sec             = 0;
    USHORT              remindex                = 0;
    USHORT              listsize                = 0;
    BOOLEAN             isEventStarted          = FALSE;
    BOOLEAN             tdt_acquired            = FALSE;
    bool                bat_acquired            = TRUE;
    ULONG               program_id              = 0;

    PPM_INT_STATUS      ppm_status              = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_CreateReminderListToNotify"));
    PPM_LOG_FN_ENTRY();

    tdt_acquired = LPSCONFIG_GetTDTAvailabilityStatus();

    /* ULive00692186 : list should be created once Engine received the BAT and
     * TDT notification. And this condition is not applicable for the projects,
     * for which the BAT notification is not mandatory */
    if (CLIENT_IsBATServicesSubsetOfOtherNetwork() == FALSE)
    {
        DBS_API_GetSITableLoadStatus(BAT, &bat_acquired);
    }

    if (tdt_acquired == TRUE && f_rem_list_created == FALSE && bat_acquired == TRUE)
    {
            ppm_status = XSTATUS_TO_PPM_INT_STATUS(XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time));
            reminder_notify_time = (reminder_notify_time + 1)/1000;

            PPM_LOG_INFO((
                        "PPM_LA_REMINER_CreateReminderListToNotify: "
                        "ReminderNotifyTime[%ld]", reminder_notify_time));

            xtv_event_filter.xtv_evt_filter_xfilter_type    = XTV_EVENT_XFILTER_TYPE_REMIND;
            xtv_event_filter.xtv_evt_filter_xsort_type      = XTV_EVENT_XSORT_TYPE_NONE;
            xtv_event_filter.xtv_evt_filter_mask            =(XTV_EVENT_FILTER_XFILTER_MASK |
                                                                    XTV_EVENT_FILTER_XSORT_MASK);

            xtv_evt_list.xtv_event_id_list = (ULONG *)APIMalloc(MAX_ALLOWED_REMINDERS * sizeof(ULONG));
            xtv_evt_list.xtv_event_id_list_size = MAX_ALLOWED_REMINDERS;

            if (NULL != xtv_evt_list.xtv_event_id_list)
            {
                /*
                 * Get the reminder event list.
                 */
                 ppm_status =  XSTATUS_TO_PPM_INT_STATUS(LPS_API_GetEventList(&xtv_event_filter, &xtv_evt_list));
            }
            else
            {
                ppm_status = PPM_INT_STATUS_NOT_OK;
                PPM_LOG_WARN((
                            "PPM_LA_REMINER_CreateReminderListToNotify: "
                            "Failed to Get the reminder event list from xtv"));
            }

            if (PPM_INT_STATUS_NOT_OK != ppm_status)
            {
                if (xtv_evt_list.xtv_event_id_list_size > MAX_ALLOWED_REMINDERS)
                {
                    listsize = MAX_ALLOWED_REMINDERS;
                }
                else
                {
                    listsize = xtv_evt_list.xtv_event_id_list_size;
                }

                for (remindex = 0; remindex < listsize; ++remindex)
                {
                    program_id = xtv_evt_list.xtv_event_id_list[remindex];
                    LPS_UTIL_GetUtcNdsCurrentTime(&ncurrent_time);
                    ppm_status = PPM_DP_GetReminderContentBasicProps(program_id, &rem_basic_props);
                    APIAnsiTimeTypeToNdsTime(&rem_basic_props.start_time, &nstart_time);
                    PPM_LOG_INFO((
                                "PPM_LA_REMINER_CreateReminderListToNotify: "
                                "currenTime[0x%x:0x%lu] evtStartTime[0x%x:0x%lu] remindStatus[%lu]",
                                ncurrent_time.mjd, ncurrent_time.mutc, nstart_time.mjd, nstart_time.mutc,
                                rem_basic_props.reminde_status));

                    if (LPS_TIMEUTIL_Diff(ncurrent_time, nstart_time) < 0)
                    {
                        APIAddSecondsToNdsTime(&nstart_time, -reminder_notify_time);
                        diff_in_sec = LPS_TIMEUTIL_Diff(ncurrent_time, nstart_time);

                        PPM_LOG_INFO(("PPM_LA_REMINER_CreateReminderListToNotify: "
                                    "diff_in_sec[%ld] ProgIDAdded[%ld] Proghandle[%lu] "
                                    "fPendingReminders[%d] isaccepted[%d] ppm_status[%d]",
                                    diff_in_sec, (ULONG)xtv_evt_list.xtv_event_id_list[remindex],
                                        program_id, fPendingReminders, rem_basic_props.is_reminder_shown, ppm_status));
                    }
                    else
                    {
                        ppm_status = PPM_INT_STATUS_OK;
                        isEventStarted = TRUE;
                    }

                    if (ppm_status == PPM_INT_STATUS_OK)
                    {
                        /* check whether event falls on rem notifying time or is it
                         * already reminded and not accepted if sent earlier, then
                         * add it to engine list */
                        if((!isEventStarted) && ((diff_in_sec >= 0) ||
                            (E_XEVENT_STAT_REMINDED == rem_basic_props.reminde_status)))
                        {
                            /* Adding into Engine Reminder Q, if not accepted */
                            if(rem_basic_props.is_reminder_shown != TRUE)
                            {
                                f_ppm_remind_notify_programs[fPendingReminders].program_id = program_id;
                                f_ppm_remind_notify_programs[fPendingReminders].valid_program   = TRUE;
                                ++fPendingReminders;

                                PPM_LOG_INFO(("PPM_LA_REMINER_CreateReminderListToNotify"
                                                "ReminderAdded => ProgID[%ld] ProgHandle[%ld] fPendingReminders[%d]",
                                                (ULONG)xtv_evt_list.xtv_event_id_list[remindex],
                                                            program_id,fPendingReminders ));
                            }
                            /* Adding into the Engine AutoTune Q, according to the autotune option */
                            SetXTVEventReminderInfo(program_id, &rem_basic_props);
                        }
                    }
                    isEventStarted = FALSE;
                } /* end for loop */
            }
            PPM_LA_REMINDER_UpdateReminders();

            if (xtv_evt_list.xtv_event_id_list != NULL)
            {
                APIFree(xtv_evt_list.xtv_event_id_list);
            }

            f_rem_list_created = TRUE;
            PPM_LOG_INFO(("PPM_LA_REMINER_CreateReminderListToNotify"
                        "f_rem_list_created [%d] ppm_status[%d] fPendingReminders[%d]",
                                        f_rem_list_created, ppm_status, fPendingReminders));
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/* Sets the auto tune timer for the reminder */
PPM_INT_STATUS PPM_LA_REMINER_SetXTVEventReminderInfo(ULONG program_id)
{
    PPM_REMINDER_CONTENT_BASIC_PROPS rem_basic_props = {0};
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINER_SetXTVEventReminderInfo"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK ==
        (ppm_status = PPM_DP_GetReminderContentBasicProps(program_id, &rem_basic_props)))
    {
        ppm_status = SetXTVEventReminderInfo(program_id, &rem_basic_props);
    }
    else
    {
        PPM_LOG_WARN(("PPM_DP_GetReminderContentBasicProps: failed "));
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

void PPM_LA_REMINDER_ClearAutoTuneInformation(ULONG program_id)
{
    USHORT reminder_index;

    PPM_DECLARE_FUNCTION(("PPM_DP_ClearAutoTuneInformation"));
    PPM_LOG_FN_ENTRY();

    for(reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
    {
        if((f_auto_tune_programs[reminder_index].valid_program == TRUE) &&
            (f_auto_tune_programs[reminder_index].prog_id == program_id))
        {
            f_auto_tune_programs[reminder_index].valid_program = FALSE;

            PPM_LOG_INFO(("PPM_DP_ClearAutoTuneInformation"
                        "auto_tune_slot cleared[%d] prog_id[%ld]", reminder_index,program_id));
            break;
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

PPM_INT_STATUS PPM_LA_REMINDER_UpdateReminders(void)
{
    PPM_REMINDER_CONTENT_BASIC_PROPS rem_basic_props = {0};

    NDS_TIME    nds_current_time = {0};
    NDS_TIME    nds_start_time = {0};
    LONG        reminder_notify_time    = 0;
    LONG        diff_in_sec = 0;
    LONG        prev_diff_in_sec        = TIME_DIFF_MAX;
    USHORT      remindex                = 0;

    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_UpdateReminders"));
    PPM_LOG_FN_ENTRY();

    if ((fReminded == FALSE) && (fPendingReminders > 0))
    {
        fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
        ppm_status = XSTATUS_TO_PPM_INT_STATUS(XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time));
        if (ppm_status != PPM_INT_STATUS_NOT_OK)
        {
            reminder_notify_time = (reminder_notify_time + 1)/1000;

            for (remindex = 0; remindex < MAX_ALLOWED_REMINDERS; ++remindex)
            {
                if (f_ppm_remind_notify_programs[remindex].valid_program == TRUE)
                {
                    ppm_status = PPM_DP_GetReminderContentBasicProps(
                        f_ppm_remind_notify_programs[remindex].program_id, &rem_basic_props);

                    if ((ppm_status == PPM_INT_STATUS_OK) && (rem_basic_props.is_reminder_shown != TRUE))
                    {
                        LPS_UTIL_GetUtcNdsCurrentTime(&nds_current_time);

                        APIAnsiTimeTypeToNdsTime(&rem_basic_props.start_time, &nds_start_time);
                        APIAddSecondsToNdsTime(&nds_start_time, -reminder_notify_time);

                        diff_in_sec = LPS_TIMEUTIL_Diff(nds_current_time, nds_start_time);

                        if((diff_in_sec >= 0) && ( prev_diff_in_sec > diff_in_sec ))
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
                ppm_status = PPM_INT_STATUS_NOT_OK;
            }
        }
        else
        {
            PPM_LOG_WARN(("PPM_LA_REMINDER_UpdateReminders"
                ":Failed to Returns the time before an event start"));
        }
    }

    PPM_LOG_INFO(("PPM_LA_REMINDER_UpdateReminders "
        "fnextslotno[%d] fReminded[%d] fPendingReminders[%d] ppm_status[%d]",
        fNextRemEventSlotNumber, fReminded, fPendingReminders, ppm_status));

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}


/******************************************************************************
 *  Function Name : PPM_LA_REMINDER_SecondHandler
 *****************************************************************************/
 /*!
 *  \brief          Second handler. Called on every second.
 *
 *  \param          void.
 *
 *  \return         PPM_INT_STATUS.
 *                      returns PPM_INT_STATUS_OK always.
 *
 *****************************************************************************/
PPM_INT_STATUS PPM_LA_REMINDER_SecondHandler(void)
{
    ReminderEventHandler();
    ExpiredEventHandler();
    return PPM_INT_STATUS_OK;
}

void PPM_LA_REMINDER_NotifyReminders(void)
{
    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_NotifyReminders"));
    PPM_LOG_FN_ENTRY();

    if ((fReminded == FALSE) && (fPendingReminders > 0) && (fNextRemEventSlotNumber != INVALID_SLOT_NUMBER))
    {
        PPM_LOG_INFO(("PPM_LA_REMINDER_NotifyReminders"
                            ": Before notification evID[%lu] PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER = %d",
                            f_ppm_remind_notify_programs[fNextRemEventSlotNumber].program_id,
                            PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER));
        PPM_LA_REMINER_SetXTVEventReminderInfo(f_ppm_remind_notify_programs[fNextRemEventSlotNumber].program_id);

        NotifyReminderToApplication(
            f_ppm_remind_notify_programs[fNextRemEventSlotNumber].program_id, PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER);

#ifdef ACCEPT_REMINDER_BY_DEFAULT
        PPM_LA_REMINDER_HandleReminderAutoAcceptance(f_ppm_remind_notify_programs[fNextRemEventSlotNumber].program_id);
#endif /*ACCEPT_REMINDER_BY_DEFAULT*/
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return;
}

void PPM_LA_REMINDER_ClearReminderInformation(ULONG program_id)
{
    USHORT rem_index;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_ClearReminderInformation"));
    PPM_LOG_FN_ENTRY();

    for (rem_index = 0; rem_index < MAX_ALLOWED_REMINDERS; ++rem_index)
    {
        if ( (f_ppm_remind_notify_programs[rem_index].valid_program == TRUE) &&
                (program_id == f_ppm_remind_notify_programs[rem_index].program_id))
        {
            /*
            * This should be reset only when a valid program is removed from the reminder list.
            */
            fReminded = FALSE;
            f_ppm_remind_notify_programs[rem_index].valid_program = FALSE;
            f_ppm_remind_notify_programs[rem_index].program_id = 0;
            --fPendingReminders;
            break;
        }
    }

    PPM_LOG_INFO(("PPM_LA_REMINDER_ClearReminderInformation()"
            " xtvprogid[%ld] index[%d] valid[%d] fPendingReminders[%d] fReminded[%d]",
                    program_id, rem_index, f_ppm_remind_notify_programs[rem_index].valid_program,
                                                                fPendingReminders, fReminded));

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

PPM_INT_STATUS PPM_LA_REMINDER_CheckForReminderNotification(ULONG prog_id)
{
    PPM_REMINDER_CONTENT_BASIC_PROPS rem_basic_props = {0};
    NDS_TIME                current_time            = {0}           ;
    NDS_TIME                event_time              = {0}           ;
    LONG                    diff_in_sec             = 0             ;
    LONG                    reminder_notify_time    = 0             ;
    DBP_NOTIFY_PL        notification_payload    = {0}           ;

    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;

    ppm_status = APIGetUtcNdsCurrentTime(&current_time);
    ppm_status |= PPM_DP_GetReminderContentBasicProps(prog_id, &rem_basic_props);

    APIAnsiTimeTypeToNdsTime(&rem_basic_props.start_time, &event_time);

    /* Check if the event is NOT already started. An PPV event can be booked after the event start time,
    but the reminder notification should not be notified */
    if ((ppm_status == PPM_INT_STATUS_OK) && (LPS_TIMEUTIL_Diff(current_time, event_time) <= 0))
    {
        ppm_status = XSTATUS_TO_PPM_INT_STATUS(XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time));

        if (ppm_status == PPM_INT_STATUS_OK)
        {
            reminder_notify_time = (reminder_notify_time + 1)/1000;
            APIAddSecondsToNdsTime(&event_time, -reminder_notify_time);
        }

        if (ppm_status == PPM_INT_STATUS_OK)
        {
            diff_in_sec = LPS_TIMEUTIL_Diff(current_time, event_time);
            if (diff_in_sec > 0 )
            {
                /* This is a workaround bcoz PSC is not posting the NotifyRemind event for the
                   event booked after Remind notify time & with in start time. */
                notification_payload.identifier = prog_id;
                notification_payload.reason = DBP_NOTIFY_PROGRAM_REMINDER;

                PPM_PostEventToPPMTask(PPM_LOCAL_AGENT_NOTIFY_XTV_EVENTS,
                    (const void *) &notification_payload, sizeof(DBP_NOTIFY_PL));
            }
        }
    }

    return ppm_status;
}

/*  XTV Event reminder notification handler */
void PPM_LA_REMINDER_handleXTVReminderNotification(ULONG prog_id)
{
    USHORT  rem_index = 0;
    USHORT  freeslot = INVALID_SLOT_NUMBER;
    UBYTE   is_prog_already_added = FALSE;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_handleXTVReminderNotification"));
    PPM_LOG_FN_ENTRY();

    if (f_rem_list_created == TRUE)
    {
        for (rem_index = 0; rem_index < MAX_ALLOWED_REMINDERS; ++rem_index)
        {
            if (f_ppm_remind_notify_programs[rem_index].valid_program == TRUE)
            {

                /*
                 * check if current program is already added
                 */
                if (f_ppm_remind_notify_programs[rem_index].program_id == prog_id)
                {
                    is_prog_already_added = TRUE;

                    PPM_LOG_INFO(("dp_handleXTVReminderNotification"
                        "Program ALREADY added in remq=> remindex[%d] "
                        "fPendingReminders[%d] program_handle[%lu] fReminded[%d]",
                            rem_index, fPendingReminders, prog_id, fReminded));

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
            f_ppm_remind_notify_programs[freeslot].program_id = prog_id;
            f_ppm_remind_notify_programs[freeslot].valid_program = TRUE;
            fNextRemEventSlotNumber = freeslot;
            ++fPendingReminders;

            PPM_LOG_INFO(("dp_handleXTVReminderNotification"
                " New Program added in remq=> remindex[%d]  fPendingReminders[%d] "
                "program_handle[%lu] fReminded[%d] freeslot[%d]", rem_index,
                fPendingReminders, prog_id, fReminded, freeslot));
        }

        PPM_LA_REMINDER_UpdateReminders();
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : PPM_LA_REMINDER_UpdateNextReminderEvent
 *****************************************************************************/
 /*!
 *  \brief          Select next reminder event to notify.
 *
 *  \param          void.
 *
 *  \return         void.
 *
 *****************************************************************************/
void PPM_LA_REMINDER_UpdateNextReminderEvent(void)
{
    PPM_REMINDER_CONTENT_BASIC_PROPS rem_props = {0};
    NDS_TIME    nstart_time={0};

    ULONG       program_id=DBP_INVALID_PROGRAM_ID;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_UpdateNextReminderEvent"));
    PPM_LOG_FN_ENTRY();

    PPM_DP_GetFirstValidReminder(&program_id);

    if (f_next_reminder_event.program_id != program_id)
    {
        f_next_reminder_event.program_id = program_id;

        if (DBP_INVALID_PROGRAM_ID != program_id)
        {
            PPM_DP_GetReminderContentBasicProps(program_id, &rem_props);
            APIAnsiTimeTypeToNdsTime( &rem_props.start_time, &nstart_time);

            f_next_reminder_event.eventStartTime = nstart_time;
        }
    }

    PPM_LOG_INFO(("PPM_LA_REMINDER_UpdateNextReminderEvent"
                    "program_id[%ld]  ",
                    f_next_reminder_event.program_id));

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return;
}


#ifdef FEATURE_USB_XTVLITE
void PPM_LA_REMINDER_HandleSynchronization(ULONG psc_prog_id, ULONG x_prog_id)
{
    USHORT      reminder_index;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_HandleSynchronization"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("PPM_LA_REMINDER_HandleSynchronization"
        " : p_prog_id[%u] x_prog_id[%u]", psc_prog_id, x_prog_id));

    /*
     * Update the PCATALOG prog_id with the XCATALOG prog_id vice versa for the autotune timer
     */
    for(reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
    {
        if ((f_auto_tune_programs[reminder_index].valid_program == TRUE) &&
            (psc_prog_id == f_auto_tune_programs[reminder_index].prog_id))
        {
            f_auto_tune_programs[reminder_index].prog_id = x_prog_id;

            PPM_LOG_INFO((" PPM_LA_REMINDER_HandleSynchronization"
                ": Index[%d] prev prog_id[%u] new prog_id[%u] ", reminder_index, psc_prog_id,
                 f_auto_tune_programs[reminder_index].prog_id));

            break;
        }
    }
    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

void PPM_LA_REMINDER_ResendReminderNotification(void)
{
    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_ResendReminderNotification"));
    PPM_LOG_FN_ENTRY();

   /* CQ:ULive00863575 - Resend reminder notification from Catalog on change of Engine System State. This
     * case will reach, after receiving notification user go for Safe Removal or Dynamic connection of HDD
     */
    PPM_LOG_INFO(("PPM_LA_REMINDER_ResendReminderNotification()"
        " : fReminded[%d]", fReminded));

    if(TRUE == fReminded)
    {
        PPM_LA_REMINDER_ClearReminderListToNotify();
        PPM_LA_REMINDER_CreateReminderListToNotify();
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}
#endif /* FEATURE_USB_XTVLITE */

void PPM_LA_REMINDER_ClearReminderListToNotify(void)
{
    f_rem_list_created = FALSE;

    /* Reset engine reminder list */
    fReminded               = FALSE;
    fPendingReminders       = 0;
    fNextRemEventSlotNumber = INVALID_SLOT_NUMBER;
    memset(&f_ppm_remind_notify_programs, 0, sizeof(REMIND_NOTIFY_INFO)*MAX_ALLOWED_REMINDERS);
}

/* Checks whether given program is already added into reminder list cache or not.  */
BOOLEAN PPM_LA_REMINDER_IsEventExistsInCache(ULONG program_id,USHORT *freeslot)
{
    USHORT  remindex=0;
    BOOLEAN isInQ=FALSE;

    *freeslot = INVALID_SLOT_NUMBER;
    for (remindex = 0; remindex < MAX_ALLOWED_REMINDERS; ++remindex)
    {
        if (f_ppm_remind_notify_programs[remindex].valid_program == TRUE)
        {
            /*
             * check if current program is already added
             */
            if (f_ppm_remind_notify_programs[remindex].program_id == program_id)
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

/* Sets the auto tune timer for the reminder */
static PPM_INT_STATUS SetXTVEventReminderInfo(ULONG program_id,
    PPM_REMINDER_CONTENT_BASIC_PROPS *rem_basic_props)
{
    LONG                diff                = 0             ;
    ULONG               cur_time            = 0             ;
    AUTO_TUNE_OPTION    auto_tune_option    = REMIND        ;
    USHORT              event_index         = 0             ;
    BOOLEAN             is_auto_tune        = FALSE        ;
    BOOLEAN             event_exists        = FALSE;
    NVRAM_GENERAL_SETTINGS  nvramData       = {0};
    STATUS              status              = ERROR;

    PPM_DECLARE_FUNCTION(("SetXTVEventReminderInfo"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("SetXTVEventReminderInfo: Proghandle[%lu] ", program_id));

    status = STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        auto_tune_option = (AUTO_TUNE_OPTION)nvramData.auto_tune_option;
    }
    PPM_LOG_INFO(("SetXTVEventReminderInfo: auto_tune_option[%d] ", auto_tune_option));


    if ((status != OK) || (auto_tune_option == AUTO_TUNE))
    {
        is_auto_tune = TRUE;
    }
    else
    {
        is_auto_tune = rem_basic_props->is_auto_tune;
    }
    PPM_LOG_INFO(("SetXTVEventReminderInfo"
        ": is_auto_tune[%d] ", is_auto_tune));

    if (is_auto_tune == TRUE)
    {
        /*
         * CQ 664637:
         * Step 1. check if the event is already in auto tune program list.
         */
        event_exists = IsEventInAutoTuneList(program_id);
        PPM_LOG_INFO(("SetXTVEventReminderInfo : event_exists[%d]", event_exists));

        /*
         * Step 2. Append in the auto tune list, ONLY if the event does not exist
         */
        if (event_exists == FALSE)
        {
            for (event_index = 0; event_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; event_index++)
            {
                if (f_auto_tune_programs[event_index].valid_program == FALSE)
                {
                    f_auto_tune_programs[event_index].prog_id = program_id;
                    f_auto_tune_programs[event_index].valid_program = TRUE;
                    LPS_UTIL_GetCurrentUTCTimeAsLong(&cur_time);
                    diff = (LONG)rem_basic_props->start_time - (LONG)cur_time ;
                    if (diff >= 0)
                    {
                        PPM_LOG_INFO(("SetXTVEventReminderInfo :diff[%ld] timer started...", diff));

                        f_auto_tune_programs[event_index].timer.delay = diff;
                        f_auto_tune_programs[event_index].timer.timer_proc = AutoTuneTimerProc;
                        LPS_TIMEUTIL_SetTimer(&f_auto_tune_programs[event_index].timer);
                    }
                    PPM_LOG_INFO(("SetXTVEventReminderInfo"
                                        ": auto_tune_slot occupied[%d]", event_index ));
                    break;
                }
            }
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return PPM_INT_STATUS_OK;
}

/* Auto tune timer callback procedure */
static STATUS AutoTuneTimerProc (_in_ TIMEUTIL_TIMER *timer)
{
    PPM_REMINDER_CONTENT_BASIC_PROPS rem_props = {0};

    ULONG      current_time        = 0;
    ULONG      event_start_time    = 0;
    USHORT     reminder_index      = 0;

    LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);

    for (reminder_index = 0; reminder_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM; reminder_index++)
    {
        if (f_auto_tune_programs[reminder_index].valid_program == TRUE)
        {
            if (PPM_INT_STATUS_OK == PPM_DP_GetReminderContentBasicProps(
                            f_auto_tune_programs[reminder_index].prog_id, &rem_props))
            {
                event_start_time = rem_props.start_time;
                if (current_time >= event_start_time)
                {
                    f_auto_tune_programs[reminder_index].valid_program = FALSE;
                    LPS_TIMEUTIL_ClearTimer(&f_auto_tune_programs[reminder_index].timer);

                    NotifyReminderToApplication(
                        f_auto_tune_programs[reminder_index].prog_id, PPM_API_REMINDER_NOTIFICATION_TYPE_TUNE);
                }
            }
            else
            {
                PPM_LA_REMINDER_ClearAutoTuneInformation(f_auto_tune_programs[reminder_index].prog_id);
            }
        }
    }

    return PPM_INT_STATUS_OK;
}

static PPM_INT_STATUS ReminderEventHandler(void)
{
    NDS_TIME current_time = {0};
    NDS_TIME start_time = {0};
    LONG     reminder_notify_time = 0;
    LONG     diff_in_sec = 0;
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    USHORT   freeslot = INVALID_SLOT_NUMBER;
    BOOLEAN  isEventInQ = FALSE;

    PPM_DECLARE_FUNCTION(("ReminderEventHandler"));
    PPM_LOG_FN_ENTRY();

    if ((f_next_reminder_event.program_id != DBP_INVALID_PROGRAM_ID))
    {
        start_time.mjd = f_next_reminder_event.eventStartTime.mjd;
        start_time.mutc = f_next_reminder_event.eventStartTime.mutc;
        APIGetUtcNdsCurrentTime(&current_time);
        ppm_status = XSTATUS_TO_PPM_INT_STATUS(XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time));
        if (ppm_status == PPM_INT_STATUS_OK)
        {
            /*
             * Calculate the time when reminder notification needs to be sent
             */
            reminder_notify_time = (reminder_notify_time + 1)/1000;
            PPM_LOG_INFO(("ReminderEventHandler :reminder_notify_time=%ld\n",
                                                    reminder_notify_time));

            ppm_status = APIAddSecondsToNdsTime(&start_time, - reminder_notify_time);
            if (ppm_status == PPM_INT_STATUS_OK)
            {
                PPM_LOG_INFO(("ReminderEventHandler :current_time=%ld :: %ld, start_time=%ld :: %ld\n",
                                current_time.mjd, current_time.mutc, start_time.mjd, start_time.mutc));
                /*
                 * Calculate the difference between time to notify and the cureent time
                 */
                diff_in_sec = CalculateTimeDiff(current_time, start_time);
                PPM_LOG_INFO(("ReminderEventHandler :program_id=%lu, diff_in_sec=%ld\n",
                                                        f_next_reminder_event.program_id,diff_in_sec));
                /*
                 * Check, if its time to send the reminder notification
                 * for this event (if the difference in seconds becomes positive)
                */
                if(diff_in_sec >= 0)
                {
                    PPM_LOG_INFO(("ReminderEventHandler :added into notify program id=%lu \n",
                                                        f_next_reminder_event.program_id));

                    isEventInQ = PPM_LA_REMINDER_IsEventExistsInCache(f_next_reminder_event.program_id,&freeslot);
                    if ((FALSE == isEventInQ) && (INVALID_SLOT_NUMBER != freeslot))
                    {
                        f_ppm_remind_notify_programs[freeslot].program_id = f_next_reminder_event.program_id;
                        f_ppm_remind_notify_programs[freeslot].valid_program   = TRUE;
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

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return PPM_INT_STATUS_OK;
}

/******************************************************************************
 *  Function Name : EventExpiryHandler
 *****************************************************************************/
 /*!
 *  \brief          Expiry even handler.
 *
 *  \param          void.
 *
 *  \return         PPM_INT_STATUS
 *                  PPM_INT_STATUS_OK on success,PPM_INT_STATUS_NOT_OK otherwise
 *
 *****************************************************************************/

static PPM_INT_STATUS ExpiredEventHandler(void)
{
    PPM_INT_STATUS status = PPM_INT_STATUS_NOT_OK;

    PPM_DP_GetFirstExpiredEvent(&gs_next_expiring_event.program_id);

    if(DBP_INVALID_PROGRAM_ID != gs_next_expiring_event.program_id)
    {
        DBP_DeleteContent(gs_next_expiring_event.program_id);
        gs_next_expiring_event.program_id = 0;
        gs_next_expiring_event.eventStartTime.mjd = 0;
        gs_next_expiring_event.eventStartTime.mutc = 0;
        PPM_LA_REMINDER_UpdateNextReminderEvent();
        status = PPM_INT_STATUS_OK;
    }
    return status;
}

/******************************************************************************
 *  Function Name : CalculateTimeDiff
 *****************************************************************************/
 /*!
 *  \brief          Calculate time difference.
 *
 *  \param
 *
 *  \return         LONG.
 *                  return time difference.
 *
 *****************************************************************************/
static LONG CalculateTimeDiff(NDS_TIME ref_time, NDS_TIME act_time)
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

/* Check if the event is already in auto tune program list */
static BOOLEAN IsEventInAutoTuneList (ULONG program_id)
{
    BOOLEAN     event_exists    =   FALSE;
    USHORT      event_index     =   0;

    /* Search through the auto tune progam list and check if the progid already exists */
    for (event_index = 0;event_index < MAX_ALLOWED_AUTO_TUNE_PROGRAM;event_index++)
    {
        if ((f_auto_tune_programs[event_index].valid_program == TRUE) &&
           (f_auto_tune_programs[event_index].prog_id== program_id))
        {
           event_exists = TRUE;
        }
    }
    return event_exists;
}

static void NotifyReminderToApplication(ULONG prog_id, PPM_API_REMINDER_NOTIFICATION_TYPE rem_type)
{
    unsigned char content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("NotifyReminderToApplication"));
    PPM_LOG_FN_ENTRY();

    /* f-Remind set to TRUE by default for normal reminder
     * and in case of service of that reminder is not present hen it will be reset
     * from Appengine
     */
    if (PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER == rem_type)
    {
        fReminded = TRUE;
    }

    PPM_LOG_INFO(("REM EV : xpid = [%ld] rem_type = [%d]", prog_id, rem_type));

#ifdef FEATURE_OPEN_APP_SUPPORT
    /*
       When CMDC content and instance id are available in event db,
       schedule instance ID to be formed as [contID~instanceID] and populated in reminder notification payload.
    */
    if ( PPM_INT_STATUS_OK == PPM_DP_GetScheduleInstanceIdByProgID(prog_id, content_identifier) )
    {
       PPM_NotifyReminderEvent(content_identifier, rem_type);
    }
#else
    if (OK ==
        LPS_API_UTIL_GetContentIdentifierFromProgramId(prog_id, content_identifier))
    {
        PPM_NotifyReminderEvent(content_identifier, rem_type);
    }
#endif

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

