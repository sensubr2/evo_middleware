/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Schedule  the next event to record/view

  ===========================================================================
  VSS file:    $Workfile: sched.h $    $Revision: 12 $
  VSS last change:    $Author: Dtoubian $    $Date: 8/16/04 4:55p $    $Modtime: 8/16/04 4:50p $

\*****************************************************************************/

#ifndef SCHED_H
#define SCHED_H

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
PUBFUNC XSTATUS SCHEDULER_Init (void);
/*!<
  \Description: Initilize scheduler
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_Term (void);
/*!<
  \Description: Terminate scheduler
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_ReceiveMessage (XMSG *msg,XBOOL *b_used);
/*!<
  \Description: calls the execute function that initiate recording.
				this function appears outside of scheduler.c
				since we might use handles in the simulator to
				call the scheduler, so we need to define this outside
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_Run (void);
/*!<
  \Description: run scheduler
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_Update (void);
/*!<
  \Description: Update the scheduler-remove old programs and set new one
				NOTE: must be called in a locked session
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_UpdateSort (void);
/*!<
  \Description: re-sort scheduler and then update scheduler.
				NOTE:this function should be called inside of a locked session
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_IsSet (XBOOL *is_set);
/*!<
  \Description: is scheduler is used
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_GetNextRecordingInfo (_out_ XPROGRAM_ID *next_prog_id,
												_out_ XTIME *next_trigger_time);
/*!<
  \Description: Obtain information about the next program which is due
				to start recording.
  \Parameters:
	next_prog_id:		id of next recording program.
	next_trigger_time:	the time when this program needs to be triggered
						by the scheduler.
  \Returns:
\*============================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_GetProgramTriggerTime (_in_ XPROGRAM_ID prog_id,
											_out_ XTIME *trigger_time);
/*!<
  \Description: Obtain triggering time of the program.
  \Parameters:
	prog_id:		id of program to get triggering time for.
	trigger_time:	the time when this program needs to be triggered
						by the scheduler.
  \Returns:
\*============================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_SetConflictReason (XCATHANDLE cat_handle,
											 XPROGHANDLE high_prog_handle,
											 XPROGHANDLE low_prog_handle);
/*!<
  \Description: Set conflict reason for a program which is not recording due to conflict.
  \Parameters:
	In:
	cat_handle:			catalog of programs.
	high_prog_handle:	the high priority program the low program is stopped for (ILLEGAL if unknown).
	low_prog_handle:	the program which is not recording due to conflict.
  \Returns:
\*============================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL SCHEDULER_GetIsSchedulerDisabled(void);
/*!<
  \Description:
  \Parameters:
  \Returns: XTRUE indicates Scheduler disabled
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_SetIsSchedulerDisabled( _in_ XBOOL new_value);
/*!<
  \Description:
  \Parameters: XBOOL to set if Scheduler disabled
  \Returns:
\*===========================================================================*/



#endif
