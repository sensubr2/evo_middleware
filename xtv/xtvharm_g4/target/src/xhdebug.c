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
  VSS last change:    $Author: Dmalki $    $Date: 01/01/09 16:43a $    $Modtime: 6/14/05 11:15a $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xhdebug.h"
#include "xcom.h"
#include "harmonizer.h"
#include "harmutil.h"
#ifdef HARM_CONFIG_HASH_FRAMES
#include "framehash.h"
#endif

XDEBUG_DEFINE_FILE(__FILE__, LLT);

#define XDEBUG_UART_MSG_FLAG           (0x40000000uL) /* If this flag is set in msg_flag, it will be written also to UART (it is important in case D2D is used) */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#ifdef  USE_XDEBUG_LOG
	#define	_GROUP_ID_	    XDEBUG_G_HARM
	#define	_FILE_NAME_     "xh.c"
#endif

static unsigned long	XhDebugLevel;
#ifdef HARM_CONFIG_HASH_FRAMES
unsigned int xhdebug_hash_frames = 0;
#endif
static const char   	*PromptStrings[] = {"NDS XH FATAL !::!",   
										   	"NDS XH ERR   !::!",   
										   	"NDS XH WARN  !::!",   
										   	"NDS XH CAUTION !::!",   
										   	"NDS XH MILEST ::",
											"NDS XH L_REP  ::",
											"NDS XH H_REP  ::",
											"NDS XH ALL_OLD ::"};
 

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


/* This must match the order of the definitions in the XHARM_DBG_COMP enum (xhdebug.h) */
static const char         *Comp_Name[]={"HARM", "XFS", "MDI", "COR", "PSC", "ALL", "Unknown"};


/*****************************************************************************\
  \Public Function prototypes
\*****************************************************************************/

XUCHAR*  XH_GetNameByCompID(XHARM_DBG_COMP XharmcompId);

XSTATUS  XH_GetXDebugCompID(XHARM_DBG_COMP XharmcompId, XULONG* XdebugcompId);


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
void XH_DebugInit(void)
{ 
 XDEBUG_DEFINE_FUNC(XH_DebugInit);
/* XHDebug Initializations */
#ifdef XH_DBG_NORM
	XhDebugLevel = XDEBUG_LEVEL_LOW_REPORT;
	XDEBUG_MILESTONE_0(0u,"NDS XH DBG  :: Debug level initialized to NORMAL");
	return;
#endif
#ifdef XH_DBG_WARN
	XhDebugLevel = XDEBUG_LEVEL_WARNING;
	XDEBUG_MILESTONE_0(0u,"NDS XH DBG  :: Debug level initialized to WARNINGS");
	return;
#endif
#ifdef XH_DBG_ERR
	XhDebugLevel = XDEBUG_LEVEL_ERROR;
	XDEBUG_MILESTONE_0(0u,"NDS XH DBG  :: Debug level initialized to ERRORS");
	return;
#endif
#ifdef XH_DBG_NONE
	XhDebugLevel = XDEBUG_LEVEL_NONE;
	XDEBUG_MILESTONE_0(0u,"NDS XH DBG  :: Debug level initialized to NONE");
	return;
#endif

	XhDebugLevel = XDEBUG_LEVEL_LOW_REPORT;
	XDEBUG_MILESTONE_0(0u,"NDS XH DBG  :: Debug level initialized to NORMAL");
	return;
}

/*===========================================================================*/
XUCHAR*  XH_GetNameByCompID(XHARM_DBG_COMP XharmcompId)
{
	if(XharmcompId <= XHARM_DBG_ALL)
		return ((XUCHAR*)Comp_Name[XharmcompId]);

	return ((XUCHAR*)Comp_Name[XHARM_DBG_ALL + 1]);
}

/*===========================================================================*/
XSTATUS  XH_GetXDebugCompID(XHARM_DBG_COMP XharmcompId, XULONG* XdebugcompId)
{
	XSTATUS stat = XSTATUS_OK;

#ifdef USE_XDEBUG_LOG

	switch(XharmcompId)
	{
		case XHARM_DBG_HARM:
			stat = RUNTIME_GetCompId(Comp_Name[XharmcompId], XdebugcompId);
			break;
		case XHARM_DBG_XFS:
			stat = RUNTIME_GetCompId(Comp_Name[XharmcompId],  XdebugcompId);
			break;
		case XHARM_DBG_MDI:
			stat = RUNTIME_GetCompId(Comp_Name[XharmcompId],  XdebugcompId);
			break;
		case XHARM_DBG_COR:
			stat = RUNTIME_GetCompId(Comp_Name[XharmcompId],  XdebugcompId);
			break;
		case XHARM_DBG_PSC:
			stat = RUNTIME_GetCompId(Comp_Name[XharmcompId],  XdebugcompId);
			break;
		default:
			stat = XSTATUS_ERROR;
			break;
	}

#endif
	return stat;
}


/*===========================================================================*/
void XH_DebugSetLevel(XULONG comp, XULONG level)
{ 
    #ifdef USE_XDEBUG_LOG
    XDEBUG_DEFINE_FUNC(XH_DebugSetLevel);
	XUCHAR   comp_id;
	XSTATUS  stat = XSTATUS_OK; 
	XBOOL    set_all = XFALSE;

	if(comp == XHARM_DBG_ALL)
	{
		/* Start from the first component */
		comp    = (XHARM_DBG_COMP)0;
		set_all = XTRUE;
	}

	do{

		stat = XH_GetXDebugCompID(comp, &comp_id);

		if(stat != XSTATUS_OK){
			XDEBUG_ERROR_1(0u," Call to XH_GetXDebugCompID(comp = %d) Failed!", comp);
			break;
		}

		switch(level){
			case XDEBUG_LEVEL_MILESTONE:
			case XDEBUG_LEVEL_LOW_REPORT:
			case XDEBUG_LEVEL_HIGH_REPORT:
				stat = RUNTIME_SetCompLevels(comp_id,  XDEBUG_BIT_ID( XDEBUG_LEVEL_FATAL)    | XDEBUG_BIT_ID( XDEBUG_LEVEL_ERROR)   |
													   XDEBUG_BIT_ID( XDEBUG_LEVEL_WARNING)  | XDEBUG_BIT_ID( XDEBUG_LEVEL_CAUTION) |
													   XDEBUG_BIT_ID( XDEBUG_LEVEL_MILESTONE)| XDEBUG_BIT_ID( XDEBUG_LEVEL_LOW_REPORT) |
													   XDEBUG_BIT_ID( XDEBUG_LEVEL_HIGH_REPORT) | XDEBUG_BIT_ID( XDEBUG_LEVEL_ALL_OLD));
				XDEBUG_MILESTONE_1(0u,"Debug comp='%s', set level to NORMAL", XH_GetNameByCompID(comp));
				break;

			case XDEBUG_LEVEL_CAUTION:
				stat = RUNTIME_SetCompLevels(comp_id, XDEBUG_BIT_ID( XDEBUG_LEVEL_FATAL)  | XDEBUG_BIT_ID( XDEBUG_LEVEL_ERROR)   |
													  XDEBUG_BIT_ID( XDEBUG_LEVEL_WARNING)| XDEBUG_BIT_ID( XDEBUG_LEVEL_CAUTION));
				XDEBUG_MILESTONE_1(0u,"Debug comp='%s', set level to CAUTIONS", XH_GetNameByCompID(comp));
				break;

			case XDEBUG_LEVEL_WARNING:
				stat = RUNTIME_SetCompLevels(comp_id, XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL) | XDEBUG_BIT_ID( XDEBUG_LEVEL_ERROR) | XDEBUG_BIT_ID( XDEBUG_LEVEL_WARNING));
				XDEBUG_MILESTONE_1(0u,"Debug comp='%s', set level to WARNINGS", XH_GetNameByCompID(comp));
				break;

			case XDEBUG_LEVEL_ERROR:
				stat = RUNTIME_SetCompLevels(comp_id,  XDEBUG_BIT_ID( XDEBUG_LEVEL_FATAL)| XDEBUG_BIT_ID( XDEBUG_LEVEL_ERROR));

				XDEBUG_MILESTONE_1(0u,"Debug comp='%s', set level to ERRORS", XH_GetNameByCompID(comp));
				break;

			case XDEBUG_LEVEL_FATAL:
				stat = RUNTIME_SetCompLevels(comp_id,  XDEBUG_BIT_ID( XDEBUG_LEVEL_FATAL));
				XDEBUG_MILESTONE_1(0u,"Debug comp='%s', set level to NONE", XH_GetNameByCompID(comp));
				break;

			default:
				stat = RUNTIME_SetCompLevels(comp_id,  XDEBUG_BIT_ID( XDEBUG_LEVEL_FATAL)    | XDEBUG_BIT_ID( XDEBUG_LEVEL_ERROR)   |
													   XDEBUG_BIT_ID( XDEBUG_LEVEL_WARNING)  | XDEBUG_BIT_ID( XDEBUG_LEVEL_CAUTION) |
													   XDEBUG_BIT_ID( XDEBUG_LEVEL_MILESTONE)| XDEBUG_BIT_ID( XDEBUG_LEVEL_LOW_REPORT) |
													   XDEBUG_BIT_ID( XDEBUG_LEVEL_HIGH_REPORT) | XDEBUG_BIT_ID( XDEBUG_LEVEL_ALL_OLD));

				XDEBUG_MILESTONE_1(0u,"Debug comp='%s', default debug level - set to NORMAL", XH_GetNameByCompID(comp));
				level = XDEBUG_LEVEL_LOW_REPORT;
				break;
		 }

		if(comp == XHARM_DBG_HARM){
			XhDebugLevel = level;
		}
		if(set_all == XFALSE){
			break;
		}

		comp++;
	
	}while((stat == X_OK) && (comp != XHARM_DBG_ALL));
 
	return;

#endif
}

void XH_DebugSpecialAction(XULONG add1, XULONG add2)
{
	switch (add2)
	{
		case 0:
#ifdef HARM_CONFIG_HASH_FRAMES 
        XDEBUG_DEFINE_FUNC(XH_DebugSpecialAction);
		
		xhdebug_hash_frames += 1; /*toggle onoff*/ /*TODO enum incremental? none, all, freeze only..*/
		xhdebug_hash_frames %= HASHING_MODE_FULL;
/*		if (!xhdebug_hash_frames){
			FH_enableFH(HASHING_MODE_NONE, NULL, (void *)&DATA_SIM_SendMsgFromFrameHash); //frame_report_CB = NULL;
		}
		else*/  {
			FH_enableFH(xhdebug_hash_frames, NULL, (void *)&DATA_SIM_SendMsgFromFrameHash); //frame_report_CB = &frame_report;
		}
		//XH_Print(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Toggling hash calc: %d", xhdebug_hash_frames);
		XDEBUG_MILESTONE_2(0u,"Toggling hash calc %d : %s", 
				xhdebug_hash_frames, getHashingModeName((HASHING_MODE)xhdebug_hash_frames));
#endif		
			break;
		default:
#ifdef XTVSER_FEATURE_XADS
#ifdef DSS_PLATFORM		
			PLE_changeMode(add2-1);
#endif
#endif
			break;
	}
	return;
}

/*===========================================================================*/
void XH_Print(XBOOL toLogTool, XH_DBG_MODULE module,XULONG level, const char *format,...)
{
	XDEBUG_DEFINE_FUNC(XH_Print);
	va_list     argList;
	char        outStr 	[OUTPUT_STR_LEN];
	char        printStr[OUTPUT_STR_LEN];
	XULONG      level_dbg;
	long        type;
	
	level &= ~XDEBUG_UART_MSG_FLAG;
	
	type = 0x00000800;
	level_dbg = level & 0x0F;

 	if(level > XhDebugLevel)
	{
		return;
	}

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
			break;

		case XDEBUG_LEVEL_WARNING:
		case XDEBUG_LEVEL_CAUTION:
			type = 0x00000400;
			break;

		case XDEBUG_LEVEL_FATAL:
		case XDEBUG_LEVEL_ERROR:
			type = 0x00000000;
			break;
	}

	if(level <= XDEBUG_LEVEL_ALL_OLD)
	{
		sprintf(printStr, "%s%s%s\n", PromptStrings[level], ModuleStrings[module], outStr);
	}

#ifndef USE_XDEBUG_LOG
	XDEBUG_MILESTONE_1(0u,"%s",printStr);
#endif	
	#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
	if(toLogTool)
	{
		SendMsg2PC(GENERIC_MSG_ID, (XULONG)strlen(printStr)+1, LOG_TOOL_MSG, type /*0x00000f00*/, (XUCHAR*)printStr);
	}
#else /* HARMONIZER_CONFIG_NO_COMMUNICATION */
	(void) toLogTool; /* Remove warning */
#endif /* HARMONIZER_CONFIG_NO_COMMUNICATION */

}

