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
*  Project Name           : Fingerprint Monitoring Feature
*  Task/Module Name       : AppEngine - Fingerprint Monitor
*  File Name              : fpmonitor.c
*  Author                 : GitHub Copilot
*  Originated             : 2026
*  Description            : Implements fingerprint (FP) EMM monitoring timer
*                           logic for the Anti Piracy Sanction OSD
*
*                           NIT linkage descriptor parameters are parsed
*                           via FPMONITOR_InitiateFPMonitor() which must be
*                           called with the private descriptor buffer from
*                           the NIT linkage descriptor.
*
*******************************************************************************/
#ifdef ENABLE_FP_MONITORING
#include <stdlib.h>
#include <string.h>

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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dvbsim.h"

#include "appenglog.h"

#include "fpmonitor.h"
#include "states.h"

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

/* Milliseconds per minute - used for timer delay calculation */
#define FP_MSECS_PER_MINUTE         (60000UL)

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
static ULONG   CalculateTTDelay(void);
static void    FPMonitorMTRTimerCallback(_in_ TAG user_data);
static void    FPMonitorTTTimerCallback(_in_ TAG user_data);
static void    NotifySanctionEvent(void);

/* =========================================================================
 * Public API implementations
 * ========================================================================= */

/******************************************************************************
 *  Function    : FPMONITOR_InitiateFPMonitor
 *
 *  Description : Retrieves the Anti-Piracy stream check private descriptor
 *                from the NIT linkage descriptor via
 *                ENGAPIDvbSimGetLinkageService() using the linkage type
 *                obtained from CLIENT_GetFPMonitorNITLinkage(), then parses
 *                the returned buffer to configure internal FP monitoring
 *                parameters and starts the monitoring timer.
 *                Called from dvbsim.c on new NIT reception.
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

STATUS FPMONITOR_InitiateFPMonitor(void)
{
    STATUS                  ret_status                          = OK;
    UBYTE                   buffer[FP_PARAMS_MAX_BUFFER_SIZE]  = {0};
    USHORT                  length                              = FP_PARAMS_MAX_BUFFER_SIZE;
    LOCATOR                 serv_locator                        = {0};
    UBYTE                   index                               = 0U;
    UBYTE                   size                                = 0U;
    UBYTE                   fp_mon_for_ap_nit_linkage_type      = 0U;
    TABLE_TYPE_LINKAGE_DESC table_type                          = TABLE_TYPE_NIT;

    do
    {
        EPGE_ENTRY_DBG(("FPMONITOR_InitiateFPMonitor"));

        if (OK != CLIENT_GetLinkageTypePerFeature(table_type,
                                                   LINKAGE_DESC_DATA_FP_MONITOR,
                                                   &fp_mon_for_ap_nit_linkage_type))
        {
            EPGE_DBG(("FPMONITOR_InitiateFPMonitor: CLIENT_GetLinkageTypePerFeature failed"));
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
            EPGE_DBG(("FPMONITOR_InitiateFPMonitor: ENGAPIDvbSimGetLinkageService failed"));
            break;
        }

        index = 0U;
        size  = buffer[index++]; /* buffer[0]: total size including size byte */
        /* Each field is 1 byte. 'Size' & 'Feature enabler' are mandatory fields. */
        if (size < FP_PARAMS_MIN_BUFFER_SIZE)
        {
            EPGE_DBG(("FPMONITOR_InitiateFPMonitor: buffer size invalid (%u)", size));
            ret_status = ERROR;
            break;
        }

        /* buffer[1]: feature enabler - 0=Disable, 1=Enable */
        f_fp_monitor_info.fp_monitor_control = (buffer[index++] != 0U);

        if (!f_fp_monitor_info.fp_monitor_control)
        {
            /* Feature disabled - stop any running timer and exit */
            FPMONITOR_StopTimer();
            break;
        }

        /* Feature enabled: validate that all mandatory timing fields are present */
        /* buffer[2]: min overt FP reception time (MTR - Minimum Time before Reporting) in minutes */
        /* buffer[3]: sanction threshold time (TT - Threshold Time) in minutes */
        /* buffer[4]: auto tune timeout (TOT - Tune Out Time) in seconds */
        if (size != FP_PARAMS_MAX_BUFFER_SIZE)
        {
            EPGE_DBG(("FPMONITOR_InitiateFPMonitor: feature enabled but buffer too short (%u), feature disabled", size));
            f_fp_monitor_info.fp_monitor_control = FALSE;
            ret_status = ERROR;
            break;
        }

        f_fp_monitor_info.min_overt_fp_reception_time = buffer[index++];
        f_fp_monitor_info.threshold_time              = buffer[index++];
        f_fp_monitor_info.auto_tune_time              = buffer[index];

        EPGE_DBG(("FPMONITOR_InitiateFPMonitor: control=%d mtr_min=%u "
                  "tt_min=%u tot_sec=%u",
                  (int)f_fp_monitor_info.fp_monitor_control,
                  f_fp_monitor_info.min_overt_fp_reception_time,
                  f_fp_monitor_info.threshold_time,
                  f_fp_monitor_info.auto_tune_time));

        (void)FPMONITOR_StartTimer();

    } while (FALSE);

    if (ret_status != OK)
    {
        f_fp_monitor_info.fp_monitor_control = FALSE;
    }

    EPGE_EXIT_DBG(("FPMONITOR_InitiateFPMonitor"));

    return ret_status;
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
        if (!f_fp_monitor_info.fp_monitor_control)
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
            f_fp_monitor_info.fp_received = FALSE;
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

    if (f_fp_mtr_timer_id != API_TIMER_ID_INVALID)
    {
        (void)TIMERUTIL_StopTimer(f_fp_mtr_timer_id);
        f_fp_mtr_timer_id = API_TIMER_ID_INVALID;
        EPGE_DBG(("FPMONITOR_StopTimer: MTR timer stopped"));
    }

    if (f_fp_threshold_timer_id != API_TIMER_ID_INVALID)
    {
        (void)TIMERUTIL_StopTimer(f_fp_threshold_timer_id);
        f_fp_threshold_timer_id = API_TIMER_ID_INVALID;
        EPGE_DBG(("FPMONITOR_StopTimer: TT timer stopped"));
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
        if (!f_fp_monitor_info.fp_monitor_control)
        {
            EPGE_DBG(("FPMONITOR_RestartTimer: monitoring disabled - skip"));
            status = OK;
            break;
        }

        FPMONITOR_StopTimer();

        status = FPMONITOR_StartTimer();

    } while (FALSE);

    /* Per STB0024: do NOT invoke sanction OSD removal callback here */
    EPGE_DBG(("FPMONITOR_RestartTimer: status=%d", (int)status));
    EPGE_EXIT_DBG(("FPMONITOR_RestartTimer"));

    return status;
}

/******************************************************************************
 *  Function    : FPMonitor_HandleOvertFPReceived
 *
 *  Description : Updates FP received state for overt FP received event and restarts
 *                monitoring timer when sanction is not applied.
 *
 *  Parameters  : None
 *
 *  Returns     : OK on success, ERROR otherwise.
 ******************************************************************************/

STATUS FPMonitor_HandleOvertFPReceived(void)
{
    EPGE_ENTRY_DBG(("FPMonitor_HandleOvertFPReceived"));

    if (!f_fp_monitor_info.fp_monitor_control)
    {
        EPGE_DBG(("ENGAPIFPMonitorHandleOvertFPReceived: monitoring disabled - skip"));
        EPGE_EXIT_DBG(("ENGAPIFPMonitorHandleOvertFPReceived"));
        return OK;
    }

    f_fp_monitor_info.fp_received = TRUE;

    if (FP_SANCTION_STATUS_APPLIED == f_fp_monitor_info.fp_sanction_status)
    {
        EPGE_DBG(("ENGAPIFPMonitorHandleOvertFPReceived: sanction active - skip restart"));
        EPGE_EXIT_DBG(("ENGAPIFPMonitorHandleOvertFPReceived"));
        return OK;
    }

    EPGE_EXIT_DBG(("ENGAPIFPMonitorHandleOvertFPReceived"));
    return FPMONITOR_RestartTimer();
}

/******************************************************************************
 *  Function    : EPGAPIRegisterFPMonitorSanctionOSDHandler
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

void EPGAPIRegisterFPMonitorSanctionOSDHandler(_in_ FPMonitorSanctionOSDHandler handler)
{
    EPGE_ENTRY_DBG(("EPGAPIRegisterFPMonitorSanctionOSDHandler"));
    EPGE_DBG(("EPGAPIRegisterFPMonitorSanctionOSDHandler: handler=0x%x",
              (unsigned int)(TAG)handler));

    f_sanction_handler = handler;

    EPGE_EXIT_DBG(("EPGAPIRegisterFPMonitorSanctionOSDHandler"));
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

    /* Clear sanction status before restarting the cycle */
    f_fp_monitor_info.fp_sanction_status = FP_SANCTION_STATUS_REMOVED;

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
            (ULONG)f_fp_monitor_info.min_overt_fp_reception_time;
        p_diag_info->threshold_time =
            (ULONG)f_fp_monitor_info.threshold_time;
        p_diag_info->auto_tune_time =
            (ULONG)f_fp_monitor_info.auto_tune_time;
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

static ULONG CalculateTTDelay(void)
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

    EPGE_DBG(("CalculateTTDelay: threshold_min=%u random_min=%lu total_ms=%lu",
              f_fp_monitor_info.threshold_time, random_min, total_msec));

    return total_msec;
}

/* -------------------------------------------------------------------------
 * Private helper - invoke the registered sanction OSD handler
 *
 * The OSD handler receives auto_tune_time (seconds from NIT descriptor) to
 * configure the tune-timeout countdown (STB0025). The sanction status is
 * tracked internally via f_fp_monitor_info.fp_sanction_status.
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

    if (ENGAPIStatesGetApplicationType() == A_ITV)
    {
        EPGE_DBG(("NotifySanctionEvent: invoking ApplicationExitInteractive"));
        ENGAPIAppStateSetLastITVExitEvent(AP_EV_MISC_EXIT_ITV_ON_SANCTION_OSD);
        ApplicationExitInteractive();
    }
    else
    {
        EPGE_DBG(("NotifySanctionEvent: EPG APP RUNNING"));
    }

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

    (void)user_data;

    EPGE_DBG(("FPMonitorMTRTimerCallback: MTR timer expired - starting TT timer"));

    f_fp_mtr_timer_id = API_TIMER_ID_INVALID;

    delay = CalculateTTDelay();

    if (OK != TIMERUTIL_StartTimer(&f_fp_threshold_timer_id, delay,
                                   (TIMER_CALLBACK)FPMonitorTTTimerCallback, NULL))
    {
        EPGE_DBG(("FPMonitorMTRTimerCallback: TIMERUTIL_StartTimer (TT) failed delay_ms=%lu",
                  delay));
        f_fp_threshold_timer_id = API_TIMER_ID_INVALID;
    }
    else
    {
        EPGE_DBG(("FPMonitorMTRTimerCallback: TT timer started delay_ms=%lu", delay));
    }
}

/******************************************************************************
 *  Function    : FPMonitorTTTimerCallback
 *
 *  Description : Callback invoked when the TT (threshold_time) timer expires.
 *                The sanction OSD handler is invoked and the sanction status
 *                is set to APPLIED.
 *
 *  Parameters  : _in_ user_data - User-defined tag parameter (unused)
 *
 *  Returns     : None
 ******************************************************************************/

static void FPMonitorTTTimerCallback(_in_ TAG user_data)
{
    (void)user_data;

    EPGE_DBG(("FPMonitorTTTimerCallback: TT timer expired"));

    f_fp_threshold_timer_id = API_TIMER_ID_INVALID;

    /* APPENG003: apply sanction OSD */
    EPGE_DBG(("FPMonitorTTTimerCallback: applying sanction"));
    f_fp_monitor_info.fp_sanction_status = FP_SANCTION_STATUS_APPLIED;
    NotifySanctionEvent();
}

#endif /* ENABLE_FP_MONITORING */
