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
*  File Name              : fpmonitor.h
*  Author                 : GitHub Copilot
*  Originated             : 2026
*  Description            : Header file for fingerprint (FP) monitoring module.
*                           Provides APIs for starting, stopping and restarting
*                           the FP EMM monitoring timer, handling timer expiry
*                           and managing FP sanction status.
*
*******************************************************************************/

#ifndef _FPMONITOR_H_
#define _FPMONITOR_H_

typedef struct _FP_MONITOR_DIAGNOSTICS_INFO
{
    BOOLEAN  fp_monitor_control;
    ULONG min_overt_fp_reception_time;
    ULONG threshold_time;
    ULONG auto_tune_time;
    ULONG last_sanction_ansi_time;
} FP_MONITOR_DIAGNOSTICS_INFO;

/* -------------------------------------------------------------------------
 * Enumerations
 * ------------------------------------------------------------------------- */

typedef enum _FP_SANCTION_STATUS
{
    FP_SANCTION_STATUS_NONE = 0,
    FP_SANCTION_STATUS_APPLIED,
    FP_SANCTION_STATUS_REMOVED
} FP_SANCTION_STATUS;

/* -------------------------------------------------------------------------
 * FP monitoring status information structure
 * ------------------------------------------------------------------------- */

typedef struct _FP_MONITOR_STATUS_INFO
{
    BOOLEAN            fp_monitor_control;           /* TRUE = monitoring enabled, FALSE = disabled */
    UBYTE              min_overt_fp_reception_time;  /* minimum overt FP reception (MTR) cycle time (minutes) */
    UBYTE              threshold_time;               /* sanction threshold time (TT) in minutes */
    UBYTE              auto_tune_time;               /* auto tune time (TOT) in seconds */
    BOOLEAN            fp_received;                  /* TRUE if FP EMM received */
    FP_SANCTION_STATUS fp_sanction_status;           /* none, applied or removed */
    ULONG              last_sanction_ansi_time;      /* ANSI time of last sanction */
} FP_MONITOR_STATUS_INFO;

/* -------------------------------------------------------------------------
 * Callback typedef for sanction OSD notification
 *
 * auto_tune_time - auto tune timeout value in seconds (from NIT descriptor)
 *                 passed to the OSD handler so it can configure the tune
 *                 timeout countdown.
 * ------------------------------------------------------------------------- */

typedef STATUS (*FPMonitorSanctionOSDHandler)(_in_ UBYTE auto_tune_time);

/* -------------------------------------------------------------------------
 * Public API declarations
 * ------------------------------------------------------------------------- */

/******************************************************************************
 * Function    :  FPMONITOR_InitiateFPMonitor
 *
 * Description :  Retrieves the Anti-Piracy stream check private descriptor
 *                from the NIT linkage descriptor via
 *                ENGAPIDvbSimGetLinkageService() using the project-specific
 *                linkage type from CLIENT_GetLinkageTypePerFeature(), and
 *                updates the internal FP monitoring parameters. Called from
 *                dvbsim.c on new NIT reception. Starts the MTR monitoring
 *                timer when the feature is enabled.
 *
 *                Expected byte layout of the returned descriptor buffer:
 *                  buffer[0] - total size of the array in bytes
 *                  buffer[1] - feature enabler: 0 = Disable, 1 = Enable
 *                  buffer[2] - min overt FP reception time in minutes (MTR)
 *                              (mandatory when feature is enabled)
 *                  buffer[3] - sanction threshold time in minutes (TT)
 *                              (mandatory when feature is enabled)
 *                  buffer[4] - auto tune timeout in seconds (TOT)
 *                              (mandatory when feature is enabled)
 *
 * Parameters  :  None
 *
 * Returns     :  OK on success, ERROR if NIT data unavailable or malformed.
 ******************************************************************************/
STATUS FPMONITOR_InitiateFPMonitor(void);

/******************************************************************************
 * Function    :  FPMONITOR_StartTimer
 *
 * Description :  Starts the FP EMM monitoring MTR timer when monitoring is
 *                enabled. The MTR timer fires after
 *                  min_overt_fp_reception_time * 60000 ms
 *                and then triggers the TT timer with a random delay in
 *                [1, threshold_time] * 60000 ms.
 *
 *                Called from FPMONITOR_InitiateFPMonitor after NIT parameters
 *                are available.
 *
 * Parameters  :  None
 *
 * Returns     :  OK on success, ERROR otherwise.
 ******************************************************************************/
STATUS FPMONITOR_StartTimer(void);

/******************************************************************************
 * Function    :  FPMONITOR_StopTimer
 *
 * Description :  Cancels both the MTR and TT FP EMM monitoring timers.
 *
 * Parameters  :  None
 *
 * Returns     :  None
 ******************************************************************************/
void FPMONITOR_StopTimer(void);

/******************************************************************************
 * Function    :  FPMONITOR_RestartTimer
 *
 * Description :  Restarts the FP EMM monitoring cycle on arrival of
 *                EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS event. Stops both
 *                MTR and TT timers and starts a fresh MTR timer cycle. No
 *                sanction OSD removal callback is invoked (per STB0024).
 *
 * Parameters  :  None
 *
 * Returns     :  OK on success, ERROR otherwise.
 ******************************************************************************/
STATUS FPMONITOR_RestartTimer(void);

/******************************************************************************
 * Function    :  FPMonitor_HandleOvertFPReceived
 *
 * Description :  Handles an overt FP received notification. Updates the FP
 *                received state and restarts the monitoring timer only when
 *                monitoring is enabled and sanction is not already applied.
 *
 * Parameters  :  None
 *
 * Returns     :  OK on success, ERROR otherwise.
 ******************************************************************************/
STATUS FPMonitor_HandleOvertFPReceived(void);

/******************************************************************************
 * Function    :  EPGAPIRegisterFPMonitorSanctionOSDHandler
 *
 * Description :  Registers the EPGEngine sanction OSD notification callback.
 *                The registered handler is invoked when the FP monitoring
 *                TT timer expires without an exempt condition, passing the
 *                auto_tune_time value (in seconds) to the OSD layer.
 *
 * Parameters  :  _in_ handler - callback function pointer
 *
 * Returns     :  None
 ******************************************************************************/
void EPGAPIRegisterFPMonitorSanctionOSDHandler(_in_ FPMonitorSanctionOSDHandler handler);


/******************************************************************************
 * Function    :  ENGAPIFPMonitorClearSanctionState
 *
 * Description :  Called when the Anti-Piracy sanction OSD is removed and tune
 *                to landing channel. Restarts the MTR (min_overt_fp_reception_time)
 *                timer to begin the next FP monitoring cycle after the sanction
 *                has been cleared. This function should be invoked by the
 *                EPG after the sanction popup is no longer displayed.
 *
 * Parameters  :  None
 *
 * Returns     :  None
 ******************************************************************************/
void ENGAPIFPMonitorClearSanctionState(void);

/******************************************************************************
 * Function    :  ENGAPIFPMonitorGetDiagnosticsInfo
 *
 * Description :  Retrieves the current FP monitoring diagnostics values for
 *                MTR, TT, TOT and last sanction ANSI time (UTC). The
 *                fp_monitor_control field indicates whether monitoring is
 *                active and must be checked before consumers use the other
 *                values. When monitoring is disabled, the application layer
 *                ignores the remaining fields, so they may still reflect the
 *                last configured or persisted values.
 *
 * Parameters  :  _out_ FP_MONITOR_DIAGNOSTICS_INFO *p_diag_info
 *
 * Returns     :  OK on success, ERROR if p_diag_info is NULL.
 ******************************************************************************/
STATUS ENGAPIFPMonitorGetDiagnosticsInfo(_out_ FP_MONITOR_DIAGNOSTICS_INFO *p_diag_info);

#endif /* _FPMONITOR_H_ */
