/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Schedule  the next event to record/view

  ===========================================================================
  VSS file:    $Workfile: xsched.h $    $Revision: 12 $
  VSS last change:    $Author: Dtoubian $    $Date: 8/16/04 4:55p $    $Modtime: 8/16/04 4:50p $

\*****************************************************************************/

#ifndef XSCHED_H
#define XSCHED_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Used by XTV Services to initialize the Scheduler module.
  *
  *  The function initializes the module's internal arrays and structures
  *
  *  @return XSTATUS_OK 
  *
  *  @see SCHEDULER_Run
  *  @see SCHEDULER_Term 
  */
PUBFUNC XSTATUS SCHEDULER_Init (void);

/*===========================================================================*/
/**  @brief Used by XTV Services to terminate the Scheduler module.
  *
  *  @return XSTATUS_OK 
  *
  *  @see SCHEDULER_Init
  *  @see SCHEDULER_Run
  */
PUBFUNC XSTATUS SCHEDULER_Term (void);

/*===========================================================================*/
/**  @brief Notifies Scheduler that device is going to disconnected
  *
  *  @param[in] hDevice the device handle
  *  @param[in] reason
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS SCHEDULER_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Commands Scheduler to enter LIVE/PVR mode.
  *         This API will be called after for each device the was a call to
  *			SCHEDULER_StopDeviceActivity, and thus nothing needs to be done here.
  *
  *  @param[in] mode LIVE/PVR mode.
  *  @param[in] action PREPARE/RUN.
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS SCHEDULER_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Used by XTV Services to deliver asynchronous messages relevant to Scheduler module.
  *
  *  The function is responsible to handle the messages sent to Scheduler module. 
  *  This function must be called from within the "context" of the module itself. 
  *  The function initiates execute function, which is responsible to start recording,
  *  notify about reminders, handle past, disappeared and ghost events
  *
  *  @param[in] msg The message identifier and payload {SIZECONST(1)} 
  *  @param[out] b_used Is set to TRUE if message was handled by the function {SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS SCHEDULER_ReceiveMessage (XMSG *msg,XBOOL *b_used);

/*===========================================================================*/
/**  @brief Used by XTV Services to notify the Scheduler module that time from stream is available
  *
  *  After the time is arrived we have reliable time in the STB. 
  *  The function starts the event scheduling and job handling,
  *  sets the 'system initialize time' parameter.
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_Init
  *  @see SCHEDULER_Run 
  *  @see SCHEDULER_Term 
  */
PUBFUNC XSTATUS SCHEDULER_TimeArrived (void);

/*===========================================================================*/
/**  @brief Updates the scheduler task
  *
  *  Update the scheduler - remove old task and sets the new one the most appropriate at the moment
  *  NOTE: must be called in a locked session
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_UpdateSort
  */
PUBFUNC XSTATUS SCHEDULER_Update (void);

/*===========================================================================*/
/**  @brief Updates the order of events in the list to be handled by the Scheduler
  *
  *  Resorts schedulers list and then update scheduler.
  *  NOTE:this function should be called inside of a locked session
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_Update
  */
PUBFUNC XSTATUS SCHEDULER_UpdateSort (void);

/*===========================================================================*/
/**  @brief The scheduler is used
  *  @param[out] is_set {SIZECONST(1)}
  *
  *  @return XSTATUS_OK 
  */
PUBFUNC XSTATUS SCHEDULER_IsSet (XBOOL *is_set);

/*===========================================================================*/
/**  @brief Returns information about the next program which is due	to start recording.
  *
  *  @param[out] next_prog_id Program identifier of next program to start {SIZECONST(1)} 
  *  @param[out] next_trigger_time Time, when this program needs to be triggered by the scheduler {SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_GetProgramTriggerTime
  */
PUBFUNC XSTATUS SCHEDULER_GetNextRecordingInfo (_out_ XPROGRAM_ID *next_prog_id,
												_out_ XTIME *next_trigger_time);

/*===========================================================================*/
/**  @brief Returns trigger time for a given program.
  *
  *  @param[in] prog_id Identifier of program to get triggering time for 
  *  @param[out] trigger_time Time, when this program needs to be triggered by the scheduler {SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_GetNextRecordingInfo
  */
PUBFUNC XSTATUS SCHEDULER_GetProgramTriggerTime (_in_ XPROGRAM_ID prog_id,
											_out_ XTIME *trigger_time);

/*===========================================================================*/
/**  @brief Requires from the scheduler to retry recording for a given program
  *
  *  @param[in] prog_id Identifier of program to retry recording
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS SCHEDULER_RetryRecording( _in_ XPROGRAM_ID prog_id);

/*===========================================================================*/
/**  @brief Returns information whether the scheduler is disabled or not
  *
  *  @return XTRUE if the schedulers activity is disabled, XFALSE otherwise 
  *
  *  @see SCHEDULER_SetIsSchedulerDisabled
  */
PUBFUNC XBOOL SCHEDULER_GetIsSchedulerDisabled(void);

/*===========================================================================*/
/**  @brief Enables/Disables the scheduler's activity
  *
  *  Disabled scheduler does not perform required operations for programs when 
  *  their time arrives
  *
  *  @param[in] new_value If given parameter is XTRUE, the scheduler stops program execution,
  *  if the parameter is XFALSE then the schedulers activates the program execution
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_GetIsSchedulerDisabled
  */
PUBFUNC XSTATUS SCHEDULER_SetIsSchedulerDisabled( _in_ XBOOL new_value);


/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_XCLIENT_Notify(_in_ XCLIENT_notifyParams *params);



#endif
