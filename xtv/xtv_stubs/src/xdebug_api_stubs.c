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
#include "xdebug_api.h"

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

#ifdef __cplusplus
#endif
#ifdef XDEBUG_LAB_COMPILE_LEVEL
#ifndef XDEBUG_FLD_COMPILE_LEVEL
#endif
#endif
#ifndef XDEBUG_CONFIG_COMPILE_LEVEL
#if defined(XDEBUG_LAB_COMPILE_LEVEL)
#elif defined(XDEBUG_FLD_COMPILE_LEVEL)
#else
#endif
#endif 
#ifdef XDEBUG_FLD_COMPILE_LEVEL
#if defined(XDEBUG_CONFIG_STACK_CHECK) && ( defined(XTVSER_CONFIG_PLATFORM_HERMES) || defined(XTVSER_CONFIG_PLATFORM_PVR1) || \
	defined(XTVSER_CONFIG_PLATFORM_PVR2) || defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined(XTVSER_CONFIG_PLATFORM_SKYIT_PVR2))
#ifdef _FILE_NAME_
#else
#endif
#else
	#undef XDEBUG_CONFIG_STACK_CHECK
#endif

/*===========================================================================*/
void XDEBUG_Init(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Init)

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

	return;
}
#if defined(XTVSER_CONFIG_PLATFORM_PC) || defined(XTVSER_CONFIG_PLATFORM_STBS) || defined(XTVSER_CONFIG_PLATFORM_BCM7401) || defined(XTVSER_CONFIG_PROJECT_ASHI)
#elif defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
#elif defined(OTV_XDEBUG_SUPPORT)
#elif defined(XTVSER_CONFIG_PLATFORM_UEC1) || defined(XTVSER_CONFIG_PLATFORM_HUMAX_BCM)
#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)
#else
#endif
#else
#endif
#ifdef XDEBUG_LAB_COMPILE_LEVEL
#else
#endif
#ifdef XDEBUG_FLD_COMPILE_LEVEL
#if defined(_FILE_NAME_) && defined(_GROUP_ID_) 
#undef XDEBUG_CHECK1
#undef XDEBUG_CHECK2
#undef _XDEBUG_CHECK_GO
#undef _XDEBUG_CHECK_RAISE
#undef XERR_RECOVER
#endif
#if !defined(XDEBUG_CHECK1)  
#endif
#else
#endif

/*===========================================================================*/
XSTATUS XDEBUG_Format_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, const char *format, ...)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Format_Msg)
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
XSTATUS XDEBUG_Abort_With_Arg(XUCHAR do_abort, const char * text, char *fileName, int lineNum,const char * expression)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Abort_With_Arg)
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
XSTATUS XDEBUG_SetAbortHook(XDEBUG_ABORT_HOOK_CALLBACK func)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_SetAbortHook)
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
XSTATUS XDEBUG_RegisterNativeHook(char * name, int event, XDEBUG_NATIVE_HOOK_CALLBACK func)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_RegisterNativeHook)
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
XSTATUS XDEBUG_NativeHook(int event, int dataLen, char *data)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_NativeHook)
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
void XDEBUG_Start(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Start)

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

	return;
}

/*===========================================================================*/
extern void XTVServicesMWDebugInit(void)
{
	XDEBUG_DEFINE_FUNC(XTVServicesMWDebugInit)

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

	return;
}

/*===========================================================================*/
XSTATUS XDEBUG_PrintText(XUSHORT str_len, XULONG level_flags, char *string)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_PrintText)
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
XSTATUS XDEBUG_Xtvfs_Msg(const char *format, va_list args)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Xtvfs_Msg)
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
XSTATUS XDEBUG_Mlc2_Msg(char *spec_prefix, const char *is_error, const char *format, va_list args)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Mlc2_Msg)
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
XSTATUS XDEBUG_Mlc_Msg(int nLevel, const char *format, va_list args)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Mlc_Msg)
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
XSTATUS XDEBUG_Ver_Msg(const char *format,...)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Ver_Msg)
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
XSTATUS XDEBUG_Mdi_Msg(int nLevel, const char *format, va_list args)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Mdi_Msg)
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
#ifndef XDEBUG_MAX_MSG_LEN
#endif
#ifdef __cplusplus
#endif

                                                                
