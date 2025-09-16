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
#include "type2str.h"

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

#ifdef TYPE_TO_STRING_ON

/*===========================================================================*/
PUBFUNC char *TYPE2STR_XConnID( _in_ int value )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XConnID)
	char* ret;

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
PUBFUNC char *TYPE2STR_XBOOL( _in_ int value )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XBOOL)
	char* ret;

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
PUBFUNC char *TYPE2STR_XConnEventStatus( _in_ int value )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XConnEventStatus)
	char* ret;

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
PUBFUNC XSTATUS TYPE2STR_Xtime( _in_ XTIME time, _out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_Xtime)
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
PUBFUNC XSTATUS TYPE2STR_Xlocator(	_in_ const XLOCATOR *xlocator,
								  _out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_Xlocator)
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
PUBFUNC XSTATUS TYPE2STR_XlocatorEvent(	_in_ const XLOCATOR_EVENT *xlocatorEvent,
										_out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XlocatorEvent)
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
#ifndef XTVSER_CONFIG_PROJECT_MOR

/*===========================================================================*/
PUBFUNC XSTATUS TYPE2STR_XlocatorIpProgram(	_in_ const XLOCATOR_IP_PROGRAM *xlocatorIpProgram,
										_out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XlocatorIpProgram)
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
#endif

/*===========================================================================*/
PUBFUNC XSTATUS TYPE2STR_XtimeTime(XTIME time, XSTRING str)
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XtimeTime)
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
PUBFUNC XSTATUS TYPE2STR_XtimeDate (XTIME time, XSTRING str)
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XtimeDate)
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
PUBFUNC char *TYPE2STR_XStatus( _in_ const XSTATUS stat )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XStatus)
	char* ret;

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
#else 
#endif 

                                                                
