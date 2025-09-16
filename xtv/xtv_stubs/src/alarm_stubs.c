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
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "alarm.h"

#include "alarm_mtu_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifndef min
#endif
#ifndef max
#endif

/*===========================================================================*/
PUBFUNC void ALARM_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}

/*===========================================================================*/
XSTATUS ALARM_Init(void)
{
	XDEBUG_DEFINE_FUNC(ALARM_Init)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS ALARM_Term(void)
{
	XDEBUG_DEFINE_FUNC(ALARM_Term)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS ALARM_SetABS(ALARM_ABS *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_SetABS)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = ALARM_MTU_STUB_SetABS(pTimer);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS ALARM_ClearABS(ALARM_ABS *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_ClearABS)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = ALARM_MTU_STUB_ClearABS(pTimer);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS ALARM_SetREL(ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_SetREL)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = ALARM_MTU_STUB_SetREL(pTimer);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS ALARM_ClearREL(ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_ClearREL)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = ALARM_MTU_STUB_ClearREL(pTimer);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS ALARM_ReceiveMessage(XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(ALARM_ReceiveMessage)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

                                                                
