/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: content streaming module API

  ===========================================================================
  VSS file:    $Workfile: cstreaming.h $    $Revision: 0 $
  VSS last change:    $Author: mathus $    $Date: 06/18/13

\*****************************************************************************/

#ifndef _CSTREAMING_H_
#define _CSTREAMING_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS
#define CSTREAMING_MAX_SESSIONS 		(MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)
#else
#define CSTREAMING_MAX_SESSIONS 		(1)
#endif

typedef XULONG	CSTREAMING_HANDLE;

/* error codes */
#define CSTREAMING_MODULE 111

#define CSTREAMING_ERR_NOT_FOUND   			X_ERR_CREATE(CSTREAMING_MODULE, XSTATUS_NO_MATCH, "content streaming: no matching handle found")
#define CSTREAMING_ERR_ALREADY_RUNNING   	X_ERR_CREATE(CSTREAMING_MODULE, XSTATUS_CONNECTION_IS_USED, "content streaming: is already running")
#define CSTREAMING_ERR_PARAM_ERROR 			X_ERR_CREATE(CSTREAMING_MODULE, XSTATUS_INVALID_PARAMS, "content streaming: Bad parameters")
#define CSTREAMING_ERR_XTV_NOT_ENTITLED		X_ERR_CREATE(CSTREAMING_MODULE,	XSTATUS_XTV_NOT_ENTITLED,"content streaming: xtv not entitled")
#define CSTREAMING_ERR_EVENT_PART_OF_RB		X_ERR_CREATE(CSTREAMING_MODULE, XSTATUS_RB_FILE_IN_USE, "content streaming: requested event is still part of RB")

#define CSTREAMING_HANDLE_ILLEGAL			(0)



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_Init(void);
/*!<
  \Description: Initialize the content streaming module

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason );
/*!<
  \Description: Terminate the content streaming module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_DebugDisplay(void);
/*!<
  \Description: Print content streaming module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the content streaming module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the content streaming module about a received message
  \Parameters:
      \- msg : received message
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_ResourceRetry ( PSC_RCM_JOB_HANDLE rcm_job_handle );
/*!<
  \Description: Notify content streaming module to resume the previously paused content streaming sesions
  \Parameters:
	  \- msg : received message
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_GetInfo(
				_in_  XCONNECTION xconnection,
				_in_  XCONN_EXT_INFO_TYPE xcon_type,
				_out_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: Retrive information about source content type (TBR,EBR or PDL) and corresponding event reference
  \Parameters:
	  \- xconnection 	: xconnection whose source information to be retrieved
	  \- xcon_type		: type of information required
	  \- xconn_ext_info	: buffer to store information retrieved
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XBOOL Cstreaming_IsInUse (_in_ XCONNECTION xconn);
/*!<
  \Description: To check if the xconnection is used for content streaming or not
  \Parameters:
	  \- xconnection 	: xconnection
  \Returns: XTRUE if given xconnection is used for content streaming
			XFALSE otherwise (may be for RB streaming)
\*===========================================================================*/

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS Cstreaming_GetLicense(_in_  XCONNECTION xcon,_out_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: To get the license identifier for drm content streaming
  \Parameters:
	  \- xconnection 	: xconnection
  \Returns:  XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS Cstreaming_GetEncryptionType(_in_  XCONNECTION xcon,_out_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: To get the encryption type of the recorded content
  \Parameters:
	  \- xconnection	: xconnection
  \Returns:  XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

#endif
#endif /* _CSTREAMING_H_ */

