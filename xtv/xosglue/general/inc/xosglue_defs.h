/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XOSGLUE common definitions.


\*****************************************************************************/

#ifndef _XOSGLUE_DEFS_H_
#define _XOSGLUE_DEFS_H_

#include	"xdebug_ng.h"
/*
Please add a definition in one place in your component of the form XDEBUG_DEFINE_VAR(COMP)
Please add a definition to each file of the form XDEBUG_DEFINE_FILE("foo.c", COMP)
Please add a call the registeration macro: XDEBUG_REGISTER(COMP,<enabled>,XDEBUG_LEVEL,<VersionString>,<UnitTestFunc>);
Please make sure that all functions that used to use the xdebug_api.h functions have XDEBUG_DEFINE_FUNC
Enjoy!
*/

int g_xdebug_register_status;
#define XOSGLUE_XDEBUG_REGISTER(_stat, _ams_version_str) \
	do{g_xdebug_register_status=XDEBUG_REGISTER(XOSGLUE_COMP,XTRUE,NORMAL_DEBUG,_ams_version_str,XDEBUG_UNIT_TEST_NONE); \
	  _stat = (int)XSTATUS_OK;if(g_xdebug_register_status!=XSTATUS_OK){\
	  XDEBUG_ERROR_1(0u,"XDEBUG_REGISTER was failed, return status %d",g_xdebug_register_status);}} while(0)
 /* XSTATUS_ERROR or XSTATUS_IN_USE or XSTATUS_NOT_AVAILABLE */

/* Max semaphores */
#define X_NDS_MAX_SEM  100

#define XOSGLUE_CHECK_QUEUE 1

typedef enum _INIT_STEP
{
	E_XOSGLUE_NOT_INIT,
	E_XOSGLUE_INIT_STEP_1,
	E_XOSGLUE_INIT_STEP_2,
	E_XOSGLUE_FULL_INIT
} XOSGLUE_INIT_STEP;

static void*				g_sem_handle = NULL;
static XOSGLUE_INIT_STEP	g_init = E_XOSGLUE_NOT_INIT;

#endif /*_XOSGLUE_DEFS_H_*/

