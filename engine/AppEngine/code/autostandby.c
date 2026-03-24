/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  States control Module                               *
*  File Name           :  Autostandby.c                                       *
*  Author              :  Anbalagan R                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG States                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   ramarajb  $$Date:   12 Oct 2006 17:56:00  $ *
*                                                                             *
******************************************************************************/

#include <time.h>
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"

/* XTV includes    */
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apicagen.h"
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
#include "dvbsim.h"
#include "stream.h"
#include "appevent.h"
#include "appinit.h"
#include "favourites.h"
#include "onsim.h"
#include "autostandby.h"
#include "applog.h"
#include "parental.h"
#include "videoguard.h"
#include "pmm.h"

#ifdef FEATURE_CMAF_2_0
#include "apigfx.h"
/*send the key event to graphics*/
#include "apigfxkeyevent.h"
#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottapp.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_AUTOSTANDBY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define TICKS_PER_SECOND        (100)

/* This is the maximum operating period possible. */
#define MAX_OPERATING_PERIOD ((((HOURS_PER_DAY - 1) * MINUTES_PER_HOUR) \
    + (MINUTES_PER_HOUR - 1)) * SECONDS_PER_MINUTE)

typedef enum _AUTO_STANDBY_STATES
{
    AUTO_STANDBY_INIT_STATE,
    AUTO_STANDBY_WAIT_STATE,
    AUTO_STANDBY_INACTIVE_STATE,
    AUTO_STANDBY_WARNING_STATE,
    AUTO_STANDBY_ON_STATE,
    AUTO_STANDBY_DISABLED_STATE,
    AUTO_STANDBY_INVALID_STATE
}AUTO_STANDBY_STATES;

typedef STATUS (*STATE_CHANGE_EVENT_HANDLER)(void);

typedef struct _AUTO_STANDBY_CONTROL
{
    AUTO_STANDBY_MODE auto_standby_mode;        /* auto standby mode */
    AUTO_STANDBY_STATES current_state;          /* current state of state machine */
    AUTO_STANDBY_STATES previous_state;     /* previous state of state machine */
    ULONG operating_start_time;                 /* In seconds */
    ULONG operating_end_time;                   /* In seconds */
    ULONG inactive_period;                      /* In seconds */
    ULONG warning_period;                       /* In seconds */
    BOOLEAN timer_running;                      /* timer running status */
    BOOLEAN settings_updated;                   /* settings update status */
    AutoStandbyHandler notify_tms_handler;	/*callback to QT/QML */
    AutoStandbyHandler notify_handler;  /*callback to EPG engine*/
}AUTO_STANDBY_CONTROL;

static STATUS ChangeAutoStandbyState(AUTO_STANDBY_STATES new_state);
static STATUS AutoStandby_InitState_Handler(void);
static STATUS AutoStandby_WaitState_Handler(void);
static STATUS AutoStandby_InactiveState_Handler(void);
static STATUS AutoStandby_WarningState_Handler(void);
static STATUS AutoStandby_OnState_Handler(void);
static STATUS AutoStandby_DisabledState_Handler(void);
static STATUS AutoStandby_Timer_Callback(TIMEUTIL_TIMER *timer);
static STATUS AutoStandby_Random_Timer_Callback(ULONG timer_id, TAG param);

static BOOLEAN IsAutoStandbyEnabled(void);
static BOOLEAN IsBoxInStandbyMode(void);
static BOOLEAN IsKeyPressedDuringInactivePeriod(void);
static BOOLEAN IsKeyPressedDuringWarningPeriod(void);
static BOOLEAN IsValidOperatingPeriod(USHORT start_time, USHORT end_time, USHORT inactivity_period);

static STATUS StartAutostandbyTimer(ULONG time_duration);
static void StopAutostandbyTimer(void);
static STATUS StartAutostandbyRandomTimer(ULONG time_duration);
static void StopAutostandbyRandomTimer(void);

static void NotifyAutoStandbyEvent(_in_ AUTO_STANDBY_EVENT event);

/*Method to check the stream type as according to Evolution if stream type is
STREAM_TYPE_REVIEWBUFFER_PLAYBACK then system should not go to Active standby*/
static BOOLEAN IsStreamTypeRBPlayback(void);
static void AutoStandbyGetTicksSinceLastKeyPress(ULONG * num_ticks);


#ifdef FEATURE_CMAF_2_0
static void AutoStandby_gfxGetTicksSinceLastKeyPress(ULONG *num_ticks);
#endif

#ifdef FEATURE_AUTO_STANDBY_REBOOT
static void ReadCEBitValue(_out_ UBYTE *ce_bit_value);
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

/* Auto standby control structure */
static AUTO_STANDBY_CONTROL f_auto_standby_control = {
                                                AUTO_STANDBY_DISABLED,
                                                AUTO_STANDBY_INVALID_STATE,
                                                AUTO_STANDBY_INVALID_STATE,
                                                0,
                                                0,
                                                0,
                                                0,
                                                FALSE,
                                                FALSE,
                                                NULL,
                                                NULL
                                            };

/* Auto standby timer handle */
static TIMEUTIL_TIMER f_auto_standby_timer = {0, NULL, NULL};
static ULONG f_auto_standby_random_timer_id = 0;

/* Remembering that is there any pending action or not on standby key press */
static BOOLEAN f_action_pending_on_standby_key_press = FALSE;

static BOOLEAN f_auto_standby_init_flag = FALSE;

/* Project specific Auto standby random duration */
static ULONG f_auto_standby_random_dur = 0;

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/* Last known CE bit value to detect changes */
static UBYTE f_last_ce_bit_value = 0; /* 0 = Residential mode (default) */
#endif

/*
 * Note: Below is the array of state handlers, the order of these handlers should be
 * same as states defined in AUTO_STANDBY_STATES
 */
static STATE_CHANGE_EVENT_HANDLER f_auto_standby_state_handlers[] = {
                    AutoStandby_InitState_Handler,
                    AutoStandby_WaitState_Handler,
                    AutoStandby_InactiveState_Handler,
                    AutoStandby_WarningState_Handler,
                    AutoStandby_OnState_Handler,
                    AutoStandby_DisabledState_Handler   };

#ifdef FEATURE_CMAF_2_0
static BOOLEAN f_is_gfx_key_required = FALSE;
static ULONG f_astby_last_key_time = 0; /* measured in ticks (1 tick = 10mSecs) */
#endif

/******************************************************************************
*   Function        :   ENGAPIAutoStandbyUpdateSettings
*
* Description       :   Update the Auto standby settings
*
*   Parameters  :   _in_ PERSISTENT_AUTO_STANDBY_CONTROL * settings to update
*
*   Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS ENGAPIAutoStandbyUpdateSettings(
                    _in_ PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyUpdateSettings"));
    EPGE_DBG(("ENGAPIAutoStandbyUpdateSettings: settings: %p", settings));

    if(ENGAPIAutoStandbyValidateSettings(settings) == OK)
    {
          EPGE_DBG(("ENGAPIAutoStandbyUpdateSettings: Mode: %u, Start time: %u, End time: %u, Inactive time: %u, Warning time: %u",
                                                        settings->autoStandbyMode,
                                                        settings->operatingStartTime,
                                                        settings->operatingEndTime,
                                                        settings->inactivePeriod,
                                                        settings->warningPeriod));

        f_auto_standby_control.auto_standby_mode        =
                    settings->autoStandbyMode;
        f_auto_standby_control.operating_start_time     =
                    APPBASE_ConvertHoursToSeconds(settings->operatingStartTime);
        f_auto_standby_control.operating_end_time       =
                    APPBASE_ConvertHoursToSeconds(settings->operatingEndTime);
        f_auto_standby_control.inactive_period          =
                    (ULONG)settings->inactivePeriod * SECONDS_PER_MINUTE;
        f_auto_standby_control.warning_period           =
                    (ULONG)settings->warningPeriod * SECONDS_PER_MINUTE;
        status = OK;
    }

    if(status == OK)
    {
        f_auto_standby_control.settings_updated = TRUE;
        EPGE_DBG(("ENGAPIAutoStandbyUpdateSettings: valid=true"));
    }
    else
    {
        EPGE_DBG(("ENGAPIAutoStandbyUpdateSettings: valid=false"));
    }

    EPGE_DBG(("ENGAPIAutoStandbyUpdateSettings: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIAutoStandbyUpdateSettings"));

    return status;
}

/******************************************************************************
*   Function        :   ENGAPIAutoStandbyInit
*
*   Description :   Initialize the Auto Standby state machine to run
*
* Parameters        :   None
*
*   Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS ENGAPIAutoStandbyInit(void)
{
    STATUS      status = ERROR;
    uint32_t    client_config_delay_duration = 0;
#ifdef FEATURE_AUTO_STANDBY_REBOOT
    AUTO_STANDBY_REBOOT_CONFIG reboot_config = {0};
    UBYTE ce_bit_value = 0;
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyInit"));

    if(f_auto_standby_init_flag ==  FALSE)
    {
        if(f_auto_standby_control.settings_updated == TRUE)
        {
            f_auto_standby_control.previous_state =
                f_auto_standby_control.current_state = AUTO_STANDBY_INVALID_STATE;

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/*
 * Auto-standby (NVRAM Value) Behaviour Table
 * CE bit is set:
 * +---------------------+---------------------------+-----------------+---------------------+--------------+-----------------------+
 * | Auto-standby        | NVRAM Value to String     | Standby Reboot  | Active Mode Reboot  | Auto Standby | Auto Standby Reboot   |
 * | (NVRAM Value)       | Mapping in UI             |                 |                     |              |                       |
 * +---------------------+---------------------------+-----------------+---------------------+--------------+-----------------------+
 * | "ON"  (SET)         | "DISABLE"                 | NO              | NO                  | NO           | NO                    |
 * | "OFF" (NOT-SET)     | "ENABLE"                  | YES             | YES                 | NO           | NO                    |
 * +---------------------+---------------------------+-----------------+---------------------+--------------+-----------------------+
 *
 * CE-Bit is not set:
 * +---------------------+---------------------------+-----------------+---------------------+--------------+-----------------------+
 * | Auto-standby        | NVRAM Value to String     | Standby Reboot  | Active Mode Reboot  | Auto Standby | Auto Standby Reboot   |
 * | (NVRAM Value)       | Mapping in UI             |                 |                     |              |                       |
 * +---------------------+---------------------------+-----------------+---------------------+--------------+-----------------------+
 * | "ON"  (SET)         | "ENABLE"                  | YES             | NO                  | YES          | YES                   |
 * | "OFF" (NOT-SET)     | "DISABLE"                 | YES             | NO                  | NO           | NO                    |
 * +---------------------+---------------------------+-----------------+---------------------+--------------+-----------------------+
 */
            /* Determine CE schedule reboot based on min_stb_run_time_CE,
             * CE bit value, and current autostandby mode.
             */
            if ((Client_AutoStandRebootConfig(&reboot_config) == OK) &&
                (reboot_config.min_stb_run_time_CE > 0))
            {
                ReadCEBitValue(&ce_bit_value);

                if (f_last_ce_bit_value != ce_bit_value)
                {
                    f_last_ce_bit_value = ce_bit_value;

                    if (ce_bit_value != 0)
                    {
                        if (f_auto_standby_control.auto_standby_mode ==
                            AUTO_STANDBY_ENABLED)
                        {
                            /* For CE bit enabled customer, Auto standby enable NVRAM field is mapped for Auto reboot disable.
                             * CE bit set, autostandby enabled: disable autostandby
                             * and disable CE schedule reboot
                             */
                            EPGE_DBG(("ENGAPIAutoStandbyInit: CE mode, disabling"
                                " autostandby"));
                            f_auto_standby_control.auto_standby_mode =
                                AUTO_STANDBY_DISABLED;
                            PMMSetCEScheduleRebootEnabled(FALSE);
                        }
                        else
                        {
                            /* CE bit set, autostandby disabled: enable CE schedule
                             * reboot
                             */
                            EPGE_DBG(("ENGAPIAutoStandbyInit: CE mode, enabling"
                                " CE schedule reboot"));
                            PMMSetCEScheduleRebootEnabled(TRUE);
                        }
                    }
                    else
                    {
                        /* CE bit not set (residential): restore autostandby mode
                         * from NVRAM (may have been overridden in CE mode) and
                         * disable CE schedule reboot.
                         */
                        PERSISTENT_AUTO_STANDBY_CONTROL nvram_settings = {0};
                        if (ENGAPIStorageGetAutoStandbyControl(&nvram_settings) == OK)
                        {
                            f_auto_standby_control.auto_standby_mode =
                                (AUTO_STANDBY_MODE)nvram_settings.autoStandbyMode;
                            EPGE_DBG(("ENGAPIAutoStandbyInit: Residential mode,"
                                " restored autostandby mode from NVRAM: %u",
                                f_auto_standby_control.auto_standby_mode));
                        }
                        PMMSetCEScheduleRebootEnabled(FALSE);
                    }
                }
            }
#endif /* FEATURE_AUTO_STANDBY_REBOOT */
            EPGE_DBG(("ENGAPIAutoStandbyInit: going to AUTO_STANDBY_INIT_STATE"));
            status = ChangeAutoStandbyState(AUTO_STANDBY_INIT_STATE);
            f_auto_standby_init_flag = TRUE;
        }
        else
        {
            EPGE_DBG(("ENGAPIAutoStandbyInit: Settings validation failed"));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIAutoStandbyInit: Already completed"));
        status = OK;
    }

    /* Initialize auto standby random delay value if client config has defined random delay */
    if(OK == CLIENT_getActionDelayDuration(CLIENT_ID_RANDOM_DELAY_AUTO_STANDBY, &client_config_delay_duration) && client_config_delay_duration > 0)
    {
        if (ERROR == ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_RANDOM_DELAY_AUTO_STANDBY, &f_auto_standby_random_dur))
        {
            EPGE_DBG(("ENGAPIAutoStandbyInit: Auto standby random delay is not enabled"));
        }
        else
        {
            EPGE_DBG(("ENGAPIAutoStandbyInit: Auto standby random delay [%u]", f_auto_standby_random_dur));
        }
     }

    EPGE_DBG(("ENGAPIAutoStandbyInit: Return status: %u", status));

    EPGE_EXIT_DBG(("ENGAPIAutoStandbyInit"));

    return status;
}

/******************************************************************************
*   Function        :   ENGAPIAutoStandbyRegisterAutoStandbyHandler
*
* Description       :   API registers the notification handler to the EPG Auto standby listener
*
* Parameters        :   handler - pointer to function which will be called to notify the listener
*
*   Returns     :   None
******************************************************************************/
void ENGAPIAutoStandbyRegisterAutoStandbyHandler(
                        _in_ AutoStandbyHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyRegisterAutoStandbyHandler"));
    EPGE_DBG(("ENGAPIAutoStandbyRegisterAutoStandbyHandler: handler: %p", handler));

    f_auto_standby_control.notify_handler = handler;

    EPGE_EXIT_DBG(("ENGAPIAutoStandbyRegisterAutoStandbyHandler"));
}

/******************************************************************************
*   Function        :   ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler
*
* Description       :   API registers the notification handler to the TMS Auto standby listener
*
* Parameters        :   handler - pointer to function which will be called to notify the listener
*
*   Returns     :   None
******************************************************************************/
void ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler(
                        _in_ AutoStandbyHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler"));
    EPGE_DBG(("ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler: handler: %p", handler));

    f_auto_standby_control.notify_tms_handler = handler;

    EPGE_EXIT_DBG(("ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler"));
}
/******************************************************************************
*   Function        :   ENGAPIAutoStandbyValidateSettings
*
*   Description :   Validates the given auto standby settings are correct or not
*
*   Parameters  :   PERSISTENT_AUTO_STANDBY_CONTROL * - auto standby settings
*
*   Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS ENGAPIAutoStandbyValidateSettings(
                        _in_ PERSISTENT_AUTO_STANDBY_CONTROL *param)
{
    STATUS ret_val = OK;

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyValidateSettings"));
    EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: param: %p", param));

    if(param == NULL)
    {
        ret_val = ERROR;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: invalid structure"));
    }
    else if(param->autoStandbyMode > AUTO_STANDBY_ENABLED)
    {
        ret_val = AUTOSTANDBY_INVALID_MODE;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: invalid mode: %u", param->autoStandbyMode));
    }
    else if(APPBASE_IsValidTime(param->operatingStartTime) == FALSE)
    {
        ret_val = AUTOSTANDBY_INVALID_START_TIME;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: invalid start time: %u", param->operatingStartTime));
    }
    else if(APPBASE_IsValidTime(param->operatingEndTime) == FALSE)
    {
        ret_val = AUTOSTANDBY_INVALID_END_TIME;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: invalid end time: %u", param->operatingEndTime));
    }
    else if(param->operatingStartTime == param->operatingEndTime)
    {
        ret_val = AUTOSTANDBY_EQUAL_START_END_TIME;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: invalid start and end time"));
    }
    else if(param->warningPeriod > MINUTES_PER_HOUR)
    {
        ret_val = AUTOSTANDBY_INVALID_WARNING_PERIOD;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: invalid warning period: %u", param->warningPeriod));
    }
    else if(param->inactivePeriod == 0)
    {
        ret_val = AUTOSTANDBY_INVALID_INACTIVE_PERIOD;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: invalid inactive time: %u", param->inactivePeriod));
    }
    else if (!IsValidOperatingPeriod(param->operatingStartTime, param->operatingEndTime, param->inactivePeriod))
    {
        ret_val = AUTOSTANDBY_OPERATING_AND_INACTIVITY_PERIOD_CONFLICT;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: inactivity period is greater"
                "then autostandby window"));
    }
    else if (param->inactivePeriod < (USHORT)(param->warningPeriod))
    {
        ret_val = AUTOSTANDBY_INACTIVITY_AND_WARNING_PERIOD_CONFLICT;
        EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: inactivity period [%u] is less"
                "then warning period [%u]", param->inactivePeriod, param->warningPeriod));
    }

    EPGE_DBG(("ENGAPIAutoStandbyValidateSettings: Return status: %u", ret_val));

    EPGE_EXIT_DBG(("ENGAPIAutoStandbyValidateSettings"));

    return ret_val;
 }

STATUS ENGAPIAutoStandbyActionOnKeyPressed(void)
{
    STATUS                  status      = OK;
    AUTO_STANDBY_STATES     next_state  = AUTO_STANDBY_DISABLED_STATE;

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyActionOnKeyPressed"));
    EPGE_DBG(("ENGAPIAutoStandbyActionOnKeyPressed "));

    if(f_auto_standby_control.current_state == AUTO_STANDBY_WARNING_STATE)
    {
        /* stop the warning timer */
        StopAutostandbyTimer();
        /* change the state */
        next_state = AUTO_STANDBY_INACTIVE_STATE;
        ChangeAutoStandbyState(next_state);
        /* send the notification to EPG for remove the warning OSD */
        NotifyAutoStandbyEvent(REMOVE_WARNING);

    }
    else
    {
        /* As per the current design no need to take any action */
    }

    EPGE_DBG(("ENGAPIAutoStandbyActionOnKeyPressed: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIAutoStandbyActionOnKeyPressed"));
    return status;
}

STATUS ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(_out_ BOOLEAN *in_range)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod"));
    EPGE_DBG(("ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod "));

    if (NULL != in_range)
    {
        *in_range = APPBASE_IsBoxWithinOperatingPeriod(f_auto_standby_control.operating_start_time,
                    f_auto_standby_control.operating_end_time);
        status = OK;
    }

    EPGE_DBG(("ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod: Return status: %u in_range: %d", status, *in_range));
    EPGE_EXIT_DBG(("ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod"));

    return status;
}

STATUS ENGAPIAutoStandbySetAutoStandbyControl(
                    _in_ PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbySetAutoStandbyControl"));
    EPGE_DBG(("ENGAPIAutoStandbySetAutoStandbyControl: settings: %p", settings));

    status = ENGAPIAutoStandbyValidateSettings(settings);
    if(status == OK)
    {
        status = ENGAPIStorageSetAutoStandbyControl(settings);
        if(status == OK)
        {
            /* Start or Restart the Auto standby state machine */
            f_auto_standby_init_flag = FALSE;
            status = ENGAPIAutoStandbyInit();
        }
    }

    EPGE_DBG(("ENGAPIAutoStandbySetAutoStandbyControl: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIAutoStandbySetAutoStandbyControl"));

    return status;
}

STATUS ENGAPIAutoStandbyGetAutoStandbyControl(
                    _out_ PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAutoStandbyGetAutoStandbyControl"));
    EPGE_DBG(("ENGAPIAutoStandbyGetAutoStandbyControl: settings: %p", settings));

    status = ENGAPIStorageGetAutoStandbyControl(settings);

    EPGE_DBG(("ENGAPIAutoStandbyGetAutoStandbyControl: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIAutoStandbyGetAutoStandbyControl"));

    return status;
}

/******************************************************************************
*   Function        :   AUTOSTANDBY_StandbyModeHandler
*
* Description       :   API which notifies Auto standby module about the box
*                   operating mode change.
*
*   Parameters  :   UBYTE - box operating mode
*
*   Returns     :   None
******************************************************************************/
void AUTOSTANDBY_StandbyModeHandler( _in_ UBYTE stand_by_mode)
{
    AUTO_STANDBY_STATES state = AUTO_STANDBY_DISABLED_STATE;

    EPGE_ENTRY_DBG(("AUTOSTANDBY_StandbyModeHandler"));
    EPGE_DBG(("AUTOSTANDBY_StandbyModeHandler: stand_by_mode: %u", stand_by_mode));

    if( stand_by_mode == NORMAL_MODE)
    {
        state = AUTO_STANDBY_INIT_STATE;
    }

    ChangeAutoStandbyState(state);

    EPGE_EXIT_DBG(("AUTOSTANDBY_StandbyModeHandler"));
}

void AUTOSTANDBY_SetPendingActionOnStandbyKeyPress(void)
{
    /* Needs to set the pending action flag if the current auto standby state is AUTO_STANDBY_WARNING_STATE,
    as we can't notify the REMOVE_WARNING now because of the VM limitation*/
    if(f_auto_standby_control.current_state == AUTO_STANDBY_WARNING_STATE)
    {
        f_action_pending_on_standby_key_press = TRUE;
    }
}

void AUTOSTANDBY_ActionOnStandbyKeyPress(void)
{
    if(f_action_pending_on_standby_key_press == TRUE)
    {
        NotifyAutoStandbyEvent(REMOVE_WARNING);
        f_action_pending_on_standby_key_press = FALSE;
    }
}

/*****************Static functions***********************/

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/******************************************************************************
*   Function        :   ReadCEBitValue
*
*   Description :   Reads CE bit value from card if card is ready.
*                   If card is not ready or read fails, treats box as residential.
*                   CE bit = 1 is Commercial mode
*                   CE bit = 0 is Residential mode
*
* Parameters        :   ce_bit_value - Output parameter to store CE bit value
*
*   Returns     :   None (always sets ce_bit_value, defaults to 0/residential on error)
******************************************************************************/
static void ReadCEBitValue(_out_ UBYTE *ce_bit_value)
{
    STATUS status = ERROR;
    UBYTE card_status = 0;

    /* Default to residential mode */
    *ce_bit_value = 0;

    /* Check card status first */
    status = ENGAPIVideoguardGetCardStatus(&card_status);
    if (status == OK && card_status == CA_CARD_READY)
    {
        status = ENGAPIVideoguardReadCaPersonalProperty(
            CA_PERSONAL_PROPERTY_IS_COMMERICAL, ce_bit_value);
        if (status != OK)
        {
            EPGE_ERROR_DBG(("ReadCEBitValue: Failed to read CE bit,"
                " treating as residential, status: 0x%x", status));
            *ce_bit_value = 0;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ReadCEBitValue: Card not ready or failed to get"
            " card status, treating as residential"));
        *ce_bit_value = 0;
    }
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

/* Changes the Auto standby state */
static STATUS ChangeAutoStandbyState(AUTO_STANDBY_STATES new_state)
{
    STATUS status = ERROR;

    EPGE_DBG(("ChangeAutoStandbyState: new_state: %u", new_state));

    f_auto_standby_control.previous_state   =
                    f_auto_standby_control.current_state;
    f_auto_standby_control.current_state    =   new_state;

    EPGE_DBG(("state change: from %d state to %d state",
                                    f_auto_standby_control.previous_state,
                                    f_auto_standby_control.current_state));

#ifdef FEATURE_CMAF_2_0
    if(new_state == AUTO_STANDBY_INACTIVE_STATE)
    {
        if (FALSE == f_is_gfx_key_required)
        {
            f_is_gfx_key_required = TRUE;
            f_astby_last_key_time = 0;
        }
    }
    else if(new_state >= AUTO_STANDBY_ON_STATE)
    {
        if (TRUE == f_is_gfx_key_required)
        {
            f_is_gfx_key_required = FALSE;
            f_astby_last_key_time = 0;
        }
    }
#endif

    if(new_state < AUTO_STANDBY_INVALID_STATE)
    {
        EPGE_DBG(("ChangeAutoStandbyState: calling state handler"));
        status = f_auto_standby_state_handlers[new_state]();
    }
    else
    {
        EPGE_DBG(("ChangeAutoStandbyState: invalid state"));
    }

    EPGE_DBG(("ChangeAutoStandbyState: return status: %u", status));

    return status;
}

/*
 * Hander for Auto standby start state, which makes the decision to transit form start_state
 * to other state,based on current box mode & operating period
 */
static STATUS AutoStandby_InitState_Handler(void)
{
    STATUS status = ERROR;

    AUTO_STANDBY_STATES next_state = AUTO_STANDBY_INVALID_STATE;

    EPGE_DBG(("AutoStandby_InitState_Handler"));

    StopAutostandbyTimer();
#ifdef FEATURE_OPEN_APP_SUPPORT
    /*Reset software download delay if user/box is wakeup from auto standby or any other scenario */
    APISetCoreConfigParam(SOFTWARE_DOWNLOAD_WAIT_TIME,(TAG)(CLIENT_GetSoftwareDownloadStandbyWaitTime()));
    EPGE_DBG(("AutoStandby_InitState_Handler : SOFTWARE_DOWNLOAD_WAIT_TIME reset to default 60 secs"));
#endif /* FEATURE_OPEN_APP_SUPPORT */

    if(IsAutoStandbyEnabled() == FALSE)
    {
        /* Transit from START to DISABLED state */
        next_state = AUTO_STANDBY_DISABLED_STATE;
    }
    else if(IsBoxInStandbyMode() == TRUE)
    {
        /* Transit from START to STANDBY_ON state */
        next_state = AUTO_STANDBY_ON_STATE;
    }
    else
    {
        if(APPBASE_IsBoxWithinOperatingPeriod(f_auto_standby_control.operating_start_time,
            f_auto_standby_control.operating_end_time) == TRUE)
        {
            /* Transit from START to COUNTDOWN state */
            next_state = AUTO_STANDBY_INACTIVE_STATE;
        }
        else
        {
            /* Transit from START to WAIT state */
            next_state = AUTO_STANDBY_WAIT_STATE;
        }
    }

    status = ChangeAutoStandbyState(next_state);

    EPGE_DBG(("AutoStandby_InitState_Handler: Return status: %u", status));

    return status;
}

/*
 * Hander for Auto standby wait state, which calculates time duration for the state machine
 * to be in wait state and start the AST1 timer
 */
static STATUS AutoStandby_WaitState_Handler(void)
{
    NDS_TIME current_time = { 0 };
    ULONG time_diff = 0;
    STATUS status = ERROR;

    EPGE_DBG(("AutoStandby_WaitState_Handler"));

    /* Get the current time */
    APIGetLocalNdsCurrentTime(&current_time);

    /* Calculate the time diff. b/w current time and operating period start time */
    if(current_time.mutc <= f_auto_standby_control.operating_start_time)
    {
        /*
         * Note: Calculate time diff, if current time is lesser than auto standby operating
         * period start time. eg: current time is 20:00 and start time is 22:00
         */
        time_diff =
        f_auto_standby_control.operating_start_time - current_time.mutc;
    }
    else
    {
        /*
         * Note: Calculate time diff, if current time is greater than auto standby operating
         * period start time. eg: current time is 21:00 and start time is 09:00
         */
        time_diff = (SECONDS_PER_DAY - current_time.mutc) +
                    f_auto_standby_control.operating_start_time;
    }

    /* Start the AST1 timer */
    status = StartAutostandbyTimer(time_diff);

    EPGE_DBG(("AutoStandby_WaitState_Handler: Return status: %u", status));

    return status;

}

/*
 * Hander for Auto standby timer countdown state, which checks box inactive period
 * during Auto standby operating period, and start the AST2 timer
 */
static STATUS AutoStandby_InactiveState_Handler(void)
{
    STATUS status = OK;
    ULONG time_since_last_key_press = 0;
    ULONG countdown_timer_period = 0;
    AUTO_STANDBY_STATES previous_state = f_auto_standby_control.previous_state;
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    UBYTE is_ott_app_active = FALSE;
#endif
    BOOLEAN is_random_timer = FALSE;

    EPGE_DBG(("AutoStandby_InactiveState_Handler"));

    if((IsStreamTypeRBPlayback() == TRUE) &&
        (previous_state == AUTO_STANDBY_INACTIVE_STATE))
    {
        /* if Stream type is RB Playback then system
           then start timer with inactive_period*/
        countdown_timer_period = f_auto_standby_control.inactive_period;
        EPGE_DBG(("AutoStandby_InactiveState_Handler:stream type is RBPlayback So start inactive timer"));
    }
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    else if((OK == ENGAPIPREINTOTTAPPGetOTTAppActiveStatus(&is_ott_app_active)) &&
        (is_ott_app_active == TRUE) &&
        (previous_state == AUTO_STANDBY_INACTIVE_STATE))
    {
        /* if native app is not active then start timer with inactive_period*/
        countdown_timer_period = f_auto_standby_control.inactive_period;
        EPGE_DBG(("AutoStandby_InactiveState_Handler:ott app is active So start inactive timer"));
    }
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
    else if((previous_state == AUTO_STANDBY_INACTIVE_STATE) ||
        (previous_state == AUTO_STANDBY_WARNING_STATE))
    {
        AutoStandbyGetTicksSinceLastKeyPress(&time_since_last_key_press);
        EPGE_DBG(("AutoStandbyGetTicksSinceLastKeyPress() Returned: time_since_last_key_press: %u", time_since_last_key_press));

        /* Contvert the ticks to seconds */
        time_since_last_key_press /= TICKS_PER_SECOND;

        /* start inactivity timer for remaining time since last key press */
        if(f_auto_standby_control.inactive_period > time_since_last_key_press)
        {
            countdown_timer_period = f_auto_standby_control.inactive_period -
                                    time_since_last_key_press;
        }
        else
        {
            /* start random inactivity timer for remaining random time since last key press */
            if (f_auto_standby_random_dur > 0)
            {
                countdown_timer_period = (f_auto_standby_control.inactive_period + (f_auto_standby_random_dur/MILLISECS_PER_SEC)) -
                                            time_since_last_key_press;
                countdown_timer_period *= MILLISECS_PER_SEC;
                countdown_timer_period += (f_auto_standby_random_dur % MILLISECS_PER_SEC);
                is_random_timer = TRUE;
             }
         }
    }
    else            /* Transition from wait_state or warning_state */
    {
        countdown_timer_period = f_auto_standby_control.inactive_period;
    }

     /* Start the AST2 timer  */
    if (FALSE == is_random_timer)
    {
        status = StartAutostandbyTimer(countdown_timer_period);
    }
    else /* Start the Random timer */
    {
        status = StartAutostandbyRandomTimer(countdown_timer_period);
    }

    EPGE_DBG(("AutoStandby_InactiveState_Handler: Return status: %u", status));

    return status;
}

/*
 * Hander for Auto standby warning state, which sends self event or notify the Auto standby
 * listener based on the interactive active status, and start the AST3 timer
 */
static STATUS AutoStandby_WarningState_Handler(void)
{
    STATUS status = OK;
    ULONG payload = 0;

    EPGE_DBG(("AutoStandby_WarningState_Handler"));

    /* if interactive is running, exit it & reload EPG*/
    if(ENGAPIStatesGetApplicationType() == A_ITV)
    {
        EPGE_DBG(("AutoStandby_WarningState_Handler: ITV active, posting AP_EV_ITV_AUTO_STANDBY_WARNING event"));
        /* Post a self event to reload EPG*/
        status = APISendSelfEvent(AP_EV_ITV_AUTO_STANDBY_WARNING,
                        (void *)&payload,
                        sizeof(payload));
    }
    else
    {
        /* Notify EPG to display the warning OSD */
        NotifyAutoStandbyEvent(DISPLAY_WARNING);
    }

    /* Start the AST3 timer */
    status = StartAutostandbyTimer(f_auto_standby_control.warning_period);

    EPGE_DBG(("AutoStandby_WarningState_Handler: Return status: %u", status));

    return status;
}

/*
 * Hander for Auto standby on state, which notifies the Auto standby
 */
static STATUS AutoStandby_OnState_Handler(void)
{
    uint32_t swdl_reboot_random_delay = 0;
    EPGE_DBG(("AutoStandby_OnState_Handler"));
#ifdef FEATURE_OPEN_APP_SUPPORT
    /*Get and update the randomization duration for software download reboot if bos is in auto standby mode (AUTO_STANDBY_ON_STATE)*/
    if(OK == ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_RANDOM_DELAY_SWDL_REBOOT, &swdl_reboot_random_delay))
    {
        /*double check we are always getting possitive number */
        if(swdl_reboot_random_delay>0)
        {
            /*convert MS to seconds*/
            swdl_reboot_random_delay = swdl_reboot_random_delay / NUMBER_OF_MILLISECONDS_PER_SEC;
        }
        else
        {
            swdl_reboot_random_delay = 0;
        }
        EPGE_DBG(("AutoStandby_OnState_Handler :  swdl_reboot_random_delay : %u", swdl_reboot_random_delay));
        /*Set the Core config param for how long the box needs to wait in standby before software download.*/
        APISetCoreConfigParam(SOFTWARE_DOWNLOAD_WAIT_TIME,(TAG)(CLIENT_GetSoftwareDownloadStandbyWaitTime() + swdl_reboot_random_delay));
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    if(IsBoxInStandbyMode() == FALSE)
    {
        /* Notify the EPG to switch to standby mode */
        NotifyAutoStandbyEvent(SWITCH_TO_STANDBY);
    }

    return OK;
}

/*
 * Hander for Auto standby end state, which kill the AST1, AST2 or AST3 timer if active
 */
static STATUS AutoStandby_DisabledState_Handler(void)
{
    EPGE_DBG(("AutoStandby_DisabledState_Handler"));

    StopAutostandbyTimer();

    f_auto_standby_control.current_state = AUTO_STANDBY_INVALID_STATE;
    f_auto_standby_control.previous_state = AUTO_STANDBY_INVALID_STATE;

    return OK;
}

/*
 * Auto standby timer callback, which take decition to transit from current state to another
 * state based on box mode, current time and current state.
 * Additionaly handles for random delay wtih separate timer running in milliseconds precession.
 */
static STATUS AutoStandby_Timer_Callback(TIMEUTIL_TIMER *timer)
{

    AUTO_STANDBY_STATES next_state = AUTO_STANDBY_INVALID_STATE;
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    UBYTE is_ott_app_active = FALSE;
#endif
    STATUS status = OK;

    EPGE_DBG(("AutoStandby_Timer_Callback"));

    f_auto_standby_control.timer_running = FALSE;

    if(IsAutoStandbyEnabled() == FALSE)
    {
        EPGE_DBG(("switching to DISABLED_STATE"));
        /* Transit to DISABLED state */
        next_state = AUTO_STANDBY_DISABLED_STATE;
    }
    else if(IsBoxInStandbyMode() == TRUE)
    {
        EPGE_DBG(("switching to ON_STATE"));
        /* Transit to STANDBY_ON state */
        next_state = AUTO_STANDBY_ON_STATE;
    }
    else
    {
        if(f_auto_standby_control.current_state == AUTO_STANDBY_WAIT_STATE)
        {
            EPGE_DBG(("operating period started: switching to INACTIVE_STATE"));
            next_state = AUTO_STANDBY_INACTIVE_STATE;
        }
        else if(f_auto_standby_control.current_state ==
                                            AUTO_STANDBY_INACTIVE_STATE)
        {
            if(APPBASE_IsBoxWithinOperatingPeriod(f_auto_standby_control.operating_start_time,
                f_auto_standby_control.operating_end_time) == TRUE)
            {
                if(IsStreamTypeRBPlayback() == TRUE)
                {
                    /* if Stream type is RB Playback then system shall not go to
                    Active Standby */
                    next_state = AUTO_STANDBY_INACTIVE_STATE;
                }
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
                else if((OK == ENGAPIPREINTOTTAPPGetOTTAppActiveStatus(&is_ott_app_active)) &&
                      (is_ott_app_active == TRUE))
                {
                    /* In IVP case if ott app is active then system shall not go to
                    Active Standby */
                    EPGE_DBG(("OTT App is active, so continue in AUTO_STANDBY_INACTIVE_STATE "));
                    next_state = AUTO_STANDBY_INACTIVE_STATE;
                }
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
                else if (f_auto_standby_random_dur == 0 || f_auto_standby_random_timer_id != 0)
                {
                    /* Handle inactivity expiry when no random delay is available or random timer expires */
                    f_auto_standby_random_timer_id = 0;
                    if(IsKeyPressedDuringInactivePeriod() == TRUE)
                    {
                        EPGE_DBG(("keypress_in_inactive_period = true : switching to INACTIVE_STATE"));
                        next_state = AUTO_STANDBY_INACTIVE_STATE;
                    }
                    else
                    {
                        EPGE_DBG(("keypress_in_inactive_period = false: switching to WARNING_STATE"));
                        next_state = AUTO_STANDBY_WARNING_STATE;
                    }
                }
                else
                {
                    /*
                     * Start random timer when random delay is available and random timer not yet started.
                     * No state change needed, continue to run random timer in INACTIVE_STATE
                     */
                    EPGE_DBG(("Continuing INACTIVE_STATE with random duration : %u", f_auto_standby_random_dur));
                    status = StartAutostandbyRandomTimer(f_auto_standby_random_dur);
                    return status;
                }
            }
            else
            {
                EPGE_DBG(("operatng_period_expired=true: switching to WAIT_STATE"));
                next_state = AUTO_STANDBY_WAIT_STATE;
            }
        }
        else if(f_auto_standby_control.current_state ==
                                            AUTO_STANDBY_WARNING_STATE)
        {
            if(IsKeyPressedDuringWarningPeriod() == TRUE)
            {
                EPGE_DBG(("keypress_in_warning_period=true: switching to INACTIVE_STATE"));
                next_state = AUTO_STANDBY_INACTIVE_STATE;
            }
            else
            {
                EPGE_DBG(("keypress_in_warning_period=false: switching to ON_STATE"));
                next_state = AUTO_STANDBY_ON_STATE;
            }
        }
    }

    ChangeAutoStandbyState(next_state);

    return(OK);
}

/*
 * Auto standby random timer callback, just forwards the notification to auto standby callback
 * to decide on transistion to next state
 */
static STATUS AutoStandby_Random_Timer_Callback(ULONG timer_id, TAG param)
{
    EPGE_DBG(("AutoStandby_Random_Timer_Callback"));
    AutoStandby_Timer_Callback(NULL);
    return(OK);
}

/*
 * starts the timer. The timer can be AST1, AST2 or AST3
 */
static STATUS StartAutostandbyTimer(ULONG time_duration)
{
    STATUS status = ERROR;

    EPGE_DBG(("StartAutostandbyTimer: time_duration: %u", time_duration));

    f_auto_standby_timer.delay      = time_duration;
    f_auto_standby_timer.timer_proc = AutoStandby_Timer_Callback;
    f_auto_standby_timer.userdata   = NULL;

    status = TIMEUTIL_SetTimer(&f_auto_standby_timer);

    if(status == OK)
    {
        f_auto_standby_control.timer_running = TRUE;
    }

    EPGE_DBG(("StartAutostandbyTimer: Return status: %u", status));
    return status;
}

/*
 * Stops the timer, if it is running. The timer can be AST1, AST2 or AST3
 */
static void StopAutostandbyTimer(void)
{
    EPGE_DBG(("StopAutostandbyTimer"));

    if(f_auto_standby_control.timer_running == TRUE )
    {
        TIMEUTIL_ClearTimer(&f_auto_standby_timer);
        f_auto_standby_control.timer_running = FALSE;
    }
    /* Stop random timer */
    StopAutostandbyRandomTimer();
}

/*
 * Starts the random timer.
 */
static STATUS StartAutostandbyRandomTimer(ULONG time_duration)
{
    STATUS status = ERROR;

    EPGE_DBG(("StartAutostandbyRandomTimer: time_duration(ms): %u", time_duration));

    /* Start new timer */
    if (OK != APISetTimerCallback(time_duration, NULL, AutoStandby_Random_Timer_Callback, &f_auto_standby_random_timer_id))
    {
        f_auto_standby_random_timer_id = 0;
        EPGE_DBG(("StartAutostandbyRandomTimer: Random timer creation failed"));
    }
    else
    {
        status = OK;
        EPGE_DBG(("StartAutostandbyRandomTimer: Successfully created Random timer"));
    }

    EPGE_DBG(("StartAutostandbyRandomTimer: Return status: %u", status));
    return status;
}

/*
 * Stops the random timer, if it is running.
 */
static void StopAutostandbyRandomTimer(void)
{
    EPGE_DBG(("StopAutostandbyRandomTimer"));

    if(f_auto_standby_random_timer_id != 0)
    {
        APIClearTimerCallback(f_auto_standby_random_timer_id);
        f_auto_standby_random_timer_id = 0;
    }
}

/*
 * Checks whether the auto standby mode is enabled or not
 */
static BOOLEAN IsAutoStandbyEnabled(void)
{
    BOOLEAN ret_val = FALSE;

    EPGE_DBG(("IsAutoStandbyEnabled"));

    ret_val = (f_auto_standby_control.auto_standby_mode ==
                AUTO_STANDBY_ENABLED) ? TRUE : FALSE;

    EPGE_DBG(("IsAutoStandbyEnabled: Return value: %u", ret_val));

    return ret_val;
}

/*
 * Checks whether the box in Auto standby operating period or not
 */
static BOOLEAN IsBoxInStandbyMode(void)
{
    OPERATING_MODES stbMode = STANDBY_MODE;
    BOOLEAN ret_val = FALSE;

    EPGE_DBG(("IsBoxInStandbyMode"));

    ENGAPISystemGetSTBOpertingMode(&stbMode);

    ret_val = (stbMode==NORMAL_MODE)? FALSE:TRUE;

    EPGE_DBG(("IsBoxInStandbyMode: Return value: %u", ret_val));

    return ret_val;
}

/*
 * Checks whether any key pressed during standby inactive period
 */
static BOOLEAN IsKeyPressedDuringInactivePeriod(void)
{
    ULONG time_since_last_key_press = 0;
    BOOLEAN ret_val = FALSE;

    EPGE_DBG(("IsKeyPressedDuringInactivePeriod"));

    AutoStandbyGetTicksSinceLastKeyPress(&time_since_last_key_press);
    /* Contvert the ticks to seconds */
    time_since_last_key_press /= TICKS_PER_SECOND;

    /* check if key is pressed during inactive_period when random timer is not available */
    if (f_auto_standby_random_dur == 0)
    {
        ret_val = (time_since_last_key_press <
            f_auto_standby_control.inactive_period)? TRUE : FALSE;
    }
    else
    {
        /* check if key is pressed during inactive_period + random delay */
        ret_val = (time_since_last_key_press <
            (f_auto_standby_control.inactive_period+(f_auto_standby_random_dur/MILLISECS_PER_SEC)))? TRUE : FALSE;
    }

    EPGE_DBG(("IsKeyPressedDuringInactivePeriod: Return value: %u", ret_val));

    return ret_val;
}

/*
 * Checks whether any key pressed during standby warning period
 */
static BOOLEAN IsKeyPressedDuringWarningPeriod(void)
{

    ULONG time_since_last_key_press = 0;
    BOOLEAN ret_val = FALSE;

    EPGE_DBG(("IsKeyPressedDuringWarningPeriod"));

    AutoStandbyGetTicksSinceLastKeyPress(&time_since_last_key_press);
    /* Contvert the ticks to seconds */
    time_since_last_key_press /= TICKS_PER_SECOND;

    ret_val = (time_since_last_key_press <
        f_auto_standby_control.warning_period)? TRUE : FALSE;

    EPGE_DBG(("IsKeyPressedDuringWarningPeriod: Return value: %u", ret_val));

    return ret_val;
}

static void NotifyAutoStandbyEvent(_in_ AUTO_STANDBY_EVENT event)
{
    if(f_auto_standby_control.notify_tms_handler)
    {
        EPGE_DBG(("NotifyAutoStandbyEvent: Notifying AUTO_STANDBY_EVENT [%d]", event));
        f_auto_standby_control.notify_tms_handler(event);
    }
    else
    {
        EPGE_DBG(("NotifyAutoStandbyEvent: Listener not registered"));
    }

    if(f_auto_standby_control.notify_handler)
    {
        EPGE_DBG(("NotifyAutoStandbyEvent: Notifying AUTO_STANDBY_EVENT [%d]", event));
        f_auto_standby_control.notify_handler(event);
    }
    else
    {
        EPGE_DBG(("NotifyAutoStandbyEvent: Listener not registered"));
    }

}

/*Method to check the stream type as according to Evolition if stream type is
STREAM_TYPE_REVIEWBUFFER_PLAYBACK then system should not go to Active standby*/
static BOOLEAN IsStreamTypeRBPlayback(void)
{
    BOOLEAN retval = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo (&xconn, &stream_type);

    EPGE_DBG(("IsStreamTypeRBPlayback: ENGAPIStreamStateGetCurrentDecoderInfo: xstatus[%d],stream_type[%d],xconn[%d]",
                xstatus, stream_type, xconn));

    if((xstatus == XSTATUS_OK) && (xconn != XCONNECTION_INVALID)&&
        (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
    {
        retval = TRUE;
        EPGE_DBG(("IsStreamTypeRBPlayback: stream_type REVIEWBUFFER_PLAYBACK"));
    }

    EPGE_DBG(("IsStreamTypeRBPlayback: retval[%d]",retval));
    return retval;
}

/* This function validates Whether operating period is greater then inactivity
   period. This function takes operating period start time, end time in 24 hours
   format and inactivity period in minutes.*/
static BOOLEAN IsValidOperatingPeriod(USHORT start_time,
                    USHORT end_time, USHORT inactivity_period)
{
    ULONG operating_period = 0;
    ULONG local_start_time = 0;
    ULONG local_end_time = 0;
    ULONG iperiod = 0;
    BOOLEAN ret = FALSE;

    EPGE_DBG(("IsValidOperatePeriod"));
    local_start_time = APPBASE_ConvertHoursToSeconds(start_time);
    local_end_time = APPBASE_ConvertHoursToSeconds(end_time);
    iperiod = inactivity_period * SECONDS_PER_MINUTE;
    EPGE_DBG(("IsValidOperatePeriod: iperiod in sec = %u", iperiod));

    if (local_start_time > local_end_time)
    {
        operating_period = SECONDS_PER_DAY - local_start_time + local_end_time;
    }
    else
    {
        operating_period = local_end_time - local_start_time;
    }
    EPGE_DBG(("IsValidOperatePeriod: operating_period in sec = %u", operating_period));

     /*Inactive period can be more then a day (i.e >24hrs) only if the operation
       period is set to max value (i.e. start time 0000 to end time 2359) or
       inactive period can be even equal to the operating period, which is
       a valid scenario. */
    if ((operating_period == MAX_OPERATING_PERIOD) || (operating_period >= iperiod))
    {
        ret = TRUE;
    }

    return ret;
}

static void AutoStandbyGetTicksSinceLastKeyPress(ULONG *num_ticks)
{
#ifdef FEATURE_CMAF_2_0
    AutoStandby_gfxGetTicksSinceLastKeyPress(num_ticks);
#else
    APIGetTicksSinceLastKeyPress(num_ticks);
#endif
}

#ifdef FEATURE_CMAF_2_0
STATUS AutoStandby_GfxKeyEvent(void)
{
    STATUS ret_status = OK;

    if (f_is_gfx_key_required == TRUE)
    {
        APIGetOSTime(&f_astby_last_key_time);
        EPGE_DBG(("AutoStandby_GfxKeyEvent : f_astby_last_key_time:%ld", f_astby_last_key_time));

        ret_status = ENGAPIAutoStandbyActionOnKeyPressed();
    }
    return ret_status;
}

static void AutoStandby_gfxGetTicksSinceLastKeyPress(ULONG *num_ticks)
{
    ULONG current_ticks = 0;

    /* getting the current time in ticks */
    APIGetOSTime(&current_ticks);

    /* diff between current time and last key time */
    *num_ticks = current_ticks - f_astby_last_key_time;

    EPGE_DBG(("AutoStandby_gfxGetTicksSinceLastKeyPress : *num_ticks = %ld ", *num_ticks));
}
#endif /* FEATURE_CMAF_2_0 */

#ifdef FEATURE_AUTO_STANDBY_REBOOT

/* This function is used to check, whether box standby is gone due to Autostandby or not.
 * if this function return as TRUE, then box went to standby due to autostandby feature
 */
BOOLEAN AutoStandby_IsBoxInAutoStandby( )
{
    BOOLEAN auto_standby = FALSE;

    EPGE_ENTRY_DBG(("AutoStandby_IsBoxInAutoStandby"));

    if( (FALSE == IsKeyPressedDuringInactivePeriod( )) &&
        (FALSE == IsKeyPressedDuringWarningPeriod( )))
    {
        auto_standby = TRUE;
    }
    EPGE_EXIT_DBG(("AutoStandby_IsBoxInAutoStandby"));
    return auto_standby;
}

/* This function is used to get the current/next start time of auto standby window timing */
ULONG AutoStandby_GetAutoStandbyTimeDiff(void)
{
    NDS_TIME current_time = { 0 };
    ULONG   time_diff = 0;

    EPGE_ENTRY_DBG(("AutoStandby_GetAutoStandbyTimeDiff"));

    /* Get the current time */
    APIGetLocalNdsCurrentTime(&current_time);
    EPGE_DBG(("APIGetLocalNdsCurrentTime: current_time mutc: %u mjd:%u", current_time.mutc, current_time.mjd));
    EPGE_DBG(("operating_start_time:%u operating_end_time:%u",
                        f_auto_standby_control.operating_start_time, f_auto_standby_control.operating_end_time));

    /* Calculate the time diff. b/w current time and operating period start time */
    if(current_time.mutc <= f_auto_standby_control.operating_start_time)
    {
        /*
         * Note: Calculate time diff, if current time is lesser than auto standby operating
         * period start time. eg: current time is 20:00 and start time is 22:00
         */
        time_diff = f_auto_standby_control.operating_start_time - current_time.mutc;
    }
    else
    {
        /*
         * Note: Calculate time diff, if current time is greater than auto standby operating
         * period start time. eg: current time is 21:00 and start time is 09:00
         */
        time_diff = (SECONDS_PER_DAY - current_time.mutc) + f_auto_standby_control.operating_start_time;
    }
    EPGE_DBG(("AutoStandby_GetAutoStandbyTimeDiff time_diff :%u", time_diff));
    EPGE_EXIT_DBG(("AutoStandby_GetAutoStandbyTimeDiff"));
    return time_diff;
}

/* This function add given seconds to current time and inform whether it is in operation window duration or not */
BOOLEAN AutoStandby_IsRandomTimeWithinOperatingPeriod(_in_ ULONG random_wait_time)
{
    ULONG start_time = 0;
    ULONG end_time = 0;
    NDS_TIME current_time = {0};
    STATUS status = ERROR;
    BOOLEAN in_range = FALSE;

    EPGE_ENTRY_DBG(("AutoStandby_IsRandomTimeWithinOperatingPeriod"));

    status = APIGetLocalNdsCurrentTime(&current_time);

    EPGE_DBG(("APIGetLocalNdsCurrentTime: current_time mutc: %u mjd:%u status:%u", current_time.mutc, current_time.mjd, status));
    EPGE_DBG(("operating_start_time:%u operating_end_time:%u", f_auto_standby_control.operating_start_time, f_auto_standby_control.operating_end_time));

    if (status == OK)
    {
        start_time  = f_auto_standby_control.operating_start_time;
        end_time    = f_auto_standby_control.operating_end_time;

        /* add random wait time into mutc to check the operation range */
        current_time.mutc+= random_wait_time;

       /* if mutc goes beyond SECONDS_PER_DAY, we are doing wrap around
        *
        * Example:
        * Box Auto standby duration is 10pm to 6 am and current time is 11.55 pm
        * and thus current time in mutc is 86100 and max possible mutc value is 86400 per day.
        * argument value "random_wait_time" comes with sum of (random value of 900 + guard time of 300)
        * if "random_wait_time" is more than 300, then this api will FALSE even though we are in auto standby duration.
        *
        * current mutc = 86100(11.55 pm) + random_wait_time = 900 ( 15 mins) ==> 87000 which is more than 24 hours
        * In this case, this api return as FALSE but we are actully in standby duration which means 00.10 AM
        *
        * To handle this use cases, we are doing wrap around , which means it goes to next day and then doing condition check.
        */
        current_time.mutc = current_time.mutc % SECONDS_PER_DAY;

        /* 8 am to 6 am */
        /* Eg: start time is 21:00 and end time is 09:00 */
        if (start_time > end_time)
        {
            if ((current_time.mutc <= end_time) || (current_time.mutc >= start_time))
            {
                in_range = TRUE;
            }
        }
        else
        {
            /* Eg: start time is 20:00 and end time is 22:00 */
            if ((current_time.mutc >=start_time) && (current_time.mutc <= end_time))
            {
                in_range = TRUE;
            }
        }
    }
    EPGE_DBG(("AutoStandby_IsRandomTimeWithinOperatingPeriod: Return in_range : %s", (in_range == TRUE) ? "TRUE":"FALSE"));
    EPGE_EXIT_DBG(("AutoStandby_IsRandomTimeWithinOperatingPeriod"));
    return in_range;
}

/******************************************************************************
*   Function        :   AUTOSTANDBY_HandleCAEvents
*
*   Description :   Public API to handle CA events from videoguard. This
*                   function reinitializes AutoStandby to adjust mode based
*                   on CE bit status. Only proceeds if CE bit value has changed.
*
* Parameters        :   None
*
*   Returns     :   None
******************************************************************************/
void AUTOSTANDBY_HandleCAEvents(void)
{
    AUTO_STANDBY_REBOOT_CONFIG reboot_config = {0};
    UBYTE ce_bit_value = 0;
    
    EPGE_ENTRY_DBG(("AUTOSTANDBY_HandleCAEvents"));
    
    /* Check if CE bit value has changed to avoid duplicate effort */
    ReadCEBitValue(&ce_bit_value);
    
    /* Only proceed if CE bit value has changed */
    if (f_last_ce_bit_value != ce_bit_value)
    {
        EPGE_DBG(("AUTOSTANDBY_HandleCAEvents: CE bit changed from %u to %u", 
                  f_last_ce_bit_value, ce_bit_value));
        
        /* Reset init flag to allow re-initialization */
        f_auto_standby_init_flag = FALSE;
        
        /* Re-initialize AutoStandby which will check CE bit and set mode */
        ENGAPIAutoStandbyInit();
    }
    else
    {
        EPGE_DBG(("AUTOSTANDBY_HandleCAEvents: CE bit unchanged (%u), skipping reinit", 
                  ce_bit_value));
    }
    
    EPGE_EXIT_DBG(("AUTOSTANDBY_HandleCAEvents"));
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */
