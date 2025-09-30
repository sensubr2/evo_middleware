/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Middleware API to XTV services - callback functions, etc.

  ===========================================================================
  VSS file:    $Workfile: XMWInit.h $    $Revision: 14 $
  VSS last change:    $Author: Dkharito $    $Date: 1/13/04 7:27p $    $Modtime: 1/13/04 7:20p $

\*****************************************************************************/

#ifndef _XMWINIT
#define _XMWINIT

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#if defined(XTVSER_CONFIG_MW_NDS_CORE)
#include "xtvser_common.h" 
#endif

#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__) /* OpenTv compilation */
#include "opentvx.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__) /* OpenTv compilation */

#define ONC_lib_number	11 /* OCode-Native bridge function table number */

#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************/
/* OpenTv functions */

#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__) /* OpenTv compilation */

/*===========================================================================*/
void XTVServicesMWRun(void);
/*!<
  \Description: XTVServices initialization and run - called by OpenTV during box init
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void XTVServicesMWInit(const secure_attb * app_attrib/* \XRPC IN */);
/*!<
  \Description: called by OpenTV whenever an application initializes
    NOTE: The correct name should be XTVServicesMWAppInit - but to avoid changes in OpenTv
	the name was not changed.
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void XTVServicesMWAppExit(const secure_attb * app_attrib/* \XRPC IN */);
/*!<
  \Description: called by OpenTV whenever an application exits
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/


#ifndef _XTVSER_COMMON_H_
#define XMSG	optv_message /* define XMSG if compiling without XTV services */
#endif

/*===========================================================================*/
XSTATUS XTVServicesMWSendMsg (XMSG *msg/* \XRPC IN */);
/*!<
  \Description: send a message to XTV services
    NOTE: In OpenTv the XTV services messages are handled by some OpenTv task - so the message is sent
    to OpenTv task using OpenTv API
  \Parameters:
      \- msg :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
int XTVServicesMWHook(XMSG * msg/* \XRPC IN */);
/*!<
  \Description: called by OpenTV when a message is received for XTV services
  \Parameters:
      \- msg :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void XTVServicesCAHook(XMSG * msg/* \XRPC IN */);
/*!<
  \Description: called by OpenTV when a CA message is received for XTV services
  \Parameters:
      \- msg :
  \Returns:
\*===========================================================================*/
/*===========================================================================*/
void XINIT_SetEPGActive(XBOOL epg_state/* \XRPC IN */);
/*!<
  \Description: called by bridge (triggered by EPG) when EPG is started\stopped
  \Parameters: 
      \- msg : 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS XINIT_DebugDisplay(void);
/*!<
  \Description: XINIT display
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/
#ifndef _XTVSER_COMMON_H_
#undef XMSG /* undefine XMSG for further compilation */
#endif


/*****************************************************************************/
/* NDS core functions */

#elif defined(XTVSER_CONFIG_MW_NDS_CORE)

/*===========================================================================*/
XSTATUS XTVServicesMWSendMsg (XMSG *msg/* \XRPC IN */);
/*!<
  \Description: send a message to XTV services
    NOTE: In NDSCore the XTV services run in a task that is created by
    project-specific code - so the message is sent by the code that created the task
  \Parameters:
      \- msg :
  \Returns:
\*===========================================================================*/


#include "xinit_int.h" 
/*===========================================================================*/
XSTATUS XtvToXInitChangeContext (XTV_INIT_MSGS msg_id, XMESSAGE_INFO msg_info);
/*!<
  \Description: Switch the context from some XTV-component's context (that called xinit) to Xinit's task
  (XTV-services task). this will be done by sending a message to the XTV-services task.
    NOTE: In NDSCore the XTV services run in a task that is created by
    project-specific code - so the message is sent by the code that created the task
  \Parameters:
      \- msg_id : describes the event that should be handled after the context-switch.
	  \- msg_info: additional data on the event (to be sent with the message).
  \Returns:
\*===========================================================================*/

#endif /* XTVSER_CONFIG_MW_NDS_CORE */

#endif /*_XMWINIT*/
