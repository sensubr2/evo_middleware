/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtvser_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(STUB)
XDEBUG_DEFINE_FILE(__FILE__, STUB)

/* version string definitions */
#define STUB_VERSION "1.0.15"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* version string for WHAT.COM */
static char *STUB_VersionString = XTVSER_VERSION_STRING("DPE", STUB_VERSION);


int      RB_time_before_split;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void STUBS_Init(void)
{
	XDEBUG_DEFINE_FUNC(STUBS_Init)
	XSTATUS status;

	status = XDEBUG_REGISTER(STUB, XTRUE, NORMAL_DEBUG, STUB_VersionString, XDEBUG_UNIT_TEST_NONE);
	if (status != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "STUBS_Init: XDEBUG_REGISTER failed (status = %d)", status);
	}

	return;
}

