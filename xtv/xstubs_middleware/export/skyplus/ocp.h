/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:


  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
#ifndef _OCP_H_
#define _OCP_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "xtvtypes.h"
#include "xtvser_common.h"

typedef enum {
	E_OCP_DEBUG_COMPONENT_PVP = 0,
	E_OCP_DEBUG_COMPONENT_TREC,
	E_OCP_DEBUG_COMPONENT_ALL			
} OCP_DEBUG_COMPONENT_ENUM;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* \XRPC_OFF(nds_dd) */

/*===========================================================================*/
PUBFUNC XSTATUS OCP_Init (void);
/*!<
  \Description: Initialize all pipe management modules (PvP_wl, xplay_wl, xtrec_wl, XSI_wl).
  \Parameters: None
  \Returns:  XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OCP_Term (void);
/*!<
  \Description: Terminate retunes on all pipes.
  \Parameters: None
  \Returns:  XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OCP_DebugDisplay (_in_ OCP_DEBUG_COMPONENT_ENUM component_id);
/*!<
  \Description: API that dumps module info into the log.
  \Parameters: 
      \- component_id : The id of the OCP component.
  \Returns:  XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void OCP_MessageHandler(_in_ optv_message	*msg);
/*!<
  \Description: Send messages to the pipe management modules (pvp, trec, play, tsl).
  \Parameters:
      \- msg : The Message
  \Returns: None
\*===========================================================================*/

/* \XRPC_ON(nds_dd) */
/*===========================================================================*/
PUBFUNC void OCP_SendMessageToMaster(_in_ XMSG *msg/* \XRPC IN */);
/*!<
  \Description: Send a Message to the master control task.
  \Parameters: 
      \- msg : The Message
  \Returns: None
\*===========================================================================*/
/* \XRPC_OFF(nds_dd) */

/*===========================================================================*/
PUBFUNC XSTATUS OCP_IsSvlExist(_in_out_ XBOOL *is_exist);
/*!<
  \Description: Check whether there is SVL currently in the system.
  \Parameters: 
      \- is_exist : Whether there is SVL or not.
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/* \XRPC_ON(nds_dd) */

//---------------------------------------------------------------------------
// Class: OCP
// Method: GetVersionString
// Purpose: returns OCP_VERSION_STRING
// Arguments:
// Returns:
//---------------------------------------------------------------------------
const char* OCP_GetVersionString();

#ifdef __cplusplus
}
#endif

#endif  /* _OCP_H_ */







