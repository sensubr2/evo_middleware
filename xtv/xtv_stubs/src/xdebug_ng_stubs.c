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
#include "xdebug_ng.h"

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
#if defined(XDEBUG_LAB_COMPILE_LEVEL)
#undef XDEBUG_LEVEL_MSG_ENABLED
#undef XDEBUG_LEVEL_API_ENABLED
#undef XDEBUG_LEVEL_EVN_ENABLED
#if !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#endif
#elif defined(XDEBUG_FLD_COMPILE_LEVEL) && !defined(XDEBUG_LAB_COMPILE_LEVEL)
#undef XDEBUG_LEVEL_HIGH_REPORT_ENABLED
#undef XDEBUG_LEVEL_MSG_ENABLED
#undef XDEBUG_LEVEL_API_ENABLED
#undef XDEBUG_LEVEL_EVN_ENABLED
#if !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#endif
#else
#if	!defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#endif
#endif
#ifdef XDEBUG_CONFIG_COMPILE_LEVEL
#undef XDEBUG_LEVEL_FATAL_ENABLED
#undef XDEBUG_LEVEL_ERROR_ENABLED
#undef XDEBUG_LEVEL_WARNING_ENABLED
#undef XDEBUG_LEVEL_CAUTION_ENABLED
#undef XDEBUG_LEVEL_MILESTONE_ENABLED
#undef XDEBUG_LEVEL_LOW_REPORT_ENABLED
#undef XDEBUG_LEVEL_HIGH_REPORT_ENABLED
#undef XDEBUG_LEVEL_ALL_OLD_ENABLED
#undef XDEBUG_LEVEL_MSG_ENABLED
#undef XDEBUG_LEVEL_API_ENABLED
#undef XDEBUG_LEVEL_EVN_ENABLED
#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR1) || (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR2)
#elif (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_WARN1)
#elif  (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_WARN2)
#elif (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE1)
#elif (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE2) || (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE3)
#elif (XDEBUG_CONFIG_COMPILE_LEVEL != XDEBUG_LEVEL_NONE)
#error Unknown value for XDEBUG_CONFIG_COMPILE_LEVEL
#endif											 
#endif											 
#if defined(XDEBUG_LEVEL_FATAL_DISABLE)
#undef XDEBUG_LEVEL_FATAL_ENABLED
#elif defined(XDEBUG_LEVEL_FATAL_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_ERROR_DISABLE)
#undef XDEBUG_LEVEL_ERROR_ENABLED
#elif defined(XDEBUG_LEVEL_ERROR_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_WARNING_DISABLE)
#undef XDEBUG_LEVEL_WARNING_ENABLED
#elif defined(XDEBUG_LEVEL_WARNING_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_CAUTION_DISABLE)
#undef XDEBUG_LEVEL_CAUTION_ENABLED
#elif defined(XDEBUG_LEVEL_CAUTION_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_MILESTONE_DISABLE)
#undef XDEBUG_LEVEL_MILESTONE_ENABLED
#elif defined(XDEBUG_LEVEL_MILESTONE_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_LOW_REPORT_DISABLE)
#undef XDEBUG_LEVEL_LOW_REPORT_ENABLED
#elif defined(XDEBUG_LEVEL_LOW_REPORT_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_HIGH_REPORT_DISABLE)
#undef XDEBUG_LEVEL_HIGH_REPORT_ENABLED
#elif defined(XDEBUG_LEVEL_HIGH_REPORT_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_API_DISABLE)
#undef XDEBUG_LEVEL_API_ENABLED
#elif defined(XDEBUG_LEVEL_API_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_MESSAGE_DISABLE)
#undef XDEBUG_LEVEL_MESSAGE_ENABLED
#elif defined(XDEBUG_LEVEL_MESSAGE_ENABLE)
#endif
#if defined(XDEBUG_LEVEL_EVENT_DISABLE)
#undef XDEBUG_LEVEL_EVENT_ENABLED
#elif defined(XDEBUG_LEVEL_EVENT_ENABLE)
#endif
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
#else												 
#endif											 
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_ERROR_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_WARNING_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_CAUTION_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_MILESTONE_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_HIGH_REPORT_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_API_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_EVENT_ENABLED
#else
#endif
#ifdef XDEBUG_LEVEL_MSG_ENABLED
#else
#endif
#ifndef XDEBUG_MAX_MSG_LEN
#endif
#if defined(XDEBUG_CONFIG_STACK_CHECK) && ( defined(XTVSER_CONFIG_PLATFORM_HERMES) || defined(XTVSER_CONFIG_PLATFORM_PVR1) || \
		defined(XTVSER_CONFIG_PLATFORM_PVR2) || defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined(XTVSER_CONFIG_PLATFORM_SKYIT_PVR2))
#else
#undef XDEBUG_CONFIG_STACK_CHECK
#endif

/*===========================================================================*/
	PUBFUNC void XTVServicesMWReboot(void)
{
	XDEBUG_DEFINE_FUNC(XTVServicesMWReboot)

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
	PUBFUNC XSTATUS XDEBUG_RegisterComp(const char *comp_name, unsigned char *comp_id, XBOOL enabled, XULONG default_levels, const char *version_string, XDEBUG_UNIT_TEST unit_test_cb)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_RegisterComp)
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
	void            XDEBUG_Init(void)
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

/*===========================================================================*/
	XSTATUS         XDEBUG_Text_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT len, char *text)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Text_Msg)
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
	XSTATUS         XDEBUG_Binary_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT len, const void *data)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Binary_Msg)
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
	char           *XDEBUG_Get_Msg_Name(XUSHORT msg_type)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Get_Msg_Name)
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
	void            XDEBUG_Repeat_Event(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, char *event)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Repeat_Event)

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
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
#if defined(XTVSER_CONFIG_PLATFORM_PC) || defined(XTVSER_CONFIG_PLATFORM_STBS) || defined(XTVSER_CONFIG_PLATFORM_BCM7401) || defined(XTVSER_CONFIG_PROJECT_ASHI)
#elif defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
#elif defined(OTV_XDEBUG_SUPPORT)
#elif defined(XTVSER_CONFIG_PLATFORM_UEC1) || defined(XTVSER_CONFIG_PLATFORM_HUMAX_BCM)
#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)
#else
#endif
#else												 
#endif											 
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
#ifndef XDEBUG_CONFIG_ASSERT_CALL
#endif 
#else
#endif

/*===========================================================================*/
	XSTATUS         XDEBUG_Abort_With_Arg(XUCHAR do_abort, const char *text, char *fileName, int lineNum, const char *expression)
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
	XSTATUS         XDEBUG_SetAbortHook(XDEBUG_ABORT_HOOK_CALLBACK func)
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
	XSTATUS         XDEBUG_RegisterNativeHook(char *name, int event, XDEBUG_NATIVE_HOOK_CALLBACK func)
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
	XSTATUS         XDEBUG_NativeHook(int event, int dataLen, char *data)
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
	void            XDEBUG_Start(void)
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
	int             XDEBUG_StackChecking(XUCHAR group_id, char *file_name, int line_no)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_StackChecking)
	int ret;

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
	XSTATUS         XDEBUG_GetMaxMsgLen(XULONG * max_len)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_GetMaxMsgLen)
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
	extern void     XTVServicesMWDebugInit(void)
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
	XSTATUS         XDEBUG_SaveCurrentConfig(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_SaveCurrentConfig)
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
	XSTATUS         XDEBUG_LoadCurrentConfig(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_LoadCurrentConfig)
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
	PUBFUNC int     XDEBUG_FullVPrintf(unsigned char group_id, char *file_name, char *func_name, int line, unsigned long level_flags, const char *format, va_list args)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_FullVPrintf)
	int ret;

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
	XSTATUS         XDEBUG_PrintText(XUSHORT str_len, XULONG level_flags, char *string)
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
	XSTATUS         XDEBUG_Xtvfs_Msg(const char *format, va_list args)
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
	XSTATUS         XDEBUG_Mlc2_Msg(char *spec_prefix, const char *is_error, const char *format, va_list args)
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
	XSTATUS         XDEBUG_Mlc_Msg(int nLevel, const char *format, va_list args)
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
	XSTATUS         XDEBUG_Mdi_Msg(int nLevel, const char *format, va_list args)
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

/*===========================================================================*/
	XSTATUS         XDEBUG_Print_Text_ln(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level, const char *text)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Print_Text_ln)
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
	void            Xdebug_Disk_Status(const char *disk_name, XDEBUG_DISK_EVENT disk_status)
{
	XDEBUG_DEFINE_FUNC(Xdebug_Disk_Status)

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
#ifdef __cplusplus
#endif

                                                                
