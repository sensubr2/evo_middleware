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

typedef STATUS (*HDD_POWER_STATE_CALLBACK) (ENGINE_HDD_STATE);

typedef enum
{
    JOB_ID_INVALID,
    JOB_ID_SW_DWLD,
#ifdef FEATURE_HOUSEKEEPING
    JOB_ID_HOUSEKEEPING,
#endif
#if defined(FEATURE_PASSIVE_STANDBY) || defined(FEATURE_HOUSEKEEPING)
    JOB_ID_USER_RECORDING,
    JOB_ID_USER_REMINDER,
    JOB_ID_PUSH_BOOKING,
    JOB_ID_PDL_BOOKING,
    JOB_ID_CONTENT_STREAMING,
#endif /* FEATURE_PASSIVE_STANDBY || FEATURE_HOUSEKEEPING */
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

typedef struct _PMM_PAYLOAD
{
    PMM_EVENT event;
    JOB_ID job_id;
}PMM_PAYLOAD;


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
    PMM_WAIT_TO_START_ACTIVITY_CHECK = 9
}PMM_STATE;

typedef enum _CE_SCHEDULE_REBOOT
{
    CE_SCHEDULE_REBOOT_INVALID = 0,
    CE_SCHEDULE_REBOOT_NOW,
    CE_SCHEDULE_REBOOT_POSTPONE
}CE_SCHEDULE_REBOOT;

/*Await 30 secs after XTV completes recording to give buffer time for XTV to
* update internal activities such as updating properties of the recorded content*/
#define PMM_XTV_JOB_FINISH_GUARD_TIME 30

typedef STATUS (*PmmNotificationHandler)();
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

#endif /*_PMM_H_*/

