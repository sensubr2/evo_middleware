/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: event functions-event time,event shown status
			record/play state machine

  ===========================================================================
  VSS file:    $Workfile: event.h $    $Revision: 17 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $
	$Modtime: 3/30/04 2:16p $

\*****************************************************************************/
#ifndef EVENT_H
#define EVENT_H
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
PUBFUNC XBOOL EVENT_IsPast (XCATHANDLE cat_handle _in_,
							XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event was finished in past
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsCurrent (XCATHANDLE cat_handle _in_,
							   XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event currently running
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsFuture (XCATHANDLE cat_handle _in_,
							  XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event scheduled to start in the future
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecord    (XCATHANDLE cat_handle _in_,
								 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event to be record in future
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecording (XCATHANDLE cat_handle _in_,
								 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: event is currently being recorded
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecorded  (XCATHANDLE cat_handle _in_,
								 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event already recorded
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsFailed    (XCATHANDLE cat_handle _in_,
								 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: event is failed
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsDeffered  (XCATHANDLE cat_handle _in_,
								 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event to marked as deffered (this should change only if sems
				message change-in this case program can be un-deffered)
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InNoRecordState (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event not to be record
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InToRecordState (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event is going to be record
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InRecordingState (XCATHANDLE cat_handle _in_,
									  XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event is in recording process
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InActualRecordingState (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event is in recording process - in real(i.e. recording
				happened)
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InRecordedState (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event is recorded
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InNoPlayState (XCATHANDLE cat_handle _in_,
								   XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event not currentlly playing
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InPlayingState (XCATHANDLE cat_handle _in_,
									XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event currentlly playing
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InActualPlayingState (XCATHANDLE cat_handle _in_,
										  XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event actually playing
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InLiveState (XCATHANDLE cat_handle _in_,
								 XPROGHANDLE prog_handle _in_);
/*!<
  \Description: is event is  the live channel
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InViewedState (XCATHANDLE cat_handle _in_,
								   XPROGHANDLE prog_handle _in_);/*NEWREMIND*/
/*!<
  \Description: is event is going to be view
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InNoRemindState (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_);/*NEWREMIND*/
/*!<
  \Description: is event is not for reminder
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InToRemindState (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_);/*NEWREMIND*/
/*!<
  \Description: is event is for reminder
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InTempDeletionState (XCATHANDLE cat_handle _in_,
										 XPROGHANDLE prog_handle _in_);
/*!<
  \Description:
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EVENT_SetTempDelete (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_);
/*!<
  \Description:
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EVENT_UnsetTempDelete (XCATHANDLE cat_handle _in_,
									   XPROGHANDLE prog_handle _in_);
/*!<
  \Description:
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsSetHiddenForBooking (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_);
/*!<
  \Description:
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EVENT_SetHiddenForBooking (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_);
/*!<
  \Description:
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS EVENT_UnsetHiddenForBooking (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_);
/*!<
  \Description:
  \Parameters:
		in:
			cat_handle-catalogHandle
			prog_handle -program handle
  \Returns:
\*===========================================================================*/

#endif
