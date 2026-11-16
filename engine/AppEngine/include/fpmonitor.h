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


/* -------------------------------------------------------------------------
 * Enumerations
 * ------------------------------------------------------------------------- */

/* FP Monitor events - tracks system level events which are interested for FP monitor */
typedef enum _FP_MONITOR_EVENT
{
    FP_MONITOR_EVENT_NONE = 0,                 /* No event */
    FP_MONITOR_EVENT_NIT_RECEIVED,             /* NIT received with FP descriptor */
    FP_MONITOR_EVENT_OVERT_FP_RECEIVED,        /* Overt FP EMM received */
    FP_MONITOR_EVENT_STANDBY,                  /* Standby mode change */
    FP_MONITOR_EVENT_PMT_UPDATE,               /* PMT update - channel change (FTA and third party) */
    FP_MONITOR_EVENT_SIGNAL_STATUS,            /* Signal lock status change */
    FP_MONITOR_EVENT_CA_PROBLEM,               /* CA viewing problem */
    FP_MONITOR_EVENT_PMT_RESPONSE_STATUS,      /* VGV PMT Response */
    FP_MONITOR_EVENT_MAX
} FP_MONITOR_EVENT;

/* -------------------------------------------------------------------------
 * FP Monitor Event Payload Structure
 * ------------------------------------------------------------------------- */
typedef union _FP_MONITOR_EVENT_PAYLOAD
{
    OPERATING_MODES operating_mode;
    SIGNAL_LOCK_INFO signal_lock_info;
    ULONG ca_msg_num;
} FP_MONITOR_EVENT_PAYLOAD;


/* FP Monitor state machine - tracks timer and monitoring state */
typedef enum _FP_MONITOR_STATE
{

    FP_MONITOR_STATE_IDLE = 0,                      /* No timers running, initial state after bootup  */
    FP_MONITOR_STATE_NIT_DESC_NOT_FOUND,            /* NIT descriptor not found from NIT table */
    FP_MONITOR_STATE_NIT_FEATURE_DISABLED,          /* NIT descriptor found but feature disabled */
    FP_MONITOR_STATE_MTR_TIMER_RUNNING,             /* MTR timer is active */
    FP_MONITOR_STATE_THRESHOLD_TIMER_RUNNING,       /* Threshold (TT) timer is active */
    FP_MONITOR_STATE_STOPPED_FOR_FTA,               /* for FTA service FP monitoring should be paused */
    FP_MONITOR_STATE_STOPPED_FOR_THIRD_PARTY_FTA,   /* for Third party FTA service FP monitoring should be paused */
    FP_MONITOR_STATE_STOPPED_FOR_NO_SIGNAL,         /* for no signal case FP monitoring should be paused */
    FP_MONITOR_STATE_STOPPED_FOR_CA_PROBLEM,        /* any viewing problem occured FP monitoring should be paused */
    FP_MONITOR_STATE_STOPPED_FOR_STANDBY,           /* when box is in standby mode FP monitoring should be paused */
    FP_MONITOR_STATE_SANCTION_APPLIED,              /* Sanction state notified to EPG to display OSD, auto-tune pending */
    FP_MONITOR_STATE_SANCTION_CLEARED               /* Sanction cleared and tune to landing channel and restart monitoring cycle */
} FP_MONITOR_STATE;

/* -------------------------------------------------------------------------
 * FP monitoring status information structure
 * ------------------------------------------------------------------------- */

typedef struct _FP_MONITOR_STATUS_INFO
{
    BOOLEAN            fp_monitor_control;           /* TRUE = monitoring enabled, FALSE = disabled */
    UBYTE              min_overt_fp_reception_time;  /* minimum overt FP reception (MTR) cycle time (minutes) */
    UBYTE              threshold_time;               /* sanction threshold time (TT) in minutes */
    UBYTE              auto_tune_time;               /* auto tune time (TOT) in seconds */
    FP_MONITOR_STATE   fp_monitor_state;             /* Current state in FP monitoring state machine */
    ULONG              last_sanction_ansi_time;      /* ANSI time of last sanction */
    BOOLEAN            is_new_desc;                  /* TRUE if descriptor parameters changed, FALSE otherwise */
} FP_MONITOR_STATUS_INFO;

/* -------------------------------------------------------------------------
 * FP Monitor Diagnostics Information Structure
 * Used by diagnostics APIs to report FP monitoring status
 * ------------------------------------------------------------------------- */
typedef struct _FP_MONITOR_DIAGNOSTICS_INFO
{
    BOOLEAN  fp_monitor_control;
    USHORT min_overt_fp_reception_time;
    USHORT threshold_time;
    USHORT auto_tune_time;
    ULONG last_sanction_ansi_time;
} FP_MONITOR_DIAGNOSTICS_INFO;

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
 * Function    :  FPMONITOR_StartTimer
 *
 * Description :  Starts the FP EMM monitoring MTR timer when monitoring is
 *                enabled. The MTR timer fires after
 *                  min_overt_fp_reception_time * 60000 ms
 *                and then triggers the TT timer with a random delay in
 *                [1, threshold_time] * 60000 ms.
 *
 *                Called internally after NIT parameters are parsed.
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
 * Function    :  ENGAPIRegisterFPMonitorSanctionOSDHandler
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
void ENGAPIRegisterFPMonitorSanctionOSDHandler(_in_ FPMonitorSanctionOSDHandler handler);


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

/******************************************************************************
 * Function    :  ENGAPIFPMonitorIsSanctionApplied
 *
 * Description :  Checks whether the FP monitor state is currently
 *                FP_MONITOR_STATE_SANCTION_APPLIED.
 *
 * Parameters  :  None
 *
 * Returns     :  TRUE when sanction is applied, else FALSE.
 *******************************************************************************/
BOOLEAN ENGAPIFPMonitorIsSanctionApplied(void);

/******************************************************************************

 * Function    :  FPMONITOR_HandleEvent
 *
 * Description :  Main event handler for FP monitoring. Central dispatcher for
 *                all FP monitoring events from various sources (PMT updates,
 *                standby changes, signal status, card status, etc.).
 *
 * Parameters  :   _in_ event   - FP monitor event type
 *                _in_ payload - Event-specific payload (can be NULL if no data needed)
 *
 * Returns     :  OK on success, ERROR otherwise
 ******************************************************************************/
STATUS FPMONITOR_HandleEvent(_in_ FP_MONITOR_EVENT event, _in_ FP_MONITOR_EVENT_PAYLOAD *fp_payload);

#endif /* _FPMONITOR_H_ */
