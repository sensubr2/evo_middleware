/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:	PC printf implementation

  ===========================================================================
  VSS file:    $Workfile: printf10.c $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:42p $    $Modtime: 2/08/05 11:21a $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <windows.h>

/* project include files */
#include "xtvtypes.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
typedef void* V10[10];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
int print10(char* format, V10 parm)
/*!<
  \Description: N/A
  \Parameters: 
      \- format : N/A
      \- parm : N/A
  \Returns: N/A
\*---------------------------------------------------------------------------*/
{
		return printf ( 
				format, 
				parm[0], parm[1], parm[2], parm[3], parm[4], 
				parm[5], parm[6], parm[7], parm[8], parm[9] );

}

/*---------------------------------------------------------------------------*/
char* XDBG_gets(char* X)
/*!<
  \Description: N/A
  \Parameters: 
      \- X : N/A
  \Returns: N/A
\*---------------------------------------------------------------------------*/
{
	return gets(X);
}

#define LOG_TOOL_MESSAGE 25
int __stdcall SendMessageToCommunicationDLL(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data);
/*---------------------------------------------------------------------------*/
XSTATUS DSSRASP_PrintDebug	(char				   *printString)
/*!<
  \Description: print a string, for debug or error purposes.
			  : This function prints a string on the debug console, however 
			  : that has been defined in this particular environment.
			  : A Newline character is added when printing In the Visual Studio 
			  : environment, as the OutputDebugString function does not 
			  : automatically add one.  The function pauses briefly, after 
			  : printing, so that repeated calls do not overload the debugger, 
			  : causing messages not to be printed.

  \Parameters: 
      \- printString : string to be printed
  \Returns: X_OK if string printed, failure status if not
\*---------------------------------------------------------------------------*/
{

	/* OutputDebugString(printString); */
	/*printf(printString);*/
	SendMessageToCommunicationDLL(LOG_TOOL_MESSAGE,(XULONG)sizeof(printString) + 1,8,0,(XUCHAR *)printString);
	/* printf("I am in the right place!\n");
	   OutputDebugString("\n");        */ 
	printf("\n");
	Sleep(20);			/* 20 msec */

	return(X_OK);
}

