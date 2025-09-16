/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Transcode module API

  ===========================================================================
  VSS file:    $Workfile: Transcode.h $    $Revision: 0 $
  VSS last change:    $Author: sivakrishnal $    $Date: 05/04/13

\*****************************************************************************/

#ifndef _TRANSCODE_H_
#define _TRANSCODE_H_

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
#include "rb.h"
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef XULONG TRANSCODE_SESSION_ID;
typedef TRANSCODE_SESSION_ID  TRANSCODE_HANDLE;

#define TRANSCODE_HANDLE_ILLEGAL 0

#define TRANSCODE_MAX_HANDLES_NUM 2

/* error codes */
#define TRANSCODE_MODULE 109

#define TRANSCODE_ERR_NOT_FOUND   X_ERR_CREATE(TRANSCODE_MODULE, XSTATUS_NO_MATCH, "transcode: no matching handle found")
#define TRANSCODE_ERR_ALREADY_RUNNING   X_ERR_CREATE(TRANSCODE_MODULE, XSTATUS_CONNECTION_IS_USED, "transcode: is already running")
#define TRANSCODE_ERR_PARAM_ERROR X_ERR_CREATE(TRANSCODE_MODULE, XSTATUS_INVALID_PARAMS, "transcode: Bad parameters")
#define TRANSCODE_ERR_NO_CONTENT X_ERR_CREATE(TRANSCODE_MODULE, XSTATUS_CONTENT_NOT_AVAILABLE, "transcode: No content")
#define TRANSCODE_ERR_ALREADY_CMPLTD X_ERR_CREATE(TRANSCODE_MODULE, XSTATUS_PROGRAM_EXIST, "transcode: already completed")

typedef XUSHORT TRANSCODEPROGHANDLE;
typedef void* TRANSCODEHANDLE;
typedef int TRANSCODE_PROP;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_Init(void);
/*!<
  \Description: Initialize the transcode module

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_Term(_in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason);
/*!<
  \Description: Terminate the transcode module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_DebugDisplay(void);
/*!<
  \Description: Print transcode module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_Notify(_in_  E_PSC_EVENT event,
							_in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the transcode module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_ReceiveMsg (_in_  XMSG *msg); /* To be added in xinit */
/*!<
  \Description: Notify the transcode module about a received message
  \Parameters:
      \- msg : received message
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_GetHandles(_in_  XULONG max_num,
									 _out_ TRANSCODE_HANDLE * pTC_handles,
									 _out_ XULONG *pNum_handles);
/*!<
  \Description: Return all the transcode handles.
  \Parameters:
      \- max_num : maximum number of handles (array size).
      \- pTC_handles : array containing transcode handles
      \- pNum_handles : number of returned handles.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_GetProgram(_in_  TRANSCODE_HANDLE tcHandle,
								  _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Get the transcode program id
  \Parameters:
      \- tcHandle : transcode handle
      \- pProg_id : pointer to the returned program id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_GetXcon(_in_  TRANSCODE_HANDLE tcHandle,
								  _out_ XCONNECTION *pxconn);
/*!<
  \Description: Get the transcode xconnection
  \Parameters:
	  \- tcHandle : transcode handle
	  \- pxconn : pointer to the returned xconn
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_FindByProgram(_in_  XPROGRAM_ID prog_id,
									 _out_ TRANSCODE_HANDLE * pTChandle);
/*!<
  \Description: Find a transcode handle by its program id
  \Parameters:
      \- prog_id : program id
      \- pRec_handle : pointer to the returned transcoding handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS Transcode_Stop(_in_ TRANSCODE_HANDLE tcHandle, XRECORD_REASON rReason );
/*!<
  \Description: Stop the transcode session - Is called from XTV
  \Parameters:
	  \- tcHandle : Handle of transcode to stop.
	  \- rReason : stop reason.
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS Transcode_HandleRcmFailReason(_in_ TRANSCODE_HANDLE tcHandle, XRECORD_REASON rReason );
/*!<
  \Description: Handle fail reason from RCM
  \Parameters:
	  \- tcHandle : Handle of transcode to stop.
	  \- rReason : fail reason.
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_ResourceRetry(_in_  XPROGRAM_ID prog_id);
/*!<
  \Description: Retrie to allocate resources to transcode session
  \Parameters:
      \- prog_id : program id of transcode session
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL Transcode_GetIsTranscodeDisabled(void);
/*!<
  \Description: Get transcode module status(enable/disable)
  \Parameters:
  \Returns: XTRUE indicates Transcode disabled
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_SetIsTranscodeDisabled( _in_ XBOOL new_value);
/*!<
  \Description: Enable/disable transcode module
  \Parameters:
 \		- new_value : XTRUE  to set if Transcode disabled
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS Transcode_HandlePMTChange(_in_ XCONNECTION xcon,_in_ XI64 packet_num);
/*!<
  \Description: Handle PMT change of transcode connection
  \Parameters:
 \		- xcon : transcode xconnection
  \ 	 	- packet_num : packet number of PMT change
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS TRANSCODE_GetInfo(
					_in_  XCONNECTION xconnection,
					_in_  XCONN_EXT_INFO_TYPE xcon_type,
					_out_ XCONN_EXT_INFO *xconn_ext_info);
PUBFUNC XSTATUS TRANSCODE_SetInfo(
					_in_  XCONNECTION xconnection,
					_in_  XCONN_EXT_INFO_TYPE xcon_type,
					_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS TRANSCODE_GetLicense(_in_  XCONNECTION xcon,
										_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC  XSTATUS TRANSCODE_SetLicense(_in_  XCONNECTION xcon,
									_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS TRANSCODE_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info);


PUBFUNC XSTATUS TRANSCODE_GetPropBool(TRANSCODEHANDLE Trans_handle,
                                     TRANSCODEPROGHANDLE prog_handle,
                                     TRANSCODE_PROP prop_num,
                                     XBOOL *val);

PUBFUNC XSTATUS TRANSCODE_SetPropBool(_in_ TRANSCODEHANDLE     Trans_handle,
                                     _in_ TRANSCODEPROGHANDLE prog_handle,
                                     _in_ TRANSCODE_PROP     prop_num,
                                     _in_ XBOOL         val);


#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
PUBFUNC XSTATUS TranscodeIsFileUsedByAnyOtherActiveXcon(
                                        _in_ XCONNECTION    current_xcon,
                                        _in_ XCHAR          *file_name,
                                        _out_ XBOOL          *isused,
                                        _out_ XCONNECTION   *used_xconn);

PUBFUNC XSTATUS Transcode_GetCurrentPlayPoint(_in_ RB_HANDLE rb_handle, _out_ XDURATION *current_play_postn);

#endif


#endif /* _TRANSCODE_H_ */
