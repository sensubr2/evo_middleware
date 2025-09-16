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
#include "xdebug.h"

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

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#endif
#ifdef __cplusplus
#endif
#if defined(XDEBUG_LAB_COMPILE_LEVEL) && !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#undef XDEBUG_FLD_COMPILE_LEVEL
#elif defined(XDEBUG_FLD_COMPILE_LEVEL) && !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#elif !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#endif
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))	
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE2)	
#else
#endif
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)	
#else
#endif
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_WARN2)
#else
#endif
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_WARN1)
#else
#endif
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR1+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR2+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_WARN1+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_WARN2+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_TRACE1+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_TRACE2+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_TRACE3+1u))		
#else		
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR1+1u))		
#ifndef XDEBUG_CHECK1
#endif 
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR2+1u))		
#ifndef XDEBUG_CHECK2
#endif 
#endif 
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))		
#ifndef _XDEBUG_CHECK_GO
#endif 
#ifndef _XDEBUG_CHECK_RAISE
#endif 
#ifndef XERR_RECOVER
#endif 
#endif 

/*===========================================================================*/
XSTATUS XDEBUG_Shut(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Shut)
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
XSTATUS XDEBUG_PrintMsg_ln(const XDEBUG_MSG_INFO *msgInfo, int line_no, XULONG level, const char * format, ...)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_PrintMsg_ln)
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
XSTATUS XDEBUG_Print_Text_ln(const XDEBUG_MSG_INFO *msgInfo, int line_no, XULONG level, const char *text)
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
void Xdebug_Disk_Status(const char *disk_name, XDEBUG_DISK_EVENT disk_status)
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
                                                                
