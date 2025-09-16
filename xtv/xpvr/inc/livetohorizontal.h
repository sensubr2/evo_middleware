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

#ifndef _LIVETOHORIZONTAL_H_
#define _LIVETOHORIZONTAL_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef LIVETOHORIZONTAL_MAX_SESSIONS
#define LIVETOHORIZONTAL_MAX_SESSIONS       (5)
#endif

typedef XULONG  LIVETOHORIZONTAL_HANDLE;

/* error codes */
#define LIVETOHORIZONTAL_MODULE 114

#define LIVETOHORIZONTAL_ERR_NOT_FOUND              X_ERR_CREATE(LIVETOHORIZONTAL_MODULE, XSTATUS_NO_MATCH, "content streaming: no matching handle found")
#define LIVETOHORIZONTAL_ERR_ALREADY_RUNNING    X_ERR_CREATE(LIVETOHORIZONTAL_MODULE, XSTATUS_CONNECTION_IS_USED, "content streaming: is already running")
#define LIVETOHORIZONTAL_ERR_PARAM_ERROR            X_ERR_CREATE(LIVETOHORIZONTAL_MODULE, XSTATUS_INVALID_PARAMS, "content streaming: Bad parameters")
#define LIVETOHORIZONTAL_ERR_XTV_NOT_ENTITLED       X_ERR_CREATE(LIVETOHORIZONTAL_MODULE,   XSTATUS_XTV_NOT_ENTITLED,"content streaming: xtv not entitled")


#define LIVETOHORIZONTAL_HANDLE_ILLEGAL         (0)



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_Init(void);
/*!<
  \Description: Initialize the content streaming module

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason );
/*!<
  \Description: Terminate the content streaming module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_DebugDisplay(void); 
/*!<
  \Description: Print content streaming module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the content streaming module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the content streaming module about a received message
  \Parameters:
      \- msg : received message
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_ResourceRetry ( PSC_RCM_JOB_HANDLE rcm_job_handle );
/*!<
  \Description: Notify content streaming module to resume the previously paused content streaming sesions
  \Parameters:
      \- msg : received message
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_GetInfo(
                _in_  XCONNECTION xconnection, 
                _in_  XCONN_EXT_INFO_TYPE xcon_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: Retrive information about source content type (TBR,EBR or PDL) and corresponding event reference
  \Parameters:
      \- xconnection    : xconnection whose source information to be retrieved
      \- xcon_type      : type of information required
      \- xconn_ext_info : buffer to store information retrieved
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#endif /* _LIVETOHORIZONTAL_H_ */

