/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "otvwapi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, GMS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
int OTVW_GetState(int file_id, OTVW_STATE *pstate)
{
	XDEBUG_DEFINE_FUNC(OTVW_GetState)
	
	XDEBUG_LOW_REPORT_0(0u, "Stub function, start. Return OTVW_STATE_WORKING");
	*pstate = OTVW_STATE_WORKING;
	return(0);
}

/*===========================================================================*/
unsigned long OTVW_GetOtvwInitDuration (int file_id)
{
	XDEBUG_DEFINE_FUNC(OTVW_GetOtvwInitDuration)

	XDEBUG_LOW_REPORT_0(0u, "Stub function, start. Return 10msec");
	return(10);	/* time in mSec */
}

/*===========================================================================*/
int OTVW_TryRecover (int file_id)
{
	XDEBUG_DEFINE_FUNC(OTVW_TryRecover)

	XDEBUG_LOW_REPORT_0(0u, "Stub function, start. Cannot Recover");
	return(-1);	
}

