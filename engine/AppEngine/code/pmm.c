/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name     :  AppEngine
*  Task/Module Name :  Power management module
*  File Name        :  pmm.c
*  Author           :  Mohan T
*  Originated       : 28-10-2009
*
*  Description      : Module to handle STB operating mode transitions. Handles
*                   the activities to be performed in standby mode. If supported,
*                   put STB in passive standby mode and calculates a wakeup timer
*                   to wake up the STB to perform any sceduled activities.
*
*******************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <string.h>
#include "type.h"
#include "device.h"

#include "ucos.h"
#include "xtv1_037.h"

/* Core Includes */
#include "apitype.h"
#include "apisienq.h"
#include "apievent.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif
#ifdef FEATURE_PASSIVE_STANDBY
#include "apidev.h"
#endif

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* MSP Headers */
#include "msptypes.h"
#include "list.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "appbase.h"
#include "istorage.h"
#include "appevent.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvsignup.h"
#include "xtvpush.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "corestubs.h"
#include "stream.h"
#include "swdownload.h"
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
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "pmm.h"
#include "session.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "ppm.h"
#include "ppm_session.h"
#endif
#include "clientdef.h"
#ifdef FEATURE_PASSIVE_STANDBY
#include "lpsapi_book.h"
#include "lpsapi_common.h"
#include "pluggabledevice.h"
#endif

#if defined(FEATURE_AUTO_STANDBY_REBOOT) || defined(FEATURE_DCSS_REPROGRAMMING)
#include "autostandby.h"
#endif
#ifdef FEATURE_DCSS_REPROGRAMMING
#include "networksearch.h"
#include "dcssprgm.h"
#endif
/*For Logger*/
#include "applog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_PMM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Minimum threshold time for spinning down HDD(in Secs) */
#define  MIN_THRESHOLD_TIME_FOR_HDD_SPINDOWN     (15*60)
#ifdef FEATURE_PASSIVE_STANDBY
#define EPGE_HDD_REMOVE_TIMEOUT_DURAION_IN_SEC (60) /* TODO: Update proper timeout value */
#endif /*FEATURE_PASSIVE_STANDBY*/
#define DCSS_SCAN_STANDBY_JOB_TIMER_VALUE (5 * 60) /* 5 minutes in seconds */

static PMM_STATE f_pmm_state = PMM_READY;
static TIMEUTIL_TIMER f_stdby_job_timer = {0, NULL, NULL}; /* timer to trigger the activities */
static PMM_JOB_INFO f_current_job_info = {{0}}; /* current job in progress */
static TIMEUTIL_TIMER f_stdby_wait_timer = {0, NULL, NULL};
static ULONG f_hdd_power_req_timer_id = INVALID_TIMER_ID;
HDD_POWER_STATE_CALLBACK f_hdd_power_state_callback = NULL;

#ifdef FEATURE_PASSIVE_STANDBY
static TIMEUTIL_TIMER f_passive_standby_timer = {0,NULL,NULL};
/* storage device safe removal wait timer */
static TIMEUTIL_TIMER f_hdd_remove_wait_timer = {0, NULL, NULL};
static ULONG f_wakeup_calc_time = 0;/* remembering the time of wakeup calculation */
static ULONG f_time_to_wakeup = 0; /* remembering the calculated wakeup time */
static BOOLEAN f_waiting_done = FALSE;
static ULONG f_standby_entered_time = 0;/* remembering the time of entering standby mode */
#endif /* FEATURE_PASSIVE_STANDBY */

#ifdef FEATURE_HOUSEKEEPING
static TIMEUTIL_TIMER f_hk_timer = {0, NULL, NULL};
static HOUSE_KEEPING_REASON f_hk_reason = STB_WAKEUP_BY_ALARM; /* reason to run HK */
static BOOLEAN f_hk_ran_on_time_unavailable = FALSE;
static UBYTE f_hk_activity_set_index = 0;
#endif

#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
#if (defined FEATURE_IP_PDL) || (defined FEATURE_SYNC_AND_GO)
static ULONG f_session_list_size = 0;
#endif /* FEATURE_IP_PDL || FEATURE_SYNC_AND_GO*/
#endif

static PmmNotificationHandler f_pmm_notification_handler ;
static OPERATING_MODES f_user_req_mode = NORMAL_MODE;
static PassiveStandbyStateHandler f_pss_notification_handler;
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
extern BOOLEAN cpu_thermal_shutdown_standby_flag;
#endif

#ifdef FEATURE_AUTO_STANDBY_REBOOT
#define STANDBY_REBOOT_RANDOM_VALUE_IN_SEC  (15*60) /* time should be generated within 15 mins */
#define TICKS_PER_SECOND        (100)
#define CE_REBOOT_WAIT_EXTRA_TIME_SECS      (60)    /* 1 minute extra after recording/reminder */

static AUTO_STANDBY_REBOOT_CONFIG f_auto_standy_reboot_config = {0,0,0,0,0};
static TIMEUTIL_TIMER f_standby_reboot_timer = {0, NULL, NULL};;
static CEScheduleRebootHandler f_schedule_reboot_handler = NULL;
#endif

#if defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
static ULONG f_standby_enter_time = 0;
static ULONG f_random_or_next_window_timer = INVALID_TIMER_ID;
static BOOLEAN f_scan_call_from_middleware = FALSE;

#endif

#ifdef FEATURE_AUTO_STANDBY_REBOOT
static BOOLEAN f_box_ran_for_minimum_up_time = FALSE;
static BOOLEAN f_random_reboot_timer_expired = FALSE;
static SERVICE_CHANNEL_NUM f_pseudo_tuned_channel = ILLEGAL_CHANNEL_NUMBER;
static BOOLEAN f_ce_schedule_reboot_enabled = FALSE;
static TIMEUTIL_TIMER f_ce_schedule_reboot_timer = {0, NULL, NULL};
static ULONG f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
static ULONG f_ce_reboot_confirm_timer_id = INVALID_TIMER_ID;
static ULONG f_ce_recording_wait_timer_id = INVALID_TIMER_ID;
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
static BOOLEAN f_random_dcss_reprogram_timer_expired = FALSE;
static ULONG f_dcss_random_timer = INVALID_TIMER_ID;
#define TICKS_PER_SECOND                   (100)
#endif

static BOOLEAN f_dcss_scan_done = FALSE;
/******************************************************************************/

static void ProcessJob(_in_ PMM_JOB_INFO *current_job);
static void ClearCurrentJobInfo(void);
static void StartStandbyJobTimer(_in_ ULONG delay);
static void StartStandbyWaitTimer(_in_ ULONG delay);
static STATUS StandbyJobTimerProc(_in_ TIMEUTIL_TIMER *timer);
static STATUS StandbyWaitTimerProc(_in_ TIMEUTIL_TIMER *timer);
static STATUS HDDPowerReqResponseTimerProc(_in_ TAG user_data);
static STATUS EnterPowerSaveMode(void);
static void GetScheduledJobToStart(_in_out_ PMM_JOB_INFO *job_info);
static void GetJobInfo(_in_ JOB_ID job_id, _out_ PMM_JOB_INFO *job_info);
static STATUS HandlePMMEventJobFinished(_in_ PMM_PAYLOAD *payload);
static STATUS HandlePMMEventCheckNextJob(_in_ PMM_PAYLOAD *payload);
static STATUS ProcessAllScheduledJobs(void);
static STATUS TriggerCheckingScheduledJobs(void);
static BOOLEAN CheckIfThisJobScheduledToStart(_in_ PMM_JOB_INFO *job_info);
static STATUS PMMStateHandler(void);
static void SetPMMState(_in_ PMM_STATE state);

#ifdef FEATURE_HOUSEKEEPING
static void HouseKeepingStatusListener(_in_ HOUSE_KEEPING_STATE hk_status);
static void ScheduleNextHouseKeeping(void);
static STATUS ProcessHouseKeepingTimerProc(_in_ TIMEUTIL_TIMER *timer);
static BOOLEAN CheckForHouseKeeping (_out_ PMM_JOB_INFO * job_info);
#endif

#ifdef FEATURE_PASSIVE_STANDBY
static void GetEarliestJobStartTime(_out_ ULONG *time_to_start,
                                    _out_ BOOLEAN *found_job);
static void CalculateWakeupTime(_out_ ULONG *wakeup_time);
static STATUS STBShutDown(_in_ OPERATING_MODES mode, _in_ ULONG wakeup_time);
static void StartActive2PassiveStandbyTimer(_in_ ULONG delay);
static void ClearActive2PassiveStandbyTimer(void);
static STATUS Active2PassiveStandbyTimerProc(_in_ TIMEUTIL_TIMER *timer);
static void CalculateActiveToPassiveStdbyWaitDuration(_out_ ULONG *duration);
static BOOLEAN IsPassiveStandbySupported(void);

static BOOLEAN IsCableModemLANPortConnected(void);
static BOOLEAN IsEnteringPassiveStandbyValid(void);
static void AdjustWakeUptime(void);
static void StartHDDSafeRemoveTimer(void);
static void ClearHDDSafeRemoveTimer(void);
static STATUS ShutDownProc(_in_ TIMEUTIL_TIMER *lock_timer);
static STATUS EnterShutdownPowerSaveMode(void);
static STATUS EnterSuspendPowerSaveMode(void);
static STATUS EnterPassiveStandbySuspend(void);
static STATUS HandleWakeup(void);
static STATUS HandlePassiveStandbyWakeup(void);
static STATUS InvokePassiveStandbyRoutines(_in_ OPERATING_MODES mode);
static BOOLEAN IsSkipJob(_in_ ULONG job_index);
#endif /* FEATURE_PASSIVE_STANDBY */

#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
static BOOLEAN CheckForUserRecording(_out_ PMM_JOB_INFO *job_info);
static BOOLEAN CheckForUserReminder(_out_ PMM_JOB_INFO *job_info);
static BOOLEAN CheckForPushBooking(_out_ PMM_JOB_INFO *job_info);

#if (defined FEATURE_IP_PDL) || (defined FEATURE_SYNC_AND_GO)
static BOOLEAN CheckForActiveSession(void);
static void SessionStatusListener(void);
static STATUS GetSessionInfo(_in_ SESSION_LIST_FILTER *session_list_filter,
                        _out_ BOOLEAN *is_valid);
#endif /* FEATURE_IP_PDL || FEATURE_SYNC_AND_GO*/

#ifdef FEATURE_CONTENT_STREAMING
    static void ContentStreamingStopListener(void);
#endif /* FEATURE_CONTENT_STREAMING */

#if defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
static STANDBY_REBOOT_TYPE GeStandbyRebootType(void);
#endif

#ifdef FEATURE_AUTO_STANDBY_REBOOT
static STANDBY_REBOOT_TYPE GeStandbyRebootType(void);
static void MinimumBoxUpRunTimeTimerCallback(_in_ TIMEUTIL_TIMER *timer);
static STATUS AutoStandbyRebootInit(void);
static ULONG GetAutoStandbyRebootRandomTime(void);
static STATUS AutoStandbyRandomTimeRebootCallback(_in_ TAG user_data);
static BOOLEAN IsAutoStandbyRebootRequire(void);
static void AutoStandbyWindowDurationTimerCallback(void);
static STATUS RegisterTimerForAutoStandbyWindowDuration(void);
static ULONG CalculateAutoStandbyRebootTime(void);
static void RestoreLastTuneChannelIfPresent(void);
static STATUS NotifyCEScheduleRebootEvent(
    _in_ CE_SCHEDULE_REBOOT_EVENT reboot_state);
static void SaveLastTunedChannelAndReboot(void);
static void StartCEScheduleRebootTimer(void);
static STATUS CEScheduleRebootTimerCallback(
    _in_ TIMEUTIL_TIMER *timer);
static void HandleCEScheduleRebootCheck(void);
static void CERebootWindowTimerCallback(void);
static void RegisterTimerForCERebootWindowDuration(void);
static void CheckAndNotifyCEScheduleReboot(void);
static STATUS CEScheduleRebootConfirmTimerCallback(
    _in_ TAG user_data);
static STATUS CERecordingWaitTimerCallback(_in_ TAG user_data);
static void CERandomDelayTimerCallback(void);
static BOOLEAN CheckForCEReminderConflict(_out_ PMM_JOB_INFO *job_info);
static void UpdateCEScheduleRebootEnabled(void);
#endif /* FEATURE_AUTO_STANDBY_REBOOT */


#ifdef FEATURE_DCSS_REPROGRAMMING
static ULONG CalculateTotalStandbyTime(void);
static ULONG  GetDCSSRandomTime(void);
static STATUS DCSSStandbyRandomTimeRebootCallback(_in_ TAG user_data);
#endif /* FEATURE_DCSS_REPROGRAMMING */
#endif /* FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING || FEATURE_AUTO_STANDBY_REBOOT */
static void DCSSScanStatusListener(void);
static BOOLEAN CheckForDCSSScan (_out_ PMM_JOB_INFO *job_info);

/*******************************************************************************
 *  Function Name : ENGAPIPMMRegisterPmmNotificationHandler
 *
 *  Description   : API to register the epgengine notification callback.
 *
 *  Arguments In  : callback function pointer
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS ENGAPIPMMRegisterPmmNotificationHandler( PmmNotificationHandler handler)
{
    f_pmm_notification_handler = handler;

    return OK;
}

void ENGAPIPMMRegisterPSSNotificationHandler(PassiveStandbyStateHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIPMMRegisterPSSNotificationHandler"));
    f_pss_notification_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIPMMRegisterPSSNotificationHandler"));
}

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/*******************************************************************************
 *  Function Name : ENGAPIPMMRegisterCEScheduleRebootHandler
 *
 *  Description   : API to register the schedule reboot confirmation notification
 *                  callback.
 *
 *  Arguments In  : callback function pointer
 *
 *  Returns       : void
 *
 *******************************************************************************/
void ENGAPIPMMRegisterCEScheduleRebootHandler(CEScheduleRebootHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIPMMRegisterCEScheduleRebootHandler"));
    f_schedule_reboot_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIPMMRegisterCEScheduleRebootHandler"));
}

/*******************************************************************************
 *  Function Name : ENGAPIPMMControlCEScheduleReboot
 *
 *  Description   : API to control the CE schedule reboot, which PMM
 *                  uses to either proceed with reboot or postpone it.
 *
 *  Arguments In  : _in_ CE_SCHEDULE_REBOOT reboot_action
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS ENGAPIPMMControlCEScheduleReboot(_in_ CE_SCHEDULE_REBOOT reboot_action)
{
    STATUS status = OK;
    ULONG time_diff = 0;

    EPGE_ENTRY_DBG(("ENGAPIPMMControlCEScheduleReboot"));

    if (reboot_action == CE_SCHEDULE_REBOOT_NOW)
    {
        /* Cancel confirmation timeout timer if running */
        if (f_ce_reboot_confirm_timer_id != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_ce_reboot_confirm_timer_id);
            f_ce_reboot_confirm_timer_id = INVALID_TIMER_ID;
            EPGE_DBG(("ENGAPIPMMControlCEScheduleReboot: "
                "Cancelled confirmation timer"));
        }
        SaveLastTunedChannelAndReboot();
    }
    else if (reboot_action == CE_SCHEDULE_REBOOT_POSTPONE)
    {
        /* Stop confirmation timer and wait for next reboot window */
        if (f_ce_reboot_confirm_timer_id != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_ce_reboot_confirm_timer_id);
            f_ce_reboot_confirm_timer_id = INVALID_TIMER_ID;
            EPGE_DBG(("ENGAPIPMMControlCEScheduleReboot: "
                "Stopped confirmation timer for postpone"));
        }

        /* Start timer for next day reboot window period */
        if (f_ce_reboot_window_timer_id != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_ce_reboot_window_timer_id);
            f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
        }
        time_diff = (ULONG)f_auto_standy_reboot_config.min_stb_run_time_CE;
        EPGE_DBG(("ENGAPIPMMControlCEScheduleReboot: Postponed. "
            "Next reboot in %lu sec", time_diff));
        TIMERUTIL_StartTimer(
            &f_ce_reboot_window_timer_id,
            (time_diff * NUMBER_OF_MILLISECONDS_PER_SEC),
            (TIMER_CALLBACK)CERebootWindowTimerCallback,
            NULL);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPMMControlCEScheduleReboot: Invalid Request"));
        status = ERROR;
    }

    EPGE_EXIT_DBG(("ENGAPIPMMControlCEScheduleReboot"));
    return status;
}
#endif

/*******************************************************************************
 *  Function Name : ENGAPIPMMSetState
 *
 *  Description   : API to set the state of PMM based on which PMM shall decide on
 *                  checking activities in standby mode
 *  Arguments In  : _in_ UBYTE state
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS ENGAPIPMMSetState(_in_ UBYTE state)
{
    EPGE_DBG(("ENGAPIPMMSetState: state[%d] ", state));

    SetPMMState((PMM_STATE)state);

    return OK;
}

/*******************************************************************************
 *  Function Name : PMM_Init
 *
 *  Description   : Function to set STB mode on bootup.If STB starts in standby
 *                  mode, initiate checking of scheduled activities to be performed
 *                  in standby mode.
 *
 *  Arguments In  :void
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_Init(void)
{
    STATUS status = OK;
    OPERATING_MODES stb_mode = NORMAL_MODE;
    WAKEUP_CAUSES cause;

    status = APIGetStartupOperatingMode(&stb_mode);
    EPGE_DBG(("PMM_Init:stb_mode[%d]", stb_mode));

    cause = WAKEUP_CAUSE_POWER_ON;
#ifdef FEATURE_PASSIVE_STANDBY
    if ((status == OK) && (stb_mode == STANDBY_MODE))
    {
        APIGetSTBWakeupCause(&cause);

        EPGE_DBG(("PMM_Init: wakeup cause[%d]", cause));

        if (cause == WAKEUP_CAUSE_POWER_ON || cause == WAKEUP_CAUSE_ALARM)
        {
            stb_mode = STANDBY_MODE;
        }
        else
        {
            stb_mode = NORMAL_MODE;
        }
    }
#endif
    f_user_req_mode = stb_mode;
    status = APISetSTBOperatingMode(stb_mode, 0);

#ifdef FEATURE_DISK_SPINDOWN
    XTVSIM_SetClientPowerNeed(XTRUE);
#endif

#ifdef FEATURE_AUTO_STANDBY_REBOOT
    AutoStandbyRebootInit();
#endif

    if (stb_mode == STANDBY_MODE)
    {
        StartStandbyWaitTimer(CLIENT_GetThresholdTimeInStandbyToStartActivity());
        SetPMMState(PMM_WAIT_TO_START_ACTIVITY_CHECK);
#ifdef FEATURE_HOUSEKEEPING
        if (cause == WAKEUP_CAUSE_POWER_ON)
        {
            /*STB went through power cycle,for housekeeping, entering in to standby
            *either by key press or power cycle will be treated as same.*/
            f_hk_reason = STB_ENTER_STANDBY;
        }
#endif
    }

    return status;
}

/*******************************************************************************
 *  Function Name : PMM_Handler
 *
 *  Description   : Function to handle events posted for PMM.
 *
 *  Arguments In  : _in_ ULONG event,_in_ void *payload
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_Handler(_in_ ULONG event, _in_ void *payload)
{
    STATUS      status  = OK;
    PMM_PAYLOAD *pld    = (PMM_PAYLOAD *)payload;
    OPERATING_MODES mode = NORMAL_MODE;

    APIGetSTBOperatingMode(&mode);
    if (mode == STANDBY_MODE)
    {
        EPGE_DBG(("PMM_Handler:pld->event[%u] pld->job_id[%d]",
            pld->event, pld->job_id));
        switch (pld->event)
        {
        case PMM_EVENT_START_JOB_CHECK:
            status = ProcessAllScheduledJobs();
            break;
        case PMM_EVENT_CHECK_NEXT_JOB:
            status = HandlePMMEventCheckNextJob(pld);
            break;
        case PMM_EVENT_JOB_FINISHED:
            status = HandlePMMEventJobFinished(pld);
            break;
        default:
            break;
        }
    }
    else
    {
        EPGE_DBG(("PMM_Handler: STB in normal mode. Don't handle any events for PMM"));
        ClearCurrentJobInfo();
        SetPMMState(PMM_READY);
        status = OK;
    }
    EPGE_DBG(("PMM_Handler:return status[%d]", status));

    return status;
}

/*******************************************************************************
 *  Function Name : PMM_SetSTBOperatingMode
 *
 *  Description   : Function to set STB mode. For standby or passive standby, start
 *                  a timer to wait to for checking activities and if there is no
 *                  pending jobs, then enter passive standby mode.
 *
 *  Arguments In  : _in_ OPERATING_MODES operating_mode
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_SetSTBOperatingMode(_in_ OPERATING_MODES operating_mode)
{
    STATUS status = ERROR;
    ULONG timer_delay = 0;

    EPGE_DBG(("PMM_SetSTBOperatingMode:operating_mode[%d]", operating_mode));
    f_user_req_mode = operating_mode;
    switch (operating_mode)
    {
    case NORMAL_MODE:
        if (TIMEUTIL_IsTimerRunning(&f_stdby_wait_timer) == FALSE)
            SWDOWNLOAD_StandbyModeHanlder(NORMAL_MODE);

        TIMEUTIL_ClearTimer(&f_stdby_wait_timer);

#ifdef FEATURE_HOUSEKEEPING
        TIMEUTIL_ClearTimer(&f_hk_timer);
#endif
#ifdef FEATURE_PASSIVE_STANDBY
        ClearActive2PassiveStandbyTimer();
#endif
        /*Workaround: If activity is already in started state, don't clear current
        * state, because if you clear, then while enter again, standbywait timer
        * will be started */
        if (JOB_STATUS_STARTED != f_current_job_info.job_status)
        {
            ClearCurrentJobInfo();
            /*On coming out of standby mode, reset PMM state*/
            SetPMMState(PMM_READY);
        }
        else
        {
            EPGE_DBG(("PMM_SetSTBOperatingMode: Activity already in progress"));
        }

#ifdef FEATURE_DISK_SPINDOWN

#ifdef FEATURE_HOUSEKEEPING
            if (!((JOB_ID_HOUSEKEEPING == f_current_job_info.job_data.job_id) &&
                (JOB_STATUS_STARTED == f_current_job_info.job_status)))
#endif /* FEATURE_HOUSEKEEPING */
            {
                 XTVSIM_SetClientPowerNeed(XTRUE);
                 PMM_StopHDDPowerReqResponseTimer();
            }
#endif /* FEATURE_DISK_SPINDOWN */

        status = APISetSTBOperatingMode(NORMAL_MODE, 0);

#ifdef FEATURE_AUTO_STANDBY_REBOOT
            /* reset all variable when box goes to AV mode as this variable again
             * will be assigned properly when box goes to standby mode */
            if(f_random_or_next_window_timer != INVALID_TIMER_ID)
            {
                TIMERUTIL_StopTimer(f_random_or_next_window_timer);
                f_random_or_next_window_timer = INVALID_TIMER_ID;
                EPGE_DBG(("stoping random_or_next_window timer"));
            }
            f_random_reboot_timer_expired = FALSE;
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
            /* Reset dcss random timer if it is present when box goes to AV mode.
             * The same timer will be set again when box goes to Standby mode
             */
            if(f_dcss_random_timer != INVALID_TIMER_ID)
            {
                TIMERUTIL_StopTimer(f_dcss_random_timer);
                f_dcss_random_timer = INVALID_TIMER_ID;
                EPGE_DBG(("stoping dcss f_dcss_random_timer timer while going to AV Mode"));
            }
            f_random_dcss_reprogram_timer_expired = FALSE;
#endif
        break;
    case STANDBY_MODE:
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
        if(cpu_thermal_shutdown_standby_flag == FALSE) /* if passive stand by initiated by cpu thermal shutdown, do not start any activities */
#endif
        {
        timer_delay = CLIENT_GetThresholdTimeInStandbyToStartActivity();

#ifdef FEATURE_PASSIVE_STANDBY
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(&f_standby_entered_time);
#endif
        }
        /* purposefully not putting the Break */
    case SHUTDOWN_MODE:
        status = APISetSTBOperatingMode(STANDBY_MODE, 0);
        SWDOWNLOAD_StandbyModeHanlder(STANDBY_MODE);

#if defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)

        /* getting the current time in ticks */
        f_standby_enter_time = OSTimeGet();
#endif
        f_dcss_scan_done = FALSE;
        /*Workaround:Already if some job is in progress, don't start timer again*/
        if (JOB_STATUS_STARTED != f_current_job_info.job_status)
        {
            /*
             * Workaround: some time we are not getting the timeout callback if
             * raise the timer with zero delay.
             */
            if (timer_delay == 0)
                timer_delay = 5;

            EPGE_DBG(("PMM_SetSTBOperatingMode:time to start standby activity check[%d] secs",
                timer_delay));

            EPGE_DBG((" total time going to be in standby [%u]",timer_delay));
            StartStandbyWaitTimer(timer_delay);
            SetPMMState(PMM_WAIT_TO_START_ACTIVITY_CHECK);
        }
        else
        {
            EPGE_DBG(("PMM_SetSTBOperatingMode: Activity already in progress"));
        }

#ifdef FEATURE_HOUSEKEEPING
        f_hk_reason = STB_ENTER_STANDBY;
        f_hk_ran_on_time_unavailable = FALSE;
#endif
        break;
    default:
        break;
    }
    EPGE_DBG(("PMM_SetSTBOperatingMode: returns [%d]", status));
    return status;
}

#ifdef FEATURE_PASSIVE_STANDBY
/*******************************************************************************
 *  Function Name : PMM_HandleHDDState
 *
 *  Description   : While entering passive standby, we set HDD in power save mode
 *                  and waiting for Disk to be powered off. On getting power off
 *                  notification, revise the calculated wakeup time with delay
 *                  in receiving this notification.
 *
 *  Arguments In  : ENGINE_HDD_STATE hdd_state
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_HandleHDDState(_in_ ENGINE_HDD_STATE hdd_state)
{
    ULONG time_dif = 0;
    ULONG cur_time = 0;
    STATUS status = OK;
    OPERATING_MODES mode = NORMAL_MODE;
    BOOLEAN is_loaded = FALSE;

    EPGE_DBG(("PMM_HandleHDDState: hdd_state[%d]", hdd_state));

    APIGetSTBOperatingMode(&mode);
    if (mode != STANDBY_MODE)
    {
        EPGE_DBG(("PMM_HandleHDDState: STB in normal mode "));
        return OK;
    }

    if (PMM_WAITING_FOR_HDD_ON == f_pmm_state)
    {
        if (ENGINE_HDD_STATE_ON == hdd_state || ENGINE_HDD_STATE_REQ_TIMEOUT == hdd_state)
        {
            PMM_StopHDDPowerReqResponseTimer();
            SetPMMState(PMM_START);
            PMMStateHandler();
        }
    }
    else if (PMM_WAITING_FOR_HDD_OFF == f_pmm_state)
    {
        if (ENGINE_HDD_STATE_OFF == hdd_state || ENGINE_HDD_STATE_REQ_TIMEOUT == hdd_state)
        {
            PMM_StopHDDPowerReqResponseTimer();
            AdjustWakeUptime();
            status = STBShutDown(SHUTDOWN_MODE, f_time_to_wakeup);
        }
    }
    else
    {
        EPGE_DBG(("PMM_HandleHDDState: PMM not looking for this event now."));
    }

    return status;
}

STATUS PMM_HandleHDDRemovedNotification(void)
{
    STATUS status = ERROR;
    PASSIVE_STANDBY_PAYLOAD pld = {0};

    EPGE_DBG(("PMM_HandleHDDRemovedNotification:"));

    ClearHDDSafeRemoveTimer();
    if (PMM_WAITING_FOR_HDD_REMOVED_NOTIFICATION == f_pmm_state)
    {
        pld.event = PASSIVE_STANDBY_EVENT_SUSPEND;
        /* Break the context */
        status = APISendSelfEvent(AP_EV_MISC_PASSIVE_STANDBY, &pld, sizeof(PASSIVE_STANDBY_PAYLOAD));
        /* If self posting fails, enter shutdown mode */
        if (OK != status)
        {
            status = STBShutDown(SHUTDOWN_MODE, f_time_to_wakeup);
        }
    }
    EPGE_DBG(("PMM_HandleHDDRemovedNotification: status[%d]", status));
    return status;
}

STATUS PMM_HandlePassiveStandby(ULONG event, PASSIVE_STANDBY_PAYLOAD *payload)
{
    STATUS status = OK;

    EPGE_DBG(("PMM_HandlePassiveStandby:"));

    if ((PMM_WAITING_FOR_HDD_REMOVED_NOTIFICATION == f_pmm_state) &&
        (PASSIVE_STANDBY_EVENT_SUSPEND == payload->event))
    {
        AdjustWakeUptime();
        status = EnterPassiveStandbySuspend();
    }
    else if ((PMM_POWER_SAVE_MODE == f_pmm_state) &&
             (PASSIVE_STANDBY_EVENT_WAKEUP == payload->event))
    {
        status = HandlePassiveStandbyWakeup();
    }

    EPGE_DBG(("PMM_HandlePassiveStandby: event status[%d]", status));
    return status;
}
#endif

/*******************************************************************************
 *  Function Name : PMM_HandleTDTAcquired
 *
 *  Description   : Handle the actions to be taken on TDT arrival. If the STB is
 *                  in standby mode and if we have not done any standby activity
 *                  because of time unavailability, start performing those
 *                  activities.
 *
 *  Arguments In  : void
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_HandleTDTAcquired(void)
{
    OPERATING_MODES mode = NORMAL_MODE;
    STATUS status = ERROR;

    EPGE_DBG(("PMM_HandleTDTAcquired"));
    status = APIGetSTBOperatingMode(&mode);
    if ((status == OK) && (mode == STANDBY_MODE))
    {
#ifdef FEATURE_PASSIVE_STANDBY
        /* [ULive00658207] Updating the global variable on getting the TDT
        notification, because it may possible that user goes into the standby just
        after reboot the box and if that time TDT doesn't aquired then it creates
        the problem while calculating the active to passive standby timer
        */
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(&f_standby_entered_time);
#endif

        /*TDT might have acquired at any point. If we are getting the TDT while
        * waiting for the HDD power off notification, start the standby activities
        * now as they were not started due to unavailability of TDT*/
        if ((f_pmm_state == PMM_WAITING_FOR_HDD_OFF) ||
            (f_pmm_state == PMM_WAITING_FOR_TDT))
        {
#ifdef FEATURE_DISK_SPINDOWN
                XTVSIM_SetClientPowerNeed(XTRUE);
                PMM_StopHDDPowerReqResponseTimer( );
#endif

#ifdef FEATURE_HOUSEKEEPING
            f_hk_reason = STB_ENTER_STANDBY;
            f_hk_ran_on_time_unavailable = FALSE;
#endif
            SetPMMState(PMM_START);
            PMMStateHandler();
        }
        else
        {
            EPGE_DBG(("PMM_HandleTDTAcquired: No need to handle TDT for current"
                " PMM state [%d]", f_pmm_state));
        }
    }
    else
    {
        EPGE_DBG(("PMM_HandleTDTAcquired: STB mode[%d] status[%d]", mode, status));
    }

    return OK;
}

void PMM_TriggerJobCheck(_in_ JOB_ID job_id)
{
    OPERATING_MODES mode = NORMAL_MODE;

    EPGE_DBG(("PMM_TriggerJobCheck: Job Check Triggered for job_id [%d]", job_id));
    /* Trigger JOB check only in
     *  a. PMM_READY - after finishing all activities
     *  b. PMM_IN_ACTIVE_TO_PASSIVE_STDBY_DURATION - on waiting to enter passive standby
     */
    APIGetSTBOperatingMode(&mode);
    if ((mode == STANDBY_MODE) &&
        ((f_pmm_state == PMM_READY) ||(f_pmm_state == PMM_IN_ACTIVE_TO_PASSIVE_STDBY_DURATION)))
    {
#ifdef FEATURE_HOUSEKEEPING
        if (job_id == JOB_ID_HOUSEKEEPING)
        {
            f_hk_reason = STB_RECEIVED_NIT_UPDATE;
        }
        TIMEUTIL_ClearTimer(&f_hk_timer);
#endif

#ifdef FEATURE_PASSIVE_STANDBY
        ClearActive2PassiveStandbyTimer();
#endif
        SetPMMState(PMM_START);
        PMMStateHandler();
        EPGE_DBG(("PMM_TriggerJobCheck: Job Check Triggered for NIT update "));
    }
}

STATUS PMM_SetHDDPowerNeed(_in_ BOOLEAN power_required)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XINIT_STATE system_state = E_XINIT_STATE_NONE;

    XTVAPPINIT_GetXTVSystemState(&system_state);
    EPGE_DBG(("PMM_SetHDDPowerNeed: XTV state[%d]", system_state));

    if ((E_XINIT_STATE_PVR_MODE == system_state) ||
	    (E_XINIT_STATE_PVR_INITIALIZED == system_state))
    {
        xstatus = XTVSIM_SetClientPowerNeed(power_required);

        if (XSTATUS_OK == xstatus)
            status = OK;
    }

    EPGE_DBG(("PMM_SetHDDPowerNeed: status[%d]", status));

    return status;
}

STATUS PMM_StartHDDPowerReqResponseTimer(_in_ HDD_POWER_STATE_CALLBACK fp_hdd_callback)
{
    STATUS status = ERROR;
    ULONG delay = 0;

    if (NULL != fp_hdd_callback)
    {
        delay = (EPGE_HDD_POWER_REQ_TIMEOUT_DURAION_IN_SEC * NUMBER_OF_MILLISECONDS_PER_SEC);
        status = TIMERUTIL_StartTimer(&f_hdd_power_req_timer_id, delay,
                    (TIMER_CALLBACK) HDDPowerReqResponseTimerProc, NULL);
        EPGE_DBG(("PMM_StartHDDPowerReqResponseTimer:delay in msecs[%u] status[%d]",
            delay,status));
        f_hdd_power_state_callback = fp_hdd_callback;
    }

    return status;
}

void PMM_StopHDDPowerReqResponseTimer(void)
{
    EPGE_DBG(("PMM_StopHDDPowerReqResponseTimer:f_stdby_wait_timer_id[%d]",
        f_hdd_power_req_timer_id));

    if (f_hdd_power_req_timer_id != INVALID_TIMER_ID)
    {
        TIMERUTIL_StopTimer(f_hdd_power_req_timer_id);
        f_hdd_power_req_timer_id = INVALID_TIMER_ID;
        f_hdd_power_state_callback = NULL;
    }
}

/*********************************************************************
 *
 *  Function Name : PMM_IsDcssScanStartedFromMiddleware
 *
 *  Description   :API used to know the TS scan happend from middleware or not.
 *
 *  Parameters    :scan_from_middleware
 *
 *  Returns       : STATUS
 *
 ********************************************************************/

void PMM_IsDcssScanStartedFromMiddleware(BOOLEAN  *scan_from_middleware)
{
#ifdef FEATURE_DCSS_REPROGRAMMING
    EPGE_DBG(("Enter PMM_IsDcssScanStartedFromMiddleware"));

    if (scan_from_middleware != NULL)
    {
       *scan_from_middleware  = f_scan_call_from_middleware;
    }

   EPGE_DBG(("Exit PMM_IsDcssScanStartedFromMiddleware"));
#endif
}

/*******************************************************************************
 *
 *  Function Name : PMM_SetScanFromMiddlewareStatus
 *  Description   : This function used to set the updated value for scan happned from
                    middlware or not
 *  Parameters    : scan_from_middleware (YES/NO)
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

void PMM_SetScanFromMiddlewareStatus(BOOLEAN scan_from_middleware)
 {
#ifdef FEATURE_DCSS_REPROGRAMMING

    EPGE_DBG(("Enter PMM_SetScanFromMiddlewareStatus"));

    f_scan_call_from_middleware = scan_from_middleware;

    EPGE_DBG(("Exit PMM_SetScanFromMiddlewareStatus"));
#endif
 }

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/*********************************************************************
 *
 *  Function Name : PMMSetCEScheduleRebootEnabled
 *
 *  Description   : Sets the CE schedule reboot enabled flag.
 *                  When enabled, calls AutoStandbyRebootInit() which
 *                  starts the CE minimum run time timer.
 *                  When disabled, stops all CE schedule reboot timers
 *                  and calls AutoStandbyRebootInit() to start the
 *                  regular standby reboot timer.
 *
 *  Parameters    : enabled - TRUE to enable CE schedule reboot,
 *                            FALSE to disable
 *
 *  Returns       : void
 *
 ********************************************************************/
void PMMSetCEScheduleRebootEnabled(_in_ BOOLEAN enabled)
{
    EPGE_ENTRY_DBG(("PMMSetCEScheduleRebootEnabled"));

    f_ce_schedule_reboot_enabled = enabled;
    EPGE_DBG(("CE schedule reboot enabled: %u", enabled));

    if (enabled == FALSE)
    {
        /* Stop all CE schedule reboot timers */
        if (TIMEUTIL_IsTimerRunning(&f_ce_schedule_reboot_timer))
        {
            TIMEUTIL_ClearTimer(&f_ce_schedule_reboot_timer);
        }
        if (f_ce_reboot_window_timer_id != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_ce_reboot_window_timer_id);
            f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
        }
        if (f_ce_reboot_confirm_timer_id != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_ce_reboot_confirm_timer_id);
            f_ce_reboot_confirm_timer_id = INVALID_TIMER_ID;
        }
        if (f_ce_recording_wait_timer_id != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_ce_recording_wait_timer_id);
            f_ce_recording_wait_timer_id = INVALID_TIMER_ID;
        }
    }

    /* Call AutoStandbyRebootInit to start the appropriate timer */
    AutoStandbyRebootInit();

    EPGE_EXIT_DBG(("PMMSetCEScheduleRebootEnabled"));
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

/*********************Static functions*****************************************/

static void SetPMMState(_in_ PMM_STATE state)
{
    EPGE_DBG(("SetPMMState:current state[%d] new state[%d]", f_pmm_state, state));
    f_pmm_state = state;
}

static STATUS PMMStateHandler(void)
{
    EPGE_DBG(("PMMStateHandler:f_pmm_state [%d]", f_pmm_state));
    switch (f_pmm_state)
    {
    case PMM_START:
        TriggerCheckingScheduledJobs();
        break;
    case PMM_POSTPONE:
        StartStandbyWaitTimer(CLIENT_GetThresholdTimeInStandbyToStartActivity());
        break;
    case PMM_WAITING_FOR_TDT:
        EnterPowerSaveMode();
        break;
    default:
        break;
    }

    return OK;
}

/*******************************************************************************
 *  Function Name : ProcessAllScheduledJobs
 *
 *  Description   : Here start checking if any activity is scheduled from first
 *                  job and on finding appropriate job, start a timer to wait for
 *                  activity start time. If no activitiy is found, enter passive
 *                  standby state.
 *
 *  Arguments In  : void
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
static STATUS ProcessAllScheduledJobs(void)
{
    PMM_JOB_INFO  job_info = {{0}};
    BOOLEAN is_loaded = FALSE;
#ifdef FEATURE_PASSIVE_STANDBY
    ULONG active_to_passive_stdby_dur = 0;
#endif

    EPGE_DBG(("ProcessAllScheduledJobs"));

    /*start checking from SW download since it is first job*/
    job_info.job_data.job_id = JOB_ID_SW_DWLD;

    GetScheduledJobToStart(&job_info);

    if (job_info.job_data.job_id != JOB_ID_INVALID)
    {
        SetPMMState(PMM_IN_PROGRESS);
        ProcessJob(&job_info);
    }
    else
    {
        /*we don't have any activities pending in window duration*/
#ifdef FEATURE_HOUSEKEEPING
        /*consider HK hereafter only for wakeup reason.*/
        if (f_hk_reason != STB_WAKEUP_BY_ALARM)
        {
            f_hk_reason = STB_WAKEUP_BY_ALARM;
        }
#endif
#ifdef FEATURE_PASSIVE_STANDBY
        if (IsPassiveStandbySupported() && IsEnteringPassiveStandbyValid())
            CalculateActiveToPassiveStdbyWaitDuration(&active_to_passive_stdby_dur);

        /*Incase we are supposed to wait after finishing all activities, start a
        timer to wait otherwise move to next state.*/
        if (active_to_passive_stdby_dur != 0)
        {
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            /* If CPU thermal shutdown initiated the stand by activity, immediately transit to
                passive stand by mode as per requirement, hence setting duration to zero */
            if(cpu_thermal_shutdown_standby_flag == TRUE)
            {
                active_to_passive_stdby_dur = 0;
            }
#endif
            StartActive2PassiveStandbyTimer(active_to_passive_stdby_dur);
#ifdef FEATURE_DISK_SPINDOWN
            if (active_to_passive_stdby_dur > MIN_THRESHOLD_TIME_FOR_HDD_SPINDOWN)
            {
                EPGE_DBG(("ProcessAllScheduledJobs: Spinning down HDD "));
                PMM_SetHDDPowerNeed(XFALSE);
            }
#endif
            SetPMMState(PMM_IN_ACTIVE_TO_PASSIVE_STDBY_DURATION);
        }
        else
#endif
        {
            ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_loaded);

            if (!is_loaded)
            {
                SetPMMState(PMM_WAITING_FOR_TDT);
            }
            else
            {
                SetPMMState(PMM_FINISHED);
            }

            EPGE_DBG(("ProcessAllScheduledJobs: EnterPowerSaveMode"));
            EnterPowerSaveMode();
        }
    }
    return OK;
}

/*******************************************************************************
 *  Function Name : HandlePMMEventCheckNextJob
 *
 *  Description   :Once the current activity is finished, here start checking if
 *                 any activity is scheduled next. So start the activity check
 *                 from next activity in the activity list. If there is no next
 *                 activity scheduled in the window duration start next check
 *                 cycle because we are in middle of scheduled activities.
 *
 *  Arguments In  : _in_ PMM_PAYLOAD *payload
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
static STATUS HandlePMMEventCheckNextJob(_in_ PMM_PAYLOAD *payload)
{
    PMM_JOB_INFO job_info = {{0}};

    /*start checking from next event of payload as the event in payload just now
    * finished*/
    job_info.job_data.job_id = payload->job_id+1;

    GetScheduledJobToStart(&job_info);

    if (job_info.job_data.job_id != JOB_ID_INVALID)
    {
        ProcessJob(&job_info);
    }
    else
    {
        /* Once the JOB is completed from the JOB list, trigger from the start
           again, to make sure that there are no other JOB waiting to start */
        TriggerCheckingScheduledJobs();
    }

    return OK;
}

/*******************************************************************************
 *  Function Name : HandlePMMEventJobFinished
 *
 *  Description   :Once the PMM initiated activity is finished, we are expected
 *                 to receive this notification.Since the current activity is
 *                 finished, start checking from the next activity.
 *
 *  Arguments In  : _in_ PMM_PAYLOAD *payload
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
static STATUS HandlePMMEventJobFinished(_in_ PMM_PAYLOAD *payload)
{
    PMM_PAYLOAD pld = {0};

    f_current_job_info.job_status = JOB_STATUS_FINISHED;

    pld.event = PMM_EVENT_CHECK_NEXT_JOB;
    pld.job_id = f_current_job_info.job_data.job_id;
    APISendSelfEvent(AP_EV_MISC_PMM_EVENT, &pld, sizeof(PMM_PAYLOAD));

    return OK;
}

/*******************************************************************************
 *  Function Name : TriggerCheckingScheduledJobs
 *
 *  Description   : Function to Initiate checking of all scheduled activities from
 *                  start in the same order the activities are declared.
 *
 *  Arguments In  : void
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
static STATUS TriggerCheckingScheduledJobs(void)
{
    PMM_PAYLOAD pld = {0};

    EPGE_DBG(("TriggerCheckingScheduledJobs:"));

    ClearCurrentJobInfo();
    pld.event = PMM_EVENT_START_JOB_CHECK;
    APISendSelfEvent(AP_EV_MISC_PMM_EVENT, &pld, sizeof(PMM_PAYLOAD));

    return OK;
}

static void ProcessJob(_in_ PMM_JOB_INFO *current_job)
{
#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
    ULONG delay = 0;
#endif

    memcpy(&f_current_job_info, current_job, sizeof(PMM_JOB_INFO));
    EPGE_DBG(("ProcessJob:f_current_job_info: job_id[%d] time_to_start[%u]"
        "duration[%u]", f_current_job_info.job_data.job_id,
        f_current_job_info.job_data.time_to_start,
        f_current_job_info.job_data.duration));

    f_current_job_info.job_status = JOB_STATUS_CREATED;

    switch (f_current_job_info.job_data.job_id)
    {
    case JOB_ID_SW_DWLD:
#ifdef FEATURE_OPEN_APP_SUPPORT
        if (TRUE == CLIENT_IsSoftwareDownloadNotificationReq())
#endif /* FEATURE_OPEN_APP_SUPPORT */
        {
            StartStandbyJobTimer(f_current_job_info.job_data.time_to_start);
        }
        break;
#ifdef FEATURE_HOUSEKEEPING
    case JOB_ID_HOUSEKEEPING:
        StartStandbyJobTimer(f_current_job_info.job_data.time_to_start);
        HOUSEKEEPING_SetStatusCallback(HouseKeepingStatusListener);
        break;
#endif
#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined(FEATURE_DCSS_REPROGRAMMING)
    case JOB_ID_USER_RECORDING:
    case JOB_ID_USER_REMINDER:
    case JOB_ID_PUSH_BOOKING:
        delay = f_current_job_info.job_data.duration
        + f_current_job_info.job_data.time_to_start
        + PMM_XTV_JOB_FINISH_GUARD_TIME;

        StartStandbyJobTimer(delay);
        break;

   case JOB_ID_MSP_SESSION:
#if (defined FEATURE_IP_PDL) || (defined FEATURE_SYNC_AND_GO)
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
        PPM_SESSION_SetSessionCompletedCallback(SessionStatusListener);
#else
        SESSION_SetStatusCallback(SessionStatusListener);
#endif
#endif /* FEATURE_IP_PDL || FEATURE_SYNC_AND_GO*/
        break;

   case JOB_ID_CONTENT_STREAMING:
#ifdef FEATURE_CONTENT_STREAMING
        STREAMSTATE_SetContentStreamStopCallback(ContentStreamingStopListener);
#endif /* FEATURE_CONTENT_STREAMING */
        break;
#endif /* FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING */

    case JOB_ID_DCSS_SCAN:
       StartStandbyJobTimer(f_current_job_info.job_data.time_to_start);
       break;

    default:
        break;
    }
}

static void ClearCurrentJobInfo(void)
{
    EPGE_DBG(("ClearCurrentJobInfo: f_current_job_info.job_data.job_id[%d]",
        f_current_job_info.job_data.job_id));

    if (f_current_job_info.job_data.job_id != JOB_ID_INVALID)
    {
        if (f_current_job_info.job_status == JOB_STATUS_CREATED)
        TIMEUTIL_ClearTimer(&f_stdby_job_timer);
        memset(&f_current_job_info, 0, sizeof(PMM_JOB_INFO));
    }
}

static void StartStandbyJobTimer(_in_ ULONG delay)
{
    EPGE_DBG(("StartStandbyJobTimer:delay[%u]", delay));

    f_stdby_job_timer.delay         = delay;
    f_stdby_job_timer.timer_proc    = StandbyJobTimerProc;
    TIMEUTIL_SetTimer(&f_stdby_job_timer);
}

static STATUS StandbyJobTimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    DCSS_LNB_REPROGRAM_METHOD method = DCSS_LNB_REPROGRAM_METHOD_NONE;

    EPGE_DBG(("StandbyJobTimerProc:f_current_job_info.job_data.job_id[%d]",
        f_current_job_info.job_data.job_id));

    switch (f_current_job_info.job_data.job_id)
    {
    case JOB_ID_SW_DWLD:
        f_current_job_info.job_status = JOB_STATUS_STARTED;
        ENGAPISWDownloadSetSoftwareDownloadState(SW_DWLD_IMMEDIATE);
        break;
#ifdef FEATURE_HOUSEKEEPING
    case JOB_ID_HOUSEKEEPING:
        f_current_job_info.job_status = JOB_STATUS_STARTED;
        HOUSEKEEPING_Schedule(f_hk_reason, f_hk_activity_set_index);
        break;
#endif
#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined(FEATURE_DCSS_REPROGRAMMING)
    case JOB_ID_USER_RECORDING:
    case JOB_ID_USER_REMINDER:
    case JOB_ID_PUSH_BOOKING:
    case JOB_ID_MSP_SESSION:
    case JOB_ID_CONTENT_STREAMING:
        /*Unlike the other activities, if any of PVR activity is finished,
        * lets start a new cycle of check.REASON: once any of PVR activity is
        * finished,if there is another PVR activity in next window duration,
        * we might start timer till end of that activity, which might miss
        * any HK activity scheduled before the PVR activity.*/
        TriggerCheckingScheduledJobs();
        break;
#endif /* FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING */
    case JOB_ID_DCSS_SCAN:
        f_current_job_info.job_status = JOB_STATUS_STARTED;
        DVBSIM_SetDCSSScanStatusCallback(DCSSScanStatusListener);
        DVBSIM_IsDCSSLNBReprogramScanRequired(&method);
        if (OK != DVBSIM_TriggerDCSSLNBReprogramScan(method))
        {
            /* In failure cases immediately clear the job */
            DCSSScanStatusListener();
        }
        break;
    default:
        EPGE_DBG(("StandbyJobTimerProc:Default"));
        break;
    }

    return OK;
}

static void StartStandbyWaitTimer(_in_ ULONG delay)
{
    EPGE_DBG(("StartStandbyWaitTimer:delay in secs[%u] ",delay));
    f_stdby_wait_timer.delay = delay;
    f_stdby_wait_timer.timer_proc = StandbyWaitTimerProc;
    TIMEUTIL_SetTimer(&f_stdby_wait_timer);
}

static STATUS StandbyWaitTimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;

    EPGE_DBG(("StandbyWaitTimerProc:"));

    if (f_pmm_notification_handler != NULL)
    {
        EPGE_DBG(("StandbyWaitTimerProc: Notify application to check EPGE can"
        "start activities in standby"));
        status = f_pmm_notification_handler();
    }
    else
    {
        EPGE_DBG(("StandbyWaitTimerProc: Change PMM state -> PMM_START"));
        SetPMMState(PMM_START);
    }

    status = PMMStateHandler();

    return status;
}

/* Shutdown mode and passive standby modes are mutually exclusives states.
   In Shutdown mode(also called Passive Standby Off) case
       1. If system is in PVR mode and if disk spin down feature is enabled
          1.a. set client power need as false()
          1.b. wait for HD spin down
       2. If Passive standby feature is enabled and hardware supported
          2.a. call XINIT_XTV_Shutdown
          2.b. Set operating mode as SHUTDOWN_MODE with Core power manager module
          2.c. The power manager call will not return

   In Passive Standby mode (called passive standby suspend) Case:
       1. If system is in PVR mode.
          1.a set client power need as false(if disk spin down feature is enabled)
       2. If Passive standby feature is enabled and if hardware supported
          2.a. If system is in PVR mode, safely remove internal mass storage device(XINIT_RemoveDevice)
          2.b. Set operating mode as PASSIVE_STANDBY_MODE with Core power manager module
          2.c. The power manager call is blocking call & will return on wake up cause.
*/
static STATUS EnterPowerSaveMode(void)
{
    STATUS  status      = OK;
    BOOLEAN psb_supported = FALSE;
#ifdef FEATURE_PASSIVE_STANDBY
    ULONG   wakeup_time = 0;
    OPERATING_MODES power_save_mode = SHUTDOWN_MODE;
#endif
#if defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
    ULONG   total_wait_time = 0;
    OPERATING_MODES mode = NORMAL_MODE;
#endif
#ifdef FEATURE_DCSS_REPROGRAMMING
    UBYTE lnb_mode = 0;
    ULONG front_end_type = INVALID_FRONTEND;
    DCSS_REPROGRAMMING_STATUS scan_status = DCSS_STATUS_NONE;
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
    STORAGE_ODU_REPROGRAM_INFO odu_reprogram_info = {0};
    UBYTE current_stage_ver = INVALID_APP_ID;
#endif
    EPGE_DBG(("EnterPowerSaveMode"));
#ifdef FEATURE_HOUSEKEEPING
    ScheduleNextHouseKeeping();
#endif

    /*calculating the wakeup time before shutdown HDD*/
#ifdef FEATURE_PASSIVE_STANDBY
    psb_supported = IsPassiveStandbySupported();

    if (psb_supported && IsEnteringPassiveStandbyValid())
    {
        power_save_mode = CLIENT_GetPassiveStandbyMode();
        EPGE_DBG(("EnterPowerSaveMode mode = %d",power_save_mode));
        CalculateWakeupTime(&wakeup_time);
        f_time_to_wakeup = wakeup_time;



        if (power_save_mode == SHUTDOWN_MODE)
        {
            EnterShutdownPowerSaveMode();
        }
        else /* handle passive standby suspend mode */
        {
             status = EnterSuspendPowerSaveMode();
        }
    }
#endif /* FEATURE_PASSIVE_STANDBY */

    if (!psb_supported)
    {
#ifdef FEATURE_DISK_SPINDOWN
        EPGE_DBG(("EnterPowerSaveMode: Set HDD in power save mode"));
        status = PMM_SetHDDPowerNeed(XFALSE);
#endif /* FEATURE_DISK_SPINDOWN */

#ifdef  FEATURE_AUTO_STANDBY_REBOOT
        if(TRUE == IsAutoStandbyRebootRequire())
        {
            EPGE_DBG(("Max Box Up timer is already expied & standby type:%u",GeStandbyRebootType()));

            if(TRUE == f_random_reboot_timer_expired)
            {
                EPGE_DBG(("Rebooting in standby ..."));
                SaveLastTunedChannelAndReboot();
            }
            else
            {
                EPGE_DBG(("Starting Random timer for Reboot in standby"));

                /* this case can come for TDT/TOT acquired. Without TDT/TOT we would not
                 * calculated proper time. Once TDT/TOT collected, cancel the already running timer if any
                 * and start the timer with proper time*/
                if(INVALID_TIMER_ID != f_random_or_next_window_timer)
                {
                    TIMERUTIL_StopTimer(f_random_or_next_window_timer);
                    f_random_or_next_window_timer = INVALID_TIMER_ID;
                    EPGE_DBG(("stop the existing timer. TDT/TOT came..."));
                }

                total_wait_time = CalculateAutoStandbyRebootTime();

                if( TRUE == AutoStandby_IsRandomTimeWithinOperatingPeriod(
                                                total_wait_time + f_auto_standy_reboot_config.min_guard_time_in_standby_reboot))
                {
                    EPGE_DBG((" Total time to box reboot in standby:[%u]sec",total_wait_time));
                    /* convert into milli seconds as Timer expects as milli seconds */
                    TIMERUTIL_StartTimer(
                                    &f_random_or_next_window_timer,
                                    (total_wait_time * NUMBER_OF_MILLISECONDS_PER_SEC),
                                    (TIMER_CALLBACK)AutoStandbyRandomTimeRebootCallback,
                                    NULL);
                }
                else
                {
                    EPGE_DBG(("Registering timer for next auto standby duration"));
                    RegisterTimerForAutoStandbyWindowDuration( );
                }
            }
        }
        else
        {
            EPGE_DBG(("Auto Standby timer is not expied. PMM job is done"));

            APIGetSTBOperatingMode(&mode);

            if((mode == STANDBY_MODE) && ( TRUE == f_box_ran_for_minimum_up_time))
            {
                /* this case comes mean, we are not in auto standby window. So, register timer for that
                 * f_box_ran_for_minimum_up_time -> FALSE means, standby reboot timer will take care during that timer expire */
                RegisterTimerForAutoStandbyWindowDuration( );
            }
        }
#endif

#ifdef  FEATURE_DCSS_REPROGRAMMING
    status = ENGAPIStorageGetLNBMode(&lnb_mode);
    if ((lnb_mode == SUPER_LNB_DEVICE) && (status != ERROR))
    {
        status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
        if ((status != ERROR) && (front_end_type == SATELLITE_FRONTEND))
        {
            if(TRUE == f_random_dcss_reprogram_timer_expired)
            {

               EPGE_DBG(("Timer not required and alreday waitied enough time"));
               /* Function to check the dcss reprogramming dynamic or not. PAIT implementation used in case of dynamic dcss reprogramming */
               status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
               if ((dcss_reprogramming_config.dynamic_dcss_flag == TRUE) && (status == OK))
               {
                   /* For dynamic DCSS reprogrmming,user need to compare the last successfull stage version from NVRAM with current stage version from PAIT*/
                   status = STORAGE_API_GetODUReprogramInfo(&odu_reprogram_info);
                   if(status == OK)
                   {
                       if(current_stage_ver == INVALID_APP_ID)
                       {
                           status = PAIT_getActiveEpgAppID(&current_stage_ver);
                       }
                       if ((status == OK) &&(current_stage_ver != INVALID_APP_ID))
                       {
                          /* Current stage version and last successfull stage version not same then TS Scan required which fails and iniate the reprogramming */
                          if (odu_reprogram_info.dcss_last_successful_stage_version != current_stage_ver)
                          {
                              /* Calling DCSS Start Scan API*/
                              f_scan_call_from_middleware = TRUE;
                              status = ENGAPIDCSSStartTSScan();
                              if (status != ERROR)
                              {
                                  EPGE_DBG(("ENGAPIDCSSStartTSScan Success\n"));
                              }
                              else
                              {
                                 EPGE_ERROR_DBG(("ERROR: ENGAPIDCSSStartTSScan Failed\n"));
                              }
                          }
                          else
                          {
                             EPGE_DBG(("ENGAPIDCSSStartTSScan and reprogramming not required as last successfull stage version and current stage version are same\n"));
                          }
                       }
                       else
                       {

                          EPGE_ERROR_DBG(("ERROR: curent_stage_ver fetching  failed from PAIT\n"));
                       }

                   }
                   else
                   {
                         EPGE_ERROR_DBG(("ERROR: STORAGE_API_GetODUReprogramInfo failed\n"));
                   }
               }
               else
               {
                   status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
                   if((status == OK) && (dcss_reprogramming_config.ts_scan_in_standby == TRUE))
                   {
                       f_scan_call_from_middleware  =  TRUE;
                       /* Calling DCSS TS Scan API */
                       status = ENGAPIDCSSStartTSScan();
                       if (status != OK)
                       {
                           EPGE_ERROR_DBG(("ERROR: ENGAPIDCSSStartTSScan Scan failed\n"));
                       }
                   }
                   else
                   {
                       EPGE_DBG(("Not calling ENGAPIDCSSStartTSScan as TS scan in standby is not enabled\n"));
                   }
               }
            }
            else
            {
                /* if scan status is Sucess then no need to do SCAN and timer again on second standby */
                status = ENGAPIDCSSGetReprogrammingStatus(&scan_status);
                if(((scan_status == DCSS_TEST_STATUS_SUCCESS) || (scan_status == DCSS_REPROGRAMMING_STATUS_IN_PROGRESS)) && (status == OK))
                {
                    EPGE_DBG(("After reboot, if DSSS TS Scan is succes on standby (or) reprogramming under progress then no need do again timer and TS Scan on second time standby\n"));
                }
                else
                {
                   status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
                   if((status == OK) && (dcss_reprogramming_config.ts_scan_in_standby == TRUE))
                   {
                        total_wait_time = CalculateTotalStandbyTime();

                        EPGE_DBG((" Total time to start timer in standby:[%u]sec for dCSS",total_wait_time));

                        /* clear dcss random timer if it is already present */
                        if(f_dcss_random_timer != INVALID_TIMER_ID)
                        {
                            TIMERUTIL_StopTimer(f_dcss_random_timer);
                            f_dcss_random_timer = INVALID_TIMER_ID;
                            EPGE_DBG(("stopping f_dcss_random_timer. setting again dCSS timer[%u]sec", total_wait_time));
                        }

                        /* convert into milli seconds as Timer expects as milli seconds */
                        TIMERUTIL_StartTimer(
                                        &f_dcss_random_timer,
                                        (total_wait_time * NUMBER_OF_MILLISECONDS_PER_SEC),
                                        (TIMER_CALLBACK)DCSSStandbyRandomTimeRebootCallback,
                                        NULL);
                    }
                    else
                    {
                        EPGE_DBG(("Not starting DCSSStandbyRandomtimer as TSScan in standby is not enabled \n"));
                    }
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("DCSS Timer Not Set lnb_mode:%u status:%d", lnb_mode, status));
    }
#endif

        /*If passive standby not supported, let PMM be back in to initial state,
        * provided not waiting for TDT to start activities*/
        if (f_pmm_state == PMM_FINISHED)
        {
            SetPMMState(PMM_READY);
        }
    }

    return status;
}

#ifdef FEATURE_PASSIVE_STANDBY
static BOOLEAN IsSkipJob(_in_ ULONG job_index)
{
    BOOLEAN skip_job = TRUE;
    JOB_ID *client_job_list = NULL;
    UBYTE num_jobs = 0;
    UBYTE index = 0;

    CLIENT_GetStandbyJobListOnLongKeyPress(&client_job_list, &num_jobs);

    if (client_job_list != NULL)
    {
        for (index = 0; index < num_jobs; index++)
        {
            if (client_job_list[index] == job_index)
            {
                skip_job = FALSE;
            }
        }
    }

    return skip_job;
}
#endif

static void GetScheduledJobToStart(_in_out_ PMM_JOB_INFO *job_info)
{
    ULONG   job_index       = job_info->job_data.job_id;
    BOOLEAN found_job       = FALSE;

    while (job_index != JOB_ID_MAX)
    {
#ifdef FEATURE_PASSIVE_STANDBY
        /* On long standby key press handle only user triggered or
           client defined maintenence jobs. This is applicable only for
           Passsive Standby Suspend mode*/
        if ((PASSIVE_STANDBY_MODE == CLIENT_GetPassiveStandbyMode()) &&
            (SHUTDOWN_MODE == f_user_req_mode))
        {
            if (TRUE == IsSkipJob(job_index))
            {
                continue;
            }
        }
#endif /* FEATURE_PASSIVE_STANDBY */
        GetJobInfo(job_index, job_info);
        if (job_info->job_data.job_id != JOB_ID_INVALID)
        {
            if (TRUE == CheckIfThisJobScheduledToStart(job_info))
            {
                found_job = TRUE;
                break;
            }
        }
        job_index++;
    }

    if (found_job == FALSE)
    {
        job_info->job_data.job_id = JOB_ID_INVALID;
        EPGE_DBG(("GetScheduledJobToStart:No job found in window duration"));
    }
    EPGE_DBG(("GetScheduledJobToStart:found_job [%d] job_id[%d] ",
        found_job, job_info->job_data.job_id));
}

BOOLEAN CheckIfThisJobScheduledToStart(_in_ PMM_JOB_INFO *job_info)
{
    ULONG   min_duration    = CLIENT_GetPassiveStandbyWindow();
    BOOLEAN start_job       = FALSE;

    switch (job_info->job_data.job_id)
    {
#ifdef FEATURE_HOUSEKEEPING
    case JOB_ID_HOUSEKEEPING:
        /*If we already tried HK without time info, no need to try again*/
        if (f_hk_ran_on_time_unavailable != TRUE)
        {
            start_job = job_info->job_data.time_to_start < min_duration?TRUE:FALSE;
        }
        break;
#endif
    case JOB_ID_SW_DWLD:
#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined(FEATURE_DCSS_REPROGRAMMING)
    case JOB_ID_USER_RECORDING:
    case JOB_ID_USER_REMINDER:
    case JOB_ID_PUSH_BOOKING:
    case JOB_ID_MSP_SESSION:
    case JOB_ID_CONTENT_STREAMING:
#endif /*  FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING */
    case JOB_ID_DCSS_SCAN:
        start_job = job_info->job_data.time_to_start < min_duration?TRUE:FALSE;

#ifdef FEATURE_AUTO_STANDBY_REBOOT
        if(TRUE == IsAutoStandbyRebootRequire())
        {
            start_job = (job_info->job_data.time_to_start < f_auto_standy_reboot_config.min_guard_time_in_standby_reboot) ? TRUE:FALSE;
            EPGE_DBG(("Auto Standby timer already expied and  start_job:%u", start_job));
        }
        else
        {
            EPGE_DBG(("Auto Standby timer is not expied"));
        }
#endif

        break;
    default:
        break;
    }

    return start_job;
}

/*Get Job info from corresponding modules*/
static void GetJobInfo(_in_ JOB_ID job_id, _out_ PMM_JOB_INFO *job_info)
{
    BOOLEAN is_valid = FALSE;

    job_info->job_data.time_to_start = 0;
    job_info->job_data.job_id = job_id;
    job_info->job_data.duration = 0;

    switch (job_id)
    {
    case JOB_ID_SW_DWLD:
        SWDOWNLOAD_GetSoftwareDownloadScheduleInfo(&job_info->job_data.time_to_start,
            &is_valid);
        break;

#ifdef FEATURE_HOUSEKEEPING
    case JOB_ID_HOUSEKEEPING:
        is_valid = CheckForHouseKeeping (job_info);
        break;
#endif

#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
        case JOB_ID_USER_RECORDING:
            is_valid = CheckForUserRecording (job_info);
            break;

        case JOB_ID_USER_REMINDER:
            is_valid = CheckForUserReminder (job_info);
            break;

        case JOB_ID_PUSH_BOOKING:
            is_valid = CheckForPushBooking(job_info);
            break;

        case JOB_ID_MSP_SESSION:
#if (defined FEATURE_IP_PDL) || (defined FEATURE_SYNC_AND_GO)
            is_valid = CheckForActiveSession();
#endif /*FEATURE_IP_PDL || FEATURE_SYNC_AND_GO*/
            break;

        case JOB_ID_CONTENT_STREAMING:
#ifdef FEATURE_CONTENT_STREAMING
            is_valid = STREAMSTATE_IsContentStreamingActive();
#endif /* FEATURE_CONTENT_STREAMING */
            break;
#endif /* FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING */

        case JOB_ID_DCSS_SCAN:
            is_valid = CheckForDCSSScan(job_info);
            break;

        default:
            EPGE_ERROR_DBG(("GetJobInfo: This Job id not exist. Invalid parameter"));
            break;
    }

    if (!is_valid)
        job_info->job_data.job_id = JOB_ID_INVALID;

    EPGE_DBG(("GetJobInfo:job_id[%d] is_valid[%d] time_to_start[%u]duration[%u]",
        job_id, is_valid, job_info->job_data.time_to_start, job_info->job_data.duration));
}

#ifdef FEATURE_PASSIVE_STANDBY

static BOOLEAN IsCableModemLANPortConnected(void)
{
    STATUS status = ERROR;
    BOOLEAN connected = FALSE;
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {{0}};

    status = APIGetDiagnosticParameter(STB_CM_LANPORT_CONNECTION_STATUS, &diagnostic_parameter);
    if (OK == status)
    {
        connected = diagnostic_parameter.cm_lanport_connection_status;
    }

    EPGE_DBG(("IsCableModemLANPortConnected: %d", connected));
    return connected;
}

static BOOLEAN IsEnteringPassiveStandbyValid(void)
{
    BOOLEAN valid = FALSE;

    if (IsCableModemLANPortConnected() == FALSE)
    {
        valid = TRUE;
    }

    EPGE_DBG(("IsEnteringPassiveStandbyValid: %d", valid));
    return valid;
}

/*consider both H/W support and user option to conclude if STB supports passive stdby*/
static BOOLEAN IsPassiveStandbySupported(void)
{
    STATUS status = ERROR;
    BOOLEAN supported = FALSE;
    DEVICE_CAPABILITY power_dev_cap = {0};
    NVRAM_PSB_SETTINGS psb_settings = {0};
    ULONG required_dev_low_power_mode = POWER_MODE_SHUTDOWN_SUPPORT;

    status  = APIGetDeviceCapability (DEVICE_POWER, 0, &power_dev_cap);

    if (PASSIVE_STANDBY_MODE == CLIENT_GetPassiveStandbyMode())
    {
        required_dev_low_power_mode = POWER_MODE_PASSIVE_STANDBY_SUPPORT;

    }
    /* Consider User option from NVRAM for automatically entering passive standby*/
    if ((OK == status) && (power_dev_cap.device_info.power_info.low_power_standby_supported & required_dev_low_power_mode))
    {
        status = STORAGE_GetPassiveStandbySettings(&psb_settings);

        if ((f_user_req_mode == STANDBY_MODE) && (psb_settings.psb_enabled == TRUE) && (OK == status))
        {
            supported = TRUE;
        }
        /*ULive01483055 [COMP-QC-CI-107-Phase 3.1]STB failed to go to passive
          standby mode via long standby button press when configuration set Disabled*/
        else if ((f_user_req_mode == SHUTDOWN_MODE) && (CLIENT_EnterPassiveStandByAlwaysOnLongKeyPress() == TRUE))
        {
            supported = TRUE;
        }
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
        /* For thermal shutdown case, irrespective of the user setting for power savings STB should go to passive standby if H/W supports . */
        else if(cpu_thermal_shutdown_standby_flag == TRUE)
        {
            supported = TRUE;
        }
#endif
    }

    EPGE_DBG(("IsPassiveStandbySupported: %d", supported));
    return supported;
}

static void GetEarliestJobStartTime(_out_ ULONG *earliest_time, _out_ BOOLEAN *found_job)
{
    UBYTE   job_id          = JOB_ID_SW_DWLD;
    PMM_JOB_INFO job_info = {{0}};

    *found_job = FALSE;
    *earliest_time = 0;

    while (job_id != JOB_ID_MAX)
    {
        GetJobInfo(job_id, &job_info);
        if (job_info.job_data.job_id != JOB_ID_INVALID)
        {
            if ((*earliest_time == 0) ||
                (*earliest_time > job_info.job_data.time_to_start))
            {
                *earliest_time = job_info.job_data.time_to_start;
            }
            *found_job = TRUE;
        }
        job_id++;
    }

    EPGE_DBG(("GetEarliestJobStartTime:*found_job[%d]*earliest_time[%u]",
        *found_job, *earliest_time));
}

static void CalculateWakeupTime(_in_ ULONG *time_wakeup)
{
    ULONG   earliest_time   = 0;
    ULONG   max_duration    = CLIENT_GetMaxPassiveStandbyDuration();
    ULONG   guard_duration  = CLIENT_GetSTBWakeUpGuardDuration();
    BOOLEAN found_job       = FALSE;
    STATUS status = ERROR;
    DEVICE_CAPABILITY power_dev_cap = {0};

    EPGE_DBG(("CalculateWakeupTime:"));
    if (f_pmm_state != PMM_WAITING_FOR_TDT)
    {
        GetEarliestJobStartTime(&earliest_time, &found_job);
        status = APIGetDeviceCapability (DEVICE_POWER, 0, &power_dev_cap);

        if (status == OK)
        {
            max_duration = (max_duration < power_dev_cap.device_info.power_info.max_alarm_duration)?
                max_duration:power_dev_cap.device_info.power_info.max_alarm_duration;
        }
        if (!found_job || earliest_time > max_duration)
        {
            earliest_time = max_duration;
        }

        if (earliest_time > guard_duration)
            earliest_time = earliest_time - guard_duration;
    }
    else
    {
        EPGE_DBG(("CalculateWakeupTime:Current time info not available. Using"
        " Default wakeup time"));
        earliest_time = CLIENT_GetDefaultPassiveStandbyDuration();
    }
    *time_wakeup = earliest_time;
    EPGE_DBG(("CalculateWakeupTime: wakeup_time[%u]", *time_wakeup));
}

static void CalculateActiveToPassiveStdbyWaitDuration(_out_ ULONG *duration)
{
    STATUS status = ERROR;
    ULONG wakeup_time = 0;
    ULONG time_diff = 0;
    ULONG current_time = 0;
    LONG duration_in_active_standby = 0;
    LONG active_to_passive_stdby_dur = 0;
    NVRAM_PSB_SETTINGS psb_settings = {0};

    if ((f_waiting_done == FALSE) && (f_user_req_mode != SHUTDOWN_MODE))
    {
        status = STORAGE_GetPassiveStandbySettings(&psb_settings);
        if (status == OK)
        {
            active_to_passive_stdby_dur = psb_settings.active_to_passive_stdby_dur;
            status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);

            if (status == OK)
            {
                duration_in_active_standby = current_time - f_standby_entered_time;
                active_to_passive_stdby_dur =
                    active_to_passive_stdby_dur - duration_in_active_standby;

                if (active_to_passive_stdby_dur < 0)
                {
                    active_to_passive_stdby_dur = 0;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("CalculateActiveToPassiveStdbyWaitDuration: Get "
                    "Current UTC Time Failed"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CalculateActiveToPassiveStdbyWaitDuration: Passive "
                "standby settings is not set in NVRAM"));
        }

        if (active_to_passive_stdby_dur != 0)
        {
            /*Get the earliest activity's duration left to start, compare with the
            * active to passive(a2p) duration. If there is a activity scheduled within
            * a2p duration, then start timer till that, otherwise, take the entire
            * a2p duration */
            CalculateWakeupTime(&wakeup_time);
            if (wakeup_time != 0)
            {
                time_diff = (wakeup_time > active_to_passive_stdby_dur) ?
                    active_to_passive_stdby_dur : wakeup_time;
            }
            else
            {
                time_diff = active_to_passive_stdby_dur;
            }
            EPGE_DBG(("CalculateActiveToPassiveStdbyWaitDuration: STB to wakeup"
                " in [%d] active_to_passive_stdby_dur[%d]time_diff[%d]", wakeup_time,
                active_to_passive_stdby_dur, time_diff));
        }
    }

    *duration = time_diff;
    EPGE_DBG(("CalculateActiveToPassiveStdbyWaitDuration:duration[%d]", *duration));
}

static STATUS EnterShutdownPowerSaveMode(void)
{
    STATUS status = ERROR;

#ifdef FEATURE_DISK_SPINDOWN
    EPGE_DBG(("EnterShutdownPowerSaveMode: Set HDD in power save mode"));
    status = PMM_SetHDDPowerNeed(XFALSE);
    if (OK == status)
    {
        SetPMMState(PMM_WAITING_FOR_HDD_OFF);
        /*Lets wait for HDD notification and remember the time we calculated
        * the wakeup time. On getting the HDD powered off notification, we need
        * to adjust our STB wakeup calculation with this notification arrived time*/
        EPGE_DBG(("EnterPowerSaveMode: Wait for HDD powered off notification"));
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(&f_wakeup_calc_time);
        PMM_StartHDDPowerReqResponseTimer(PMM_HandleHDDState);
    }
    else
    {
        STBShutDown(SHUTDOWN_MODE, f_time_to_wakeup);
    }
#else
    STBShutDown(SHUTDOWN_MODE, f_time_to_wakeup);
#endif /* FEATURE_DISK_SPINDOWN */
}

static STATUS EnterSuspendPowerSaveMode(void)
{
    STATUS status = OK;
    XSTATUS xstatus = XSTATUS_OK;
    XINIT_STATE system_state = E_XINIT_STATE_NONE;

#ifdef FEATURE_DISK_SPINDOWN
    EPGE_DBG(("EnterSuspendPowerSaveMode: Set HDD in power save mode"));
    status = PMM_SetHDDPowerNeed(XFALSE);
#endif /* FEATURE_DISK_SPINDOWN */
    XTVAPPINIT_GetXTVSystemState(&system_state);
    EPGE_DBG(("EnterSuspendPowerSaveMode: XTV state[%d]", system_state));

    if ((E_XINIT_STATE_PVR_MODE == system_state) ||
        (E_XINIT_STATE_PVR_INITIALIZED == system_state))
    {
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
        xstatus = XTVPLUGGABLEDEVICE_RemoveMassStorageDevice();
#endif
        /* Start timer. If HDD safe removal doesn't happen then
           enter shutdown mode */
        if (XSTATUS_ASYNCHRONOUS == xstatus)
        {
            ENGAPIAppBaseGetCurrentUTCTimeAsLong(&f_wakeup_calc_time);
            StartHDDSafeRemoveTimer();
            SetPMMState(PMM_WAITING_FOR_HDD_REMOVED_NOTIFICATION);
        }
        else if (XSTATUS_OK == xstatus)
        {
            EnterPassiveStandbySuspend();
        }
        else
        {
            status = ERROR;
        }
    }
    else /* STB in Live mode */
    {
        status = EnterPassiveStandbySuspend();
    }

    EPGE_DBG(("EnterSuspendPowerSaveMode: status = %d",status));

    return status;
}

static STATUS STBShutDown(_in_ OPERATING_MODES mode, _in_ ULONG wakeup_time)
{
    STATUS status = ERROR;

    EPGE_DBG(("STBShutDown: Entering %d mode...Will wake up in %u secs",
            mode, wakeup_time));

#if (defined FEATURE_IP_PDL) || (defined FEATURE_SYNC_AND_GO)
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
        /* Deregistering the session callback */
        PPM_SESSION_SetSessionCompletedCallback(NULL);
#else
        SESSION_SetStatusCallback(NULL);
#endif
#endif /* FEATURE_IP_PDL || FEATURE_SYNC_AND_GO*/

    /* Shuting down the XTV in case of shutdown. Not required for passive standby
       suspend. In case of suspend core power manager will notify XTV*/
    if (SHUTDOWN_MODE == mode)
    {
        XTVSIM_XTVShutdown();
    }

    status = SYSTEM_ToggleFrontPanelLED(FEATURE_ID_PASSIVE_STANDBY,SHUTDOWN_MODE);
    EPGE_DBG(("SYSTEM_ToggleFrontPanelLED returned. Status = %d", status));

    /* In case of SHUTDOWN_MODE Core API doesn't return.
       In case of PASSIVE_STANDBY_MODE Core API is blocking call and returns
       on wake up cause */
    status = APISetSTBOperatingMode(mode, wakeup_time);
    if(OK != status)
    {
        EPGE_ERROR_DBG(("STBShutDown:oops!failed to enter shutdown mode:status[%d]",
        status));
    }

    return status;
}

static void StartActive2PassiveStandbyTimer(_in_ ULONG delay)
{
    EPGE_DBG(("StartActive2PassiveStandbyTimer:delay[%u]", delay));

    f_passive_standby_timer.delay = delay;
    f_passive_standby_timer.timer_proc = Active2PassiveStandbyTimerProc;
    TIMEUTIL_SetTimer(&f_passive_standby_timer);
}

static void ClearActive2PassiveStandbyTimer(void)
{
    f_waiting_done = FALSE;
    TIMEUTIL_ClearTimer(&f_passive_standby_timer);
    EPGE_DBG(("ClearActive2PassiveStandbyTimer"));
}

static STATUS Active2PassiveStandbyTimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;

 #ifdef FEATURE_DISK_SPINDOWN
    ULONG power_status = 0;
 #endif

    EPGE_DBG(("Active2PassiveStandbyTimerProc"));
    f_waiting_done = TRUE;

#ifdef FEATURE_DISK_SPINDOWN

    status = XTVSIM_GetHDDPowerState (CLIENT_GetHDDSpinDownDeviceID (), &power_status);

    if ((OK == status) && (power_status != E_DEVICEMAN_POWER_STATE_ON) && (OK == PMM_SetHDDPowerNeed(XTRUE)))
    {
        SetPMMState(PMM_WAITING_FOR_HDD_ON);
        PMM_StartHDDPowerReqResponseTimer(PMM_HandleHDDState);
        EPGE_DBG(("Active2PassiveStandbyTimerProc: PMM state set to PMM_WAITING_FOR_HDD_ON"));
    }
    else
#endif
    {
        SetPMMState(PMM_START);
        status = PMMStateHandler();
    }
    return status;
}

static void AdjustWakeUptime(void)
{
    ULONG time_dif = 0;
    ULONG cur_time = 0;
    BOOLEAN is_loaded = FALSE;

    ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_loaded);
    /*revise the wakeup time calculation only if time information is available*/
    if (is_loaded)
    {
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(&cur_time);
        time_dif = cur_time - f_wakeup_calc_time;
        f_time_to_wakeup -= time_dif;
    }
    else
    {
        EPGE_DBG(("PMM_HandleHDDState:TDT not loaded.Hence not revising the"
                " time to wakeup."));
    }
}

static void StartHDDSafeRemoveTimer(void)
{
    f_hdd_remove_wait_timer.delay = EPGE_HDD_REMOVE_TIMEOUT_DURAION_IN_SEC;
    f_hdd_remove_wait_timer.timer_proc = ShutDownProc;
    TIMEUTIL_SetTimer(&f_hdd_remove_wait_timer);
}

static void ClearHDDSafeRemoveTimer(void)
{
    TIMEUTIL_ClearTimer(&f_hdd_remove_wait_timer);
}

static STATUS ShutDownProc(_in_ TIMEUTIL_TIMER *lock_timer)
{
     AdjustWakeUptime();
     EPGE_DBG(("ShutDownProc: TIMEOUT happend for HDD removal: calling STBShutDown"));
     /*Don't notify EPG*/
     STBShutDown(SHUTDOWN_MODE, f_time_to_wakeup);

     return OK;
}

static STATUS EnterPassiveStandbySuspend(void)
{
    STATUS status = ERROR;

    /* Notify EPG */
    if (NULL != f_pss_notification_handler)
    {
        EPGE_DBG(("EnterPassiveStandbySuspend : Notify EPG"));
        f_pss_notification_handler(SHUTDOWN_MODE);
    }
    /* Call standby handler routines */
    InvokePassiveStandbyRoutines(SHUTDOWN_MODE);
    SetPMMState(PMM_POWER_SAVE_MODE);
    ClearActive2PassiveStandbyTimer();
    /* STBShutDown is blocking call. STB wakesup after f_time_to_wakeup or
       on standby key press.*/
    status = STBShutDown(PASSIVE_STANDBY_MODE, f_time_to_wakeup);
    if (OK == status)
    {
        status = HandleWakeup();
    }

    return status;
}

static STATUS HandleWakeup(void)
{
    STATUS status = OK;
    PASSIVE_STANDBY_PAYLOAD pld = {0};

   // f_hk_reason = STB_WAKEUP_BY_ALARM; May not required handle in processallscheduledjobs
    /* On wakeup from suspend do self post to break the context */
    pld.event = PASSIVE_STANDBY_EVENT_WAKEUP;
    status = APISendSelfEvent(AP_EV_MISC_PASSIVE_STANDBY, &pld, sizeof(PASSIVE_STANDBY_PAYLOAD));

    if (OK != status)
    {
        /* reboot the box if self posting fails */
        APIResetSTB();
    }
    return status;
}

static STATUS HandlePassiveStandbyWakeup(void)
{
    STATUS status = OK;
    XSTATUS xstatus = XSTATUS_OK;

    SetPMMState(PMM_READY);
    /* STB wakeup from passive standby suspend. PMM_Init will handle next
       operating mode change */
    status = PMM_Init();
    /* Call standby handler routines */
    InvokePassiveStandbyRoutines(STANDBY_MODE);
    if (NORMAL_MODE == f_user_req_mode)
    {
        /* Operating mode changed from standby to normal. Notify dependent modules */
        /*TODO: BDH: The same function is called in system.c. Check the flow */
        SYSTEM_NotifySTBOperatingModeToOtherModules(f_user_req_mode);
    }
#ifdef FEATURE_XTV_TWO_STEP_INIT
       /* Provide the PVR permission irrespective of box mode */
       xstatus = XTVAPPINIT_EnableMode(XINIT_MODE_FULL_PVR, TRUE);
       EPGE_DBG(("HandlePassiveStandbyWakeup: XTVAPPINIT_EnableMode"
       ":xstatus = %u", xstatus));
#endif
    /*Notify EPG*/
    if (NULL != f_pss_notification_handler)
    {
        EPGE_DBG(("HandlePassiveStandbyWakeup : Notify EPG"));
        f_pss_notification_handler(STANDBY_MODE);
    }

    return status;
}

static STATUS InvokePassiveStandbyRoutines(_in_ OPERATING_MODES mode)
{
    XTVAPPINIT_HandlePassiveStandby(mode);
    VIDEOGUARD_HandlePassiveStandby(mode);

#ifdef FEATURE_PLUGGABLE_DEVICE
    PLUGGABLEDEVICE_HandlePassiveStandby(mode);
#endif

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    WIFI_HandlePassiveStandby(mode);
#endif

    APPBASE_HandlePassiveStandby(mode);

#ifdef FEATURE_BMAIL
    BMAIL_HandlePassiveStandby(mode);
#endif
}

#endif /* FEATURE_PASSIVE_STANDBY */

#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)

static BOOLEAN CheckForUserRecording(_out_ PMM_JOB_INFO *job_info)
{
    BOOLEAN             is_valid = FALSE;
    XTV_EVENT_FILTER  xtv_filter = {0};
    XLONG             guard_time = 0;
    STATUS                status = ERROR;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    if (SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif/* FEATURE_XTV_TWO_STEP_INIT */
    {
        xtv_filter.xtv_evt_filter_mask =    XTV_EVENT_FILTER_XFILTER_MASK |
                                            XTV_EVENT_FILTER_XSORT_MASK |
                                            XTV_EVENT_FILTER_DATA_MASK;
        xtv_filter.xtv_evt_filter_xfilter_type
                            = XTV_EVENT_XFILTER_TYPE_BY_EVENT_STATUS;
        xtv_filter.xtv_evt_filter_xsort_type
                            = XTV_EVENT_XSORT_TYPE_START_TIME;
        xtv_filter.xtv_evt_filter_data
                            = F_XEVENT_STAT_FILTER_DATA_RECORDING |
                            F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDING |
                            F_XEVENT_STAT_FILTER_DATA_RECORDING_IN_START_REQ;

        status = XTVEIM_GetCurrentXTVEventInfo(&xtv_filter, &is_valid,
                                &(job_info->job_data.time_to_start),
                                &(job_info->job_data.duration));

        if (is_valid)
        {
            XTVCONTROL_GetRecordGuardTime(START_EXTENSION, &guard_time);

            guard_time = (guard_time/NUMBER_OF_MILLISECONDS_PER_SEC);

            if (job_info->job_data.time_to_start > guard_time)
            {
                job_info->job_data.time_to_start -= guard_time;
            }

            XTVCONTROL_GetRecordGuardTime(END_EXTENSION, &guard_time);

            guard_time = (guard_time/NUMBER_OF_MILLISECONDS_PER_SEC);

            job_info->job_data.duration += guard_time;
        }
        else
        {
#ifdef ENABLE_EMD_SUPPORT
            xtv_filter.xtv_evt_filter_xsort_type =   XTV_EVENT_XSORT_TYPE_START_TIME;
            xtv_filter.xtv_evt_filter_data = F_XEVENT_STAT_FILTER_DATA_RECORD;
            xtv_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_BY_EVENT_STATUS;
            status = XTVEIM_GetCurrentXTVEventInfo(&xtv_filter, &is_valid,
                                &(job_info->job_data.time_to_start),
                                &(job_info->job_data.duration));
#else
            xtv_filter.xtv_evt_filter_xfilter_type = E_XFILTER_BY_EVENT_STATUS;
            xtv_filter.xtv_evt_filter_xsort_type =   E_XSORT_TIME;
            xtv_filter.xtv_evt_filter_data = F_XEVENT_STAT_FILTER_DATA_RECORD;
            status = XTVEIM_GetNextXTVEventInfo(&xtv_filter, &is_valid,
                            &(job_info->job_data.time_to_start));
#endif
        }
    }
    EPGE_DBG(("CheckForUserRecording: is_valid=%d", is_valid));
    return is_valid;
}

static BOOLEAN CheckForUserReminder (_out_ PMM_JOB_INFO *job_info)
{
    BOOLEAN            is_valid = FALSE;
    XTV_EVENT_FILTER xtv_filter = {0};
    STATUS               status = ERROR;

    if (CLIENT_ConsiderReminderInStandby())
    {
        xtv_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK |
                                           XTV_EVENT_FILTER_XSORT_MASK;
        xtv_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_REMIND;
        xtv_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;

        status = XTVEIM_GetCurrentXTVEventInfo(&xtv_filter, &is_valid,
                                &(job_info->job_data.time_to_start),
                                &(job_info->job_data.duration));
    }
    EPGE_DBG(("CheckForUserReminder: is_valid=%d", is_valid));
    return is_valid;
}

static BOOLEAN CheckForPushBooking(_out_ PMM_JOB_INFO *job_info)
{
    BOOLEAN            is_valid = FALSE;

#ifdef FEATURE_XPUSH
    XTV_EVENT_FILTER xtv_filter = {0};
    XLONG            guard_time = 0;
    STATUS               status = ERROR;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    if (SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif/* FEATURE_XTV_TWO_STEP_INIT */
    {
        xtv_filter.xtv_evt_filter_mask =    XTV_EVENT_FILTER_XFILTER_MASK |
                                            XTV_EVENT_FILTER_XSORT_MASK |
                                            XTV_EVENT_FILTER_DATA_MASK;
        xtv_filter.xtv_evt_filter_xfilter_type
                            = XTV_EVENT_XFILTER_TYPE_XPUSH_BY_EVENT_STATUS;
        xtv_filter.xtv_evt_filter_xsort_type
                                = XTV_EVENT_XSORT_TYPE_START_TIME;
        xtv_filter.xtv_evt_filter_data
                            = F_XEVENT_STAT_FILTER_DATA_RECORDING |
                            F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDING |
                            F_XEVENT_STAT_FILTER_DATA_RECORDING_IN_START_REQ;

        status = XTVEIM_GetCurrentXTVEventInfo(&xtv_filter, &is_valid,
                                        &(job_info->job_data.time_to_start),
                                        &(job_info->job_data.duration));

        if (is_valid)
        {
            XTVCONTROL_GetRecordGuardTime(START_EXTENSION, &guard_time);

            guard_time = (guard_time/NUMBER_OF_MILLISECONDS_PER_SEC);

            if (job_info->job_data.time_to_start > guard_time)
            {
                job_info->job_data.time_to_start -= guard_time;
            }

            XTVCONTROL_GetRecordGuardTime(END_EXTENSION, &guard_time);

            guard_time = (guard_time/NUMBER_OF_MILLISECONDS_PER_SEC);

            job_info->job_data.duration += guard_time;
        }
        else
        {
            xtv_filter.xtv_evt_filter_xfilter_type
                                            = E_XFILTER_XPUSH_BY_EVENT_STATUS;
            xtv_filter.xtv_evt_filter_data = F_XEVENT_STAT_FILTER_DATA_RECORD;
            status = XTVEIM_GetNextXTVEventInfo(&xtv_filter, &is_valid,
                                        &(job_info->job_data.time_to_start));
        }
    }

#endif

    EPGE_DBG(("CheckForPushBooking: is_valid=%d", is_valid));
    return is_valid;
}

#if (defined FEATURE_IP_PDL) || (defined FEATURE_SYNC_AND_GO)
static BOOLEAN CheckForActiveSession(void)
{
    BOOLEAN            is_valid = FALSE;


    STATUS               status = ERROR;
    SESSION_LIST_FILTER session_list_filter = {0};

#ifdef FEATURE_XTV_TWO_STEP_INIT
    if (SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif/* FEATURE_XTV_TWO_STEP_INIT */
    {
        session_list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
        /* Set the session type to undefined, which will return all
        type of sessions(PDL+Transcode+Transfer) */
        session_list_filter.session_type = E_UNDEFINED_MEDIA_SESSION;
        status = GetSessionInfo(&session_list_filter, &is_valid);
    }
    EPGE_DBG(("CheckForActiveSession:is_valid[%d]", is_valid));
    return is_valid;
}

/* This function is called on the completion of the session */
static void SessionStatusListener(void)
{
    PMM_PAYLOAD  pld = {0};

    f_session_list_size = f_session_list_size -1;

    if(f_session_list_size == 0)
    {
        pld.job_id = f_current_job_info.job_data.job_id;
        pld.event = PMM_EVENT_JOB_FINISHED;
        APISendSelfEvent(AP_EV_MISC_PMM_EVENT, &pld, sizeof(PMM_PAYLOAD));
    }
}

static STATUS GetSessionInfo(_in_ SESSION_LIST_FILTER *session_list_filter,
                                        _out_ BOOLEAN *is_valid)
{
    STATUS status = ERROR;
    List session_list = 0;
    ULONG session_index = 0;
    ULONG property_value = 0;
    ULONG session_list_size = 0;
    MEDIA_SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;

    *is_valid = FALSE;
    status = ENGAPISessionGetSessionList(session_list_filter, &session_list);
    session_list_size = List_GetNumberOfItems(session_list);
    EPGE_DBG(("GetSessionInfo:session_list_size[%d] status[%d]",
        session_list_size, status));
    f_session_list_size = session_list_size;

    if ((status == OK) && (session_list_size > 0))
    {
        session_handle = (MEDIA_SESSION_HANDLE)List_GetDataAtIndex(session_list,
                            session_index);
        for (session_index = 0; ((session_handle != INVALID_SESSION_HANDLE)
            && (session_index < f_session_list_size)); session_index++)
        {
            status = ENGAPISessionGetSessionProperty(session_handle,
                    E_SESSION_PROP_STATE, &property_value);
            EPGE_DBG(("GetSessionInfo:property_value[%d] status[%d]",
                property_value, status));
            if (property_value == E_SESSION_STATE_SUSPENDED)
            {
                status = ENGAPISessionGetSessionProperty(session_handle,
                    E_SESSION_PROP_SUSPEND_REASON, &property_value);

                if (property_value == E_SUSPEND_REASON_STOPPED_BY_USER)
                {
                    session_list_size--;
                }
            }
            session_handle = (MEDIA_SESSION_HANDLE)List_GetNext(session_list);
        }
        f_session_list_size = session_list_size;
        if (f_session_list_size != 0)
        {
            *is_valid = TRUE;
        }
        status = ENGAPISessionDestroySessionList(session_list_filter);
    }
    EPGE_DBG(("GetSessionInfo:is_valid[%d] status[%d]", *is_valid, status));
    return status;
}

#endif /* FEATURE_IP_PDL || FEATURE_SYNC_AND_GO */

#endif /* FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING  */

#ifdef FEATURE_HOUSEKEEPING
static void HouseKeepingStatusListener(_in_ HOUSE_KEEPING_STATE hk_status)
{
    PMM_PAYLOAD     pld     = {0};

    EPGE_DBG(("HouseKeepingStatusListener:hk_status[%d]", hk_status));

    if ((hk_status == HK_FINISHED) || (hk_status == HK_CANCELLED))
    {
        BOOLEAN is_loaded = FALSE;

        pld.job_id = f_current_job_info.job_data.job_id;
        pld.event = PMM_EVENT_JOB_FINISHED;
        APISendSelfEvent(AP_EV_MISC_PMM_EVENT, &pld, sizeof(PMM_PAYLOAD));
        ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_loaded);

        if (!is_loaded)
        {
            /*On completion of HK, if time info is unavailable, regardless of HK
            reason, we shall be asked to start HK activity now. To avoid that
            remember we finished HK on TDT unavailable scenario, so that don't
            try to run it again*/
            f_hk_ran_on_time_unavailable = TRUE;
        }
        /* Finished HK activities now and next HK activity will be for configured
        time, So change the reason here. Also this takes care incase Appl cancels
        HK, we don't notify again the same activity set*/
        f_hk_reason = STB_WAKEUP_BY_ALARM;
    }
}

static void ScheduleNextHouseKeeping(void)
{
    ULONG time_to_start = 0;
    ULONG guard_duration = CLIENT_GetSTBWakeUpGuardDuration();
    LONG delay         = 0;
    UBYTE activity_set_index = 0;


    if (f_pmm_state != PMM_WAITING_FOR_TDT)
    {
        HOUSEKEEPING_GetActivitySet(f_hk_reason, &activity_set_index, &time_to_start);
        delay = time_to_start - guard_duration ;

        EPGE_DBG(("ScheduleNextHouseKeeping: next HK scheduled in [%lu] secs",
            time_to_start));
        if ((activity_set_index != INVALID_ACTIVITY_INDEX) && (time_to_start > 0) && (delay > 0))
        {
            /*Starting a timer for next housekeeping here. On timeout, lets handle
            *in same way as is done for entering standby.Hence adding guradtime.*/

            f_hk_timer.delay        = (ULONG)delay;
            f_hk_timer.timer_proc   = ProcessHouseKeepingTimerProc;
            TIMEUTIL_SetTimer(&f_hk_timer);
        }
        else
        {
            EPGE_DBG(("ScheduleNextHouseKeeping: No Scheduled Activity Present"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ScheduleNextHouseKeeping: current time info not available"
            " wait for TDT arrival"));
    }
}

static STATUS ProcessHouseKeepingTimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;

    EPGE_DBG(("ProcessHouseKeepingTimerProc: "));
    /* spin on the disk on this timer expiry. We already included guard duration,
     * so we have some time till HK actually starts.
     */
#ifdef FEATURE_DISK_SPINDOWN
        XTVSIM_SetClientPowerNeed(XTRUE);
#endif
    SetPMMState(PMM_START);
    status = PMMStateHandler();

    return status;
}

static BOOLEAN CheckForHouseKeeping (_out_ PMM_JOB_INFO * job_info)
{
    BOOLEAN            is_valid = FALSE;

    f_hk_activity_set_index = 0;
    HOUSEKEEPING_GetActivitySet(f_hk_reason, &f_hk_activity_set_index,
        &(job_info->job_data.time_to_start));
    if (f_hk_activity_set_index != INVALID_ACTIVITY_INDEX)
    {
        EPGE_DBG(("CheckForHouseKeeping: Start Time [%lu]",
            job_info->job_data.time_to_start));
        is_valid = TRUE;
    }
    EPGE_DBG(("CheckForHouseKeeping: is_valid=%d", is_valid));
    return is_valid;
}
#endif /* FEATURE_HOUSEKEEPING */

static STATUS HDDPowerReqResponseTimerProc(_in_ TAG user_data)
{
    STATUS status = ERROR;

    if (NULL != f_hdd_power_state_callback)
    {
        f_hdd_power_state_callback(ENGINE_HDD_STATE_REQ_TIMEOUT);
        status = OK;
    }

    EPGE_DBG(("HDDPowerReqResponseTimerProc: status[%d]", status));

    return status;
}

#ifdef FEATURE_CONTENT_STREAMING
/* This function is called when content streaming is stopped */
static void ContentStreamingStopListener(void)
{
    PMM_PAYLOAD pmm_payload = {0};

    pmm_payload.job_id = f_current_job_info.job_data.job_id;
    pmm_payload.event = PMM_EVENT_JOB_FINISHED;
    APISendSelfEvent(AP_EV_MISC_PMM_EVENT, &pmm_payload, sizeof(PMM_PAYLOAD));
}
#endif /* FEATURE_CONTENT_STREAMING */

#ifdef FEATURE_AUTO_STANDBY_REBOOT

/*******************************************************************************
 *  Function Name : PMM_CachePseudoTunedChannel
 *
 *  Description   : Cache the Channel Number which is presently tuned.
 *
 *  Arguments In  : void
 *
 *  Returns       : void
 *
 *******************************************************************************/
void PMM_CachePseudoTunedChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch)
{
    f_pseudo_tuned_channel = pseudo_ch;
    EPGE_DBG(("PMM_CachePseudoChannelNumber f_pseudo_tuned_channel[%d]", f_pseudo_tuned_channel));
}

/*********************************************************************
 *
 *  Function Name : RestoreLastTuneChannelIfPresent
 *
 *  Description   : On Every reboot, box will ensure whether last tuned Channel from nvram (during auto standby reboot)
 *                   is copied to last tuned channel structure (on ram)
 *
 *  Parameters    : void
 *
 *  Returns       : void
 ********************************************************************/
static void RestoreLastTuneChannelIfPresent(void)
{
    STATUS  status = ERROR;
    NVRAM_LAST_TUNED_CHANNEL nvram_data = {0};

    EPGE_DBG(("Enter RestoreLastTuneChannelIfPresent"));

    status =  STORAGE_API_GetLastTunedChannel(&nvram_data);
    if ((status == OK) && (nvram_data.last_tuned_ch != ILLEGAL_CHANNEL_NUMBER))
    {
        ENGAPIStorageSetLastTunedChannel(nvram_data.last_tuned_ch);
        EPGE_DBG(("last tuned Channel %d ",nvram_data.last_tuned_ch));
        nvram_data.last_tuned_ch = ILLEGAL_CHANNEL_NUMBER;
        status =  STORAGE_API_PutLastTunedChannel(&nvram_data);
    }
    EPGE_DBG(("Exit RestoreLastTuneChannelIfPresent"));
}

/*********************************************************************
 *
 *  Function Name : SaveLastTunedChannelAndReboot
 *
 *  Description   : Before reboot, box will ensure whether current tuned Channel is
 *                  persisted in Nvram
 *
 *  Parameters    : void
 *
 *  Returns       : void
 ********************************************************************/
static void SaveLastTunedChannelAndReboot(void)
{
    NVRAM_LAST_TUNED_CHANNEL    nvram_data  = {0};
    STATUS  status = ERROR;

    EPGE_DBG(("Enter SaveLastTunedChannelAndReboot"));

    status =  STORAGE_API_GetLastTunedChannel(&nvram_data);
    if (status == OK)
    {
        nvram_data.last_tuned_ch = f_pseudo_tuned_channel;
        /* ignoring STORAGE_API return value purposefully */
        STORAGE_API_PutLastTunedChannel(&nvram_data);
    }
    else
    {
        EPGE_ERROR_DBG(("get last tuned channel failed..."));
    }

    EPGE_DBG(("Rebooting STB in standby..."));

    /* ignoring STORAGE_API return value and go for box reboot */
    APIResetSTB();

    EPGE_DBG(("Exit SaveLastTunedChannelAndReboot"));
}

/*********************************************************************
 *
 *  Function Name : UpdateCEScheduleRebootEnabled
 *
 *  Description   : Reads the CE bit from the CA card and the current
 *                  autostandby mode from persistent storage, then sets
 *                  f_ce_schedule_reboot_enabled accordingly.
 *                  CE schedule reboot is enabled only when:
 *                    - min_stb_run_time_CE is configured (> 0)
 *                    - CE bit is set (commercial box)
 *                    - autostandby mode is disabled
 *                  In all other cases the flag is cleared.
 *
 *                  Must be called after f_auto_standy_reboot_config has
 *                  been populated by Client_AutoStandRebootConfig().
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ********************************************************************/
static void UpdateCEScheduleRebootEnabled(void)
{
    UBYTE ce_bit_value = 0;
    UBYTE card_status = 0;
    STATUS status = ERROR;
    PERSISTENT_AUTO_STANDBY_CONTROL auto_standby_settings = {0};

    if (f_auto_standy_reboot_config.min_stb_run_time_CE > 0)
    {
        status = ENGAPIVideoguardGetCardStatus(&card_status);
        if ((status == OK) && (card_status == CA_CARD_READY))
        {
            status = ENGAPIVideoguardReadCaPersonalProperty(
                CA_PERSONAL_PROPERTY_IS_COMMERICAL, &ce_bit_value);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("UpdateCEScheduleRebootEnabled: Failed to read"
                    " CE bit, defaulting to residential"));
                ce_bit_value = 0;
            }
        }
        else
        {
            EPGE_DBG(("UpdateCEScheduleRebootEnabled: Card not ready,"
                " defaulting to residential"));
            ce_bit_value = 0;
        }

        if (ce_bit_value != 0)
        {
            if (ENGAPIAutoStandbyGetAutoStandbyControl(&auto_standby_settings)
                    == OK)
            {
                if (auto_standby_settings.autoStandbyMode == AUTO_STANDBY_DISABLED)
                {
                    EPGE_DBG(("UpdateCEScheduleRebootEnabled: CE bit set,"
                        " autostandby disabled. Enabling CE schedule reboot"));
                    f_ce_schedule_reboot_enabled = TRUE;
                }
                else
                {
                    EPGE_DBG(("UpdateCEScheduleRebootEnabled: CE bit set,"
                        " autostandby enabled. Disabling CE schedule reboot"));
                    f_ce_schedule_reboot_enabled = FALSE;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("UpdateCEScheduleRebootEnabled: Failed to read"
                    " autostandby settings, disabling CE reboot"));
                f_ce_schedule_reboot_enabled = FALSE;
            }
        }
        else
        {
            EPGE_DBG(("UpdateCEScheduleRebootEnabled: CE bit not set"
                " (residential). Disabling CE schedule reboot"));
            f_ce_schedule_reboot_enabled = FALSE;
        }
    }
    else
    {
        EPGE_DBG(("UpdateCEScheduleRebootEnabled: min_stb_run_time_CE not set."
            " Disabling CE schedule reboot"));
        f_ce_schedule_reboot_enabled = FALSE;
    }
}

/*********************************************************************
 *
 *  Function Name : AutoStandbyRebootInit
 *
 *  Description   : This function will open the cfg file and
 *                  read the all the configuation from cfg file and store it in variable
 *
 *  Parameters    : VOID
 *
 *  Returns       : OK on success
 *                  ERROR on failure
 *
 ********************************************************************/
static STATUS AutoStandbyRebootInit(void)
{
    STATUS ret_val = OK;

    EPGE_DBG(("Enter AutoStandbyRebootInit"));

    do
    {
        EPGE_DBG(("Reading client cfg for auto Standby reboot"));

        ret_val = Client_AutoStandRebootConfig(&f_auto_standy_reboot_config);
        if(OK == ret_val)
        {
            /* Populate f_ce_schedule_reboot_enabled from hardware only when the
             * flag has not already been set by the caller (e.g. via
             * PMMSetCEScheduleRebootEnabled(TRUE)). On first boot the flag is
             * FALSE because PMMSetCEScheduleRebootEnabled() has not run yet, so
             * we read the CE bit and autostandby mode directly from hardware.
             */
            if (f_ce_schedule_reboot_enabled == FALSE)
            {
                UpdateCEScheduleRebootEnabled();
            }

            if (f_ce_schedule_reboot_enabled == TRUE)
            {
                /* CE conditions met: start CE schedule reboot timer */
                EPGE_DBG(("AutoStandbyRebootInit: CE mode, starting CE schedule reboot timer for [%lu] sec",
                    f_auto_standy_reboot_config.min_stb_run_time_CE));
                StartCEScheduleRebootTimer();
            }
            else
            {
                /* Regular autostandby reboot flow */
                f_standby_reboot_timer.delay =
                    (ULONG)f_auto_standy_reboot_config.min_stb_run_time;
                f_standby_reboot_timer.timer_proc =
                    MinimumBoxUpRunTimeTimerCallback;
                EPGE_DBG(("Standby reboot timer set for [%d] sec",
                    f_standby_reboot_timer.delay));
                TIMEUTIL_SetTimer(&f_standby_reboot_timer);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("client config read failed for Auto Standby reboot"));
        }
        /*restore the channel Number from nvram and mark it invalid*/
        RestoreLastTuneChannelIfPresent();
    }while(false);

    EPGE_DBG(("Exit AutoStandbyRebootInit ret_val[%d]", ret_val));
    return ret_val;
}

/*********************************************************************
 *
 *  Function Name : MinimumBoxUpRunTimeTimerCallback
 *
 *  Description   : This function will be called once registered reboot timer expires
 *
 *  Parameters    : timer - the complete timer struch will be returned when timer expires
 *
 *  Returns       : OK on success
 *                  ERROR on failure
 *
 ********************************************************************/
static void MinimumBoxUpRunTimeTimerCallback(_in_ TIMEUTIL_TIMER *timer)
{
    OPERATING_MODES mode = NORMAL_MODE;
    BOOLEAN     in_range = FALSE;

    EPGE_DBG(("Enter MinimumBoxUpRunTimeTimerCallback"));

    APIGetSTBOperatingMode(&mode);

    EPGE_DBG(("Standby reboot timer expired and box mode:[%u]", mode));

    f_box_ran_for_minimum_up_time = TRUE;
    if(mode == STANDBY_MODE)
    {
        ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(&in_range);
        if(TRUE == in_range)
        {
            EPGE_DBG(("Box is in operation period. check PMM before reboot"));
            TriggerCheckingScheduledJobs();
        }
        else
        {
            EPGE_DBG(("Box is not in operation period. register timer for operation period"));
            /* register timer for next auto standby window duration */
            RegisterTimerForAutoStandbyWindowDuration();
        }
    }
    else
    {
        EPGE_DBG(("Minimum box run timer expired but box in AV mode. wait for standby mode..."));
    }
    EPGE_DBG(("Exit MinimumBoxUpRunTimeTimerCallback"));
}

#endif
#if defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)

/*********************************************************************
 *
 *  Function Name : GeStandbyRebootType
 *
 *  Description   : This function is used to get standby type. Whether standby comes from Auto or User
 *
 *  Parameters    : void
 *
 *  Returns       : STANDBY_REBOOT_TYPE_AUTO - if standby comes automatically
 *                  STANDBY_REBOOT_TYPE_USER - if standby comes when user press standby key
 *
 ********************************************************************/
static STANDBY_REBOOT_TYPE GeStandbyRebootType(void)
{
    STANDBY_REBOOT_TYPE standby_type = STANDBY_REBOOT_TYPE_AUTO;

    EPGE_DBG(("Enter GeStandbyRebootType"));

#ifdef FEATURE_AUTO_STANDBY_REBOOT
    /* need to check whether standby comes from manual/auto */
    if(TRUE == AutoStandby_IsBoxInAutoStandby( ))
    {
        standby_type = STANDBY_REBOOT_TYPE_AUTO;
    }
    else
#endif
    {
        standby_type = STANDBY_REBOOT_TYPE_USER;
    }

    EPGE_DBG(("Exit GeStandbyRebootType:standby_type[%s]", (STANDBY_REBOOT_TYPE_AUTO==standby_type)?"AUTO":"USER"));
    return standby_type;
}

#endif

#ifdef FEATURE_AUTO_STANDBY_REBOOT

/*********************************************************************
 *
 *  Function Name : GetAutoStandbyRebootRandomTime
 *
 *  Description   : This function is used to generate random time value b/w STANDBY_REBOOT_RANDOM_VALUE_IN_SEC
 *
 *  Parameters    : void
 *
 *  Returns       : rand_timer_delay - generated random time with 15 min ( interm of seconds )
 *
 ********************************************************************/
static ULONG GetAutoStandbyRebootRandomTime( )
{
    ULONG rand_timer_delay = 0;

    EPGE_DBG(("Enter GetAutoStandbyRebootRandomTime"));

    /* add random timer value to avoid box over load and +1 has added to avoid 0 case */
    rand_timer_delay = (rand( ) % STANDBY_REBOOT_RANDOM_VALUE_IN_SEC) + 1;

    EPGE_DBG(("Exit GetAutoStandbyRebootRandomTime rand_timer_delay:[%u]", rand_timer_delay));
    return rand_timer_delay;
}

/*********************************************************************
 *
 *  Function Name : IsAutoStandbyRebootRequire
 *
 *  Description   : This function will check whether box is satisfying all the condition to reboot or not
 *
 *  Parameters    : void
 *
 *  Returns       : TRUE - Box is satisfying all the condition to reboot
 *                  FALSE - Box is NOT satisfying all the condition to reboot
 *
 ********************************************************************/
static BOOLEAN IsAutoStandbyRebootRequire(void)
{
    OPERATING_MODES mode = NORMAL_MODE;
    BOOLEAN is_standby_reboot = FALSE;
    BOOLEAN in_range = FALSE;

    EPGE_DBG(("Enter IsAutoStandbyRebootRequire"));

    APIGetSTBOperatingMode(&mode);
    ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(&in_range);

    EPGE_DBG(("Reboot require conditions. STB mode:%u f_box_ran_for_minimum_up_time:%u operation_period_status:%u",
                mode,
                f_box_ran_for_minimum_up_time,
                in_range));

    if( (mode == STANDBY_MODE) && (TRUE == f_box_ran_for_minimum_up_time) && (TRUE == in_range))
    {
        is_standby_reboot = TRUE;
        EPGE_DBG(("box met all condition & reboot require"));
    }
    else
    {
        EPGE_DBG(("Reboot Not required now f_box_ran_for_minimum_up_time:[%u] in_range:[%s]",
                        f_box_ran_for_minimum_up_time,
                        ((in_range?"TRUE":"FALSE"))));
    }

    EPGE_DBG(("Exit IsAutoStandbyRebootRequire is_standby_reboot:[%u]", is_standby_reboot));
    return(is_standby_reboot);
}

/*********************************************************************
 *
 *  Function Name : AutoStandbyWindowDurationTimerCallback
 *
 *  Description   : Before reboot, box will ensure whether current time is in between
 *                  operation start time & end time. If it is lying, then BOX will
 *                  go further to reboot. Otherwise, box will register timer to come
 *                  to operation start time. Once, time reaches operation start time
 *                  this resgitered callback will be called
 *
 *  Parameters    : void
 *
 *  Returns       :
 ********************************************************************/
static void AutoStandbyWindowDurationTimerCallback(void)
{
    EPGE_DBG(("Enter AutoStandbyWindowDurationTimerCallback"));

    /* reset timer handle as timer is expired*/
    f_random_or_next_window_timer = INVALID_TIMER_ID;

    if(IsAutoStandbyRebootRequire() == TRUE)
    {
        TriggerCheckingScheduledJobs( );
    }
    EPGE_DBG(("Exit AutoStandbyWindowDurationTimerCallback"));
}

/*********************************************************************
 *
 *  Function Name : AutoStandbyRandomTimeRebootCallback
 *
 *  Description   : Once PMM is completed all its task and before reboot, box will create
 *                  randomization timer to avoid overload. To avoid that, random timer
 *                  will be genrated and this callback will be called once timer is expired
 *
 *  Parameters    : user_data - This data given when timer is set. The same value will be returned
 *                              during timer expires
 *
 *  Returns       : STATUS
 *
 ********************************************************************/
static STATUS AutoStandbyRandomTimeRebootCallback(_in_ TAG user_data)
{
    EPGE_DBG(("Enter AutoStandbyRandomTimeRebootCallback"));

    /* reset timer handle as timer is expired*/
    f_random_or_next_window_timer = INVALID_TIMER_ID;

    f_random_reboot_timer_expired = TRUE;

    /* check all conditions are met after random timer expired. we may missed standby window duration */
    if(IsAutoStandbyRebootRequire() == TRUE)
    {
        TriggerCheckingScheduledJobs( );
    }

    EPGE_DBG(("Exit AutoStandbyRandomTimeRebootCallback"));
    return OK;
}

/*********************************************************************
 *
 *  Function Name : RegisterTimerForAutoStandbyWindowDuration
 *
 *  Description   : Before reboot, box will ensure whether current time is in between
 *                  operation start time & end time. If it is not lying, then box will
 *                  register timer to come to operation start time
 *
 *  Parameters    : void
 *
 *  Returns       : OK - if timer set is success
 *                  ERROR - if timer set is failed
 ********************************************************************/
static STATUS RegisterTimerForAutoStandbyWindowDuration(void)
{
    ULONG   time_diff = 0;
    STATUS  status = ERROR;

    EPGE_DBG(("Enter RegisterTimerForAutoStandbyWindowDuration"));

    /* just clear the existing auto standy window timer if running */
    if(INVALID_TIMER_ID != f_random_or_next_window_timer)
    {
        TIMERUTIL_StopTimer(f_random_or_next_window_timer);
        f_random_or_next_window_timer = INVALID_TIMER_ID;
        EPGE_DBG(("stop the existing Auto standby window timer"));
    }

    time_diff = AutoStandby_GetAutoStandbyTimeDiff();

    EPGE_DBG(("Total Time registed for next Operation Period:%u sec", time_diff));

    status = TIMERUTIL_StartTimer(
                            &f_random_or_next_window_timer,
                            time_diff * NUMBER_OF_MILLISECONDS_PER_SEC,
                            (TIMER_CALLBACK)AutoStandbyWindowDurationTimerCallback,
                            NULL);

    EPGE_DBG(("Exit RegisterTimerForAutoStandbyWindowDuration"));
    return status;
}

/*********************************************************************
 *
 *  Function Name : CalculateAutoStandbyRebootTime
 *
 *  Description   : This function is used to get the total time to reboot in auto standby
 *                  by considering standby type(auto/manual) & random time genration
 *
 *  Parameters    : void
 *
 *  Returns       : ULONG - total wait time to reboot box
 *
 ********************************************************************/
static ULONG CalculateAutoStandbyRebootTime(void)
{
    ULONG   cfg_time_delay = 0;
    ULONG   total_waited_time_in_standby = 0;
    ULONG   total_wait_time = 0;

    EPGE_DBG(("Enter CalculateAutoStandbyRebootTime"));

    if(GeStandbyRebootType()== STANDBY_REBOOT_TYPE_USER)
    {
        EPGE_DBG((" Going to User standby.. cfg config for user standby[%u]sec",f_auto_standy_reboot_config.min_wait_time_in_user_standby));
        cfg_time_delay = f_auto_standy_reboot_config.min_wait_time_in_user_standby;

        /* calculate total wait time in standby in seconds */
        total_waited_time_in_standby = (OSTimeGet() - f_standby_enter_time)/TICKS_PER_SECOND;

        EPGE_DBG((" Total time waited in STB :%u sec",total_waited_time_in_standby));

        if(total_waited_time_in_standby < cfg_time_delay )
        {
            /* finding delta value to wait in standby for reboot check */
            total_wait_time = cfg_time_delay - total_waited_time_in_standby;
            EPGE_DBG((" STB cfg wait time:%u sec waited_time_in_standby:%usec Timer Wait Time:%u sec",
                                    cfg_time_delay,
                                    total_waited_time_in_standby,
                                    total_wait_time));
        }
        else
        {
            total_wait_time = 0;
            EPGE_DBG((" Box already waited max cfg time value in standby. consider only random time not cfg time"));
        }
    }
    else
    {
        total_wait_time = 0;
        EPGE_DBG((" Box standby due to auto case.consider only random time"));
    }

     total_wait_time = (total_wait_time + GetAutoStandbyRebootRandomTime( ));

    EPGE_DBG(("Exit CalculateAutoStandbyRebootTime"));

    return(total_wait_time);
}

/*********************************************************************
 *
 *  Function Name : NotifyCEScheduleRebootEvent
 *
 *  Description   : Notify the registered handler about schedule reboot 
 *                  confirmation request with the current reboot state
 *
 *  Parameters    : reboot_state - Current state of reboot process
 *
 *  Returns       : STATUS - OK if handler executed successfully, ERROR otherwise
 ********************************************************************/
static STATUS NotifyCEScheduleRebootEvent(_in_ CE_SCHEDULE_REBOOT_EVENT reboot_state)
{
    STATUS status = OK;

    if (NULL != f_schedule_reboot_handler)
    {
        EPGE_DBG(("Notifying schedule reboot handler with state: %u",
                  reboot_state));
        status = f_schedule_reboot_handler(reboot_state);
    }
    else
    {
        EPGE_DBG(("Schedule reboot handler not registered"));
        status = ERROR;
    }

    return status;
}

/*********************************************************************
 *
 *  Function Name : CERecordingWaitTimerCallback
 *
 *  Description   : Called when the recording/reminder wait timer expires.
 *                  Re-checks recordings and reminders then notifies or
 *                  waits again.
 *
 *  Parameters    : user_data - Timer user data
 *
 *  Returns       : STATUS
 *
 ********************************************************************/
static STATUS CERecordingWaitTimerCallback(_in_ TAG user_data)
{
    f_ce_recording_wait_timer_id = INVALID_TIMER_ID;

    CheckAndNotifyCEScheduleReboot();

    return OK;
}

/*********************************************************************
 *
 *  Function Name : CheckForCEReminderConflict
 *
 *  Description   : Checks for pending reminder events that would
 *                  conflict with a CE schedule reboot. Combines the
 *                  logic of CheckForUserReminder() with the alert-time
 *                  window check from IsReminderConflictExist() in
 *                  periodicreboot.c. A conflict is detected if a
 *                  reminder exists and either the reminder is imminent
 *                  (time_to_start <= reminder_alert_time) or it has
 *                  not yet started.
 *
 *  Parameters    : job_info - Output PMM_JOB_INFO populated with
 *                             reminder time_to_start and duration
 *
 *  Returns       : TRUE if a reminder conflict exists, FALSE otherwise
 *
 ********************************************************************/
static BOOLEAN CheckForCEReminderConflict(_out_ PMM_JOB_INFO *job_info)
{
    BOOLEAN is_valid = FALSE;
    XTV_EVENT_FILTER xtv_filter = {0};
    STATUS status = ERROR;
    USHORT reminder_alert_time = 0;

    xtv_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK |
                                     XTV_EVENT_FILTER_XSORT_MASK;
    xtv_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_REMIND;
    xtv_filter.xtv_evt_filter_xsort_type   = XTV_EVENT_XSORT_TYPE_START_TIME;

    status = XTVEIM_GetCurrentXTVEventInfo(&xtv_filter, &is_valid,
                            &(job_info->job_data.time_to_start),
                            &(job_info->job_data.duration));

    if ((status == OK) && (is_valid == TRUE))
    {
        /* Apply reminder_alert_time check: a conflict exists only when
         * we are within the alert window (time_to_start <= reminder_alert_time),
         * meaning the reminder is imminent. If outside the alert window the
         * CE reboot may proceed.
         */
        if (ENGAPIStorageGetBookedProgramAlertTime(&reminder_alert_time) == OK)
        {
            EPGE_DBG(("CheckForCEReminderConflict: time_to_start=%lu"
                " duration=%lu reminder_alert_time=%u",
                job_info->job_data.time_to_start,
                job_info->job_data.duration,
                reminder_alert_time));

            if (job_info->job_data.time_to_start <= (ULONG)reminder_alert_time)
            {
                /* Within alert window - imminent reminder, conflict */
                EPGE_DBG(("CheckForCEReminderConflict:"
                    " within alert window, conflict"));
            }
            else
            {
                /* Outside alert window - not yet imminent, no conflict */
                EPGE_DBG(("CheckForCEReminderConflict:"
                    " outside alert window, no conflict"));
                is_valid = FALSE;
            }
        }
        else
        {
            /* Cannot read alert time - treat as no conflict to allow reboot */
            EPGE_ERROR_DBG(("CheckForCEReminderConflict:"
                " failed to read alert time, treating as no conflict"));
            is_valid = FALSE;
        }
    }
    else
    {
        is_valid = FALSE;
    }

    EPGE_DBG(("CheckForCEReminderConflict: is_valid=%d", is_valid));
    return is_valid;
}

/*********************************************************************
 *
 *  Function Name : CheckAndNotifyCEScheduleReboot
 *
 *  Description   : Checks for pending user recordings and reminders.
 *                  If none are found, notifies the application with
 *                  CE_SCHEDULE_REBOOT_EVENT_AWAITING_CONFIRMATION and
 *                  starts the reboot confirmation timeout timer.
 *                  If recordings or reminders are found, starts a wait
 *                  timer for time_to_start + 1 minute, then retries.
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ********************************************************************/
static void CheckAndNotifyCEScheduleReboot(void)
{
    PMM_JOB_INFO recording_info = {{0}};
    PMM_JOB_INFO reminder_info = {{0}};
    BOOLEAN has_recording = FALSE;
    BOOLEAN has_reminder = FALSE;
    ULONG wait_time = 0;
    ULONG reminder_wait = 0;
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    UBYTE is_ott_app_active = FALSE;
    ULONG time_diff = 0;
#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    if ((OK == ENGAPIPREINTOTTAPPGetOTTAppActiveStatus(&is_ott_app_active)) &&
        (is_ott_app_active == TRUE))
    {
        /* OTT app is active: postpone reboot to next CE schedule reboot period */
        time_diff = (ULONG)f_auto_standy_reboot_config.min_stb_run_time_CE;
        EPGE_DBG(("CE reboot: OTT app active, postponing for %lu sec",
            time_diff));

        if (f_ce_reboot_window_timer_id != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_ce_reboot_window_timer_id);
            f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
        }
        TIMERUTIL_StartTimer(
            &f_ce_reboot_window_timer_id,
            (time_diff * NUMBER_OF_MILLISECONDS_PER_SEC),
            (TIMER_CALLBACK)CERebootWindowTimerCallback,
            NULL);
    }
    else
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
    {
        has_recording = CheckForUserRecording(&recording_info);
        has_reminder = CheckForCEReminderConflict(&reminder_info);

        if ((!has_recording) && (!has_reminder))
        {
            EPGE_DBG(("No recordings or reminders. Notifying CE schedule reboot"));
            NotifyCEScheduleRebootEvent(
                CE_SCHEDULE_REBOOT_EVENT_AWAITING_CONFIRMATION);

            if (f_ce_reboot_confirm_timer_id != INVALID_TIMER_ID)
            {
                TIMERUTIL_StopTimer(f_ce_reboot_confirm_timer_id);
                f_ce_reboot_confirm_timer_id = INVALID_TIMER_ID;
            }
            TIMERUTIL_StartTimer(
                &f_ce_reboot_confirm_timer_id,
                (f_auto_standy_reboot_config.reboot_confirmation_timeout *
                    NUMBER_OF_MILLISECONDS_PER_SEC),
                (TIMER_CALLBACK)CEScheduleRebootConfirmTimerCallback,
                NULL);
            EPGE_DBG(("CE reboot confirmation timer started for [%lu] sec",
                f_auto_standy_reboot_config.reboot_confirmation_timeout));
        }
        else
        {
            /* Recording or reminder pending - wait for time_to_start + 1 min,
             * then retry. Use the maximum wait time to cover all pending jobs.
             */
            if (has_recording)
            {
                wait_time = recording_info.job_data.time_to_start +
                    (ULONG)CE_REBOOT_WAIT_EXTRA_TIME_SECS;
            }
            if (has_reminder)
            {
                reminder_wait = reminder_info.job_data.time_to_start +
                    (ULONG)CE_REBOOT_WAIT_EXTRA_TIME_SECS;
                if (reminder_wait > wait_time)
                {
                    wait_time = reminder_wait;
                }
            }
            EPGE_DBG(("Recording/reminder pending. Waiting %lu sec", wait_time));

            if (f_ce_recording_wait_timer_id != INVALID_TIMER_ID)
            {
                TIMERUTIL_StopTimer(f_ce_recording_wait_timer_id);
                f_ce_recording_wait_timer_id = INVALID_TIMER_ID;
            }
            TIMERUTIL_StartTimer(
                &f_ce_recording_wait_timer_id,
                (wait_time * NUMBER_OF_MILLISECONDS_PER_SEC),
                (TIMER_CALLBACK)CERecordingWaitTimerCallback,
                NULL);
        }
    }
}

/*********************************************************************
 *
 *  Function Name : CEScheduleRebootConfirmTimerCallback
 *
 *  Description   : Called when the reboot confirmation timeout expires.
 *                  The application did not respond within the timeout,
 *                  so proceed with the reboot.
 *
 *  Parameters    : user_data - Timer user data
 *
 *  Returns       : STATUS
 *
 ********************************************************************/
static STATUS CEScheduleRebootConfirmTimerCallback(_in_ TAG user_data)
{
    f_ce_reboot_confirm_timer_id = INVALID_TIMER_ID;

    EPGE_DBG(("CE reboot confirmation timeout expired. Rebooting..."));
    SaveLastTunedChannelAndReboot();

    return OK;
}

/*********************************************************************
 *
 *  Function Name : RegisterTimerForCERebootWindowDuration
 *
 *  Description   : Registers a timer to fire at the start of the next
 *                  CE reboot operating window. Mirrors
 *                  RegisterTimerForAutoStandbyWindowDuration() but uses
 *                  the CE-specific timer handle and callback.
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ********************************************************************/
static void RegisterTimerForCERebootWindowDuration(void)
{
    ULONG time_diff = 0;

    if (f_ce_reboot_window_timer_id != INVALID_TIMER_ID)
    {
        TIMERUTIL_StopTimer(f_ce_reboot_window_timer_id);
        f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
    }

    /* CE reboot uses the same operating-period boundary as auto standby to
     * determine the start of the next reboot window. */
    time_diff = AutoStandby_GetAutoStandbyTimeDiff();

    EPGE_DBG(("CE reboot: Total time registered for next window: %lu sec",
        time_diff));

    TIMERUTIL_StartTimer(
        &f_ce_reboot_window_timer_id,
        (time_diff * NUMBER_OF_MILLISECONDS_PER_SEC),
        (TIMER_CALLBACK)CERebootWindowTimerCallback,
        NULL);
}

/*********************************************************************
 *
 *  Function Name : HandleCEScheduleRebootCheck
 *
 *  Description   : Core logic for the CE schedule reboot window check.
 *                  If the box is in NORMAL_MODE and in the reboot window,
 *                  checks recordings/reminders and notifies. If not in
 *                  window, starts a timer for the next window start.
 *                  Used by both the CE minimum run time timer callback
 *                  and the reboot window start timer callback.
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ********************************************************************/
static void HandleCEScheduleRebootCheck(void)
{
    OPERATING_MODES mode = NORMAL_MODE;
    BOOLEAN in_range = FALSE;
    STATUS status = ERROR;
    ULONG total_wait_time = 0;

    APIGetSTBOperatingMode(&mode);

    if (mode == NORMAL_MODE)
    {
        status = ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(&in_range);
        EPGE_DBG(("HandleCEScheduleRebootCheck: in_range=%d status=%d",
            in_range, status));

        if ((status == OK) && (in_range == FALSE))
        {
            /* Not in reboot window - start timer for start of window */
            RegisterTimerForCERebootWindowDuration();
        }
        else if ((status == OK) && (in_range == TRUE))
        {
            /* In reboot window - add a random delay before checking recordings
             * and notifying, same as the auto standby reboot random timer
             * logic in EnterPowerSaveMode(). Guard time is not considered to
             * keep the CE reboot delay short and avoid missing the window.
             */
            if (f_ce_reboot_window_timer_id != INVALID_TIMER_ID)
            {
                TIMERUTIL_StopTimer(f_ce_reboot_window_timer_id);
                f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
            }

            total_wait_time = CalculateAutoStandbyRebootTime();
            EPGE_DBG(("CE reboot: in window, random wait %lu sec",
                total_wait_time));

            if (TRUE == AutoStandby_IsRandomTimeWithinOperatingPeriod(
                    total_wait_time))
            {
                TIMERUTIL_StartTimer(
                    &f_ce_reboot_window_timer_id,
                    (total_wait_time * NUMBER_OF_MILLISECONDS_PER_SEC),
                    (TIMER_CALLBACK)CERandomDelayTimerCallback,
                    NULL);
            }
            else
            {
                /* Random time extends beyond window - register for next window */
                EPGE_DBG(("CE reboot: Registering timer for next CE reboot window"));
                RegisterTimerForCERebootWindowDuration();
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleCEScheduleRebootCheck: "
                "IsCurrentTimeInOperatingPeriod failed, status=%d", status));
        }
    }
    else
    {
        EPGE_DBG(("HandleCEScheduleRebootCheck: Box not in NORMAL_MODE [%u]",
            mode));
    }
}

/*********************************************************************
 *
 *  Function Name : CERandomDelayTimerCallback
 *
 *  Description   : Called after the random delay within the CE reboot
 *                  window expires. Proceeds to check recordings and
 *                  reminders before notifying the application.
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ********************************************************************/
static void CERandomDelayTimerCallback(void)
{
    f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
    CheckAndNotifyCEScheduleReboot();
}

/*********************************************************************
 *
 *  Function Name : CERebootWindowTimerCallback
 *
 *  Description   : Called when the reboot window start timer expires.
 *                  Delegates to HandleCEScheduleRebootCheck.
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ********************************************************************/
static void CERebootWindowTimerCallback(void)
{
    f_ce_reboot_window_timer_id = INVALID_TIMER_ID;
    HandleCEScheduleRebootCheck();
}

/*********************************************************************
 *
 *  Function Name : CEScheduleRebootTimerCallback
 *
 *  Description   : Called when the CE minimum run time timer expires.
 *                  Delegates to HandleCEScheduleRebootCheck.
 *
 *  Parameters    : timer - TIMEUTIL_TIMER structure
 *
 *  Returns       : STATUS
 *
 ********************************************************************/
static STATUS CEScheduleRebootTimerCallback(_in_ TIMEUTIL_TIMER *timer)
{
    HandleCEScheduleRebootCheck();
    return OK;
}

/*********************************************************************
 *
 *  Function Name : StartCEScheduleRebootTimer
 *
 *  Description   : Starts the CE schedule reboot timer using the
 *                  already-read f_auto_standy_reboot_config.
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ********************************************************************/
static void StartCEScheduleRebootTimer(void)
{
    f_ce_schedule_reboot_timer.delay =
        (ULONG)f_auto_standy_reboot_config.min_stb_run_time_CE;
    f_ce_schedule_reboot_timer.timer_proc = CEScheduleRebootTimerCallback;
    TIMEUTIL_SetTimer(&f_ce_schedule_reboot_timer);
    EPGE_DBG(("CE schedule reboot timer started for [%lu] sec",
        f_ce_schedule_reboot_timer.delay));
}

#endif

#ifdef FEATURE_DCSS_REPROGRAMMING

/*********************************************************************
 *
 *  Function Name : CalculateTotalStandbyTime
 *
 *  Description   : This function is used to get the total time required for timer which used before DCSS reprogramme by standby type(auto/manual)
 *  Parameters    : void
 *
 *  Returns       : ULONG - total wait time for DCSS timer
 *
 ********************************************************************/
static ULONG CalculateTotalStandbyTime(void)
{
    ULONG   cfg_time_delay = 0;
    ULONG   total_waited_time_in_standby = 0;
    ULONG   total_wait_time = 0;

    EPGE_DBG(("Enter CalculateTotalStandbyTime"));

    if(GeStandbyRebootType()== STANDBY_REBOOT_TYPE_USER)
    {

        cfg_time_delay = CLIENT_GetTimeInStandbyToStartDCSS();

        /* calculate total wait time in standby in seconds */
        total_waited_time_in_standby = (OSTimeGet() - f_standby_enter_time)/TICKS_PER_SECOND;

        EPGE_DBG((" Total time waited in STB :%u sec",total_waited_time_in_standby));

        if(total_waited_time_in_standby < cfg_time_delay )
        {
            /* finding delta value to initate timer */
            total_wait_time = cfg_time_delay - total_waited_time_in_standby;
            EPGE_DBG((" STB cfg wait time:%u sec waited_time_in_standby:%usec Timer Wait Time:%u sec",
                                    cfg_time_delay,
                                    total_waited_time_in_standby,
                                    total_wait_time));
        }
        else
        {
            total_wait_time = 0;
            EPGE_DBG((" Box already waited max cfg time value in standby. "));
        }
    }
    else
    {
        total_wait_time = 0;
        EPGE_DBG((" Box standby due to auto case.consider only random time"));
    }
    total_wait_time = (total_wait_time + GetDCSSRandomTime( ));

    EPGE_DBG(("Exit CalculateTotalStandbyTime"));

    return(total_wait_time);
}


/*********************************************************************
 *
 *  Function Name : GetDCSSRandomTime()
 *
 *  Description   : This function is used to generate random time value
 *  Parameters    : void
 *
 *  Returns       : rand_timer_delay - generated random time with 15 min ( interm of seconds )
 *
 ********************************************************************/
static ULONG  GetDCSSRandomTime(void)
{
    ULONG rand_timer_delay = 0;
    ULONG duration = 0;

    EPGE_DBG(("Enter GetDCSSRandomTime"));

    duration = CLIENT_GetRandomTimeInStandbyToStartDCSS();
    /* add random timer value to avoid box over load and +1 has added to avoid 0 case */
    rand_timer_delay = (rand( ) % duration) + 1;

    EPGE_DBG(("Exit GetDCSSRandomTime rand_timer_delay:[%u]", rand_timer_delay));

    return rand_timer_delay;
}

/*********************************************************************
 *
 *  Function Name : DCSSStandbyRandomTimeRebootCallback
 *
 *  Description   : Once PMM is completed all its task and before timer, box will create
 *                  randomization timer to avoid overload. To avoid that, random timer
 *                  will be genrated and this callback will be called once timer is expired
 *
 *  Parameters    : user_data - This data given when timer is set. The same value will be returned
 *                              during timer expires
 *
 *  Returns       : STATUS
 *
 ********************************************************************/
static STATUS DCSSStandbyRandomTimeRebootCallback(_in_ TAG user_data)
{

    EPGE_DBG(("Enter DCSSStandbyRandomTimeRebootCallback"));

    /* reset the dcss random timer handle as timer is expired*/
    f_dcss_random_timer = INVALID_TIMER_ID;

    f_random_dcss_reprogram_timer_expired = TRUE;

    TriggerCheckingScheduledJobs();

    EPGE_DBG(("Exit DCSSStandbyRandomTimeRebootCallback"));
    return OK;
}

#endif

static BOOLEAN CheckForDCSSScan (_out_ PMM_JOB_INFO *job_info)
{
    BOOLEAN            is_valid = FALSE;
    STATUS status = OK;
    DCSS_LNB_REPROGRAM_METHOD method = DCSS_LNB_REPROGRAM_METHOD_NONE;

    status = DVBSIM_IsDCSSLNBReprogramScanRequired(&method);
    if((OK == status) && (f_dcss_scan_done  == FALSE)  && (DCSS_LNB_REPROGRAM_METHOD_NONE != method))
    {
        job_info->job_data.time_to_start = DCSS_SCAN_STANDBY_JOB_TIMER_VALUE; /*add correct timeout value*/
        is_valid = TRUE;
    }
    EPGE_DBG(("CheckForDCSSScan: is_valid=%d", is_valid));
    return is_valid;
}

static void DCSSScanStatusListener(void)
{
    PMM_PAYLOAD  pld = {0};
    DVBSIM_SetDCSSScanStatusCallback(NULL);
    pld.job_id = f_current_job_info.job_data.job_id;
    pld.event = PMM_EVENT_JOB_FINISHED;
    f_dcss_scan_done = TRUE;
    APISendSelfEvent(AP_EV_MISC_PMM_EVENT, &pld, sizeof(PMM_PAYLOAD));
}

