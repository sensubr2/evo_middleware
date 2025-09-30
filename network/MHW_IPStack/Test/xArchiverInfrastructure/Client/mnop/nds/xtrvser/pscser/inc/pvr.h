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

#define _PVR_MODULE		                    12

/* error code for the case when a request is made for a connection which doesn't exist */
#define PVR_ERR_NOT_RUNNING   X_ERR_CREATE(_PVR_MODULE, XSTATUS_CONNECTION_ISNT_USED, "pvr: connection is not running")
#define PVR_ERR_PARAM_ERROR X_ERR_CREATE(_PVR_MODULE, XSTATUS_INVALID_PARAMS, "pvr: Bad parameters")

/*================== PSC INTERNAL FUNCTIONS ====================*/
/*===========================================================================*/
PUBFUNC XSTATUS PVR_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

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
PUBFUNC XSTATUS PVR_IsFileExist(_in_ XCATHANDLE cat_handle,
                     _in_ XPROGHANDLE prog_handle, _out_ XBOOL *pIs_exist );
/*!<
  \Description: Check whether a recording file exists for the program.
  \Parameters:
		cat_handle - catalog handle for the program to check for.
		prog_handle - program handle for the program to check for.
		pIs_exist - whether a file exists for that program
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_GetFileDuration(_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle, _out_ XDURATION *pFile_duration );
/*!<
  \Description: Get the duration of the recording file for the program.
  \Parameters:
		cat_handle - catalog handle for the program to obtain duration for.
		prog_handle - program handle for the program to obtain duration for.
		pFile_duration - the file duration of that program
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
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
#endif
