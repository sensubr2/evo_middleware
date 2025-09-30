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


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* a RB handle */
typedef int RB_HANDLE;


#define RB_HANDLE_ILLEGAL (-1)	/* illegal RB handle value */
#define RB_MAX_HANDLE		1	/* Max review buffer */
#define RB_MIN_HANDLE		0	/* Min review buffer */

/* error codes */
#define RB_MODULE 30

#define RB_ERR_PARAM_ERROR				X_ERR_CREATE(RB_MODULE, XSTATUS_INVALID_PARAMS, "RB: Bad parameters")
#define RB_ERR_NOT_FOUND				X_ERR_CREATE(RB_MODULE, XSTATUS_NO_MATCH, "RB: no matching handle found")
#define RB_ERR_CANT_RECORD				X_ERR_CREATE(RB_MODULE, XSTATUS_PROGRAM_CANT_RECORD, "RB: can not record item")
#define RB_ERR_CANT_PLAY				X_ERR_CREATE(RB_MODULE, XSTATUS_PROGRAM_CANT_PLAY, "RB: can not play item")
#define RB_ERR_NO_NEW_RECORD			X_ERR_CREATE(RB_MODULE, XSTATUS_NO_NEW_REC, "RB: can not play item")


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*------------------------*/
/* Get catalog of RB events */
PUBFUNC XSTATUS RB_GetRBCatalog (XCATHANDLE *cat_handle);
/*-------------------------------------------------*/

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
PUBFUNC XSTATUS RB_GetNewHandle(_in_ RB_HANDLE          *rbHandle);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRbHandles(    _in_  XULONG max_num,
									_out_ RB_HANDLE * pRb_handles,
									_out_ XULONG *pNum_handles);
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
PKGFUNC XSTATUS RB_DeleteReviewBufferFiles(void);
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
							_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Start Review Buffer
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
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
PUBFUNC XSTATUS RB_Play(    _in_ RB_HANDLE          rbHandle,
 							_in_ XLOCATOR			*pDest,
							_in_ XLONG				speed,
							_in_ XPOSITION_OFFSET	origin,
							_in_ XDURATION			position_in_ms);
/*!<
  \Description: start playback of a RB on a destination
  \Parameters:
      \- RB_handle : RB handle
      \- pDest : playback destination - usually a device (e.g. decoder)
      \- speed : playback speed
      \- pos_origin : start position origin
      \- pos_in_ms : start position offset from origin, in millisecs
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS RB_HandleReviewBufferSize(void);
/*!<
  \Description:  Handle size of the review buffer
  \Parameters:
      \- RB_handle : RB handle
      \- pRec_xcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_GetRecordXcon(   _in_ RB_HANDLE          rbHandle,
									_out_ XCONNECTION		*pRec_xcon);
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
									_out_ XULONG			*pNum_SFRB_items,
									_out_ XULONG			*pNum_RB_items);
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
PUBFUNC XBOOL RB_IsStopping(_in_ XCONNID            *xconnId);
/*!<
  \Description: check if any RB is in its asynchronous stop process
  \Parameters:
	  \- Xconn : pointer to the xconnection which review buffer is stopping on
  \Returns: XTRUE if in stop review buffer stopping process
        other XFALSE
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_WaitStop(void);
/*!<
  \Description: wait for all RBs to finish their asynchronous stop process
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_ActionFailed (   _in_ XCONNECTION        xconn,
									_in_ XPROGRAM_ID		prog_id,
									_in_ XBOOL				is_record);
/*!<
  \Description: RB failed
  \Parameters:
      \- msg :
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

//Extra public func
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
PUBFUNC XSTATUS RB_FindByXconn( _in_ XCONNECTION        xconn,
								_out_ RB_HANDLE			*rbHandle);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_getNewFileName(  _out_ XUCHAR            *file_name);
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
PUBFUNC XSTATUS RB_GetGlobalNewFileName(    _in_ XCATHANDLE         cat_handle,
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
PUBFUNC XBOOL RB_isLP_Mode(void);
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
  \Description: Notify the module about a received message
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
PUBFUNC XSTATUS RB_GetEventSize(_in_ RB_HANDLE		rbHandle,
								_in_ XPROGRAM_ID		prog_id,
								_out_ XULONG	*		size);
/*!<
  \Description:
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

#endif /* _RB_H_ */
