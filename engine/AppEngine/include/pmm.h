/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
**********************************************************************
*
*  Project Name        : AppEngine
*  Task/Module Name    : Power management module
*  File Name           : pmm.h
*  Author              : Mohan T
*  Originated          :
*
*  Description         :
*
*********************************************************************/

#ifndef _PMM_H_
#define _PMM_H_

#define EPGE_HDD_POWER_REQ_TIMEOUT_DURAION_IN_SEC   (5*60)

#ifdef FEATURE_AUTO_STANDBY_REBOOT
typedef enum _CE_SCHEDULE_REBOOT_EVENT
{
    CE_SCHEDULE_REBOOT_EVENT_NONE = 0,
    CE_SCHEDULE_REBOOT_EVENT_AWAITING_CONFIRMATION,
}CE_SCHEDULE_REBOOT_EVENT;

typedef enum _CE_SCHEDULE_REBOOT
{
    CE_SCHEDULE_REBOOT_INVALID = 0,
    CE_SCHEDULE_REBOOT_NOW,
    CE_SCHEDULE_REBOOT_POSTPONE
}CE_SCHEDULE_REBOOT;
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

typedef STATUS (*HDD_POWER_STATE_CALLBACK) (ENGINE_HDD_STATE);

typedef enum
{
    JOB_ID_INVALID,
    JOB_ID_SW_DWLD,
#ifdef FEATURE_HOUSEKEEPING
    JOB_ID_HOUSEKEEPING,
#endif
#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined(FEATURE_DCSS_REPROGRAMMING)
    JOB_ID_USER_RECORDING,
    JOB_ID_USER_REMINDER,
    JOB_ID_PUSH_BOOKING,
    JOB_ID_MSP_SESSION,
    JOB_ID_CONTENT_STREAMING,
#endif /* FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING || FEATURE_AUTO_STANDBY_REBOOT*/
    JOB_ID_DCSS_SCAN,
    JOB_ID_MAX
}JOB_ID;

typedef struct _JOB_DETAIL
{
    JOB_ID job_id;
    ULONG time_to_start;
    ULONG duration;
}JOB_DETAIL;

typedef enum
{
    JOB_STATUS_NONE = 0,
    JOB_STATUS_CREATED = 1,
    JOB_STATUS_STARTED = 2,
    JOB_STATUS_PENDING = 3,
    JOB_STATUS_FINISHED = 4
}JOB_STATUS;

typedef struct _PMM_JOB_INFO
{
    JOB_DETAIL job_data;
    JOB_STATUS job_status;
}PMM_JOB_INFO;

typedef enum
{
    PMM_EVENT_NONE,
    PMM_EVENT_START_JOB_CHECK,
    PMM_EVENT_CHECK_NEXT_JOB,
    PMM_EVENT_JOB_FINISHED,
    PMM_EVENT_JOB_PENDING
}PMM_EVENT;

typedef enum _PASSIVE_STANDBY_EVENT
{
    PASSIVE_STANDBY_EVENT_SUSPEND,
    PASSIVE_STANDBY_EVENT_WAKEUP
}PASSIVE_STANDBY_EVENT;

typedef struct _PMM_PAYLOAD
{
    PMM_EVENT event;
    JOB_ID job_id;
}PMM_PAYLOAD;

typedef struct _PASSIVE_STANDBY_PAYLOAD
{
    PASSIVE_STANDBY_EVENT event;
}PASSIVE_STANDBY_PAYLOAD;

typedef enum _PMM_STATE
{
    PMM_READY = 0,
    PMM_START = 1,
    PMM_POSTPONE = 2,
    PMM_IN_PROGRESS = 3,
    PMM_FINISHED = 4,
    PMM_WAITING_FOR_TDT = 5,
    PMM_WAITING_FOR_HDD_OFF = 6,
    PMM_WAITING_FOR_HDD_ON = 7,
    PMM_IN_ACTIVE_TO_PASSIVE_STDBY_DURATION = 8,
    PMM_WAIT_TO_START_ACTIVITY_CHECK = 9,
    PMM_WAITING_FOR_HDD_REMOVED_NOTIFICATION = 10,
    PMM_POWER_SAVE_MODE = 11
}PMM_STATE;

#if defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_DCSS_REPROGRAMMING)
typedef enum _STANDBY_REBOOT_TYPE_
{
    STANDBY_REBOOT_TYPE_AUTO,
    STANDBY_REBOOT_TYPE_USER,
    MAX_STANDBY_REBOOT_TYPE,
}STANDBY_REBOOT_TYPE;

#endif /* FEATURE_AUTO_STANDBY_REBOOT || FEATURE_DCSS_REPROGRAMMING*/

/*Await 30 secs after XTV completes recording to give buffer time for XTV to
* update internal activities such as updating properties of the recorded content*/
#define PMM_XTV_JOB_FINISH_GUARD_TIME 30

typedef STATUS (*PmmNotificationHandler)();

typedef void (*PassiveStandbyStateHandler)(OPERATING_MODES mode);

#ifdef FEATURE_AUTO_STANDBY_REBOOT
typedef STATUS (*CEScheduleRebootHandler)(_in_ CE_SCHEDULE_REBOOT_EVENT reboot_state);
#endif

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
STATUS ENGAPIPMMRegisterPmmNotificationHandler(PmmNotificationHandler handler );

/*******************************************************************************
 *  Function Name : ENGAPIPMMRegisterPSSNotificationHandler
 *
 *  Description   : API to register the passive standby state notification callback.
 *
 *  Arguments In  : callback function pointer
 *
 *  Returns       : void
 *
 *******************************************************************************/
void ENGAPIPMMRegisterPSSNotificationHandler(PassiveStandbyStateHandler handler);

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
void ENGAPIPMMRegisterCEScheduleRebootHandler(_in_ CEScheduleRebootHandler handler);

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
STATUS ENGAPIPMMControlCEScheduleReboot(_in_ CE_SCHEDULE_REBOOT reboot_action);

/*******************************************************************************
 *  Function Name : PMMSetCEScheduleRebootEnabled
 *
 *  Description   : Set CE schedule reboot enabled or disabled. When enabled,
 *                  starts the CE minimum run time timer. Called from the
 *                  autostandby init flow based on CE bit and autostandby mode.
 *
 *  Arguments In  : _in_ BOOLEAN enabled - TRUE to enable, FALSE to disable
 *
 *  Returns       : void
 *
 *******************************************************************************/
void PMMSetCEScheduleRebootEnabled(_in_ BOOLEAN enabled);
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
STATUS ENGAPIPMMSetState(_in_ UBYTE state);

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
STATUS PMM_Init(void);

/*******************************************************************************
 *  Function Name : PMM_Handler
 *
 *  Description   : Function to handle events posted for PMM.
 *
 *  Arguments In  : _in_ ULONG event,_in_ void *payload
 *
 *  Returns       : PARENTAL_STATUS
 *
 *******************************************************************************/
STATUS PMM_Handler(_in_ ULONG event, _in_ void *payload);

/*******************************************************************************
 *  Function Name : PMM_SetSTBOperatingMode
 *
 *  Description   : Function to set STB mode. For standby or passive standby, start
 *                  a timer to wait to for checking activities and if ther is no
 *                  pending jobs, then enter passive standby mode.
 *
 *  Arguments In  : _in_ OPERATING_MODES operating_mode
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_SetSTBOperatingMode(_in_ OPERATING_MODES operating_mode);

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
STATUS PMM_HandleHDDState(ENGINE_HDD_STATE hdd_state);

/*******************************************************************************
 *  Function Name : PMM_HandleHDDRemovedNotification
 *
 *  Description   : While entering passive standby suspend, PMM module request XTV
 *                  to remove the mass storage device. On safe removal of device
 *                  XTV notify E_XINIT_PVR_STATUS_ORDERLY_TERMINATED.
 *                  On this notification, PMM module should proceed for suspend
 *                  state. This function do a self post to break the context. 
 *
 *  Arguments In  : void
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_HandleHDDRemovedNotification(void);

/*******************************************************************************
 *  Function Name : PMM_HandlePassiveStandby
 *
 *  Description   : This function takes the change the operating mode depending
 *                  on payload it receives. 
 *
 *  Arguments In  : _in_ event,  _in_ payload
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PMM_HandlePassiveStandby(ULONG event, PASSIVE_STANDBY_PAYLOAD *payload);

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
STATUS PMM_HandleTDTAcquired(void);

/*******************************************************************************
 *  Function Name : PMM_TriggerJobCheck
 *
 *  Description   : Triggers PMM Job Check on certain scenarios
 *
 *  Arguments In  : void
 *
 *  Returns       : void
 *
 *******************************************************************************/
void PMM_TriggerJobCheck (_in_ JOB_ID job_id);

/*******************************************************************************
 *  Function Name : PMM_SetHDDPowerNeed
 *
 *  Description   : Set the HDD power request based on the XTV system state.
 *
 *  Arguments In  : BOOLEAN power_required
 *
 *  Returns       : STATUS
 *                  OK - Successfully sent the request.
 *                  ERROR - Request has failed.
 *
 *******************************************************************************/
STATUS PMM_SetHDDPowerNeed(_in_ BOOLEAN power_required);

/*******************************************************************************
 *  Function Name : PMM_StartHDDPowerReqResponseTimer
 *
 *  Description   : Start the timer for HDD power request timeout.
 *                  If not getting response from low level layer for HDD power
 *                  request, need to timeout after some threshold time and
 *                  continue with our normal flow.
 *
 *  Arguments In  : HDD_POWER_STATE_CALLBACK fp_hdd_callback
 *
 *  Returns       : STATUS
 *                  OK - Successfully sent the request.
 *                  ERROR - Request has failed.
 *
 *******************************************************************************/
STATUS PMM_StartHDDPowerReqResponseTimer(_in_ HDD_POWER_STATE_CALLBACK fp_hdd_callback);

/*******************************************************************************
 *  Function Name : PMM_StopHDDPowerReqResponseTimer
 *
 *  Description   : Stop the HDD power request timer.
 *
 *  Arguments In  : void
 *
 *  Returns       : void
 *
 *******************************************************************************/
void PMM_StopHDDPowerReqResponseTimer(void);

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
#ifdef FEATURE_AUTO_STANDBY_REBOOT
void PMM_CachePseudoTunedChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch);
#endif

/*****************************************************************************
 *
 *  Function Name : PMM_IsDcssScanStartedFromMiddleware
 *
 *  Description   :API used to know the TS scan happend from middleware or not.
 *
 *  Parameters    :scan_from_middleware
 *
 *  Returns       : STATUS
 *
 *****************************************************************************/
void PMM_IsDcssScanStartedFromMiddleware(BOOLEAN  *scan_from_middleware);

/*******************************************************************************
 *
 *  Function Name : PMM_SetScanFromMiddlewareStatus
 *  Description   : This function used to set the updated value for scan happned
 *                  from middlware or not
 *  Parameters    : scan_from_middleware (YES/NO)
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PMM_SetScanFromMiddlewareStatus(BOOLEAN scan_from_middleware);


#endif /*_PMM_H_*/

