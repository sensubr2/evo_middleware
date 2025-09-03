/********
*********************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include "CDL_Debug.h"


/* Debug Levels prompts */
static const char  *PromptStrings[] =  {"CDL DBG  :: ",  /* DBG_NORM	*/
									   	"CDL WRN !::!",	 /* DBG_WARN	*/
									   	"CDL ERR !::!"}; /* DBG_ERR	*/








/* debug */
int CDL_TRACE(eDebugLevel level,const char *format,...)
{
	va_list		argList;
	char		outStr 	[MAX_CDL_TRACE_STR_LEN];
	char   		printStr[MAX_CDL_TRACE_STR_LEN];

	
	va_start(argList, format);
    vsprintf(outStr, format, argList);
    va_end 	(argList);

	sprintf(printStr, "%s%s\n", PromptStrings[level],outStr);
	printf(printStr);

	return /*printf(printStr)*/0;
}




/*EOF*/

