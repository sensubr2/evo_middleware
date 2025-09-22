/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Implementation details: RASP simulation for DSS. Utility module.
						 : Contains: a - debug functions
  ===========================================================================
  VSS file:    $Workfile: RASPUtil.c $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:42p $    $Modtime: 2/08/05 11:21a $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* project include files */
#include "xtvtypes.h"
#include "RASPUtil.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifdef DEBUG_PRINTF
static int debug_on = 1;
#else
static int debug_on = 0;
#endif

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static RASP_MESSAGE_LEVEL		moduleDebug = RASP_NONE;

/*
  This value specifies the minimum level of messages to be printed by the DSS RASP
  Simulation.  Until it is set by MetaUtlPrintfSetLevel below, no messages will be
  printed.
 */
static RASP_MESSAGE_LEVEL		RaspMessageLevel = RASP_NONE;

/*
  We define a introduction for each level of message.  Note that the offset of
  each string in this array *must* match the corresponding element in the
  MESSAGE_LEVEL enum!
 */
static const char   *introStrings[] = {"RASP_Sim ???  ",  /* undefined			*/
									   "RASP_Sim :     ", /* DSS_RASP_ALL	*/
									   "RASP_Sim DBG: ",  /* DSS_RASP_DEBUG	*/
									   "RASP_Sim ERR: ",  /* DSS_RASP_ERROR	*/
									   "RASP_Sim : "};    /* DSS_RASP_REQUIRED	*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
typedef void* V10[10];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int print10(char* format, V10 parm);
XSTATUS DSSRASP_PrintDebug	(char				   *printString);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XSTATUS RASP_UtlPrintf	(RASP_MESSAGE_LEVEL		messageLevel,
						 const char			   *formatString, ...)
/*!<
  \Description: print a formatted message on the debug console
			  : This function formats and prints a message on the debug console.  
			  : The message is preceded by an introductory string, for easier 
			  : identification.
			  : The function takes a parameter indicating its severity level.  
			  : The message is *not* printed unless DSSRaspMessageLevel indicates 
			  : that messages of that level should be printed.  Because this is 
			  : a run-time parameter, messages at a given level can be enabled 
			  : or disabled at run time. 
  \Parameters: 
      \- messageLevel : severity level of the message
      \- formatString : standard C formatting string
      \- ...		  : arguments to be formatted
  \Returns: X_OK if successful, failure status otherwise
\*---------------------------------------------------------------------------*/
{
	char					printBuffer[200];
	va_list					list;
	const char			   *introString;

	RaspMessageLevel = 0;
		
	/*
	  Don't print this message if messages at this level aren't being printed.
	 */
	if (messageLevel < RaspMessageLevel)
	{
		return(X_OK);
	}

	/*
	  Select the appropriate introductory string.
	 */
	if (messageLevel < RASP_NONE)
	{
		introString = introStrings[messageLevel];
	}
	else
	{
		introString = introStrings[0];
	}

	strcpy(printBuffer, introString);
	va_start(list, formatString);
	if (vsprintf((printBuffer + strlen(introString)), formatString, list) < 0)
	{
		return(X_ERROR);
	}

	return(DSSRASP_PrintDebug(printBuffer));
}


