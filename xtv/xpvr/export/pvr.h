/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  pvr.h
*  Author              :
*  Originated          :  14/03/00  09:52:51
*
*  Description         : play and record modul.
*					   : It is a glue between the application and core
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 50 $$Author: Rnimrod $$Date: 8/25/04 12:09p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/PSC/Inc/PVR.h $Author:
*$Date: 8/25/04 12:09p $Modtime:
*$Revision: 50 $Workfile:
*$History:
********************************************************************/

#ifndef PVR_H
#define PVR_H

#include "pscser_common.h"

/* error code for the case when a request is made for a connection which doesn't exist */
#define PVR_ERR_PARAM_ERROR X_ERR_CREATE(_PVR_MODULE, XSTATUS_INVALID_PARAMS, "pvr: Bad parameters")
#define PVR_ERR_NOT_INITIALIZED X_ERR_CREATE(_PVR_MODULE, XSTATUS_NOT_INITIALIZED, "pvr: Bad parameters")

/* record destination id */
typedef XULONG XPVR_DEST_ID;

/* illegal recording handle value */
#define XPVR_DEST_ID_ILLEGAL (0xFFFFFFFF) /* illegal value for prop E_XCATALOG_PROP_FG_DEST_ID */
#define XPVR_DEST_ID_ANY (0xFFFFFFFE) /* value prop E_XCATALOG_PROP_FG_DEST_ID indicating any destination is valid */

/* destination definitions */
#define	XPVR_DEST_FIRST_DECODER_ID		DECODER_DEFAULT_ID	/* TODO: replace with future TV_Core definations */
#define	XPVR_DEST_SECOND_DECODER_ID		DECODER_DEFAULT_ID+1

/* primary playback decoder that lights LEDs */
#define XPVR_PRIMARY_DECODER_ID			DECODER_DEFAULT_ID

#define XPVR_MAX_DESTINATIONS			8 // max number of destinations (display or network) in the system

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#define XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH
#define XTVSER_CONFIG_DIRECTV_PART_REC_ALLOWED_MISS_TOTAL  (60 * MILI_PER_SEC)
#endif

/* DBS features */
/*#ifdef XTVSER_CONFIG_PROJECT_DBS
#define XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
#define XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_NONRB  (30 * MILI_PER_SEC)
#define XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_RB     (120 * MILI_PER_SEC)
#endif

*/
#define XPVR_MAX_DIRECTORY_NAME_SIZE	8 /* Maximum size for file names (including terminating NULL) */

/* Macro for testing validity of an XDURATION */
#define PVR_IS_VALID_DURATION(x)      ((x) < XDURATION_MAX)

/*The record file size should be greater than this threshold if it is to be marked as a valid recording*/
#define PVR_MIN_RECORDING_SIZE_IN_KB (1000)	/*1MB*/

/*================== PSC INTERNAL FUNCTIONS ====================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_Init(void);
/*!<
  \Description: Basic Initializiation module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured*/


/*===========================================================================*/

PUBFUNC void PVR_Catalog_Close (void );

/*!<
  \Description: Closes PVR catalog
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_EnterMode( _in_ XSYSTEM_MODE_BITMASK		mode,
			       _in_ XSYSTEM_MODE_ACTION 		action,
			       _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
			       _in_ XULONG tag);
/*!<
  \Description: Initialize module
  \Parameters:
  	\-mode : System mode - Live or PVR
       \- action :Action to be taken in defined mode
       \-cb : Callback function pointer to be used by component to notify XINIT
       	   if the component initialisation is asynchronous
       \-tag: component tag to be used by component in callback
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured*/

/*===========================================================================*/
 PUBFUNC XSTATUS PVR_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON  reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK  cb_func,
	_in_	XULONG	compTag);


/*!<
  \Description:  Stopping activity of module
  \Parameters:
  	\-hDevice :Logical handle of the device
       \- reason :Reason for stopping the device
       \-cb_func : Callback function pointer to be used by component to notify XINIT
       	   if the component termination is asynchronous
       \-compTag: component tag to be used by component in callback
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured*/


/*===========================================================================*/
PUBFUNC XSTATUS PVR_Term(void);
/*!<
  \Description: Terminate module. MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_Lock(void);
/*!<
  \Description: Lock module.  Functionally in digibox mode as well.
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_Unlock(void);
/*!<
  \Description: Unlock module.  Functionally in digibox mode as well.
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_GetCatalogHandle (_in_ XCATHANDLE *pCat_handle);
/*!<
  \Description: Allocate catalog handle to be used by PVR internal functions.
  \Parameters:
		pCat_handle - the catalog handle allocated.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PvrCleanup_ReceiveMessage (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message of PVR cleanup
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XBOOL PVR_IsReasonOK (XRECORD_REASON  rec_reason);
/*!<
  \Description: Returns whether a given error reason code indicates state is OK.
  \Parameters:
 		rec_reason - the error code to check.
  \Returns:
		XTRUE - if this error code is for a case which is not an error.
		XFALSE - otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_CreateDirectoryName (_in_  XPROGRAM_ID prog_id,
                                                _out_ XSTRING directory_name);
/*!<
  \Description: converts program id to directory name
  \Parameters:
		In:
			prog_id:		program id to be converted
		Out:
			directory_name:	    Directory name matching the program.
								(Size of this string is guaranteed
								to no more than XPVR_MAX_DIRECTORY_NAME_SIZE,
								including the terminating NULL character.)
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_IsFileExist(_in_ XCATHANDLE cat_handle,
                                _in_ XPROGHANDLE prog_handle,
								_in_ XDURATION file_duration,
								_out_ XBOOL *pIs_exist );
/*!<
  \Description: Check whether a recording file exists for the program.
  \Parameters:
		cat_handle - catalog handle for the program to check for.
		prog_handle - program handle for the program to check for.
        file_duration - the file duration if available, or XDURATION_MAX if the file duration is not available.
                        this parameter helps to optimize the number of calls made to the PANEL_GetFileDuration,
                        which is very expensive call, when calling this function while having a valid file duration,
                        the caller should pass its value to this function, otherwise the caller should pass XDURATION_MAX,
                        and this function will get the file duration using a call to PANEL_GetFileDuration.
		pIs_exist - whether a file exists for that program
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_GetFileDuration(_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle, _out_ XDURATION *pFile_duration );
/*!<
  \Description: Get the duration of the recording file for the program.
		Note that the duration of the entire file is returned. Therefore,
		if the file includes multiple events (RB, for example), the duration
		returned will not actually be the duration of the given event. For
		RB events specifically, you may use RB_GetEventDuration.
    There is a special treatment for PDL events during download. The duration
    is calculated by using mdi to convert file size on disk to time.
  \Parameters:
		cat_handle - catalog handle for the program to obtain duration for.
		prog_handle - program handle for the program to obtain duration for.
		pFile_duration - the file duration of that program
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
  \see RB_GetEventDuration
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetStopPlayFileName(_in_ XCATHANDLE         cat_handle,
										_in_ XPROGHANDLE		prog_handle,
										_in_ XCONNECTION		xconn);
/*!<
  \Description: Sets the file name for a Playback after it stopped playing.
  \Parameters:
		cat_handle - catalog handle for obtaining the program which stopped playing.
		prog_handle - program handle for the program which stopped playing.
		xconn - the connection on which the program had played.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetStopRecordFileName(  _in_ XCATHANDLE         cat_handle,
											_in_ XPROGHANDLE		prog_handle,
											_in_ XCONNECTION		xconn);
/*!<
  \Description: Sets the file name for a recording after it stopped recording.
  \Parameters:
		cat_handle - catalog handle for obtaining the program which stopped recording.
		prog_handle - program handle for the program which stopped recording.
		xconn - the connection on which the program had recorded.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetStartRecordFileName( _in_ XCATHANDLE         cat_handle,
											_in_ XPROGHANDLE		prog_handle);
/*!<
  \Description: Sets the file name for a recording before it starts recording.
  \Parameters:
		cat_handle - catalog handle for obtaining the program which is about to start recording.
		prog_handle - program handle for the program which is about to start recording.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_isFileUsedByXcon(   _in_ XCONNECTION        xconn,
										_in_ XUCHAR				*file_name,
										_out_ XBOOL				*is_used,
										_out_ XCONNECTION        *usedXconn);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetLED(void);

/*!<
  \Description: to set the front PANEL LED's
  \Parameters:
      \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetSpeedLED(_in_ XCONNECTION xcon, _in_ XLONG speed);
/*!<
  \Description: to set the speed of the front panel LEDs
  \Parameters:
    \- play_xcon : the xconnection which changed
 	\- speed	 : the speed requested.
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TransferJobOwnership(XPROGRAM_ID prog_id, XRCM_JOB_HANDLE job_handle);
/*!<
  \Description: to transfer an RCM job to PVR ownership
  \Parameters:
	\- prog_id : the program Id associated with the job
    \- job_handle : the handle to the job to transfer
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_CreateTransferDirectory(_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Create an Import to XTV.
  \Parameters:
    \- prog_id : the program Id to set
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
PUBFUNC XSTATUS PVR_AssignDiskLabel(_in_  XRCM_JOB_HANDLE  job,_in_ XPROGRAM_ID prog_id);

/*!<
  \Description: Set Disk Label.
  \Parameters:
	\- job : RCM Job Handle
    \- prog_id : the program Id to set
  \Returns: XSTATUS_OK if ok, other if error.

\*===========================================================================*/
#endif
/*===========================================================================*/
PUBFUNC XSTATUS PVR_ContentTransferStarted(_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Started an Import to XTV. Adjust necessary catalog properties.
  \Parameters:
    \- prog_id : the program Id to set
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_ContentTransferStopped(_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Stopped content Import to XTV. Adjust necessary catalog properties.
  \Parameters:
    \- prog_id : the program Id to set
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_ContentTransferComplete(_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Completed content Import to XTV. Adjust necessary catalog properties.
  \Parameters:
    \- prog_id : the program Id to set
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DeleteTransferDirectory(_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Delete an Import to XTV. Remove the directory and adjust
  necessary catalog properties.
  \Parameters:
    \- prog_id : the program Id to set
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_NewTransferProgram(_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Notify about a new booked import to XTV (disk Label should be set here).
  \Parameters:
    \- prog_id : the program Id to set
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetFileName(_in_ XPROGRAM_ID prog_id, XUCHAR *file_name);
/*!<
  \Description: to set the file name for the program
  \Parameters:
    \- prog_id : the program Id to set
	\- file_name : the file name to set (maximum length XFILE_NAME_MAX_LEN)
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetProgramSizeKb(_in_ XPROGRAM_ID prog_id, XULONG size);
/*!<
  \Description: to set the real program size.
  \Parameters:
    \- prog_id : the program Id to set
	\- size : the size (in KB) of the program
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_UpdateAllCurrentlyRecordingsReason ( _in_ XRECORD_REASON rec_reason);
/*!<
  \Description: update reason for all record that are currently being recorded
  \Parameters:
  \Returns:
\*===========================================================================*/

#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
/*===========================================================================*/

PUBFUNC XSTATUS PVR_SetPlayability (_in_ XCATHANDLE cat_handle,
							_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Set the Palyability code in catalog for the program
  \Parameters:
      \- cat_handle  : catalog handle
      \- prog_handle : program handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured

\*===========================================================================*/

#endif

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_IsXconUsedByReviewBuffer (_in_ XCONNECTION	xcon, _out_ XBOOL *pIsUsed);
/*!<
  \Description: Check if the Conn is part of review buffer xconnections Play/Rec
  \Parameters:
      \- value : xconnection to check
  \Returns:
	  XBOOL					pIsUsed = true / false
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StopCurrentRecording_internal ( _in_ XPROGRAM_ID prog_id );
/*!<
  \Description: \Description: Stops the current recording of the given ProgramID.
                This is an asynchronous function, therefore the notify function is
                called when the request is completed.
		NOTE: This function, as opposed to XPVR_StopCurrentRecording() ,does not update the record_reason
		to REASON_REQUESTED in the database.
		If the program is also a Review Buffer program, the recording will not be stopped, instead
			at the end of the Review Buffer recording, the program will be save only until the file offset
			at the time this call was made.
  \Parameters:
      \- prog_id : IN     ProgramID for recording to be stopped.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_ResolveSameContent(_in_ XPROGRAM_ID ProgId,
										_out_ int   *pNumProg,
										_out_ XPROGRAM_ID  *pProgDeleteList);
/*!<
\Description: Retrieve a list of programs which should be deleted in order to
 resolve the "same content" conflict.
\- ProgId 			: IN   Program id which trigger the content conflict.
\- pNumProg		: OUT   Number of programs in array.
\- pProgDeleteList[]	: OUT   Array with the program ids to delete.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	XPVR_GetNewPvrRbHandle(XPVR_RB_HANDLE	*rbPvrHandle);
/*!<
  \Description:
  \Parameters:
      \- XCATHANDLE : cat_handle
	  \- XPROGHANDLE : prog_handle
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_XCLIENT_NotifyEventByDestination(	_in_ XUSHORT	event,
														_in_ XULONG		id,
														_in_ XULONG		msg_param,
														_in_ XULONG		clientId,
														_in_ XLOCATOR	*pDestination);
/*!<
  \Description:
  \Parameters:
      \- XCATHANDLE : cat_handle
	  \- XPROGHANDLE : prog_handle
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StopAllPlay( void );
/*!<
  \Description: Stop all play
  \Parameters:
    \- param name : param description
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_SetDisabled(XBOOL disable);
/*!<
  \Description:
  \Parameters:
    \- disable : set XTRUE if disable
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetPlaybackDestination( _in_ XCONNECTION play_xcon,
            _out_ XLOCATOR *pDest);
/*!<
  \Description: to retrieve the destination of a Play xconnection
  \Parameters:
    \- play_xcon : the xconnection of the playback requested
 \- *pDest : destination locator.
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS XPVR_IsDisappearAllowed(_in_	XCATHANDLE		cat_handle,
										_in_	XPROGHANDLE		progHandle,
            							_out_	XBOOL			*pIsDisappearAllowed);
/*!<
  \Description: indicates if the event is allowed to be disappeared
  \Parameters:
    \- cat_handle : the catalog handle
    \- prog_handle : the prog handle
    \- isDisappearAllowed : boolean indicating if the event is allowed
							to be disappeared
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_FindRecoveryCandidates (  _in_ XCATHANDLE cat_handle);
/*!<
\Description: Finds events that are candidates for recording recovery
and reset their record statuses so can flag them down
later to do actual recovery
\Parameters:
\- cat_handle : the catalog handle

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PVR_HandleRecordings (  _in_ XCATHANDLE cat_handle);
/*!<
\Description: Handles past and current recordings at bootup time
\Parameters:
\- cat_handle : the catalog handle

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PVR_InitRecovery(  _in_ XCATHANDLE         cat_handle);
/*!<
\Description: Init recovery process at bootup time
\Parameters:
\- cat_handle : the catalog handle

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PVR_StartRecovery(  _in_ XCATHANDLE         cat_handle);
/*!<
\Description: Start recovery process at bootup time
\Parameters:
\- cat_handle : the catalog handle

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PVR_DeleteCleanup(_in_ XCATHANDLE cat_handle);
/*!<
\Description: Handle cleanup catalog at boot up time
\Parameters:
\- cat_handle : the catalog handle

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PVR_TimeArrived(void);
/*!<
\Description: Handle PVR Time arrived

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/

PUBFUNC XSTATUS PVR_InitRecovery(_in_ XCATHANDLE cat_handle);
/*!<
\Description: Init recovery process.
\Parameters:
\- cat_handle : the catalog handle

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/
/*===========================================================================*/

PUBFUNC XSTATUS PVR_StartRecovery(void *);
/*!<
\Description: Start recovery process.
\Parameters:
\-

\Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_AddDriveLetterFromFullFileName(_in_	XUCHAR  *file_name,
										                          _in_	XUCHAR  *full_path_name,
            						                    	_out_	XUCHAR	*drive_letter_file_name);
/*!<
  \Description: takes drive letter from full path name and concatenate to other file name
  \Parameters:
    \- file_name : regular file name
    \- full_path_name : full path name (drive letter + file name)
    \- drive_letter_file_name : drive letter + file name
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetPartHandleFromDiskLabel( _in_	  XUCHAR  *disk_label,
                                                 _in_   XQUOTA_ID quota_id,
            						                    	   _out_	XQUOTA_PART_HANDLE *part_handle);
/*!<
  \Description: returns part handle from disk label
  \Parameters:
    \- disk_label : disk label
    \- quota_id : quota type identifier
    \- part_handle : suitable part handle returned from xquota
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetFileNameProperty( _in_ XCATHANDLE cat_handle,
                                          _in_ XPROGHANDLE prog_handle,
                                          _out_ XUCHAR *file_name);
/*!<
  \Description: wrapper to return file name \full path name from catalog.
  \Parameters:
    \- cat_handle : catalog handle
    \- prog_handle : program handle
    \- file_name : file name or full path name
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/
PUBFUNC XSTATUS XPVR_RecordStart( _in_ XPROGRAM_ID prog_id);
                               
 /*!<
   \Description: wrapper to Record Start.
   \Parameters:
   \- Program Id prog_id
   \Returns: XSTATUS_OK if ok, other if error
 \*===========================================================================*/

PUBFUNC XSTATUS PVR_SetDRM_LicenseInfo(
				_in_  XCONNECTION xconnection, 
				_in_  XCONN_EXT_INFO_TYPE xcon_type,
				_out_ XCONN_EXT_INFO *xconn_ext_info);
 
 PUBFUNC XSTATUS PVR_GetDRM_LicenseInfo(
				 _in_  XCONNECTION xconnection, 
				 _in_  XCONN_EXT_INFO_TYPE xcon_type,
				 _out_ XCONN_EXT_INFO *xconn_ext_info);

#ifdef XTVSER_FEATURE_SAFE_REMOVAL    
PUBFUNC XSTATUS PVR_ReleaseRecordResources(void);
#endif

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#ifdef XTVSER_FEATURE_SAFE_REMOVAL    
PUBFUNC XSTATUS PVR_ReleasePlayResources(void);
#endif
#endif

PUBFUNC XSTATUS PVR_GetEncryptionType(_in_  XCONNECTION xcon, 
				_out_ XCONN_EXT_INFO *xconn_ext_info);

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
PUBFUNC XSTATUS PvrGetFileCutPosition(_in_ XCONNECTION  xcon, _out_ XDURATION *pLastCutPosition);
#endif
#endif

