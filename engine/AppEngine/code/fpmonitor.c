/******************************************************************************
*  Copyright (c) 2026  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name           : Fingerprint Reception Monitoring for Anti-Piracy Sanction OSD
*  Task/Module Name       : AppEngine - Fingerprint Monitor
*  File Name              : fpmonitor.c
*  Author                 : GitHub Copilot
*  Originated             : 2026
*  Description            : Implements fingerprint (FP) EMM monitoring timer
*                           logic for the Anti Piracy Sanction OSD
*
*                           Monitors overt FP EMM reception with MTR and TT
*                           timers. Exempt conditions (standby, FTA, third
*                           party services, CA problems) suspend monitoring.
*                           NIT linkage descriptor parsed for configuration.
*
*******************************************************************************/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "api_ffs.h"
#include <sys/stat.h>
#include <stdbool.h>
#include "apimhc.h"
#include "apicaci.h"
#include "appevent.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiprov.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apirtc.h"


#include "appbase.h"
#include "states.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "transportstream.h"

#include "dvbsim.h"
#include "parental.h"
#include "videoguard.h"
#include "streamstate.h"
#include "appenglog.h"
#include "fpmonitor.h"

/* NIT table-type value for ENGAPIDvbSimGetLinkageService */
/* TABLE_TYPE_NIT (2) is used from TABLE_TYPE_LINKAGE_DESC enum in client_cfg.h */

/* -------------------------------------------------------------------------
 * Debug macro
 * ------------------------------------------------------------------------- */

#if (defined _DEBUG && (defined ENG_FPMONITOR_DBG || defined ENG_ALL_DBG))
    #define EPGE_DBG(params)   EPGE_FPMONITOR_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/* -------------------------------------------------------------------------
 * Internal constants
 * ------------------------------------------------------------------------- */

/* Minimum buffer size: size byte + feature enabler byte */
#define FP_PARAMS_MIN_BUFFER_SIZE   (2U)

/* Maximum buffer size: size + enabler + MTR + TT + TOT = 5 bytes */
#define FP_PARAMS_MAX_BUFFER_SIZE   (5U)

/* Minimum MTR (min_overt_fp_reception_time) value in minutes */
#define FP_MONITOR_MTR_TIME_MIN_VALUE            (5U)

/* Minimum auto tune time (TOT) value in seconds */
#define FP_MONITOR_AUTO_TUNE_TIME_MIN_VALUE  (1U)

/* Milliseconds per minute - used for timer delay calculation */
#define FP_MSECS_PER_MINUTE         (60000UL)

/* NIT descriptor buffer offsets */
#define FP_DESC_SIZE_OFFSET           (0U)
#define FP_DESC_FEATURE_OFFSET        (1U)
#define FP_DESC_MTR_OFFSET            (2U)
#define FP_DESC_TT_OFFSET             (3U)
#define FP_DESC_TOT_OFFSET            (4U)

/* Macro to set current FP monitor state */
#define SET_FP_MONITOR_STATE(_STATE) f_fp_monitor_info.fp_monitor_state = _STATE;

/* Macro to get current FP monitor state */
#define GET_FP_MONITOR_STATE() f_fp_monitor_info.fp_monitor_state

/* Macro to check if FP monitor is enabled */
#define IS_FP_MONITOR_ENABLED() f_fp_monitor_info.fp_monitor_control

/* -------------------------------------------------------------------------
 * Static module state
 * ------------------------------------------------------------------------- */

/* NIT-derived FP monitoring configuration (zeroed until
 * FPMONITOR_InitiateFPMonitor is called) */
static FP_MONITOR_STATUS_INFO f_fp_monitor_info;

/* MTR timer id - API_TIMER_ID_INVALID when no MTR timer is running */
static ULONG f_fp_mtr_timer_id = API_TIMER_ID_INVALID;

/* Threshold timer id - API_TIMER_ID_INVALID when no threshold timer is running */
static ULONG f_fp_threshold_timer_id = API_TIMER_ID_INVALID;

/* EPGEngine sanction OSD notification callback */
static FPMonitorSanctionOSDHandler f_sanction_handler = NULL;

/* -------------------------------------------------------------------------
 * Forward declarations of private functions
 * ------------------------------------------------------------------------- */

static ULONG   CalculateMTRDelay(void);
static ULONG   CalculateThresholdTimerDelay(void);
static void    FPMonitorMTRTimerCallback(_in_ TAG user_data);
static void    FPMonitorThresholdTimerCallback(_in_ TAG user_data);
static void    NotifySanctionEvent(void);
static void    HandleSignalLockStatus(USHORT context_id, TUNING_STATUS tuning_status);
static STATUS  ParseFPMonitorNitLinkageDescriptor(void);
static STATUS  HandleNewNitReceived(void);
static STATUS  HandleOvertFPReceived(void);
static void    HandleStandbyMode(_in_ OPERATING_MODES operating_mode);
static void    HandleNewPMTUpdate(void);
static void    HandleCAViewingProblem(ULONG msg_num);
static BOOLEAN IsCAMsgNumInExemptionList(ULONG msg_num);
static BOOLEAN IsFPMonitorDescChanged(UBYTE* desc_buffer, USHORT length);
/* =========================================================================
 * Public API implementations
 * ========================================================================= */

/******************************************************************************
 *  Function    : FPMONITOR_HandleEvent
 *
 *  Description : Main event handler for FP monitoring. Central dispatcher for
 *                all FP monitoring events from various sources (PMT updates,
 *                standby changes, signal status, card status, etc.).
 *                Follows event-based architecture pattern for consistency.
 *
 *  Parameters  : _in_ event   - FP monitor event type
 *                _in_ payload - Event-specific payload (can be NULL if no data needed)
 *
 *  Returns     : OK on success, ERROR otherwise
 ******************************************************************************/

STATUS FPMONITOR_HandleEvent(_in_ FP_MONITOR_EVENT event, _in_ FP_MONITOR_EVENT_PAYLOAD *fp_payload)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("FPMONITOR_HandleEvent"));

    EPGE_DBG(("FPMONITOR_HandleEvent Received EVENT[%d]", event));

    switch (event)
    {
        case FP_MONITOR_EVENT_NIT_RECEIVED:
            /* NIT received - initialize FP monitoring parameters */
            EPGE_DBG(("FPMONITOR_HandleEvent: processing FP_MONITOR_EVENT_NIT_RECEIVED"));
            status = HandleNewNitReceived();
            break;

        case FP_MONITOR_EVENT_OVERT_FP_RECEIVED:
            /* Overt FP EMM received - restart monitoring cycle */
            EPGE_DBG(("FPMONITOR_HandleEvent: processing FP_MONITOR_EVENT_OVERT_FP_RECEIVED"));
            status = HandleOvertFPReceived();
            break;

        case FP_MONITOR_EVENT_STANDBY:
            /* Handle standby mode changes - stop timers on standby, restart on resume */
            if (fp_payload != NULL)
            {
                EPGE_DBG(("FPMONITOR_HandleEvent: processing FP_MONITOR_EVENT_STANDBY"));
                HandleStandbyMode(fp_payload->operating_mode);
            }
            else
            {
                EPGE_DBG(("FPMONITOR_HandleEvent: FP_MONITOR_EVENT_STANDBY with NULL payload"));
                status = ERROR;
            }
            break;

        case FP_MONITOR_EVENT_PMT_UPDATE:
        case FP_MONITOR_EVENT_PMT_RESPONSE_STATUS:
            /* PMT update indicates channel change - check service type and scrambling */
            EPGE_DBG(("FPMONITOR_HandleEvent: processing FP_MONITOR_EVENT_PMT_UPDATE"));
            HandleNewPMTUpdate();
            break;

        case FP_MONITOR_EVENT_SIGNAL_STATUS:
            /* Handle signal lock status - stop timers on signal loss, restart on signal restore */
            if (fp_payload != NULL)
            {
                EPGE_DBG(("FPMONITOR_HandleEvent: processing FP_MONITOR_EVENT_SIGNAL_STATUS"));
                HandleSignalLockStatus(fp_payload->signal_lock_info.context_id, fp_payload->signal_lock_info.tuning_status);
            }
            else
            {
                EPGE_DBG(("FPMONITOR_HandleEvent: FP_MONITOR_EVENT_SIGNAL_STATUS with NULL payload"));
                status = ERROR;
            }
            break;

        case FP_MONITOR_EVENT_CA_PROBLEM:
            /* Handle CA card or viewing problem - check if critical CA message requires timer stop */
            if (fp_payload != NULL)
            {
                EPGE_DBG(("FPMONITOR_HandleEvent: processing FP_MONITOR_EVENT_CA_PROBLEM"));
                HandleCAViewingProblem(fp_payload->ca_msg_num);
            }
            else
            {
                EPGE_DBG(("FPMONITOR_HandleEvent: FP_MONITOR_EVENT_CA_PROBLEM with NULL payload"));
                status = ERROR;
            }
            break;

        case FP_MONITOR_EVENT_NONE:
        default:
            EPGE_DBG(("FPMONITOR_HandleEvent: FP_MONITOR_EVENT_NONE"));
            status = ERROR;
            break;
    }

    EPGE_DBG(("FPMONITOR_HandleEvent: status=%d", status));
    EPGE_EXIT_DBG(("FPMONITOR_HandleEvent"));

    return status;
}

/******************************************************************************
 *  Function    : FPMONITOR_StartTimer
 *
 *  Description : Starts the FP EMM monitoring MTR timer when monitoring is
 *                enabled. The MTR timer fires after
 *                  min_overt_fp_reception_time * 60000 ms.
 *                When the MTR timer expires, the TT timer is fired with a
 *                random delay in [1, threshold_time] * 60000 ms.
 *
 *  Parameters  : None
 *
 *  Returns     : OK on success, ERROR if the underlying timer API fails.
 ******************************************************************************/

STATUS FPMONITOR_StartTimer(void)
{
    STATUS status = ERROR;
    ULONG  delay  = 0UL;

    EPGE_ENTRY_DBG(("FPMONITOR_StartTimer"));

    do
    {
        if (!IS_FP_MONITOR_ENABLED())
        {
            EPGE_DBG(("FPMONITOR_StartTimer: feature disabled - skip"));
            status = OK;
            break;
        }

        delay = CalculateMTRDelay();

        if (OK != TIMERUTIL_StartTimer(&f_fp_mtr_timer_id, delay,
                                       (TIMER_CALLBACK)FPMonitorMTRTimerCallback, NULL))
        {
            EPGE_DBG(("FPMONITOR_StartTimer: TIMERUTIL_StartTimer failed delay_ms=%lu",
                      delay));
            f_fp_mtr_timer_id = API_TIMER_ID_INVALID;
            break;
        }
        else
        {
            SET_FP_MONITOR_STATE(FP_MONITOR_STATE_MTR_TIMER_RUNNING);
            EPGE_DBG(("FPMONITOR_StartTimer: MTR timer started successfully delay_ms=%lu", delay));
        }

        status = OK;

    } while (FALSE);

    EPGE_EXIT_DBG(("FPMONITOR_StartTimer"));

    return status;
}

/******************************************************************************
 *  Function    : FPMONITOR_StopTimer
 *
 *  Description : Cancels both the MTR and TT FP EMM monitoring timers if
 *                they are active. Has no effect on timers that are not running.
 *
 *  Parameters  : None
 *
 *  Returns     : None
 ******************************************************************************/

void FPMONITOR_StopTimer(void)
{
    EPGE_ENTRY_DBG(("FPMONITOR_StopTimer"));

    if (f_fp_threshold_timer_id != API_TIMER_ID_INVALID)
    {
        TIMERUTIL_StopTimer(f_fp_threshold_timer_id);
        f_fp_threshold_timer_id = API_TIMER_ID_INVALID;
        EPGE_DBG(("FPMONITOR_StopTimer: Threshold timer stopped"));
    }

    if (f_fp_mtr_timer_id != API_TIMER_ID_INVALID)
    {
        TIMERUTIL_StopTimer(f_fp_mtr_timer_id);
        f_fp_mtr_timer_id = API_TIMER_ID_INVALID;
        EPGE_DBG(("FPMONITOR_StopTimer: MTR timer stopped"));
    }

    EPGE_EXIT_DBG(("FPMONITOR_StopTimer"));
}

/******************************************************************************
 *  Function    : FPMONITOR_RestartTimer
 *
 *  Description : Restarts the FP EMM monitoring cycle on arrival of the
 *                EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS event (APPENG005).
 *                Stops both the MTR and TT timers and starts a fresh MTR
 *                timer cycle. Per STB0024, no sanction OSD removal callback
 *                is invoked.
 *
 *  Parameters  : None
 *
 *  Returns     : OK on success, ERROR if the underlying timer API fails.
 ******************************************************************************/

STATUS FPMONITOR_RestartTimer(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FPMONITOR_RestartTimer"));

    do
    {
        if (!IS_FP_MONITOR_ENABLED())
        {
            EPGE_DBG(("FPMONITOR_RestartTimer: monitoring disabled - skip"));
            status = OK;
            break;
        }

        FPMONITOR_StopTimer();

        status = FPMONITOR_StartTimer();

    } while (FALSE);

    EPGE_DBG(("FPMONITOR_RestartTimer: status=%d", (int)status));
    EPGE_EXIT_DBG(("FPMONITOR_RestartTimer"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIRegisterFPMonitorSanctionOSDHandler
 *
 *  Description : Registers the EPGEngine sanction OSD notification callback.
 *                The registered handler will be called when the FP monitoring
 *                TT timer expires without an exempt condition, passing the
 *                auto_tune_time value (seconds) for the OSD tune countdown.
 *
 *  Parameters  : _in_ handler - function pointer to the OSD notification callback
 *
 *  Returns     : None
 ******************************************************************************/

void ENGAPIRegisterFPMonitorSanctionOSDHandler(_in_ FPMonitorSanctionOSDHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterFPMonitorSanctionOSDHandler"));
    EPGE_DBG(("ENGAPIRegisterFPMonitorSanctionOSDHandler: handler=0x%x",
              (unsigned int)(TAG)handler));

    f_sanction_handler = handler;

    EPGE_EXIT_DBG(("ENGAPIRegisterFPMonitorSanctionOSDHandler"));
}


/******************************************************************************
 *  Function    : ENGAPIFPMonitorClearSanctionState
 *
 *  Description : Called when the Anti-Piracy sanction OSD is removed and tune
 *                to landing channel. Restarts the MTR (min_overt_fp_reception_time)
 *                timer to begin the next FP monitoring cycle after the sanction
 *                has been cleared. This function should be invoked by the
 *                EPG after the sanction popup is no longer displayed.
 *
 *  Parameters  : None
 *
 *  Returns     : None
 ******************************************************************************/

void ENGAPIFPMonitorClearSanctionState()
{
    EPGE_ENTRY_DBG(("ENGAPIFPMonitorClearSanctionState"));

    EPGE_DBG(("ENGAPIFPMonitorClearSanctionState: Sanction OSD removed, clearing sanction state and restarting MTR timer"));

    /* Clear sanction state before restarting the cycle */
    SET_FP_MONITOR_STATE(FP_MONITOR_STATE_SANCTION_CLEARED);

    /* Restart MTR timer to begin the next monitoring cycle after Sanction cleared */
    FPMONITOR_StartTimer();

    EPGE_EXIT_DBG(("ENGAPIFPMonitorClearSanctionState"));
}

/******************************************************************************
 *  Function    : ENGAPIFPMonitorGetDiagnosticsInfo
 *
 *  Description : Retrieves the FP monitoring diagnostics data. The
 *                fp_monitor_control field indicates whether monitoring is
 *                active and must be checked before consumers use the other
 *                fields. When monitoring is disabled, the application layer
 *                ignores the timing values and last sanction timestamp, so
 *                they may still reflect the last configured or persisted
 *                values. When monitoring is enabled, MTR/TT/TOT are returned
 *                as configured and last sanction time (UTC ANSI time) is 0
 *                until a sanction has occurred.
 *
 *  Parameters  : _out_ FP_MONITOR_DIAGNOSTICS_INFO *p_diag_info
 *
 *  Returns     : OK on success, ERROR if p_diag_info is NULL.
 ******************************************************************************/
STATUS ENGAPIFPMonitorGetDiagnosticsInfo(_out_ FP_MONITOR_DIAGNOSTICS_INFO *p_diag_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIFPMonitorGetDiagnosticsInfo"));

    if (p_diag_info != NULL)
    {
        p_diag_info->fp_monitor_control = f_fp_monitor_info.fp_monitor_control;
        p_diag_info->min_overt_fp_reception_time =
            (USHORT)f_fp_monitor_info.min_overt_fp_reception_time;
        p_diag_info->threshold_time =
            (USHORT)f_fp_monitor_info.threshold_time;
        p_diag_info->auto_tune_time =
            (USHORT)f_fp_monitor_info.auto_tune_time;
        p_diag_info->last_sanction_ansi_time =
            f_fp_monitor_info.last_sanction_ansi_time;

        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIFPMonitorGetDiagnosticsInfo: NULL p_diag_info"));
    }

    EPGE_EXIT_DBG(("ENGAPIFPMonitorGetDiagnosticsInfo"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIFPMonitorIsSanctionApplied
 *
 *  Description : Checks whether FP monitor is currently in sanction-applied
 *                state.
 *
 *  Parameters  : None
 *
 *  Returns     : TRUE when sanction is applied, else FALSE.
 ******************************************************************************/
BOOLEAN ENGAPIFPMonitorIsSanctionApplied(void)
{
    return (BOOLEAN)(f_fp_monitor_info.fp_monitor_state == FP_MONITOR_STATE_SANCTION_APPLIED);
}

/* =========================================================================
 * Private helper implementations
 * ========================================================================= */

/* -------------------------------------------------------------------------
 * Private helper - calculate MTR timer delay
 *
 * Returns the MTR delay in milliseconds:
 *   min_overt_fp_reception_time * 60000 ms
 * ------------------------------------------------------------------------- */

static ULONG CalculateMTRDelay(void)
{
    ULONG total_msec = (ULONG)f_fp_monitor_info.min_overt_fp_reception_time * FP_MSECS_PER_MINUTE;

    EPGE_DBG(("CalculateMTRDelay: mtr_min=%u total_ms=%lu",
              f_fp_monitor_info.min_overt_fp_reception_time, total_msec));

    return total_msec;
}

/* -------------------------------------------------------------------------
 * Private helper - calculate TT (threshold) timer delay with random value
 *
 * Returns the TT delay in milliseconds:
 *   random_value_in_[1, threshold_time] * FP_MSECS_PER_MINUTE ms
 * +1 is added to avoid the 0 case.
 * PRNG is seeded once here to ensure different random values per call.
 * ------------------------------------------------------------------------- */

static ULONG CalculateThresholdTimerDelay(void)
{
    ULONG random_min = 0UL;
    ULONG total_msec = 0UL;

    srand((unsigned int)APPBASE_GetTimeFromBootup());

    if (f_fp_monitor_info.threshold_time > 0U)
    {
        /* +1 is added to avoid 0 case */
        random_min = (ULONG)(((ULONG)rand() % (ULONG)f_fp_monitor_info.threshold_time) + 1UL);
    }

    total_msec = random_min * FP_MSECS_PER_MINUTE;

    EPGE_DBG(("CalculateThresholdTimerDelay: threshold_min=%u random_min=%lu total_ms=%lu",
              f_fp_monitor_info.threshold_time, random_min, total_msec));

    return total_msec;
}

/* -------------------------------------------------------------------------
 * Private helper - invoke the registered sanction OSD handler
 *
 * The OSD handler receives auto_tune_time (seconds from NIT descriptor) to
 * configure the tune-timeout countdown (STB0025). The sanction status is
 * tracked internally via f_fp_monitor_info.fp_monitor_state.
 * ------------------------------------------------------------------------- */

static void NotifySanctionEvent(void)
{
    STATUS status = ERROR;

    status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(
        &f_fp_monitor_info.last_sanction_ansi_time);

    if (status != OK)
    {
        f_fp_monitor_info.last_sanction_ansi_time = 0UL;
        EPGE_ERROR_DBG(("NotifySanctionEvent: failed to capture sanction timestamp status=%d",
            status));
    }

    SET_FP_MONITOR_STATE(FP_MONITOR_STATE_SANCTION_APPLIED);
    /* After ITV exit, EPG displays Sanction OSD based on ITV EXIT Reason
       and auto_tune_time is extracted from diagnostics API */
    if(ENGAPIStatesGetApplicationType() == A_ITV)
    {
        EPGE_DBG(("NotifySanctionEvent: invoking ApplicationExitInteractive"));
        ENGAPIAppStateSetLastITVExitEvent(AP_EV_MISC_EXIT_ITV_ON_SANCTION_OSD);
        ApplicationExitInteractive();
    }
    else
    {
        EPGE_DBG(("NotifySanctionEvent: EPG APP RUNNING"));
        if (f_sanction_handler != NULL)
        {
            EPGE_DBG(("NotifySanctionEvent: invoking handler auto_tune_time=%u",
            f_fp_monitor_info.auto_tune_time));
            f_sanction_handler(f_fp_monitor_info.auto_tune_time);
        }
        else
        {
            EPGE_DBG(("NotifySanctionEvent: no handler registered"));
        }
    }
}

/******************************************************************************
 *  Function    : FPMonitorMTRTimerCallback
 *
 *  Description : Callback invoked when the MTR (min_overt_fp_reception_time)
 *                timer expires. Starts the TT (threshold_time) timer with a
 *                random delay in [1, threshold_time] * 60000 ms.
 *
 *  Parameters  : _in_ user_data - User-defined tag parameter (unused)
 *
 *  Returns     : None
 ******************************************************************************/

static void FPMonitorMTRTimerCallback(_in_ TAG user_data)
{
    ULONG delay = 0UL;
    STATUS status = ERROR;

    (void)user_data;

    EPGE_DBG(("FPMonitorMTRTimerCallback: MTR timer expired - starting TT timer"));

    f_fp_mtr_timer_id = API_TIMER_ID_INVALID;

    delay = CalculateThresholdTimerDelay();

    if(delay != 0)
    {
        status = TIMERUTIL_StartTimer(&f_fp_threshold_timer_id, delay,
                                   (TIMER_CALLBACK)FPMonitorThresholdTimerCallback, NULL);
        if(OK == status)
        {
            SET_FP_MONITOR_STATE(FP_MONITOR_STATE_THRESHOLD_TIMER_RUNNING);
            EPGE_DBG(("FPMonitorMTRTimerCallback: TT timer started delay_ms=%lu", delay));
        }
        else
        {
            EPGE_DBG(("FPMonitorMTRTimerCallback: TIMERUTIL_StartTimer (TT) failed delay_ms=%lu",
                      delay));
            f_fp_threshold_timer_id = API_TIMER_ID_INVALID;
        }
    }
    else
    {
        EPGE_DBG(("FPMonitorMTRTimerCallback:threshold_time is zero, No need start TT timer, apply sanction immediately"));
        NotifySanctionEvent();
    }
}

/******************************************************************************
 *  Function    : FPMonitorThresholdTimerCallback
 *
 *  Description : Callback invoked when the TT (threshold_time) timer expires.
 *                The sanction OSD handler is invoked and the sanction status
 *                is set to APPLIED.
 *
 *  Parameters  : _in_ user_data - User-defined tag parameter (unused)
 *
 *  Returns     : None
 ******************************************************************************/

static void FPMonitorThresholdTimerCallback(_in_ TAG user_data)
{
    (void)user_data;

    EPGE_DBG(("FPMonitorThresholdTimerCallback: TT timer expired"));

    f_fp_threshold_timer_id = API_TIMER_ID_INVALID;

    /* APPENG003: apply sanction OSD */
    EPGE_DBG(("FPMonitorThresholdTimerCallback: applying sanction"));
    NotifySanctionEvent();
}

/******************************************************************************
 *  Function    : IsFPMonitorDescChanged
 *
 *  Description : Checks if FP descriptor parameters have changed by comparing
 *                new buffer values with currently stored values. Returns TRUE
 *                only if monitor control, MTR, or TT values have changed.
 *                Auto tune time (TOT) changes are tracked but don't trigger
 *                timer restart.
 *
 *  Parameters  : desc_buffer - pointer to descriptor buffer
 *                length      - buffer length
 *
 *  Returns     : TRUE if descriptor changed (control/MTR/TT), FALSE otherwise
 ******************************************************************************/

static BOOLEAN IsFPMonitorDescChanged(UBYTE* desc_buffer, USHORT length)
{
	BOOLEAN is_desc_data_changed = FALSE;
	UBYTE desc_size = 0;

	if((NULL != desc_buffer) && (0 != length))
	{
		desc_size = desc_buffer[FP_DESC_SIZE_OFFSET];

		/* Always check if monitor control (enable/disable) has changed */
		if (desc_size > FP_DESC_FEATURE_OFFSET)
		{
			if (desc_buffer[FP_DESC_FEATURE_OFFSET] != f_fp_monitor_info.fp_monitor_control)
			{
				is_desc_data_changed = TRUE;
			}
			/* Only compare timing values if feature is enabled in BOTH old and new descriptors */
			/* This avoids comparing against stale/uninitialized values when feature was disabled */
			else if ((desc_buffer[FP_DESC_FEATURE_OFFSET] != 0U) && f_fp_monitor_info.fp_monitor_control)
			{
				/* Both old and new are enabled - compare timing parameters */
				/* Only MTR and TT changes trigger timer restart; TOT is updated but doesn't restart */
				if ((desc_size > FP_DESC_MTR_OFFSET) && (desc_buffer[FP_DESC_MTR_OFFSET] != f_fp_monitor_info.min_overt_fp_reception_time))
				{
					is_desc_data_changed = TRUE;
				}
				else if ((desc_size > FP_DESC_TT_OFFSET) && (desc_buffer[FP_DESC_TT_OFFSET] != f_fp_monitor_info.threshold_time))
				{
					is_desc_data_changed = TRUE;		
				}
			}
		}
	}

	return is_desc_data_changed;
}

/******************************************************************************
 *  Function    : ParseFPMonitorNitLinkageDescriptor
 *
 *  Description : Retrieves and parses the Anti-Piracy stream check private
 *                descriptor from the NIT linkage descriptor via
 *                ENGAPIDvbSimGetLinkageService(). Updates internal FP monitoring
 *                configuration parameters (MTR, TT, TOT).
 *
 *                Expected byte layout of the returned descriptor buffer:
 *                  buffer[0] - total size of the array in bytes (including
 *                              this size byte)
 *                  buffer[1] - feature enabler: 0 = Disable, 1 = Enable
 *                  buffer[2] - min overt FP reception time in minutes (MTR)
 *                              (mandatory when feature is enabled)
 *                  buffer[3] - sanction threshold time in minutes (TT)
 *                              (mandatory when feature is enabled)
 *                  buffer[4] - auto tune timeout in seconds (TOT)
 *                              (mandatory when feature is enabled)
 *
 *  Parameters  : None
 *
 *  Returns     : OK on success, ERROR if NIT data unavailable or malformed.
 ******************************************************************************/

static STATUS ParseFPMonitorNitLinkageDescriptor(void)
{
    STATUS                  ret_status                          = OK;
    UBYTE                   buffer[FP_PARAMS_MAX_BUFFER_SIZE]   = {0};
    USHORT                  length                              = FP_PARAMS_MAX_BUFFER_SIZE;
    LOCATOR                 serv_locator                        = {0};
    UBYTE                   size                                = 0U;
    UBYTE                   fp_mon_for_ap_nit_linkage_type      = 0U;
    TABLE_TYPE_LINKAGE_DESC table_type                          = TABLE_TYPE_NIT;

    do
    {
        if (OK != CLIENT_GetLinkageTypePerFeature(table_type,
                                                   LINKAGE_DESC_DATA_FP_MONITOR,
                                                   &fp_mon_for_ap_nit_linkage_type))
        {
            EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: CLIENT_GetLinkageTypePerFeature failed"));
            ret_status = ERROR;
            break;
        }

        ret_status = ENGAPIDvbSimGetLinkageService((UBYTE)table_type,
                                                   fp_mon_for_ap_nit_linkage_type,
                                                   buffer,
                                                   &length,
                                                   &serv_locator);
        if (ret_status != OK)
        {
            EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: ENGAPIDvbSimGetLinkageService failed"));
            SET_FP_MONITOR_STATE(FP_MONITOR_STATE_NIT_DESC_NOT_FOUND);
            break;
        }

        /* buffer[FP_DESC_SIZE_OFFSET]: total size including size byte */
        size = buffer[FP_DESC_SIZE_OFFSET];
        
        /* Validate buffer size: only 2 (disabled short) or 5 (enabled/disabled full) allowed per spec */
        if ((size != FP_PARAMS_MIN_BUFFER_SIZE && size != FP_PARAMS_MAX_BUFFER_SIZE) || (length < size))
        {
            EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: Invalid buffer size=%u, must be 2 or 5, length=%u", 
                      size, length));
            ret_status = ERROR;
            break;
        }

        /* Check if descriptor parameters have changed (for timer control decisions) */
        /* Note: Buffer is always parsed and values updated regardless of change status */
        f_fp_monitor_info.is_new_desc = IsFPMonitorDescChanged(buffer, length);
        EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: is_descriptor_changed=%d", (int)f_fp_monitor_info.is_new_desc));

        /* Parse buffer and update stored values (always done regardless of is_new_desc) */
        /* buffer[FP_DESC_FEATURE_OFFSET]: feature enabler - 0=Disable, 1=Enable (strict validation) */
        if (buffer[FP_DESC_FEATURE_OFFSET] > 1U)
        {
            /* Invalid feature enabler value - must be 0 or 1 per specification */
            EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: Invalid feature enabler value (%u), must be 0 or 1",
                      buffer[FP_DESC_FEATURE_OFFSET]));
            ret_status = ERROR;
            break;
        }

        f_fp_monitor_info.fp_monitor_control = (buffer[FP_DESC_FEATURE_OFFSET] == 1U);

        /* Feature enabled: validate that all mandatory timing fields are present and copy data */
        /* buffer[FP_DESC_MTR_OFFSET]: min overt FP reception time (MTR - Minimum Time before Reporting) in minutes */
        /* buffer[FP_DESC_TT_OFFSET]: sanction threshold time (TT - Threshold Time) in minutes */
        /* buffer[FP_DESC_TOT_OFFSET]: auto tune timeout (TOT - Tune Out Time) in seconds */
        if ((IS_FP_MONITOR_ENABLED()) && (size != FP_PARAMS_MAX_BUFFER_SIZE))
        {
            EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: feature enabled but buffer too short (%u), feature disabled", size));
            ret_status = ERROR;
            break;
        }

        /* Copy additional data only if feature is enabled */
        if (IS_FP_MONITOR_ENABLED())
        {
            f_fp_monitor_info.min_overt_fp_reception_time = buffer[FP_DESC_MTR_OFFSET];
            f_fp_monitor_info.threshold_time              = buffer[FP_DESC_TT_OFFSET];
            f_fp_monitor_info.auto_tune_time              = buffer[FP_DESC_TOT_OFFSET];

            /* Validate MTR (5-255 mins) values are within valid range */
            if (f_fp_monitor_info.min_overt_fp_reception_time < FP_MONITOR_MTR_TIME_MIN_VALUE)
            {
                EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: Invalid MTR value (%u), must be %u-255 mins, feature disabled",
                          f_fp_monitor_info.min_overt_fp_reception_time, FP_MONITOR_MTR_TIME_MIN_VALUE));
                ret_status = ERROR;
                break;
            }

            /* Validate auto tune time (1-255 secs) value is within valid range */
            if (f_fp_monitor_info.auto_tune_time < FP_MONITOR_AUTO_TUNE_TIME_MIN_VALUE)
            {
                EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: Invalid auto tune time value (%u), must be %u-255 secs, feature disabled",
                          f_fp_monitor_info.auto_tune_time, FP_MONITOR_AUTO_TUNE_TIME_MIN_VALUE));
                ret_status = ERROR;
                break;
            }

            EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: control=%d mtr_min=%u tt_min=%u tot_sec=%u",
                      (int)IS_FP_MONITOR_ENABLED(),
                      f_fp_monitor_info.min_overt_fp_reception_time,
                      f_fp_monitor_info.threshold_time,
                      f_fp_monitor_info.auto_tune_time));
        }
        else
        {
            /* Feature disabled - clear timing fields to avoid stale values */
            f_fp_monitor_info.min_overt_fp_reception_time = 0U;
            f_fp_monitor_info.threshold_time              = 0U;
            f_fp_monitor_info.auto_tune_time              = 0U;
            SET_FP_MONITOR_STATE(FP_MONITOR_STATE_NIT_FEATURE_DISABLED);
            EPGE_DBG(("ParseFPMoniorNitLinkageDescriptor: FP monitoring disabled by NIT"));
            ret_status = OK;
            break;
        }

    } while (FALSE);

    if (ret_status == OK)
    {
        /* NIT descriptor parsed successfully - update state */
        EPGE_DBG(("ParseFPMonitorNitLinkageDescriptor: NIT descriptor parsed successfully"));
    }
    else
    {
        f_fp_monitor_info.fp_monitor_control = FALSE;
        /* Preserve any more-specific failure state set earlier (e.g. NIT_DESC_NOT_FOUND). */
        if (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_NIT_DESC_NOT_FOUND)
        {
            SET_FP_MONITOR_STATE(FP_MONITOR_STATE_NIT_FEATURE_DISABLED);
        }
    }

    return ret_status;
}

/******************************************************************************
 *  Function    : HandleNewNitReceived
 *
 *  Description : Handles new NIT received event. Parses FP monitoring
 *                parameters from NIT linkage descriptor and restarts
 *                monitoring timer if FP monitoring is enabled.
 *                Called from FPMONITOR_HandleEvent on NIT_RECEIVED event.
 *
 *  Parameters  : None
 *
 *  Returns     : OK on success, ERROR if parsing fails.
 ******************************************************************************/

static STATUS HandleNewNitReceived(void)
{
    STATUS status = ERROR;
    OPERATING_MODES stb_mode = NORMAL_MODE;

    /* Parse NIT linkage descriptor for FP monitoring parameters */
    status = ParseFPMonitorNitLinkageDescriptor();

    if (status == OK)
    {
        /* Handle FP monitoring for bootup and run time - only restart/stop timers if descriptor changed */
        if (f_fp_monitor_info.is_new_desc)
        {
            EPGE_DBG(("HandleNewNitReceived: Descriptor changed - processing timer update"));
            if(IS_FP_MONITOR_ENABLED())
            {
                status = ENGAPISystemGetSTBOpertingMode(&stb_mode);
                EPGE_DBG(("HandleNewNitReceived: stb_mode [%d]", stb_mode));
                if(OK == status) 
                {
                    if((stb_mode == NORMAL_MODE)
                        && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_FTA)
                        && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_STANDBY)
                        && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_CA_PROBLEM)
                        && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_THIRD_PARTY_FTA)
                        && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_SANCTION_APPLIED))
                    {
                        EPGE_DBG(("HandleNewNitReceived: starting timers"));
                        status = FPMONITOR_RestartTimer();
                    }
                    else if (stb_mode == STANDBY_MODE)
                    {
                        EPGE_DBG(("HandleNewNitReceived: STB not in Normal mode,so not starting timers"));
                        SET_FP_MONITOR_STATE(FP_MONITOR_STATE_STOPPED_FOR_STANDBY);
                    }
                    else
                    {
                        EPGE_DBG(("HandleNewNitReceived: Monitoring stopped due to exempt conditions or sanction state so not starting timers"));
                    }
                }
                else
                {
                    EPGE_DBG(("HandleNewNitReceived: Failed to get STB operating mode"));
                }
            }
            else if(!IS_FP_MONITOR_ENABLED())
            {
                EPGE_DBG(("HandleNewNitReceived: FP monitoring disabled - stopping timers"));
                /* no need to update the state here, it is taken care inside NIT parsing */
                FPMONITOR_StopTimer();
            }
        }
        else
        {
            EPGE_DBG(("HandleNewNitReceived: Descriptor unchanged - no timer action needed"));
        }
    }
    else
    {
        EPGE_DBG(("HandleNewNitReceived: Failed to parse NIT - stopping timers"));
        /* no need to update the state here, it is taken care inside NIT parsing */
        FPMONITOR_StopTimer();
    }

    return status;
}

/******************************************************************************
 *  Function    : HandleOvertFPReceived
 *
 *  Description : Updates FP received state for overt FP received event and restarts
 *                monitoring timer when sanction is not applied.
 *
 *  Parameters  : None
 *
 *  Returns     : OK on success, ERROR otherwise.
 ******************************************************************************/

static STATUS HandleOvertFPReceived(void)
{
    STATUS return_value = OK;

    if (!IS_FP_MONITOR_ENABLED())
    {
        EPGE_DBG(("HandleOvertFPReceived: monitoring disabled - skip"));
        return OK;
    }

    /* Check if sanction is already applied */
    if (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_SANCTION_APPLIED)
    {
        EPGE_DBG(("HandleOvertFPReceived: sanction active - skip restart"));
        return OK;
    }

    if ((GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_MTR_TIMER_RUNNING) ||
            (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_THRESHOLD_TIMER_RUNNING))
    {
        /* No exempt conditions and timer is running - restart monitoring timer cycle */
        EPGE_DBG(("HandleOvertFPReceived: Restarting FP monitoring timer"));
        return_value = FPMONITOR_RestartTimer();
    }
    else
    {
        /* Defensive code: This block should not be reachable under normal operation.
         * All valid states should be handled by the above conditions. */
        EPGE_DBG(("HandleOvertFPReceived: UNEXPECTED - Code should not reach here (state=%d)", GET_FP_MONITOR_STATE()));
    }

    return return_value;
}


/******************************************************************************
 *  Function    : HandleStandbyMode
 *
 *  Description : Handles STB operating mode changes for FP monitoring.
 *                When entering STANDBY_MODE, stops all active timers and
 *                updates state. When returning to NORMAL_MODE, restarts
 *                monitoring if enabled and no sanction is applied.
 *
 *  Parameters  : _in_ operating_mode - NORMAL_MODE or STANDBY_MODE
 *
 *  Returns     : None
 ******************************************************************************/

static void HandleStandbyMode(_in_ OPERATING_MODES operating_mode)
{
    EPGE_DBG(("HandleStandbyMode: operating_mode=%d current_state=%d",
              operating_mode, f_fp_monitor_info.fp_monitor_state));

    if(IS_FP_MONITOR_ENABLED() && (operating_mode == STANDBY_MODE))
    {
        /* Entering standby - stop all active FP monitoring timers */
        EPGE_DBG(("HandleStandbyMode: Stopping FP monitoring timers for standby"));
        FPMONITOR_StopTimer();
        SET_FP_MONITOR_STATE(FP_MONITOR_STATE_STOPPED_FOR_STANDBY);
    }
    else if (operating_mode == NORMAL_MODE)
    {
        /* Exiting standby - PMT_UPDATE event will handle timer restart for scrambled services */
        EPGE_DBG(("HandleStandbyMode: Exiting standby - PMT_UPDATE will handle timer restart"));
    }

    EPGE_DBG(("HandleStandbyMode: new_state=%d", f_fp_monitor_info.fp_monitor_state));
}

/******************************************************************************
 *  Function    : HandleNewPMTUpdate
 *
 *  Description : Handles PMT update (channel change) for FP monitoring. Performs checks in order:
 *                1. Checks if service is third party using IsHomeNetworkService()
 *                   - If third party: Stops timers if running
 *                2. Checks if service is scrambled using VIDEOGUARD_IsCurrentServiceScrambled()
 *                   - If NOT scrambled (FTA): Stops timers if running
 *                   - If scrambled: Continues existing timer or starts fresh if idle
 *                Gets current service information from StreamState API.
 *
 *  Parameters  : None
 *
 *  Returns     : None
 ******************************************************************************/

static void HandleNewPMTUpdate(void)
{
    BOOLEAN is_scrambled = FALSE;
    BOOLEAN is_home_network_service = FALSE;
    LOCATOR current_service_locator = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    do
    {
        if (!IS_FP_MONITOR_ENABLED())
        {
            EPGE_DBG(("HandleNewPMTUpdate: monitoring disabled"));
            break;
        }

        if (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_SANCTION_APPLIED)
        {
            EPGE_DBG(("HandleNewPMTUpdate: sanction applied - no action"));
            break;
        }

        /* Get current service locator from StreamState API */
        xstatus = STREAMSTATE_GetCurrentDecoderServiceLocator(&current_service_locator);
        if (XSTATUS_OK == xstatus)
        {
            /* Print service triplet for debugging */
            EPGE_DBG(("HandleNewPMTUpdate: Service triplet - ONID:0x%04X TSID:0x%04X SID:0x%04X",
                      current_service_locator.loc.srv_ref.original_network_id,
                      current_service_locator.loc.srv_ref.transport_stream_id,
                      current_service_locator.loc.srv_ref.service_id));

            /* Check if this is a home network service (not third party) */
            is_home_network_service = IsHomeNetworkService(&(current_service_locator.loc.srv_ref));
        }
        else
        {
            EPGE_DBG(("HandleNewPMTUpdate: Failed to get current service locator, status=%d", xstatus));
            break;
        }

        /* if a service is home network service, then we need to check scramble service to start FP monitoring timer */
        if(is_home_network_service)
        {
            /* Check if current service is scrambled */
            is_scrambled = VIDEOGUARD_IsCurrentServiceScrambled();

            EPGE_DBG(("HandleNewPMTUpdate: is_home_network=%d is_scrambled=%d state=%d",
                      is_home_network_service, is_scrambled, f_fp_monitor_info.fp_monitor_state));

            if (is_scrambled)
            {
                /* Scrambled service - start timer only if not already running */
                if (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_MTR_TIMER_RUNNING ||
                    GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_THRESHOLD_TIMER_RUNNING)
                {
                    /* Timer already running - continue monitoring without restart */
                    EPGE_DBG(("HandleNewPMTUpdate: Scrambled service - timer already running, continuing"));
                }
                else
                {
                    /* Timer not running - start fresh MTR timer */
                    EPGE_DBG(("HandleNewPMTUpdate: Scrambled service - starting fresh timer"));
                    FPMONITOR_StartTimer();
                }
            }
            else
            {
                /* FTA service - stop timers if running */
                if (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_MTR_TIMER_RUNNING ||
                    GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_THRESHOLD_TIMER_RUNNING)
                {
                    EPGE_DBG(("HandleNewPMTUpdate: FTA service - stopping timers"));
                    FPMONITOR_StopTimer();
                    SET_FP_MONITOR_STATE(FP_MONITOR_STATE_STOPPED_FOR_FTA);
                }
                else
                {
                    EPGE_DBG(("HandleNewPMTUpdate: FTA service - timers already stopped"));
                }
            }
        }
        else
        {
            /* Third party service - stop timers if running */
            EPGE_DBG(("HandleNewPMTUpdate: Third party service detected"));
            if (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_MTR_TIMER_RUNNING ||
                GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_THRESHOLD_TIMER_RUNNING)
            {
                EPGE_DBG(("HandleNewPMTUpdate: Stopping timers for third party service"));
                FPMONITOR_StopTimer();
                SET_FP_MONITOR_STATE(FP_MONITOR_STATE_STOPPED_FOR_THIRD_PARTY_FTA);
            }
            else
            {
                EPGE_DBG(("HandleNewPMTUpdate: Third party service - timers already stopped"));
            }
            break;
        }
    } while (FALSE);

    EPGE_DBG(("HandleNewPMTUpdate: new_state=%d", f_fp_monitor_info.fp_monitor_state));
}

static void HandleSignalLockStatus(USHORT context_id, TUNING_STATUS tuning_status)
{
    CONTEXT_ID primary_ctx_id  = CONTEXT_ID_INVALID;

    if (IS_FP_MONITOR_ENABLED() && (OK == ENGAPIContextGetPrimaryContextID(&primary_ctx_id))
            && (primary_ctx_id == context_id))
    {
        EPGE_DBG(("HandleSignalLockStatus : context_id [%d] Locked Status [%d] ",context_id, tuning_status));

        // SIGNAL_REGAINED is to be logged only when preceded with SIGNAL_FAILURE.
        if (tuning_status == TUNING_STATUS_LOCKED)
        {
            /* Signal regained - timer start will happen from PMT_UPDATE event */
            EPGE_DBG(("HandleSignalLockStatus: TUNING_STATUS_LOCKED timer start will happen from PMT_UPDATE event"));
        }
        else if(tuning_status == TUNING_STATUS_NOT_LOCKED)
        {
            /* Signal lost - stop FP monitoring timers */
            if (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_MTR_TIMER_RUNNING ||
                GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_THRESHOLD_TIMER_RUNNING)
            {
                EPGE_DBG(("HandleSignalLockStatus: Signal lost - stopping FP monitoring timers"));
                FPMONITOR_StopTimer();
                SET_FP_MONITOR_STATE(FP_MONITOR_STATE_STOPPED_FOR_NO_SIGNAL);
            }
        }
        else
        {
            EPGE_DBG(("HandleSignalLockStatus: Unexpected state !!!"));
        }
    }
    return;
}

/******************************************************************************
 *  Function    : HandleCAViewingProblem
 *
 *  Description : Handles CA viewing problem events for FP monitoring. 
 *                Checks if the CA message indicates a critical viewing problem
 *                that requires stopping FP monitoring timers. The CA messages
 *                that trigger timer stop are configured in client.h via
 *                CLIENT_FPMONITOR_CA_OSD_EXEMPTION_LIST macro.
 *
 *  Parameters  : _in_ msg_num - CA message number
 *
 *  Returns     : None
 ******************************************************************************/

static void HandleCAViewingProblem(ULONG msg_num)
{
    do
    {
        EPGE_DBG(("HandleCAViewingProblem: msg_number [%lu]", msg_num));
        /* Check if monitoring is enabled and not in sanction state */
        if (!IS_FP_MONITOR_ENABLED())
        {
            EPGE_DBG(("HandleCAViewingProblem: monitoring disabled"));
            break;
        }

        if (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_SANCTION_APPLIED)
        {
            EPGE_DBG(("HandleCAViewingProblem: sanction applied - no action"));
            break;
        }

        /* Check if CA message indicates a critical viewing problem */
        if (msg_num == APP_CA_MSG_CLEAR)
        {
            /* CLEAR message received - start timers if not running and no other exempt conditions */
            if ((GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_FTA)
                && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_THIRD_PARTY_FTA)
                && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_NO_SIGNAL)
                && (GET_FP_MONITOR_STATE() != FP_MONITOR_STATE_STOPPED_FOR_STANDBY)
                && (GET_FP_MONITOR_STATE() == FP_MONITOR_STATE_STOPPED_FOR_CA_PROBLEM)
                )
            {
                EPGE_DBG(("HandleCAViewingProblem: CLEAR message - starting timers"));
                FPMONITOR_StartTimer();
            }
        }
        else if (IsCAMsgNumInExemptionList(msg_num))
        {
            /* CA message is in the configured stop list - stop FP monitoring timers */
            EPGE_DBG(("HandleCAViewingProblem: Stopping FP monitoring timers due to CA msg_num=%lu", msg_num));
            FPMONITOR_StopTimer();
            SET_FP_MONITOR_STATE(FP_MONITOR_STATE_STOPPED_FOR_CA_PROBLEM);
        }
        else
        {
            EPGE_DBG(("HandleCAViewingProblem: msg_num=%lu - no action required", msg_num));
        }
    } while (FALSE);
}

/******************************************************************************
 *  Function    : IsCAMsgNumInExemptionList
 *
 *  Description : Checks if the given CA message number is in the configured
 *                exemption list from CLIENT_FPMONITOR_CA_OSD_EXEMPTION_LIST.
 *
 *  Parameters  : _in_ msg_num - CA message number to check
 *
 *  Returns     : TRUE if message is in exemption list, FALSE otherwise
 ******************************************************************************/

static BOOLEAN IsCAMsgNumInExemptionList(ULONG msg_num)
{
    ULONG *ca_msg_list = NULL;
    UBYTE list_size = 0;
    UBYTE i = 0;
    STATUS status = ERROR;

    status = CLIENT_GetFPMonitorCAOSDExemptionList(&ca_msg_list, &list_size);
    
    if (status != OK || ca_msg_list == NULL)
    {
        EPGE_DBG(("IsCAMsgNumInExemptionList: Failed to get CA message list"));
        return FALSE;
    }

    for (i = 0; i < list_size; i++)
    {
        if (ca_msg_list[i] == msg_num)
        {
            EPGE_DBG(("IsCAMsgNumInExemptionList: msg_num=%lu found in exemption list at index=%u", msg_num, i));
            return TRUE;
        }
    }

    return FALSE;
}
