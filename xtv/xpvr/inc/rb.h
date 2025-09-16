/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Review buffer module API

  ===========================================================================
  VSS file:    $Workfile: rb.h $    $Revision: 31 $
  VSS last change:    $Author: Rnimrod $    $Date: 8/29/04 12:05p $    $Modtime: 8/25/04 6:54p $

\*****************************************************************************/


#ifndef _RB_H_
#define _RB_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include "stdint.h"

/* project include files */
#include "rb_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* a RB handle */
typedef XULONG	RB_HANDLE;

#define RB_HANDLE_ILLEGAL	XPVR_RB_HANDLE_ILLEGAL	/* illegal RB handle value */
#define RB_ID_ILLEGAL       ((XUCHAR)-1)
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
#define RB_MAX_HANDLE		(2)		/* Max review buffer */
#else
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
/*Maximum nu,mner of RB instances that can exist simultaneously;
currently put to 5 (1 local; 2 rbstreaming; 2 inactive transcode slots on which recording has been stopped*/
/*Also adding the vertical sesions; need to discuss further for below confiuguration and for followme;*/
#define RB_MAX_HANDLE       (1+ \
                            MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS\
                            + MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS\
                            + MAX_NUMBER_OF_TRANSCODER_SESSIONS)
#else
#define RB_MAX_HANDLE       (1)     /* Max review buffer */
#endif
#endif

#define RB_MIN_HANDLE		(0)		/* Min review buffer */
#define RB_MAX_FILES_PER_HANDLE	(2)		/* Maximum RB files per RB handle */

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
#define RB_EOF_OFFSET		(0)
#endif
#define ReviewBufferDefaultFileName	"RBS"

#define FILE_POSITION_EOF               (0x7FFFFFFF)    /* indicates file end position */


/* error codes */
#define RB_MODULE 30

#define RB_ERR_PARAM_ERROR				X_ERR_CREATE(RB_MODULE, XSTATUS_INVALID_PARAMS, "RB: Bad parameters")
#define RB_ERR_NOT_FOUND				X_ERR_CREATE(RB_MODULE, XSTATUS_NO_MATCH, "RB: no matching handle found")
#define RB_ERR_CANT_RECORD				X_ERR_CREATE(RB_MODULE, XSTATUS_PROGRAM_CANT_RECORD, "RB: can not record item")
#define RB_ERR_CANT_PLAY				X_ERR_CREATE(RB_MODULE, XSTATUS_PROGRAM_CANT_PLAY, "RB: can not play item")
#define RB_ERR_NO_NEW_RECORD			X_ERR_CREATE(RB_MODULE, XSTATUS_NO_NEW_REC, "RB: can not play item")
#define RB_ERR_CANT_SHARE               X_ERR_CREATE(RB_MODULE, XSTATUS_RELEASING_RESOURCES, "RB: can not share item")


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRBCatalog (	_in_ RB_HANDLE		rbHandle,
									_out_ XCATHANDLE	*cat_handle);
/*!<
  \Description: Get catalog of RB events
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetHandles(	_in_  XULONG max_num,
									_out_ RB_HANDLE * pRb_handles,
									_out_ XULONG *pNum_handles);
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT

PUBFUNC XSTATUS RB_GetRecHandles(    _in_  XULONG max_num,
									_out_ RB_HANDLE * pRb_handles,
									_out_ XULONG *pNum_handles);

#endif
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByProgram(	_in_ XPROGRAM_ID        progId,
									_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Find RB handle by leading program ID
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RbSetPlayFileName(  _in_ RB_HANDLE          rbHandle,
                                    _in_ XUCHAR             *fileName);
/*!<
  \Description: Set the RB file name
  \Parameters:
      \- rbHandle : RB Handle
      \- filename   : file name to set.
  \Returns: XSTATUS_OK on successful completion
          other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS RB_SetRecordReason (  _in_ RB_HANDLE          rbHandle,
                                      _in_ XRECORD_REASON     reason);
/*!<
  \Description: Set record error/warning reason
  \Parameters:
      \- rbHandle : RB Handle
      \- reason   : Record error/warning reason
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRecordReason (  _in_ RB_HANDLE          rbHandle,
                                      _out_ XRECORD_REASON    *reason);
/*!<
  \Description: Get record error/warning reason
  \Parameters:
      \- rbHandle : RB Handle
      \- reason   : Record error/warning reason
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured


/*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RB_GetProgram(  _in_ RB_HANDLE          rbHandle,
								_out_ XPROGRAM_ID		*progId);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetProgram(  _in_ RB_HANDLE          rbHandle,
								_in_ XPROGRAM_ID		progId);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS RB_CleanReviewBufferFilesAndItems(  _in_ XCATHANDLE         cat_handle);
/*!<
  \Description: Clean all review buffer files and programs.
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS RB_DeleteReviewBufferFiles(_in_ RB_HANDLE	rbHandle);
/*!<
  \Description: Delete all review buffer items that end before "file_offset". (old)
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS RB_DeleteReviewBufferFilesEx(_in_ RB_HANDLE	rbHandle);
/*!<
  \Description: Delete all review buffer items that end before "file_offset".
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL RB_isReviewBufferLP_Mode(void);
/*!<
  \Description: Are we in Live Pause or Review Buffer mode
  \Parameters:
      \- msg :
  \Returns: XTRUE in Live Pause mode
\*===========================================================================*/




/*===========================================================================*/
PUBFUNC XSTATUS RB_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_Run(void);
/*!<
  \Description: Run module
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_Term(void);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_Notify(_in_ E_PSC_EVENT      event,
						  _in_ PSC_EVENT_DATA * eventData);
/*!<
  \Description: Notify the module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS RbIsValidRb ( _in_ RB_HANDLE RbHandle, _out_ XBOOL *pIsValidRB );
PUBFUNC XSTATUS RbSetTimer(RB_HANDLE rb_handle);
#endif
/*===========================================================================*/
PUBFUNC XSTATUS RB_ReceiveMsg (_in_ XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS RB_Start(   _in_ XLOCATOR           *pSrc,
							_in_ XLOCATOR		*pDest,
							_in_ PBAG_HANDLE		hPbag,
							_in_out_ RB_HANDLE		*pRb_Handle);
/*!<
\Description: Initiates a review buffer recording.
\- pSrc   	: IN   Reference for the source  event on which to start review buffer.
\- pDest	: IN   Review buffer destination.
\- pRb_config	: IN   RB start configiration
\- pRb_handle	: OUT  Pointer to the returned unique  handle that identifies the review buffer.
\Returns: XSTATUS_OK on successful completion other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS   RB_Stop(  _in_ RB_HANDLE          rbHandle);
/*!<
  \Description: Stop review Buffer
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_Play(
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                            _in_ XLOCATOR           *pSrc,
#endif
                            _in_ RB_HANDLE          rbHandle,
                            _in_ XLOCATOR           *pDest,
                            _in_ XLONG              speed,
                            _in_ XPOSITION_OFFSET   origin,
                            _in_ XDURATION          position_in_ms
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                            ,_in_ XDURATION         user_last_viewed_position_in_ms
                            ,_in_ XDURATION          end_position,
                             _in_ XBOOL              is_playback_of_content_from_rb
#endif
                             );
/*!<
  \Description: start playback of a RB on a destination
  \Parameters:
      \- RB_handle : RB handle
      \- pDest : playback destination - usually a device (e.g. decoder)
      \- speed : playback speed
      \- pos_origin : start position origin
      \- pos_in_ms : start position offset from origin, in millisecs
      \- is_playback_of_content_from_rb: used to distinguish following two use cases:
            i) rb playback (live pause or trick mode)
            ii) playback of recorded or recording content which is still a part of RB
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT

PUBFUNC XSTATUS RB_ReEvaluateTrimmingByRB(_in_ RB_HANDLE           rbHandle,
                                          _in_ XBOOL               isSplit);
/*!<
  \Description:  Evaluate trimming process in the given RB, loop through all clients and get final list of consolidated positions
  \Parameters:
	  \- RB_handle : RB handle
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured

\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS RB_HandleReviewBuffersSize(_in_ RB_HANDLE          rbHandle);
/*!<
  \Description:  Handle size of the review buffer (old)
  \Parameters:
      \- RB_handle : RB handle
      \- pRec_xcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS RB_ReEvaluateTrimming(_in_ RB_HANDLE          rbHandle);
#else
PUBFUNC XSTATUS RB_HandleReviewBuffersSizeEx(_in_ RB_HANDLE          rbHandle);
#endif
/*!<
  \Description:  Handle size of the review buffer
  \Parameters:
      \- RB_handle : RB handle
      \- pRec_xcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RbSetStopPlayXconnId(   _in_ RB_HANDLE          rbHandle,
                                        _in_ XCONNID            xconnId);
/*!<
  \Description: Set the stopPlayRbXconnId property in the RB struct to xconnId
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS RbSetPlayXcon(      _in_ RB_HANDLE          rbHandle,
                                    _in_ XCONNECTION        xconn);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRecordXcon(   _in_ RB_HANDLE          rbHandle,
                                    _out_ XCONNECTION       *pRec_xcon);
/*!<
  \Description: Get the RB recording xconnection
  \Parameters:
      \- RB_handle : RB handle
      \- pRec_xcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsInDepth(       _in_ XCONNECTION        xconn,
									_out_ XBOOL				*pIs_in_depth);
/*!<
  \Description: check if the RB playback position is "in depth" of the RB - i.e. this content
    will be automatically deleted when the playback is stopped
  \Parameters:
      \- play_xcon : RB playback xconnection
      \- pIs_in_depth : pointer to the returned result
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetNumSaveItems( _in_ RB_HANDLE			rbHandle,
									_out_ int32_t			*pNum_SFRB_items,
									_out_ int32_t			*pNum_RB_items);
/*!<
  \Description: Get number of events in Review Buffer & number of events which sign to be save
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindBySrc(   _in_ XLOCATOR           *pSrc,
								_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Find RB Handle by Src
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByXconn( _in_ XCONNECTION        xconn,
								_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByDestinationEx(_in_ XLOCATOR *pDestLocator,
                                                _in_ XPVR_RB_CLIENT_PROFILE clientProfile,
                                                _out_ RB_HANDLE *rbHandle);
/*!<
  \Description: Find RB handle by given destination
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByDestination(	_in_ XLOCATOR			*pDestLocator,
										_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Find RB handle by given destination
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByRecordXcon(    _in_ XCONNECTION        xconn,
										_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Find RB by its recording xconnection
  \Parameters:
      \- rec_xcon : RB recording xconnection
      \- pRB_handle : pointer to the returned RB handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByPlayXcon(  _in_ XCONNECTION        xconn,
									_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Find RB by its playback xconnection
  \Parameters:
      \- play_xcon : RB playback xconnection
      \- pRB_handle : pointer to the returned RB handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByFileName(_in_	XUCHAR		*filename,
								  _out_	RB_HANDLE	*rbHandle,
								  _out_	XBOOL		*isRecording);
/*!<
  \Description: Find RB by a filename which it is recording to or playing from.

  				Given a filename, provides the following information:
  				*) If there is an RB which is recording to the given file,
				   set rbHandle to that RB's handle, and set isRecording
				   to XTRUE.
				*) Otherwise, if there is an RB which is playing from the
				   given file, set rbHandle to *that* RB's handle, and
				   set isRecording to XFALSE.
				*) If no RB was found which is either recording or playing
				   to the given file, rbHandle will be RB_HANDLE_ILLEGAL,
				   and isRecording will be XFALSE.
  \Parameters:
  \Returns: XSTATUS_OK if a matching RB was found;
  			RB_ERR_NOT_FOUND if no matching RB was found.
			other XSTATUS value if error occurred (e.g., lock failure)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetLastSplitOrCutPositionByProgHandle (
											_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle,
											_out_ XDURATION *last_cut_position);
/*!<
  \Description: Return the last_cut_position or last_split_cut_position of
  				the file on which the given RB program is recorded,
				whichever is appropriate.

				If unable to get the last split/cut position,
				last_cut_position will be set to XDURATION_MAX.

  \Parameters:
  \Returns: XSTATUS_OK on successful completion;
  			RB_ERR_NOT_FOUND if can't get program's filename or RB handle.
			other XSTATUS value if error occurred (e.g., lock failure)
\*===========================================================================*/

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
/*===========================================================================*/

PUBFUNC XSTATUS RbSetPlayParams( _in_ RB_HANDLE	rbHandle, _in_ XCONNECTION	xconn, _in_ XULONG PlayHandle );
/*!<
  \Description: Set the playback xconection in the given RB


  \Parameters:
  \Returns: XSTATUS_OK on successful completion;
			other XSTATUS value if error occurred (e.g., lock failure)
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS RbSetViewingFileName( _in_ RB_HANDLE           rbHandle,
                                      _in_ XUCHAR           *fileName);
/*!<
  \Description: Set the playback filename in the given RB


  \Parameters:
  \Returns: XSTATUS_OK on successful completion;
			other XSTATUS value if error occurred (e.g., lock failure)
\*===========================================================================*/

#endif
/*===========================================================================*/
PUBFUNC XBOOL RB_IsStopping(_in_ RB_HANDLE		rbHandle,
							_out_ XCONNID		*xconnId);
/*!<
  \Description: check if any RB is in its asynchronous stop process
  \Parameters:
	  \- Xconn : pointer to the xconnection which review buffer is stopping on
  \Returns: XTRUE if in stop review buffer stopping process
        other XFALSE
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL RB_IsStopped(_in_ RB_HANDLE		rbHandle);
/*!<
  \Description: check if stop called for any RB which is in asynchronous stop process
  \Parameters:
	  \- RB_handle : RB handle on which RB is running
  \Returns: XTRUE if RB is stopped
        other XFALSE
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_WaitStop(_in_ RB_HANDLE		rbHandle);
/*!<
  \Description: wait for all RBs to finish their asynchronous stop process
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetSaveItemFromRBInternal (  _in_ XCATHANDLE         cat_handle,
												_in_ XPROGHANDLE		prog_handle,
												_in_ XBOOL				bRecordSaveRequested);
/*!<
  \Description: Sign entry as save from RB
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_ClearSaveItem (  _in_ XCATHANDLE         cat_handle,
									_in_ XPROGHANDLE		prog_handle);
/*!<
  \Description: Clear save from RB properties (e.g case of cancel clash)
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsSaveItem(  _in_ XCATHANDLE         hCatalog,
								_in_ XPROGHANDLE		hProgram,
								_out_ XBOOL				*pbRecordRequested);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetBookedToSaveFromRB (  _in_ XCATHANDLE         cat_handle,
												_in_ XPROGHANDLE		prog_handle);
/*!<
  \Description: Sign entry which is already booked by the user as save from RB
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_isEventInReviewBuffer (	_in_ XCATHANDLE			cat_handle,
											_in_ XPROGHANDLE		prog_handle,
											_out_	XBOOL			*isExist);
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_UseRbEventStatus(_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE prog_handle,
									_out_ XBOOL *useRbEventStatus);
/*!<
  \Description: Should EVENT_BOOKING_STATUS be read from EVENT_STATUS or from
  			RB_BOOKING_STATUS?

			For toggled-off RB events, the value of EVENT_STATUS is not what
			should be shown to the user (because, for example, the event is
			still recording, but as far as the user is concerned it should
			have already stopped recording). For those situations, we have a
			separate property RB_BOOKING_STATUS, which reflects the value
			that should be shown to the user in these cases. In addition, there
			is a virtual property EVENT_BOOKING_STATUS which should *always*
			reflect the value that the user should see. The decision on
			whether to EVENT_BOOKING_STATUS should return the value of
			EVENT_STATUS or of RB_BOOKING_STATUS is made in this function.

			Note that it is the RB module's responsibility to make sure that
			whenever this function returns true, the value of RB_BOOKING_STATUS
			is actually correct (\see RbUpdateEventBookingStatus).
  \Parameters:
  	\- useRbEventStatus : XTRUE if the EVENT_BOOKING_STATUS should be read
			from RB_BOOKING_STATUS; XFALSE if the EVENT_BOOKING_STATUS
			should be read from EVENT_STATUS, or if an error occurred
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

//Extra public func

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetDestination(  _in_ RB_HANDLE          rbHandle,
									_out_ XLOCATOR			*pDestLocator);
/*!<
  \Description: Get the source locator
  \Parameters:
      \- RB_handle : RB handle
      \- pDestLocator : pointer to the destination locator
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetSource(	_in_ RB_HANDLE          rbHandle,
								_out_ XLOCATOR_EVENT	*pSrc);
/*!<
  \Description: Get the source locator
  \Parameters:
      \- RB_handle : RB handle
      \- pSrct : pointer to the source locator
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS RbGetRecordingFileName( 		/*ENABLE_RB_SHARING*/
									_in_ RB_HANDLE		   rbHandle,
									_in_ XUCHAR 			*fileName);
/*!<
  \Description: Get the file name of rb recording
  \Parameters:
      \- RB_handle : RB handle
      \- fileName : Recording flie name
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#endif
/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPlayXcon( _in_ RB_HANDLE          rbHandle,
								_out_ XCONNECTION		*pPlay_xcon);
/*!<
  \Description: Get the RB playback on a destination xconnection
  \Parameters:
      \- RB_handle : RB handle
      \- pDest : pointer to destination
      \- pPlay_xcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_getNewFileName(	_in_ RB_HANDLE	rbHandle,
									_out_ XUCHAR	*file_name);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsXconnActive(   _in_ XCONNECTION        xcon,
									_out_ XBOOL				*bVal);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetGlobalNewFileName(    _in_ XCATHANDLE         cat_handle,/* TODO: Should move to PVR module */
											_in_ XPROGHANDLE		prog_handle,
											_in_ XUCHAR				*source_file_name,
											_out_ XUCHAR			*file_name);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_IsDefaultFile (  _in_ XUCHAR             *FileName,
									_out_ XBOOL				*b_IsReviewBufferDefaultFile);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL RB_isLP_Mode(RB_HANDLE rbHandle);
/*!<
  \Description: Are we in Live Pause or Review Buffer mode
  \Parameters:
      \- msg :
  \Returns: XTRUE in Live Pause mode
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetLastCutPositionByXcon(_in_ XCONNECTION        xconn,
											_out_ XDURATION			*last_cut_position);
/*!<
  \Description: Get the last_cut_position of the RB associated with the given xconn.
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetLastSplitCutPositionByXcon(_in_ XCONNECTION   xconn,
											 	 _out_ XDURATION	*last_split_cut_position);
/*!<
  \Description: Get the last_split_cut_position of the RB associated with the given xconn.
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_isActive(_in_ RB_HANDLE          rbHandle,
							_out_ XBOOL             *val);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetTotalDiskSize(    _in_ RB_HANDLE              rbHandle,
										_in_ XULONG					*rbDiskSize);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetEventDuration(_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE prog_handle,
									_out_ XDURATION *pDuration,
									_out_ XBOOL *user_still_recording);
/*!<
  \Description: Get the estimated duration of the given RB event.
		As opposed to PVR_GetFileDuration, which returns the duration
		of the entire file to which the given event belongs (and hence
		will probably be wrong for an RB event, whose file may include
		multiple events), this function returns the estimated duration
		of only the single event.

		Note, however, that this estimation does not take into account
		program priorites, EITs, guard times, etc. When the event is
		finally saved (at RB termination, or during cut-and-save), its
		duration may be different because of this.

		In addition, a flag is returned, specifying whether or not the user
		is still interested in having the rest of the event recorded: a file
		which has been toggled off, for example, will return false, even though
		the program is still being recorded by the RB. Conversely, and event
		which is SFRB, has not been toggled off, and is still within the
		skevt time of the event --- but which is not recording because, say,
		the disk is full --- will return true.

		This function should only be called for RB events. Calling it for
		a non-RB event will cause an assertion! (In non-debug, it will call
		PVR_GetFileDuration(), and user_still_recording will be false.)

  \Parameters:
		cat_handle - catalog handle for the program to obtain duration for.
		prog_handle - program handle for the program to obtain duration for.
		pDuration - the file duration of that program
		user_still_recording - a flag which is true if the user is still
				recording the event, false if not.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
  \see PVR_GetFileDuration
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetEventApproxFileSize(_in_ XCATHANDLE		cat_handle,
										  _in_ XPROGHANDLE		prog_handle,
										  _out_ XULONG			*size);
/*!<
  \Description: Calculates the approximate size of the given RB event's file.
  				The size returned is only an estimate, because an RB file
				may actually include multiple events, and only when the RB
				is terminated will the events be saved individually. For
				events which are still recording (from the user's point of
				view), the estimated time assumes that the recording will
				complete successfully.

				Note that we do not take into account EITs, guard time,
				or priorities of back-to-back events.

				This function should only be called for RB events. Calling
				it for a non-RB event will cause an assertion! (In non-debug,
				it will call XCATALOG_GetProgramSize.)

  \Parameters:
  \Returns: XSTATUS_OK on successful completion,
  			other XSTATUS values if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	RB_GetAverageBitrate(	_in_ RB_HANDLE		rbHandle,
										_in_ XPROGRAM_ID		prog_id,
										_out_ XULONG	*		pAverageBitrate);
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetSaveFromRBSize(_in_ RB_HANDLE	rbHandle,
									 _out_ XULONG	*	size);
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_isProgramSplit (	_in_ XCATHANDLE     cat_handle,
									_in_ XPROGHANDLE	prog_handle,
									_out_ XBOOL			*isProgSplit);
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetHandleByPvrRbHandle(	_in_ XPVR_RB_HANDLE	rbPvrHandle,
											_out_ RB_HANDLE		*rbHandle);
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS RbGetRecordingPvrRbHandle( _in_ RB_HANDLE   rbHandle,
 											_out_ XPVR_RB_HANDLE   *prbPvrHandle );
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS Rb_GetMainRbHandle( _in_ RB_HANDLE   rbHandle,
                                   _out_ RB_HANDLE   *prbMainHandle );
/*!<
  \Description: RB handle has two parts, actual index which is main handle of RB and instance index
  \Parameters: rbHandle [in] which has both actual index and instance index
               prbMainHandle [out] to receive main handle
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#endif

PUBFUNC XSTATUS RbFindByProgId( _in_ XPROGRAM_ID		prog_id,
								_out_ RB_HANDLE          *rbHandle);


/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPvrRbHandle(	_in_ RB_HANDLE			rbHandle,
									_out_ XPVR_RB_HANDLE	*rbPvrHandle);
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPscRcmJob(	_in_ RB_HANDLE          rbHandle,
									_out_ PSC_RCM_JOB_HANDLE *psc_rcm_job_handle);
/*!<
  \Description:	Retrieve the Review Buffer psc_rcm_job handle
  \Parameters:
      \- rbHandle :	RB_HANDLE
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FindByPscRcmJob(	_in_ PSC_RCM_JOB_HANDLE		psc_rcm_job_handle,
									_out_ RB_HANDLE				*rbHandle);
/*!<
  \Description:	Retrieve the psc_rcm_job handle by Review Buffer handle
  \Parameters:
      \- PSC_RCM_JOB_HANDLE	: psc_rcm_job_handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_SendRcmMsg(	_in_  RB_HANDLE				rbHandle,
								_in_  XNOTIFY_TYPE instruction,
								_in_  XRECORD_REASON instruction_reason);
/*!<
  \Description:	Pass RCM notification to the client of the review buffer.
  \Parameters:
      \- rbHandle	handle to the relevant review buffer
	  \- instruction the instruction to send to the client
	  \- instruction_reason the conflict reason to add to the message params
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_SetPropHandleID (_in_ XCATHANDLE     cat_handle,
									_in_ XPROGHANDLE	prog_handle,
									_in_ XPVR_RB_HANDLE	pvrRbHandle);
/*!<
  \Description: Set the Review Buffer RB_ID
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPropHandleID(	_in_ XCATHANDLE			cat_handle,
									_in_ XPROGHANDLE		prog_handle,
									_out_ XUCHAR			*rbId);
/*!<
  \Description: Retrieve the Review Buffer RB_ID
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetPvrRbHandleByRbId(_in_ XUCHAR				rbId,
										_out_ XPVR_RB_HANDLE	*pvrRbHandle);
/*!<
  \Description: Retrieve the PvrRbHandle using RbId
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRbSize(	_in_ RB_HANDLE			rbHandle,
								_out_ XDURATION			*rbSize);
/*!<
  \Description: Retrieve the Rb Size.
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_UpdateRbStuctForRecovery(	_in_ RB_HANDLE	rbHandle,
										        _in_ XDURATION	lastCutPosition,
										        _in_ XUCHAR* drive_letter);
/*!<
\Description: Update struct parameters to recovery process.
\Parameters: last cut position
		   : drive letter
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_ClearRbStuct(RB_HANDLE rb_handle);
/*!<
\Description: Clear RB struct parameters to init state.
\Parameters: Review buffer handle.
\- msg :
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RbcleanupRBfile(	_in_ RB_HANDLE		rbHandle,
									_in_ XBOOL			busyStopRB);
/*!<
\Description: Cleanup stopped RB file.
\Parameters:
	rbHandle - Review buffer handle.
	busyStopRB - XTRUE always
\- msg :
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRbDiskLabel(	_in_ RB_HANDLE			rbHandle,
                                  _out_ XUCHAR			*rbDiskLabel);
/*!<
  \Description: Retrieve RB disk label per RB handle.
  \Parameters:
      \- rbHandle : RB handle
      \- rbDiskLabel: RB disk label.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRbDriveLetter(	_in_ RB_HANDLE			rbHandle,
                                  _out_ XUCHAR			*rbDriveLetter);
/*!<
  \Description: Retrieve RB drive letter per RB handle.
  \Parameters:
      \- rbHandle : RB handle
      \- rbDriveLetter: RB drive letter.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_ADDRbDriveLetterToFileName( _in_ XUCHAR			*rbDriveLetter,
                                               _in_ XUCHAR			*fileName,
                                               _out_ XUCHAR      *fullPathName);
/*!<
  \Description: add rb drive letter to file name.
  \Parameters:
      \- rbDriveLetter : rb drive letter
      \- fileName: file name.
      \- fullPathName: result string: drive letter+file name.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
PKGFUNC void RB_GetDefaultRBConfigValues(_out_ XPVR_RB_CONFIG *pRb_config);

/*===========================================================================*/
PUBFUNC XSTATUS RB_ReviewBufferActionFailed (   _in_ XCONNECTION        xconn,
												_in_ XPROGRAM_ID		prog_id,
												_in_ XBOOL				is_record);
/*!<
  \Description: ?? is it still used ??
  \Parameters:
      \- xconn : xconnection
      \- prog_id: prog id
      \- is_record: is record
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XBOOL RB_isPrevDelAndCurrentSFRB(	_in_ XCATHANDLE			cat_handle,
											_in_ XPROGHANDLE		prog_handle);
/*!<
  \Description: check if the event was previously deleted during ongoing recording and reinitiated again by user.
  \Parameters:
	\- cat_handle - catalog handle for the program .
	\- prog_handle - program handle for the program
  \Returns: XFALSE on condition fails else XTRUE
\*===========================================================================*/

PUBFUNC XSTATUS RbGetPlayFileName( _in_ RB_HANDLE          rbHandle,
									_out_ XUCHAR			*fileName);
/*!<
  \Description: check if the event was previously deleted during ongoing recording and reinitiated again by user.
  \Parameters:
	\- cat_handle - catalog handle for the program .
	\- prog_handle - program handle for the program
  \Returns: XFALSE on condition fails else XTRUE
\*===========================================================================*/

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT

PUBFUNC XSTATUS RbSetPvrRbHandle(	_in_ RB_HANDLE			rbHandle,
									_in_ XPVR_RB_HANDLE		rbPvrHandle);

/*!<
  \Description: Set the PvrRbHandle
  \Parameters:
	\- rbHandle - Review buffer handle
	\- rbPvrHandle - A unique review buffer handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


PUBFUNC XSTATUS RbSetRecordingPvrRbHandle( 	_in_ RB_HANDLE   rbHandle,
											_in_ XPVR_RB_HANDLE   rbPvrHandle );

/*!<
  \Description: Set the RecordingPvrRbHandle
  \Parameters:
	\- rbHandle - Review buffer handle
	\- rbPvrHandle -  A unique review buffer handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/



/* Following API is temporarily added to avoid notifying EPG for CD related calls. Should be removed when integrated with EPG */

/*===========================================================================*/
PUBFUNC XBOOL RB_IsCDInitiatedRB ( _in_ RB_HANDLE rbHandle );
/*!<
  \Description: Check if the RB is started by CD
  \Parameters:
	\- rbHandle - handle to RB
  \Returns: XTRUE If CD initiated the RB, XFALSE otherwise
\*===========================================================================*/

/* Following API is temporarily added to avoid notifying EPG for CD related calls. Should be removed when integrated with EPG */

/*===========================================================================*/
PUBFUNC XBOOL RB_IsCDTerminatedRB ( _in_ RB_HANDLE rbHandle );
/*!<
  \Description: Check if the RB is stopped by CD
  \Parameters:
	\- rbHandle - handle to RB
  \Returns: XTRUE If CD stopped the RB, XFALSE otherwise
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RB_GetClientProfile(
						_in_ 	RB_HANDLE rbHandle,
                        _out_ 	XPVR_RB_CLIENT_PROFILE *pClientProfile);
/*!<
  \Description: Get the profile of client who is using given RB handle
  \Parameters:
	\- rbHandle - handle to RB
	\- pClientProfile - in/out parameter to hold client profile
  \Returns:
  	\- XSTATUS_OK - If successfully complete. Error code otherwise
\*===========================================================================*/

PUBFUNC XSTATUS RB_SetClientProfile(
                        _in_    RB_HANDLE rbHandle,
                        _out_   XPVR_RB_CLIENT_PROFILE ClientProfile);
/*!<
  \Description: Set the profile of client who is using given RB handle
  \Parameters:
	\- rbHandle - handle to RB
	\- pClientProfile - in/out parameter to hold client profile
  \Returns:
  	\- XSTATUS_OK - If successfully complete. Error code otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RbFindRecFileName(	_in_  RB_HANDLE          rbHandle,
									_out_ XUCHAR			 *fileName );
/*!<
  \Description: Get the name of the file on which RB recording is going on
  \Parameters:
	\- rbHandle - handle to RB
	\- fileName - in/out parameter to hold RB recording file name
  \Returns:
  	\- XSTATUS_OK - If successfully complete. Error code otherwise
\*===========================================================================*/

PUBFUNC XSTATUS RbGetFullFileName( _in_ RB_HANDLE          rbHandle,
                                    _out_ XUCHAR            *fileName,
                                    _out_ XUCHAR            *full_file_name);

/*!<
  \Description: Get the full name of the file with full path on which RB recording is going on
  \Parameters:
	\- rbHandle - handle to RB
	\- fileName - in parameter to hold RB recording file name
	\full_file_name: out paramter to hold the full pth of provided filename
  \Returns:
  	\- XSTATUS_OK - If successfully complete. Error code otherwise
\*===========================================================================*/


PUBFUNC XSTATUS RB_SetAccessMode(
                        _in_    RB_HANDLE rbHandle,
                        _out_   XPVR_RB_ACCESS_MODE access_mode);
/*!<
  \Description:Sets the access mode for rb; whether rb is required for record/ playback or for both
  \Parameters:
    \- rbHandle - handle to RB
    \- access_mode - record/playback/both
  \Returns:
    \- XSTATUS_OK - If successfully complete. Error code otherwise
\*===========================================================================*/

#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PUBFUNC XSTATUS RB_SetSplit(
                        _in_    RB_HANDLE rbHandle);
/*!<
  \Description:Sets the RB split flag
  \Parameters:
    \- rbHandle - handle to RB
  \Returns:
    \- XSTATUS_OK - If successfully complete. Error code otherwise
\*===========================================================================*/
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */
#endif /* _RB_H_ */
