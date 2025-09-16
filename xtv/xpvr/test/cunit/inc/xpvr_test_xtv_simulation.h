/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
/*****************************************************************************\
  \Purpose: 
	Simulate the notification and receive message functions of XTV - but only 
	those needed for xpvr testing + special tracking functions needed for the
	testing
  
\*****************************************************************************/


/*  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef XPVT_TEST_CUNIT_H
#define XPVT_TEST_CUNIT_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief XTV simulator for XTV_Notify - tailored for xpvr testing needs. 
	@param[in]	event
	@param[in]	pEventData
	@return		XSTATUS
*/
PUBFUNC XSTATUS PVR_TESTS_XTV_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData);
/*===========================================================================*/

/*===========================================================================*/
/** @brief XTV simulator for XTV_ReceiveMessage - tailored for xpvr testing needs. 
			Includes a call to PVR_TESTS_SetInternalLiveInput which tracks the
			internal state of live for testing purposes
	@param[in]	msg
	@param[in]	b_used
	@return		XSTATUS
*/
PUBFUNC XSTATUS PVR_TESTS_XTV_ReceiveMessage (XMSG *msg, XBOOL *b_used);
/*===========================================================================*/


#endif
