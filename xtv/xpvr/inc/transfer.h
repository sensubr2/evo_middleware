/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: transfer module API

  ===========================================================================
  VSS file:    $Workfile: transfer.h $    $Revision: 4 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:19p $

\*****************************************************************************/

#ifndef _TRANSFER_H_
#define _TRANSFER_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pbag.h"
#include "uplayer.h"
#include "uplugin.h"
#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "content_util.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* A transfer handle */
typedef int TRANSFER_HANDLE;

#define TRANSFER_HANDLE_ILLEGAL (-1)	/* illegal transfer handle value */

/* Maximum number of transfer sessions */
#define TRANSFER_MAX_HANDLES_NUM 5
#define MAX_LICENSE_BLOB_LEN 64
/* Maximum number of transfer sessions per destination */

/* error codes */

/* transfer states */
typedef enum TRANSFER_STATE_ {
	E_TRANSFER_STATE_UNDEF = 0,
	E_TRANSFER_STATE_STARTING,
	E_TRANSFER_STATE_RUNNING,
	E_TRANSFER_STATE_STOPPING,
	E_TRANSFER_STATE_STOPPED,

	E_TRANSFER_STATE_LAST /* enum last value */
} TRANSFER_STATE;
/* error codes */

#define TRANSFER_MODULE 109

#define TRANSFER_ERR_NOT_FOUND   X_ERR_CREATE(TRANSFER_MODULE, XSTATUS_NO_MATCH, "transfer: no matching handle found")
#define TRANSFER_ERR_ALREADY_RUNNING   X_ERR_CREATE(TRANSFER_MODULE, XSTATUS_CONNECTION_IS_USED, "transfer: is already running")
#define TRANSFER_ERR_PARAM_ERROR X_ERR_CREATE(TRANSFER_MODULE, XSTATUS_INVALID_PARAMS, "transfer: Bad parameters")
#define TRANSFER_ERR_INCORRECT_STATE X_ERR_CREATE(TRANSFER_MODULE, XSTATUS_IP_ERR_UNSPECIFIED, "transfer: invalid state")

//#define TRANSCODE_ERR_XTV_NOT_ENTITLED		X_ERR_CREATE(TRANSCODE_MODULE,XSTATUS_XTV_NOT_ENTITLED,"transcode: xtv not entitled")
//#define TRANSCODE_ERR_SRC_NOT_RECORDED		X_ERR_CREATE(TRANSCODE_MODULE,XSTATUS_PROGRAM_NOT_SUPPORTED,"transcode: source program is not recorded")


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- mode : to indicate the current system mode
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_Term(_in_ XBOOL IsTermFSM, _in_ XRECORD_REASON StopRecReason );
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- term_fsm : indicates if transfer fsm should be terminated or not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_Notify(_in_  E_PSC_EVENT event,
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
PUBFUNC XSTATUS Transfer_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS TransferStop(_in_  TRANSFER_HANDLE transfer_handle,_in_ XRECORD_REASON stop_reason);

/*!<
  \Description: Stop a transfer
  \Parameters:
      \- transfer_handle : transfer handle
	  stop_reason : stop reason
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_GetProgram(_in_  TRANSFER_HANDLE transfer_handle,
								  _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Get the transfer program id
  \Parameters:
      \- transfer_handle : transfer handle
      \- pProg_id : pointer to the returned program id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_GetXcon(_in_  TRANSFER_HANDLE transfer_handle,
							   _out_ XCONNECTION *pXcon);
/*!<
  \Description: Get the  transfer xconnection
  \Parameters:
      \- transfer_handle : transfer handle
      \- pXcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/

PUBFUNC XSTATUS Transfer_GetHandles(_in_  XULONG max_num,
									 _out_ TRANSFER_HANDLE * ptransfer_handles,
									 _out_ XULONG *pNum_handles);
/*!<
  \Description: Get the  transfer handle active
  \Parameters:
      \- transfer_handle : transfer handle
      \- pNum_handles : pointer to the rnumber of handles
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS Transfer_FindByXconn(_in_  XCONNECTION xconn,								 
									   _out_ TRANSFER_HANDLE * transfer_handle);
PUBFUNC XSTATUS TRANSFER_GetLicense(_in_  XCONNECTION xcon,
									_out_ XCONN_EXT_INFO *xconn_ext_info);
PUBFUNC XSTATUS TRANSFER_SetLicense(_in_  XCONNECTION xcon,
									_out_ XCONN_EXT_INFO *xconn_ext_info);


#endif /* _TRANSFER_H_ */
