/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  Debug output support functions.

  Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: xhdebug.c $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 6/14/05 11:15a $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <Windows.h>
#include "xtvtypes.h"
#include "xhdebug.h"
#include "xcom.h"
#include "harmonizer.h"
#include "harmutil.h"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#ifdef  USE_XDEBUG_LOG
	#define	_GROUP_ID_	    XDEBUG_G_HARM
	#define	_FILE_NAME_     "xh.c"
#endif

static unsigned long	XhDebugLevel;

#define DBG_NORM 1
#define DBG_WARN 2
#define DBG_ERR  3

static const char   	*PromptStrings[] = {"NDS XH ???  :: ",  	/* Undefined*/
										   	"NDS XH DBG  :: ",  	/* DBG_NORM	*/
										   	"NDS XH WRN !::!",	/* DBG_WARN	*/
										   	"NDS XH ERR !::!"}; 	/* DBG_ERR	*/

static const char   	*ModuleStrings[] = {"         :",		/* Undefined*/
											"Generic  :",		/* DBG_MOD_GEN */
											"FSTests  :",  		/* DBG_MOD_FS */
											"PlayRec  :",     	/* DBG_MOD_PLAYREC */
											"RaspTest :",  		/* DBG_MOD_RASP */
											"FileTrans:",  		/* DBG_MOD_FT */
											"XCOM     :",  		/* DBG_MOD_COMM */
											"DevMgr   :",  		/* DBG_MOD_PIPE */
											"RaspHigh :",		/* DBG_MOD_RH */
											"RaspChip :",		/* DBG_MOD_RCHIP */
											"Verifier :",		/* DBG_MOD_VER */
											"FS / MDI :"};		/* DBG_MOD_FS_MDI */




void  XTV_Harm_trace(const char *format,...)
{
	OutputDebugString((LPCTSTR) format);
}

/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

#ifndef USE_XDEBUG_LOG
/*===========================================================================*/
void XH_DebugInit(void)
{
/* XHDebug Initializations */
#ifdef XH_DBG_NORM
	XhDebugLevel = XDEBUG_LEVEL_LOW_REPORT;
	XHARMDBG(("NDS XH DBG  :: Debug level initialized to NORMAL.\n"));
	return;
#endif
#ifdef XH_DBG_WARN
	XhDebugLevel = XDEBUG_LEVEL_WARNING;
	XHARMDBG(("NDS XH DBG  :: Debug level initialized to WARNINGS.\n"));
	return;
#endif
#ifdef XH_DBG_ERR
	XhDebugLevel = XDEBUG_LEVEL_ERROR;
	XHARMDBG(("NDS XH DBG  :: Debug level initialized to ERRORS.\n"));
	return;
#endif
#ifdef XH_DBG_NONE
	XhDebugLevel = XDEBUG_LEVEL_NONE;
	XHARMDBG(("NDS XH DBG  :: Debug level initialized to NONE.\n"));
	return;
#endif

	XhDebugLevel = XDEBUG_LEVEL_LOW_REPORT;
	XHARMDBG(("NDS XH DBG  :: Debug level initialized to NORMAL.\n"));
	return;
}

/*===========================================================================*/
void XH_DebugSetLevel(XULONG level)
{
	switch(level){
		case XDEBUG_LEVEL_LOW_REPORT:
			XHARMDBG(("NDS XH DBG  :: Debug level set to NORMAL.\n"));
			break;
		case XDEBUG_LEVEL_WARNING:
			XHARMDBG(("NDS XH DBG  :: Debug level set to WARNINGS.\n"));
			break;
		case XDEBUG_LEVEL_ERROR:
			XHARMDBG(("NDS XH DBG  :: Debug level set to ERRORS.\n"));
			break;
		case XDEBUG_LEVEL_NONE:
			XHARMDBG(("NDS XH DBG  :: Debug level set to NONE.\n"));
			break;
		default:
            XHARMDBG(("NDS XH DBG  :: Default debug level set to DBG_NORM.\n"));
            level = XDEBUG_LEVEL_LOW_REPORT;
            break;
     }
	XhDebugLevel = level;

	return;
}

#endif

/*===========================================================================*/
void XH_Print(XBOOL toLogTool, XH_DBG_MODULE module,XULONG level, const char *format,...)
{
	va_list		argList;
	char		outStr 	[OUTPUT_STR_LEN];
	char   		printStr[OUTPUT_STR_LEN];
	XULONG          level_dbg, level1;
	long		type;

	type = 0x00000800;
	level1 = 0;
	level_dbg = level & 0x0F;

#ifndef USE_XDEBUG_LOG
 	if(level < XhDebugLevel)
	{
		return;
	}
#endif

    va_start(argList, format);
    vsprintf(outStr, format, argList);
    va_end 	(argList);

	switch(level_dbg)
	{
		case XDEBUG_LEVEL_MILESTONE:
		case XDEBUG_LEVEL_LOW_REPORT:
		case XDEBUG_LEVEL_HIGH_REPORT:
		case XDEBUG_LEVEL_ALL_OLD:
			type = 0x00000800;
			level1 = DBG_NORM;
			break;

		case XDEBUG_LEVEL_WARNING:
		case XDEBUG_LEVEL_CAUTION:
			type = 0x00000400;
			level1 = DBG_WARN;
			break;

		case XDEBUG_LEVEL_FATAL:
		case XDEBUG_LEVEL_ERROR:
			type = 0x00000000;
			level1 = DBG_ERR;
			break;
		}
	sprintf(printStr, "%s%s%s\n", PromptStrings[level1], ModuleStrings[module], outStr);

#ifndef USE_XDEBUG_LOG
	XHARMDBG((printStr));
#endif

	if(toLogTool)
	{
		SendMsg2PC(GENERIC_MSG_ID, (XULONG)strlen(printStr)+1, LOG_TOOL_MSG, type /*0x00000f00*/, (XUCHAR*)printStr);
	}
}

