/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: confl.h $    $Revision: 28 $
  VSS last change:    $Author: Snovogro $    $Date: 9/22/04 7:08p $    $Modtime: 9/22/04 5:01p $

\*****************************************************************************/

#ifndef CONFL_H
#define CONFL_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct
{
	int TunerNumber;
	XPROGRAM_ID prog_id;
	XPROGHANDLE prog_handle;
	XPRIORITY prior;
	XBOOL InRecordMode;
	XBOOL InPreTune; /* record in pre-tune priority = pre-tune state + snatch allowed */
	XBOOL IsSnatchAllowed;
	XLOCATOR event_ref;
	XTIME start_time;
} RECORD_INFO;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Init (void);
/*!<
  \Description: Initialize the conflict data.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Term   (void);
/*!<
  \Description: Terminate conflict module.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Run (void);
/*!<
  \Description: Start actual running of conflict module.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ReceiveMessage (XMSG *msg,
										 XBOOL *b_used);
/*!<
  \Description: Handle messages for conflict module.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_sendNotification(XPROGRAM_ID prog_id _in_,
										  XCONFLICT_TYPE type _in_,
                                          XBOOL is_resolved _in_,
										  XBOOL b_interactive _in_);
/*!<
  \Description: Send conflict notifications to outside clients.
  \Parameters:
		 In:
		   prog_id:			Id of conflicting program.
		   type:			Type of conflict.
		   is_resolved:		If there is a conflict now or not.
		   b_interactive:	If this is an interactive conflict or not.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_CloseInternal(XCONHANDLE conHandle _in_);
/*!<
  \Description: Closes a conflict resolution session and frees allocated
				resources.
  \Parameters:
		 In:
		   conHandle:	A handle to the conflict resource.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CONFLICT_IsHandle (XCATHANDLE cat_handle _in_);
/*!<
  \Description: check if the catalog handle is a conflict catalog handle.
  \Parameters:
		 In:
		   cat_handle: The catalog handle.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetByCatalog(XCATHANDLE cat_handle _in_,
									  XCONHANDLE *con_handle _out_);
/*!<
  \Description: Get the conflict handle for that catalog.
  \Parameters:
		 In:
		   cat_handle: The catalog handle.
		 Out:
		   con_handle: The conflict handle.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_CheckInternal(XPROGRAM_ID prog_id _in_,
									   XCONFLICT_TYPE type _in_,
									   XBOOL *res _out_,
									   XBOOL *SendMessage);
/*!<
  \Description: Checks if conflict exists (no locks)
  \Parameters:
		 In:
		   prog_id: The program ID that poses a conflict.
		   type:	Specifies the type of conflict involved
		 Out:
		   res:		Result (conflict exists or not).
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ProgramAdded(XPROGRAM_ID prog_id _in_);
/*!<
  \Description: Check if conflict was created by the new program added
				to the psc.
  \Parameters:
		In:
			prog_id: The new program id.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ProgramChanged(XPROGRAM_ID prog_id _in_,
										XTIME old_start_time _in_,
										XDURATION old_duration _in_);
/*!<
  \Description: Check if new conflicts occurred or old conflict have been
				resolved after program time has changed.
  \Parameters:
		 In:
		   prog_id:			The program id of the changed program.
		   old_start_time:	Start time of program before the change.
		   old_duration:	Duration of program before the change.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ProgramDeleted(XTIME old_start_time _in_,
										XDURATION old_duration _in_);
/*!<
  \Description: Check old conflict have been resolved after program time
				has been deleted.
  \Parameters:
		 In:
		   old_start_time:	Start time of deleted program.
		   old_duration:	Duration of deleted program.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ResolveDynamicConflict(XPROGRAM_ID prog_id _in_,
												XPROGRAM_ID *stop_prog_id _out_,
												XBOOL *is_guard_time _out_,
												XBOOL *is_stop_live _out_);
/*!<
  \Description: Handle dynamic conflicts  - conflicts that occur
				when program actually needs to start record.
  \Parameters:
		 In:
		   prog_id:			The program that needs to start record.
		 Out:
		   stop_prog_id:	The program that needs to be stopped.
							 XPROGRAM_ID_ILLEGAL if no program to stop.
		   is_guard_time:	Whether to stop for guard time or just for
							 actual start time.
		   is_stop_live:	Whether requiring to notify the live about conflict.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG CONFLICT_ComparePriorities(XCATHANDLE cat_handle _in_,
										 XPROGHANDLE prog_handle_1 _in_,
										 XPROGHANDLE prog_handle_2 _in_);
/*!<
  \Description: Sort function - compares priorities of two programs
  \Parameters:
		 In:
		   cat_handle:		Catalog handle of programs.
		   prog_handle_1:	Handle for program 1.
		   prog_handle_2:	Handle for program 2.

  \Returns:    -1  priority1 < priority2
                0  priority1 = priority2
                1  priority1 > priority2
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetRecordInfo(XCATHANDLE cat_handle _in_,
									   int TunerNumber _in_,
									   RECORD_INFO* RecordInfo _out_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_CheckNewRecordInSGT(XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XBOOL *InStartGuardTime,
											XBOOL *InPreTuneTime,
											XBOOL *InConflictResolutionTime);
/*!<
  \Description: check the GT / pre-tune states of a non-recording program
  \Parameters:
		 In:
		   cat_handle:		Catalog handle of programs.
		   prog_handle:		Handle for program to check states for.
		Out:
		   InStartGuardTime:	Event is in SGT period.
		   InPreTuneTime:		Event is in pre-tune period, but not inside conflict resolution period.
		   InConflictResolutionTime: Event is in conflict resolution period.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CONFLICT_isTimeOverlap(XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle1 _in_,
									 XPROGHANDLE prog_handle2 _in_,
									 XCONFLICT_TYPE conf_type _in_);
/*!<
  \Description: check if 2 programs overlap in time.
  \Parameters:
		 In:
		   cat_handle:		Catalog handle of programs.
		   prog_handle1:	Handle for program 1.
		   prog_handle2:	Handle for program 2.
		   conf_type:		Type of conflict to check overlaps for.
  \Returns:
\*===========================================================================*/

#endif

