/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

*/
/*****************************************************************************\
\Implementation details: 

Project:		XTV 
Module:		XTVFS
File:			DefaultMWDispatcher.c
Author:		Elad Dinur
Date:			1/11/2009

Description:	Implementation of a default dispatcher, to emulated the dispatcher behaviour
		in xinit
\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvser_common.h"
#include "general_mw_stubs.h"
#ifdef NWNP_XUTILS_COMPONENT_COMPILES
#include "xutils.h"
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/*****************************************************************************\
\Function Implementation
\*****************************************************************************/
/** 
	NOTICE: The header file which holds the declaration of this function, is general_mw_stubs.h
*/
XBOOL DefaultEmulationDispatcher(XMSG *msg)
{
  XSTATUS status; 
  XBOOL dummyIsHandled ; 
  XBOOL isHandled = XFALSE; 

#ifdef NWNP_XUTILS_COMPONENT_COMPILES
  if ((msg->type >= XNOTIFY_TYPE_XUTILS_RANGE_START) &&
      (msg->type <= XNOTIFY_TYPE_XUTILS_RANGE_END )){
    status = XUTIL_ReceiveMessage(msg, &dummyIsHandled); 
    if ((X_OK == status) && (XTRUE == dummyIsHandled )) {
      isHandled = XTRUE ; 
    }
  }
#endif

  return isHandled; 
}



