/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Record module API

  ===========================================================================
  VSS file:    $Workfile: record.h $    $Revision: 7 $
  VSS last change:    $Author: Snovogro $    $Date: 24/05/04 12:13 $    $Modtime: 23/05/04 18:27 $

\*****************************************************************************/


#ifndef _RECORD_H_
#define _RECORD_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* a recording handle */
typedef int RECORD_HANDLE;

/* illegal recording handle value */
#define RECORD_HANDLE_ILLEGAL (-1)

/* maximum number of recording programs (2 * num tuners + 1) */
#define RECORD_MAX_HANDLES_NUM 5


/* error codes */
#define RECORD_MODULE 28

#define RECORD_ERR_PARAM_ERROR X_ERR_CREATE(RECORD_MODULE, XSTATUS_INVALID_PARAMS, "record: Bad parameters")
#define RECORD_ERR_NOT_FOUND   X_ERR_CREATE(RECORD_MODULE, XSTATUS_NO_MATCH, "record: no matching handle found")
#define RECORD_ERR_XTV_NOT_ENTITLED		X_ERR_CREATE(RECORD_MODULE,XSTATUS_XTV_NOT_ENTITLED,"record: xtv not entitled")
#define RECORD_ERR_OUT_OF_DISK		X_ERR_CREATE(RECORD_MODULE,XSTATUS_DISK_FAIL,"record: not enough free disk")
#define RECORD_ERR_ALREADY_RECORDING   X_ERR_CREATE(RECORD_MODULE, XSTATUS_CONNECTION_IS_USED, "record: program is already recording")
#define RECORD_ERR_UNSUPPORTED_STREAM_TYPE X_ERR_CREATE(RECORD_MODULE, XSTATUS_UNSUPPORTED_STREAM_TYPE, "record: unsupported stream type")

/* recording event states */
typedef enum RECORD_STATE_ {
	E_RECORD_STATE_UNDEF = 0,

	E_RECORD_STATE_PRE_TUNE,
	E_RECORD_STATE_SGT,
#ifdef RECORD_EXTENSIONS
	E_RECORD_STATE_SREX,
#endif
	E_RECORD_STATE_BODY,
#ifdef RECORD_EXTENSIONS
	E_RECORD_STATE_EREX,
#endif
	E_RECORD_STATE_EGT,
	E_RECORD_STATE_STOPPING,
	E_RECORD_STATE_STOPPED,

	E_RECORD_STATE_LAST /* enum last value */
} RECORD_STATE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Term(void);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Notify(_in_  E_PSC_EVENT event,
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
PUBFUNC XSTATUS Record_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Start(_in_  XPROGRAM_ID prog_id,
							 _out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Start a recording of a catalog program
  \Parameters:
      \- prog_id : program id of the catalog event to be recorded
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Stop(_in_  RECORD_HANDLE rec_handle,
							_in_  XBOOL is_cancel);
/*!<
  \Description: Stop a recording
  \Parameters:
      \- rec_handle : recording handle
      \- is_cancel : XTRUE if the recording is to be canceled, XFALSE otherwise
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetState(_in_  RECORD_HANDLE rec_handle,
								_out_ RECORD_STATE *pRecord_state);
/*!<
  \Description: Get the recording state
  \Parameters:
      \- rec_handle : recording handle
      \- pRecord_state : pointer to the returned recording state
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetProgram(_in_  RECORD_HANDLE rec_handle,
								  _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Get the recording program id
  \Parameters:
      \- rec_handle : recording handle
      \- pProg_id : pointer to the returned program id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetXcon(_in_  RECORD_HANDLE rec_handle,
							   _out_ XCONNECTION *pXcon);
/*!<
  \Description: Get the recording xconnection
  \Parameters:
      \- rec_handle : recording handle
      \- pXcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetFileName(_in_  RECORD_HANDLE rec_handle,
							   _out_ XUCHAR *file_name);
/*!<
  \Description: Get the recording file name
  \Parameters:
      \- rec_handle : recording handle
      \- file_name : pointer to the returned file name
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByProgram(_in_  XPROGRAM_ID prog_id,
									 _out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Find a recording by its program id
  \Parameters:
      \- prog_id : program id
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByXcon(_in_  XCONNECTION xcon,
 						_in_  RECORD_HANDLE prev_rec_handle,
						_out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Find a recording by its xconnection
    NOTE: currently there may be a few recordings that answer this criteria - this API allows to find each of them
  \Parameters:
      \- xcon : xconnection
      \- prev_rec_handle : recording handle returned in a previous call to this API, or
	    RECORD_HANDLE_ILLEGAL to find the first recording
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByService(_in_  XLOCATOR_EVENT service_ref,
 						_in_  RECORD_HANDLE prev_rec_handle,
						_out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Find a recording by its service
    NOTE: currently there may be a few recordings that answer this criteria - this API allows to find each of them
  \Parameters:
      \- service_ref : service reference
      \- prev_rec_handle : recording handle returned in a previous call to this API, or
	    RECORD_HANDLE_ILLEGAL to find the first recording
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetHandles(_in_  XULONG max_num,
									 _out_ RECORD_HANDLE * pRec_handles,
									 _out_ XULONG *pNum_handles);
/*!<
  \Description: Return all record handles.
  \Parameters:
      \- max_num : maximum number of handles (array size).
      \- pRec_handles : array containing record handles
      \- pNum_handles : number of returned handles.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL Record_GetIsRecordDisabled(void);
/*!<
  \Description:
  \Parameters:
  \Returns: XTRUE indicates record disabled
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_SetIsRecordDisabled( _in_ XBOOL new_value);
/*!<
  \Description:
  \Parameters: XBOOL to set if record disabled
  \Returns:
\*===========================================================================*/


#endif /* _RECORD_H_ */
