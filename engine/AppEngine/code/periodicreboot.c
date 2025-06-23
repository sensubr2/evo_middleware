/*****************************************************************************
*  Copyright (c) 2024  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Periodic Reboot Feature
*  Task/Module Name       : PMM - Sub module to check periodic reboot
*  File Name              : Periodicreboot.c
*  Author                 : Saurabh Tak
*  Originated             :
*  Description            : Implementation details for periodic reboot feature
*
********************************************************************************/

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "type.h"
#include "device.h"

/* XTV includes  */
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apidld.h"
#include "appmgr.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "transportstream.h"
#include "istorage.h"
#include "system.h"
#include "appevent.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvappinit.h"
#include "periodicreboot.h"
#include "streamstate.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */

/* For Logger */
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_PERIODICREBOOT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

typedef enum  _PERIODIC_REBOOT_CONTROL_STATUS
{
    PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE = 0,   /* when user presses any key to dismiss the reboot.*/
    PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE = 1,     /* when EPG is in non-presentable state.his happens when Text OSD is already displayed which is priority*/
    PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT = 2,         /* when user does not respond.This will enable the reboot to happen*/
    PERIODIC_REBOOT_CONTROL_STATUS_CONFIRMED = 3        /* User confirmed reboot. */
}PERIODIC_REBOOT_CONTROL_STATUS;

typedef enum _PERIODIC_REBOOT_STATE
{
    PERIODIC_REBOOT_STATE_INIT,
    PERIODIC_REBOOT_STATE_AWAITING_CONFIRMATION,    /* when EPG response is pending */
    PERIODIC_REBOOT_STATE_END
}PERIODIC_REBOOT_STATE;

/* number of seconds to check periodic reboot condition before MPRT */
#define PERIODIC_REBOOT_INTERVAL_CHECK          (300)

/* number of seconds to check periodic reboot condition on MPRT */
#define PERIODIC_REBOOT_INTERVAL_CHECK_ON_MPRT  (60)

/* Number of ticks per second */
#define TICKS_PER_SECOND                        (100)

/* Number of seconds to check STB inacibity in Standby mode */
#define STANDBY_INACTIVITY_TIME                 (120)

/* Number of seconds to delay the STB reboot to ensure the persistent data is preserved */
#ifndef STB_ZAPPER
    #define PERIODIC_REBOOT_TIME_DLY    (300)
#else
    #define PERIODIC_REBOOT_TIME_DLY    (100)
#endif

/************STATIC Global Variable declaration************************/
/* Cache the periodic reboot reason on init and set it to storage in case of Automatic reboot */
static UBYTE f_periodic_reboot_reason;

/* Periodic reboot current State */
static PERIODIC_REBOOT_STATE f_periodic_reboot_state;

/* periodic rebooot reason for ITV exit */
static  PERIODIC_REBOOT_PERIOD f_periodic_reboot_period = PERIODIC_REBOOT_PERIOD_NONE;
/* feature status signled from nit delivery descriptor [0xBA] */
static PERIODIC_REBOOT_STATUS f_feature_status_signaled = PERIODIC_REBOOT_STATUS_ENABLED;

/* Periodic reboot interval time */
static ULONG f_periodic_reboot_interval_time;

/* periodic reboot settings read from client.h */
static PERIODIC_REBOOT_SETTINGS f_periodic_reboot_settings = {0};

/* last tuned channel cache which is saved in nvram before periodic reboot */
static SERVICE_CHANNEL_NUM f_last_tuned_channel_cache = 0;

/* store the time when STB went to Stanby mode */
static ULONG f_last_standby_mode_time = 0;

/* Timer for checking standby inactivity */
static TIMEUTIL_TIMER f_standby_inactivity_reboot_timer = {0, NULL, NULL};

/* standby inactivity timer running status */
static BOOLEAN f_standby_inactivity_reboot_timer_running = FALSE;

static PeriodicRebootStatusHandler f_periodic_reboot_status_handler = NULL;

/************STATIC Function declaration************************/
static BOOLEAN IsPeriodicRebootEnabled(void);
static BOOLEAN IsBoxInStandbyOperatingMode(void);
static BOOLEAN IsMinPeriodicRebootTimeCompleted(_in_ ULONG time_from_bootup);
static BOOLEAN IsMaxPeriodicRebootTimeCompleted(_in_ ULONG time_from_bootup);
static BOOLEAN IsBoxWithinRebootWindowPeriod(void);
static STATUS SavePeriodicRebootStateInNVRAM(void);
#ifndef STB_ZAPPER
static STATUS SaveLastViewedPlaybackPosition(void);
#endif /* STB_ZAPPER */
static BOOLEAN IsBoxInactive(void);
static BOOLEAN IsConflictExist(void);
static BOOLEAN IsReminderConflictExist(void);
#ifndef STB_ZAPPER
static BOOLEAN IsRecordingConflictExist(void);
#endif /* STB_ZAPPER */
static void PerformPeriodicReboot(void);
static void AttemptPeriodicRebootInNormalMode(void);
static void AttemptPeriodicRebootInStandbyMode(void);
static void StandbyRebootTimerCallback(_in_ TIMEUTIL_TIMER *timer);
static void NotifyPeriodicReboot(void);
static void PeriodicRebootHandling(_in_ ULONG time_from_bootup);
static void StartStandbyRebootTimer(_in_ USHORT standby_mode_duration);

/******************************************************************************
*   Function        :   ENGAPIPeriodicRebootRegisterStatusHandler
*
* Description       :   API registers the notification handler to the EPG Periodic reboot listener
*
* Parameters        :   handler - pointer to function which will be called to notify the listener
*
*   Returns     :   None
******************************************************************************/
void ENGAPIPeriodicRebootRegisterStatusHandler(_in_ PeriodicRebootStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIPeriodicRebootRegisterStatusHandler"));

    EPGE_DBG(("ENGAPIPeriodicRebootRegisterStatusHandler"));

    f_periodic_reboot_status_handler = handler;

    EPGE_EXIT_DBG(("ENGAPIPeriodicRebootRegisterStatusHandler"));
}

/******************************************************************************
*   Function        :   ENGAPISetPeriodicRebootControlStatus
*
* Description       :   API receives Periodic reboot control status from EPG when user presses any
*                              key on reboot confirmaton OSD
*
* Parameters        :  acknowlegment status from EPG
*
*   Returns     :   None
******************************************************************************/

void ENGAPISetPeriodicRebootControlStatus(_in_ USHORT ack)
{
    EPGE_ENTRY_DBG(("ENGAPISetPeriodicRebootControlStatus"));

    EPGE_DBG(("ENGAPISetPeriodicRebootControlStatus: ack:%d",ack));

    if (f_periodic_reboot_state == PERIODIC_REBOOT_STATE_AWAITING_CONFIRMATION &&
        ((ack == PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT) || (ack == PERIODIC_REBOOT_CONTROL_STATUS_CONFIRMED)))
    {
        EPGE_DBG(("ENGAPISetPeriodicRebootControlStatus: PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT/PERIODIC_REBOOT_CONTROL_STATUS_CONFIRMED"));
        PerformPeriodicReboot();
    }
    else if (ack == PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE ||
        ack == PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE)
    {
        f_periodic_reboot_state = PERIODIC_REBOOT_STATE_INIT;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISetPeriodicRebootControlStatus: invalid input"));
    }

    EPGE_EXIT_DBG(("ENGAPISetPeriodicRebootControlStatus"));
}

/*********************************************************************
 *
 *  Function Name : PeriodicReboot_Init
 *
 *  Description   : This function will read the all the configuation from client file and 
 *                         store it in variable
 *
 *  Parameters    : VOID
 *
 *  Returns       : OK on success
 *                  ERROR on failure
 *
 ********************************************************************/
void  PeriodicReboot_Init(void)
{
    STATUS status = OK;
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nv_periodic_reboot_info = {0};
#ifdef FEATURE_AMS
    AMS_BOOTUP_DATA bootup_data = {0};
#endif /* FEATURE_AMS */

    EPGE_DBG(("PeriodicRebootInit: Reading client cfg for Periodic  Reboot"));

    status = CLIENT_GetDefaultPeriodicRebootSettings(&settings);

    if (status == OK)
    {
        f_periodic_reboot_state = PERIODIC_REBOOT_STATE_INIT;
        f_periodic_reboot_interval_time = PERIODIC_REBOOT_INTERVAL_CHECK;

        EPGE_DBG(("PeriodicRebootInit:  StartTime: %u, EndTime: %u, Min PRT: %u, Threshold reboot time: %u, Inactivity period: %u",
                                  settings.periodic_reboot_start_time,
                                  settings.periodic_reboot_end_time,
                                  settings.minimun_periodic_reboot_time,
                                  settings.threshold_reboot_time,
                                  settings.inactivity_period));

        /*Convert Hours  to seconds*/
        f_periodic_reboot_settings.periodic_reboot_start_time = APPBASE_ConvertHoursToSeconds(settings.periodic_reboot_start_time);
        f_periodic_reboot_settings.periodic_reboot_end_time = APPBASE_ConvertHoursToSeconds(settings.periodic_reboot_end_time);
        f_periodic_reboot_settings.minimun_periodic_reboot_time = settings.minimun_periodic_reboot_time * SECONDS_PER_DAY;
        f_periodic_reboot_settings.threshold_reboot_time = settings.threshold_reboot_time * SECONDS_PER_DAY;
        f_periodic_reboot_settings.inactivity_period = settings.inactivity_period * SECONDS_PER_HOUR;
    }
    else
    {
        EPGE_ERROR_DBG(("PeriodicRebootInit : client config read failed for Periodic Reboot"));
    }

    /*Get periodic reboot information data from NVRAM*/
    status =  STORAGE_API_GetPeriodicRebootInfo(&nv_periodic_reboot_info);

    if (status == OK)
    {
        /* If periodic reboot reason is Automatic, cache the reboot reason and then reset the reason as Regular in Nvram */
        /* caching helps the EPG to always get the latest reboot reason for diagnostics screen display and  */
        /* reseting ensures that even the next power cycle is Regular/Automatic, the diagnostics screen displays valid reboot reason*/
        if (nv_periodic_reboot_info.reboot_reason == PERIODIC_REBOOT_REASON_AUTOMATIC)
        {
#ifdef FEATURE_AMS
            /* If periodic reboot reason is Automatic, posting reboot reason to AMS engine */
            bootup_data.reboot_reason = AMS_REBOOT_REASON_AUTOMATIC;
            AMSDATA_PostBootUpData(&bootup_data);
#endif /* FEATURE_AMS */

             f_periodic_reboot_reason = nv_periodic_reboot_info.reboot_reason;
            /*Reset periodic reboot reason to regular*/
            nv_periodic_reboot_info.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;

            EPGE_DBG(("PeriodicRebootInit: Update reboot reason data in nvram"));

            /*Save Reset data in nvram*/
            status = STORAGE_API_PutPeriodicRebootInfo(&nv_periodic_reboot_info);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("PeriodicRebootInit : failed to read periodic reboot info data from nvram"));
    }

    EPGE_DBG(("Exit PeriodicRebootInit status[%d]", status));
}

/*******************************************************************************
 *  Function Name : PeriodicReboot_GetCachedRebootReason
 *
 *  Description   : Return the periodic reboot reason cached in RAM
 *
 *  Arguments In  : VOID
 *
 *  Returns       : PERIODIC_REBOOT_REASON
 *
 *******************************************************************************/
PERIODIC_REBOOT_REASON PeriodicReboot_GetCachedRebootReason(void)
{
    EPGE_DBG(("PeriodicReboot_GetCachedRebootReason : periodic reboot reasonl[%d]", f_periodic_reboot_reason));
    return  f_periodic_reboot_reason;
}

/*******************************************************************************
 *  Function Name : PeriodicReboot_CachePseudoTunedChannel
 *
 *  Description   : Cache the Channel Number which is presently tuned.
 *
 *  Arguments In  : service channel number
 *
 *  Returns       : void
 *
 *******************************************************************************/
void PeriodicReboot_CachePseudoTunedChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch)
{
    /* validate if pseudo channel number is surfable before storing */
    if (pseudo_ch >0 && pseudo_ch < CLIENT_GetInvalidPseudoChannelNumber())
    {
        f_last_tuned_channel_cache = pseudo_ch;
        EPGE_DBG(("PeriodicReboot_CachePseudoTunedChannel f_last_tuned_channel[%d]", f_last_tuned_channel_cache));
    }
}

/*********************************************************************
  *  Function Name : PeriodicReboot_HandleStandbyMode
 *
 *    Description   : This function handles capturing standby mode time when STB enters standby
 *                          or clear the standby inactivity timer if STB is in normal mode.
 *
 *   Parameters  : STB operating mode
 *
 *    Returns     : VOID
 *
 ********************************************************************/
void PeriodicReboot_HandleStandbyMode(_in_ OPERATING_MODES new_opr_mode)
{
    STATUS status = ERROR;
    ULONG  current_ansi_time = 0;

    EPGE_DBG(("PeriodicReboot_HandleStandbyMode"));

    /* Check if the STB is in Standby mode */
    if (new_opr_mode == STANDBY_MODE)
    {
        status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_ansi_time);
        if (status == OK)
        {
            /* capture the time when STB went to standby */
            f_last_standby_mode_time = current_ansi_time;
            EPGE_DBG(("PeriodicReboot_StandbyModeHandler last_standby_mode_time:%u secs",f_last_standby_mode_time));

            PeriodicRebootHandling(APPBASE_GetTimeFromBootup());
        }
        else
        {
            EPGE_ERROR_DBG(("PeriodicReboot_HandleStandbyMode: Get Current UTC Time Failed"));
        }
    }
    else if (new_opr_mode == NORMAL_MODE)
    {
        /* reset the last recorded time for Standby mode */
        f_last_standby_mode_time = 0;
        EPGE_DBG(("PeriodicReboot_StandbyModeHandler in NORMAL MODE")); 

        if ( f_standby_inactivity_reboot_timer_running == TRUE)
        {
            /* clear the standby inactivity timer */
            TIMEUTIL_ClearTimer(&f_standby_inactivity_reboot_timer);

             /* reset standby inactivity timer running status */
             f_standby_inactivity_reboot_timer_running = FALSE;
        }
    }
}

/*********************************************************************
  *  Function Name : PeriodicReboot_UpdateSettings
 *
 *    Description   : This function to update periodic reboot settings
 *    Parameters    : periodic_reboot_settings
 *                  : settings_len length of settings data
 *
 *    Returns       : VOID
 *
 ********************************************************************/
void PeriodicReboot_UpdateSettings(_in_ PERIODIC_REBOOT_SETTINGS *periodic_reboot_settings, _in_ USHORT settings_len)
{
    EPGE_DBG(("PeriodicReboot_UpdateSettings: Updating settings for Periodic Reboot: settings_len = %d",settings_len));

    if ((NULL != periodic_reboot_settings) && (0 != settings_len))
    {
        if ((sizeof(UBYTE) == settings_len) && (0 == (UBYTE)f_periodic_reboot_settings.periodic_reboot_start_time))
        {
            f_feature_status_signaled = PERIODIC_REBOOT_STATUS_DISABLED;
        }
        else
        {
            EPGE_DBG(("PeriodicReboot_UpdateSettings: Before  StartTime: %u, EndTime: %u, Min PRT: %u, Threshold reboot time: %u, Inactivity period: %u",
                                          periodic_reboot_settings->periodic_reboot_start_time,
                                          periodic_reboot_settings->periodic_reboot_end_time,
                                          periodic_reboot_settings->minimun_periodic_reboot_time,
                                          periodic_reboot_settings->threshold_reboot_time,
                                          periodic_reboot_settings->inactivity_period));
             /* Update cached periodic reboot settings */
            f_periodic_reboot_settings.periodic_reboot_start_time = periodic_reboot_settings->periodic_reboot_start_time;
            f_periodic_reboot_settings.periodic_reboot_end_time = periodic_reboot_settings->periodic_reboot_end_time;
            f_periodic_reboot_settings.minimun_periodic_reboot_time = periodic_reboot_settings->minimun_periodic_reboot_time;
            f_periodic_reboot_settings.threshold_reboot_time = periodic_reboot_settings->threshold_reboot_time;
            f_periodic_reboot_settings.inactivity_period = periodic_reboot_settings->inactivity_period;

            f_feature_status_signaled = PERIODIC_REBOOT_STATUS_ENABLED;
        }
    }
}

/*********************************************************************
  *  Function Name : PeriodicReboot_ConditionCheckHandler
 *
 *    Description   : This function checks the conditions required for periodic reboot to occur
 *
 *   Parameters  : time_from_bootup
 *
 *    Returns       : VOID
 *
 ********************************************************************/
void PeriodicReboot_Handler(_in_ ULONG time_from_bootup)
{
    if (time_from_bootup % f_periodic_reboot_interval_time == 0)
    {
        EPGE_DBG(("PeriodicReboot_Handler: Periodic Reboot condition check started"));
        PeriodicRebootHandling(time_from_bootup);
    }
}

ITV_EXIT_REASON_CODE PeriodicReboot_GetReasonCodeForITVExit(void)
{
    ITV_EXIT_REASON_CODE reason = ITV_EXIT_REASON_PERIODIC_REBOOT;

    if (PERIODIC_REBOOT_PERIOD_THRESHOLD == f_periodic_reboot_period)
    {
        reason = ITV_EXIT_REASON_THRESHOLD_PERIODIC_REBOOT;
    }

    EPGE_DBG(("PeriodicReboot_GetReasonCodeForITVExit: reason = %d",reason));
    return reason;
}

/************STATIC Function Definition************************/

/* This function checks the conditions required for periodic reboot to occur */
static void PeriodicRebootHandling(_in_ ULONG time_from_bootup)
{
    BOOLEAN is_max_pr_completed = FALSE;

    EPGE_DBG(("PeriodicRebootHandling"));
    
    /* Check if feature is enabled and Minimum periodic reboot time is completed */
    if ((IsPeriodicRebootEnabled() == TRUE) && (IsMinPeriodicRebootTimeCompleted(time_from_bootup) == TRUE))
    {
        f_periodic_reboot_interval_time = PERIODIC_REBOOT_INTERVAL_CHECK_ON_MPRT;
        f_periodic_reboot_period = PERIODIC_REBOOT_PERIOD_WARNING;

        /* Check if Time is available and Threshold periodic reboot time + minimum periodic reboot time  is completed */
        /* OR the STB is within the reboot window period */
        if ((TRUE == APPBASE_IsSystemTimeAvailable()) && (IsBoxWithinRebootWindowPeriod() == TRUE))
        {
            is_max_pr_completed = IsMaxPeriodicRebootTimeCompleted(time_from_bootup);
            if (TRUE == is_max_pr_completed)
            {
                f_periodic_reboot_period = PERIODIC_REBOOT_PERIOD_THRESHOLD;
            }
            if (IsBoxInStandbyOperatingMode() == TRUE)
            {
                /* Standby Mode */
                AttemptPeriodicRebootInStandbyMode();
            }
            else
            {
                /* Normal mode */
                /*is_max_pr_completed or is box inactive for Inactivity duration */
                if ((TRUE == is_max_pr_completed) || (TRUE == IsBoxInactive()))
                {
                    AttemptPeriodicRebootInNormalMode();
                }
            }
        }
        else
        {
            EPGE_DBG(("PeriodicRebootHandling : Either Max periodic reboot time is not completed "
                "or STB is not within the reboot window period "));
        }
    }
    else
    {
        EPGE_DBG(("PeriodicRebootHandling : Feature not enabled or minimum reboot time not completed "));
    }
}

/* This function will read the feature_status field from NVRAM 
     to check if Periodic Reboot feature is enabled /disabled */
static BOOLEAN IsPeriodicRebootEnabled(void)
{
    BOOLEAN ret_val = FALSE;
    STATUS status = ERROR;
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};
    PERIODIC_REBOOT_STATUS feature_status = PERIODIC_REBOOT_STATUS_DISABLED;

    EPGE_DBG(("IsPeriodicRebootEnabled"));

    status = STORAGE_API_GetPeriodicRebootInfo(&periodic_reboot_info);
    if (OK == status)
    {
        if ((PERIODIC_REBOOT_STATUS_ENABLED == periodic_reboot_info.feature_status) &&
            (PERIODIC_REBOOT_STATUS_ENABLED == f_feature_status_signaled))
        {
            feature_status = PERIODIC_REBOOT_STATUS_ENABLED;
        }
        ret_val = (feature_status == PERIODIC_REBOOT_STATUS_ENABLED ) ? TRUE : FALSE;
    }
    else
    {
        EPGE_ERROR_DBG(("IsPeriodicRebootEnabled: nvram read failed"));
    }

    EPGE_DBG(("IsPeriodicRebootEnabled: Return value: %s", (ret_val == TRUE) ? "TRUE" : "FALSE"));

    return ret_val;
}

/* This function will check Standby operating mode */
static BOOLEAN IsBoxInStandbyOperatingMode(void)
{
    OPERATING_MODES stb_mode = STANDBY_MODE;
    BOOLEAN ret_val = FALSE;

    EPGE_DBG(("IsBoxInStandbyOperatingMode"));

    ENGAPISystemGetSTBOpertingMode(&stb_mode);

    ret_val = (stb_mode == STANDBY_MODE) ? TRUE : FALSE;

    EPGE_DBG(("IsBoxInStandbyOperatingMode: Return value: %s",(ret_val == TRUE) ? "TRUE":"FALSE"));

    return ret_val;
}

/* This function will check if the STB is running for more than
     Minimum Periodic Reboot time */
static BOOLEAN IsMinPeriodicRebootTimeCompleted(_in_ ULONG time_from_bootup)
{
    BOOLEAN ret_val = FALSE;

    EPGE_DBG(("IsMinPeriodicRebootTimeCompleted"));

    /* check if the time from bootup is more than the client configuration for minimum periodic reboot time */
    if (time_from_bootup >= f_periodic_reboot_settings.minimun_periodic_reboot_time)
    {
        ret_val = TRUE;
    }

    EPGE_DBG(("IsMinPeriodicRebootTimeCompleted: Return value: %s", (ret_val == TRUE) ? "TRUE":"FALSE"));

    return ret_val;
}

/* This function will check if the STB is running for more than 
     Minimum Periodic Reboot time + Threshold reboot time*/
static BOOLEAN IsMaxPeriodicRebootTimeCompleted(_in_ ULONG time_from_bootup)
{
    BOOLEAN ret_val = FALSE;

    EPGE_DBG(("IsMaxPeriodicRebootTimeCompleted"));

    if (time_from_bootup >= (f_periodic_reboot_settings.minimun_periodic_reboot_time + f_periodic_reboot_settings.threshold_reboot_time))
    {
        ret_val = TRUE;
    }

    EPGE_DBG(("IsMaxPeriodicRebootTimeCompleted: Return value: %s", (ret_val == TRUE) ? "TRUE":"FALSE"));

    return ret_val;
}

 /* This function will check whether the box is within the Reboot window period or not. */
static BOOLEAN IsBoxWithinRebootWindowPeriod(void)
{
    BOOLEAN in_range = FALSE;
    ULONG start_time = 0;
    ULONG end_time = 0;

    start_time = f_periodic_reboot_settings.periodic_reboot_start_time;
    end_time = f_periodic_reboot_settings.periodic_reboot_end_time;

    EPGE_DBG(("IsBoxWithinRebootWindowPeriod start_time[%u] seconds, end_time[%u] seconds",start_time,end_time));

    in_range = APPBASE_IsBoxWithinOperatingPeriod(start_time,end_time);

    EPGE_DBG(("IsBoxWithinRebootWindowPeriod: Return in_range : %s", (in_range == TRUE) ? "TRUE":"FALSE"));

    return in_range;
}

#ifndef STB_ZAPPER
/* This function will update the last viewed position for the recorded event 
   before periodic reboot */
static STATUS SaveLastViewedPlaybackPosition(void)
{
    STATUS status = ERROR;
    LONG last_viewed_position = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    LOCATOR locator = {0};

    EPGE_DBG(("SaveLastViewedPlaybackPosition"));
#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* get the current Engine state */
    if (SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif /* FEATURE_XTV_TWO_STEP_INIT */
    {
        /* Get stream type */
        xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo xstatus=[%d] stream_type=[%d]",xstatus, stream_type));
        /* Update position if recording playback */
        if ((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_PLAYBACK))
        {
            /* Get playback postion */
            xstatus = ENGAPIStreamStateGetPlayPosition(xconnection, &last_viewed_position);
            EPGE_DBG(("ENGAPIStreamStateGetPlayPosition status=[%d], xconnection=[%d], position=[%ld]",xstatus, xconnection, last_viewed_position));
            if (xstatus == XSTATUS_OK)
            {
                /* Get current event reference */
                xstatus = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
                if (xstatus == XSTATUS_OK)
                {
                    /* Update the last viewed position for the recorded event before periodic reboot */
                    xstatus = ENGAPIXtvEimSetXTVLastPlaybackPosition(&locator, (XULONG)last_viewed_position);
                    if (xstatus == XSTATUS_OK)
                    {
                        status = OK;
                    }
                }
            }
        }
        EPGE_DBG(("SaveLastViewedPlaybackPosition status=[%d],last_viewed_position=[%ld]",xstatus, last_viewed_position));
    }

    return status;
}
#endif /* STB_ZAPPER */

/* This function will store Periodic reboot reason, Mute status, last tuned 
     channel number and last audio level to nvram before Periodic reboot. */
static STATUS SavePeriodicRebootStateInNVRAM(void)
{
     STATUS status = ERROR;
     BOOLEAN is_mute = FALSE;
     ULONG current_ansi_time = 0;
     USHORT audio_percentage_level =0;
     STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};

     EPGE_DBG(("SavePeriodicRebootStateInNVRAM"));

     /* Get current mute status */
     status = ENGAPISystemGetMuteState(&is_mute);

     /* Get current ANSI time */
     status |= ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_ansi_time);

    /* Get current Audio level */
    status |= ENGAPIStorageGetAudioVolume(&audio_percentage_level);

    if( IsBoxInStandbyOperatingMode() == TRUE )
    {
        /* If periodic reboot happens in Standby mode , set the last tuned channel to 0 */
        /* This ensure when box boots up in standby mode next time, EPG doesnt apply */
        /* audio level , mute status and last tuned channel */
        periodic_reboot_info.last_tuned_channel = 0;
    }
    else
    {
        periodic_reboot_info.last_tuned_channel = f_last_tuned_channel_cache;
    }

    periodic_reboot_info.reboot_reason = PERIODIC_REBOOT_REASON_AUTOMATIC;
    periodic_reboot_info.last_mute_status = (is_mute == TRUE ) ? PERIODIC_REBOOT_STATUS_MUTE : PERIODIC_REBOOT_STATUS_UNMUTE;
    periodic_reboot_info.last_audio_output_level = audio_percentage_level;
    periodic_reboot_info.last_reboot_time = current_ansi_time;

    /* Save data in NVRAM */
    status |= STORAGE_API_PutPeriodicRebootInfo(&periodic_reboot_info);

    EPGE_DBG(("SavePeriodicRebootStateInNVRAM status[%d]",status));

    return status;
}

/* This function will check if any key press happened during Inactivity period */
static BOOLEAN IsBoxInactive(void)
{
     BOOLEAN ret_val = FALSE;
     ULONG seconds_since_last_keypress = 0;
     ULONG num_ticks = 0;

     APIGetTicksSinceLastKeyPress(&num_ticks);
     /* Convert  ticks to seconds */
     seconds_since_last_keypress = num_ticks / TICKS_PER_SECOND;

     EPGE_DBG(("IsBoxInactive: seconds_since_last_keypress:%u ", seconds_since_last_keypress));

     /* Check if any key is pressed during inactivity period. */
     /*  If last key pressed time is greater than Inactivity period , then it means */
     /* key was not pressed during inactivity period */
     if (seconds_since_last_keypress >= f_periodic_reboot_settings.inactivity_period)
     {
          ret_val = TRUE;
     }

     EPGE_DBG(("IsBoxInactive ret_value:%s", (ret_val == TRUE) ? "TRUE" : "FALSE"));

     return ret_val;
}

#ifndef STB_ZAPPER
/* This function will check if any inprogress recording exist during periodic reboot window */
static BOOLEAN IsRecordingConflictExist(void)
{
    BOOLEAN           recording_conflict = FALSE;
    XTV_EVENT_FILTER  xtv_filter = {0};
    STATUS            status = ERROR;
    ULONG             duration_to_start = 0;
    ULONG             event_duration = 0;

    EPGE_DBG(("IsRecordingConflictExist"));

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* get the current Engine state */
    if (SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif /* FEATURE_XTV_TWO_STEP_INIT */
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

        /* This api will returns recording conflict as true if any on going recording
        considering Start guard and End guard times */
        status = XTVEIM_GetCurrentXTVEventInfo(&xtv_filter, &recording_conflict,
                                               &duration_to_start, &event_duration);

        EPGE_DBG(("IsRecordingConflictExist :status[%d] recording_conflict:[%d]"
            "duration_to_start:[%u] secs event_duration:[%u] secs",
            status,recording_conflict,duration_to_start,event_duration));
    }

    EPGE_DBG(("IsRecordingConflictExist: recording_conflict=[%s]", (recording_conflict == TRUE) ? "TRUE" : "FALSE"));

    return recording_conflict;
}
#endif /* STB_ZAPPER */

/* This function will check if reminder is active during reboot window period */
static BOOLEAN IsReminderConflictExist(void)
{
    STATUS status = ERROR;
    BOOLEAN reminder_conflict = FALSE;
    BOOLEAN   reminder_active    = FALSE;
    XTV_EVENT_FILTER xtv_filter = {0};
    ULONG reminder_time_to_start = 0;
    ULONG reminder_duration = 0;
    USHORT reminder_alert_time = 0;

    EPGE_DBG(("IsReminderConflictExist"));

    xtv_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK |XTV_EVENT_FILTER_XSORT_MASK;
    xtv_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_REMIND;
    xtv_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;

    /* This function provide details about the first reminder event in the reminder list. 
       Reminder_active is returned true in case if any reminder is available.*/
    /* reminder_time_to_start value means hw much time in seconds is pending for reminder event to start.
       If reminder event has already started, */
    /* the value returned is 0 throughout the event duration. */
    /* Reminder_duration gives the duration of the event which is booked for reminder.*/
    status = XTVEIM_GetCurrentXTVEventInfo(&xtv_filter, &reminder_active,&reminder_time_to_start,&reminder_duration);

    /* There is an active reminder, so check further for reminder conflict with periodic reboot */
    if( (status == OK) && (reminder_active == TRUE) )
    {
        /*Get reminder alert time from nvram*/
        status =  ENGAPIStorageGetBookedProgramAlertTime(&reminder_alert_time);

        EPGE_DBG(("IsReminderConflictExist : reminder_active:%d, reminder_time_to_start:%u secs "
            "reminder_duration:%u secs, reminder_alert_time:%d secs",
            reminder_active,reminder_time_to_start,reminder_duration,reminder_alert_time));

        /* If reminder_time_to_start is less or equal toreminder_alert_time, means STB is in active reminder window */
        /* So return reminder conflict as true */
        if (reminder_time_to_start <= reminder_alert_time)
        {
             reminder_conflict = TRUE;
        }
    }

    EPGE_DBG(("IsReminderConflictExist reminder_conflict:%s",(reminder_conflict == TRUE) ? "TRUE" : "FALSE"));

    return reminder_conflict;
}

/* This function will save data in nvram and reset the STB. */
static void PerformPeriodicReboot(void)
{
    EPGE_DBG(("Enter PerformPeriodicReboot"));

#ifndef STB_ZAPPER
    /* Save playback postion for PVR BOX */
    if (OK != SaveLastViewedPlaybackPosition())
    {
        EPGE_FATAL_DBG(("PerformPeriodicReboot: saving record playback position Failed!! Not expected"));
    }
#endif /* STB_ZAPPER */

    if (OK == SavePeriodicRebootStateInNVRAM())
    {
        OSTimeDly(PERIODIC_REBOOT_TIME_DLY);
        APIResetSTB();
    }
    else
    {
        EPGE_FATAL_DBG(("PerformPeriodicReboot: NVRAM set Failed!! Not expected"));
    }
}

/* This function will attempt to do periodic reboot in standby mode.
    If the STB is in standby mode for more than inactivity time, perform reboot.
    If not , then start a timer for standby inactivity duration. */
static void AttemptPeriodicRebootInStandbyMode(void)
{
    STATUS status = ERROR;
    ULONG current_ansi_time = 0;
    ULONG standby_mode_duration = 0;
#ifndef STB_ZAPPER
    BOOLEAN recording_conflict = FALSE;
#endif /* STB_ZAPPER */

    EPGE_DBG(("AttemptPeriodicRebootInStandbyMode"));

#ifndef STB_ZAPPER
    /* Check if any inprogress recording can conflict with periodic reboot */
    recording_conflict = IsRecordingConflictExist();
    if (FALSE == recording_conflict)
#endif /* STB_ZAPPER */
    {
        status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_ansi_time);

        if (status == OK)
        {
            /* Calculate the time duration for which the STB was in Standby mode */
            standby_mode_duration = current_ansi_time - f_last_standby_mode_time;

            EPGE_DBG(("AttemptPeriodicRebootInStandbyMode standby_mode_duration:%d seconds", standby_mode_duration));

            if (standby_mode_duration >=  STANDBY_INACTIVITY_TIME)
            {
                PerformPeriodicReboot();
            }
            else
            {
                StartStandbyRebootTimer(standby_mode_duration);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AttemptPeriodicRebootInStandbyMode: Get Current UTC Time Failed"));
        }
    }
}

  /* Function to start the timer for standby inactivity */
 static void StartStandbyRebootTimer(_in_ USHORT standby_mode_duration)
 {
    STATUS status = ERROR;

    EPGE_DBG(("Enter StartStandbyRebootTimer"));

    /* Check if timer is already running */
    if ( f_standby_inactivity_reboot_timer_running == FALSE)
    {
        /* start a timer for the remaining duration */
        f_standby_inactivity_reboot_timer.delay        =  STANDBY_INACTIVITY_TIME - standby_mode_duration;
        f_standby_inactivity_reboot_timer.timer_proc   = StandbyRebootTimerCallback;
        status = TIMEUTIL_SetTimer(&f_standby_inactivity_reboot_timer);

        if (status == OK)
        {
            f_standby_inactivity_reboot_timer_running = TRUE;
        }
    }
 }

 /* Callback function for standby inactivty reboot timer */
static void StandbyRebootTimerCallback(_in_ TIMEUTIL_TIMER *timer)
{
     EPGE_DBG(("Enter StandbyRebootTimerCallback"));

     /* reset standby inactivity timer running status */
     f_standby_inactivity_reboot_timer_running = FALSE;

     if (IsBoxInStandbyOperatingMode() == TRUE)
     {
         EPGE_DBG(("Enter StandbyRebootTimerCallback : AttemptPeriodicRebootInStandbyMode"));
         AttemptPeriodicRebootInStandbyMode();
     }
}

/* This function will check if reminder/recoding exist during periodic reboot window period */
static BOOLEAN IsConflictExist(void)
{
    STATUS status = ERROR;
    BOOLEAN conflict_status = FALSE;

    EPGE_DBG(("IsConflictExist"));

    /* Check if any reminders are booked which can conflict with periodic reboot */
    conflict_status = IsReminderConflictExist();
#ifndef STB_ZAPPER
    /* If their is no reminder conflict check if any inprogress recording
    which can conflict with periodic reboot */
    if (FALSE == conflict_status)
    {
        /* Check if any inprogress recording exist */
        conflict_status = IsRecordingConflictExist();
    }
#endif /* STB_ZAPPER */

    EPGE_DBG(("IsConflictExist conflict_status:%s",(conflict_status == TRUE) ? "TRUE" : "FALSE"));

    return conflict_status;
}


/* This function is called for attempting periodic reboot in Normal STB operating mode */
static void AttemptPeriodicRebootInNormalMode(void)
{
    EPGE_DBG(("AttemptPeriodicRebootInNormalMode"));

    /* Check if any reminder/record conflict exist */
    if (IsConflictExist() == FALSE)
    {
        /* Notify EPG to display Confirmation OSD */
        NotifyPeriodicReboot();
    }
    else
    {
        EPGE_DBG(("AttemptPeriodicRebootInNormalMode: deferred due to reminder/record conflict"));
    }
}

/* Once periodic reboot conditions are met ,this function will exit the ITV and notify EPG to display 
   Periodic reboot confirmation screen */
static void NotifyPeriodicReboot(void)
{
    ULONG payload = 0;
    STATUS status = ERROR;

    EPGE_DBG(("NotifyPeriodicReboot"));

    if (ENGAPIStatesGetApplicationType() == A_ITV)
    {
        f_periodic_reboot_state = PERIODIC_REBOOT_STATE_AWAITING_CONFIRMATION;
        
        /* Post a self event to reload EPG */
        status = APISendSelfEvent(AP_EV_ITV_EXIT_PERIODIC_REBOOT,
                      (void *)&payload,
                      sizeof(payload));

        EPGE_DBG(("NotifyPeriodicReboot: ITV active, posting AP_EV_ITV_EXIT_PERIODIC_REBOOT event status:%d",status));
    }
    else
    {
        /* Notify EPG to display Reboot confirmation OSD */
        if (f_periodic_reboot_status_handler != NULL)
        {
            f_periodic_reboot_state = PERIODIC_REBOOT_STATE_AWAITING_CONFIRMATION;
            f_periodic_reboot_status_handler(f_periodic_reboot_period);
        }
    }
}

