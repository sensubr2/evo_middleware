/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: RB common definitions

  ===========================================================================
  VSS file:    $Workfile: PSC_common.h $    $Revision: 64 $
  VSS last change:    $Author: Snovogro $    $Date: 9/26/04 1:42p $    $Modtime: 9/26/04 1:41p $

\*****************************************************************************/


#ifndef _RB_COMMON_H_
#define _RB_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define RB_MAX_EVENTS						(64)
#define RB_ALLOWED_TOLERANCE				(3*MILI_PER_SEC)
#define	ASSERT_ERROR						(XDEBUG_ASSERT (XFALSE))
#define ASSERT_STAT							(XDEBUG_ASSERT (stat == X_OK));
#define RB_STAT(val)						(val)
#define RB_IS_DURATION_VALID(val)			( (val != XDURATION_MAX) )
#define RB_IS_PROG_ID_VALID(progId)			( (progId != XPROGRAM_ID_ILLEGAL) )
#define RB_IS_SAME_OFFSET(offset1, offset2)	( (offset1 <= (offset2 + RB_ALLOWED_TOLERANCE)) \
											&&(offset1 >= (offset2 - RB_ALLOWED_TOLERANCE)) )

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbFindCutAndSplitPoints (   _in_ RB_HANDLE          rbHandle,
                                            _out_ XDURATION         *pCutPosition,
                                            _out_ XDURATION         *pSplitPosition
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                                            ,_in_  XBOOL             isSplit
#endif
                                            );

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RB_SaveEvents (	_in_ RB_HANDLE		rbHandle,
								_in_ XSTRING		rbFileName,
								_in_ XCONNECTION	xconn,
								_in_ XDURATION		cut_position,
								_in_ XBOOL			rbStopping,
								_in_ XBOOL			busyStopRB,
								_in_ XBOOL			forceCutAndSave);
/*!<
  \Description: Process the Cut and Save of the Review Buffer
  \Parameters:
	 \- XSTRING : RB Filename.
	 \- XCONNECTION : Xconnection of the RB.
	 \- XDURATION : Offset for the cut. (0 = Whole file)
	 \- XBOOL : Is the RB in Stop process.
	 \- XBOOL : If the Cut and Cut&Save must be done unlocked.
	 \- XBOOL : If the Cut&Save must be forced.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetXconType(	_in_ XCONNECTION        xcon,
								_out_ PANEL_XCON_TYPE	*eXconType);
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetLastSplitCutPosition(	_in_ RB_HANDLE          rbHandle,
											_out_ XDURATION			*last_split_cut_position);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetLastCutPosition(	_in_ RB_HANDLE          rbHandle,
										_out_ XDURATION			*last_cut_position);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
#if defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT)

PKGFUNC XSTATUS RbGetLastCalculatedCutPosition(  _in_ RB_HANDLE          rbHandle,
										_out_ XDURATION			*last_cut_position);
PKGFUNC XSTATUS RbSetLasCalculatedtCutPosition(	_in_ RB_HANDLE          rbHandle,
										_in_ XDURATION			last_cut_position);
#endif
/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetEventStopRecordStatus (	_in_ XCONNECTION        xconn,
												_in_ XCATHANDLE			cat_handle,
												_in_ XPROGHANDLE		prog_handle,
												_in_ XDURATION			event_saved_end_position);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetEventPositionValues (	_in_ XCONNECTION        xconn,
												_in_ XCATHANDLE			cat_handle,
												_in_ XPROGHANDLE		prog_handle,
												_in_ XDURATION 			time_base_offset);
/*!<
  \Description: Updated the EIT_OFFSET values after cut and save or reset time base for event
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbDeleteReviewBufferItems( _in_ RB_HANDLE              rbHandle);
/*!<
  \Description: Delete all review buffer items that end before "file_offset".
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbUpdateItemsRealDuration(	_in_ RB_HANDLE			rbHandle,
											_in_ XCONNECTION        xconn,
											_in_ XDURATION			latest_cut_offset,
											_in_ XDURATION			file_offset,
											_in_ XDURATION 			previous_cut_offset,
											_in_ XSTRING			rbFileName);
/*!<
  \Description:  Update Real Duration of all review buffer items
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetIsInSplit(		_in_ RB_HANDLE          rbHandle,
									_out_ XBOOL				*bVal);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetLastCutPosition(	_in_ RB_HANDLE          rbHandle,
										_in_ XDURATION			last_cut_position);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbSetLastSplitCutPosition(	_in_ RB_HANDLE          rbHandle,
											_in_ XDURATION			last_split_cut_position);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbIsEventsBackToBack(	_in_ XCATHANDLE		cat_handle,
										_in_ XPROGHANDLE	prog_handle_1,
										_in_ XPROGHANDLE	prog_handle_2,
										_out_ XBOOL	*		isBackToBack);
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetProgramExtStartTime (	_in_ XCATHANDLE     cat_handle,
											_in_ XPROGHANDLE	prog_handle,
											_out_ XDURATION *	ExtTime);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbGetProgramExtEndTime (	_in_ XCATHANDLE     cat_handle,
											_in_ XPROGHANDLE	prog_handle,
											_out_ XDURATION *	ExtTime);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbRecordFindByXcon(	_in_  RB_HANDLE		rbHandle,
									_in_  XCONNECTION	xcon,
 									_in_  RECORD_HANDLE prev_rec_handle,
									_out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Get the xconn type by RB handle - not using panel cause the xconn could be already released
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC int RbGetTimeBeforeSplit(_in_ RB_HANDLE          rbHandle);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/


PKGFUNC XSTATUS RbUpdateStartingPoint ( _in_ XCATHANDLE cat_handle,
											  _in_ XPROGRAM_ID ProgId,
											  _in_ RECORD_STATE      rec_stat );

/*!<
  \Description: Updates the start time property based on start cut offset (body/sgt)
  \Parameters:
                \- XCATHANDLE : RB catalog handle.
                \- XPROGRAM_ID : ID of the program whose start point has to be updated
                \- RECORD_STATE : Start offset is SGT/BODY
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/


#endif /* _RB_COMMON_H_ */

