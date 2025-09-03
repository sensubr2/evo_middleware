/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XDFG_Debug.c $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 7:57a $
 *
 * Module Description: This file was obtained from NDS.
 * 
 * Copyright (C) 2004  : NDS Ltd.
 *
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 *
 * ===========================================================================
 * Implementation details:
 *   Implementation of Debug functions.
 *
 * ===========================================================================
 *
 * File name:
 *	  XDFG_Debug.c
 *
 * 
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/server/XDFG_Debug.c $
 * 
 * M3_NDS_HDI4/2   6/16/09 7:57a agadre
 * CSP237016: Update server components to match version M.
 * 
 * M3_NDS_HDI4/1   2/10/09 11:42a agadre
 * CSP208604: Add SVP Harmonizer within our build system.
 * 
 * yonglu_97454_NDS_HDI4/3   12/18/07 9:46a yonglu
 * CSP142245: clean up compiling warnings
 * 
 * yonglu_97454_NDS_HDI4/2   11/16/07 1:28a yonglu
 * CSP142245:
 * 
 * yonglu_97454_NDS_HDI4/1   11/15/07 3:00p yonglu
 * CSP142245:
 *
 *
 ***************************************************************************/

/*****************************************************************************
 INCLUDE FILES
 *****************************************************************************/

#include "XDFG_Debug.h"

static void	   	*DFGFireUpSem;

/*****************************************************************************\
\FUNCTIONS
\*****************************************************************************/
extern XSTATUS DFG_debug_Init(XULONG msgSize);
extern XSTATUS DFG_SendMessage( XUCHAR *msg );


/*****************************************************************************\
\Implementation of PrintToDebug function
\*****************************************************************************/

/* 
Note: There are two ways to print the debug output.
if PRINT_DEBUG_TASK isn't defined in XDFG_Debug.h then 
debug output is done through the main task.
if PRINT_DEBUG_TASK is defined, debug output is done in a seperate task.
In the PC this is not critical, but in the STB it is, 
to verify that debug output doesn't effecr performance,
*/

XSTATUS PrintToDebug(char* str, int flag, char* lineBuffer)
{
	static char temp_buffer[MAX_DEBUG_LINE_SIZE + 7];

	/* If GetBuffer failed, we continue working but we don't want to write to NULL */
	if (!lineBuffer)
	{
		DFGCaDebugPrintLine("NDSQC.lineBuffer = NULL. Exiting...\n");
		return 1;
	}

	switch (flag)
	{
		case SIMPLE_PARAMETER: /* not last parameter */
			if ( (strlen(lineBuffer) + strlen(str)) >= MAX_DEBUG_LINE_SIZE - 3 ) /* if lineBuffer is full */
			{
				sprintf(temp_buffer, "NDSQC.%s", lineBuffer);
#ifdef PRINT_DEBUG_TASK
				DFG_SendMessage(temp_buffer);
#else
				DFGCaDebugPrintLine(temp_buffer);
#endif
				memset(lineBuffer,'\0',strlen(lineBuffer));
				sprintf(lineBuffer,"%s%c",str,';');
			}
			else /* lineBuffer isn't full ==> append new string & sign character */
			{
				sprintf(temp_buffer,"%s%s%c",lineBuffer,str,';');
				sprintf(lineBuffer,"%s",temp_buffer);
			}
			break;

		case MODULE_NAME: /* module name */
			/* lineBuffer is empty at this stage ==> append new string & sign character */
			sprintf(temp_buffer,"%s%s%c",lineBuffer,str,']');
			sprintf(lineBuffer,"%s",temp_buffer);
			break;

		case FUNCTION_NAME: /* function name */
			/* lineBuffer can't be full at this stage ==> append new string & sign character */
			sprintf(temp_buffer,"%s%s%c",lineBuffer,str,':');
			sprintf(lineBuffer,"%s",temp_buffer);
			break;

		case FUNCTION_NAME_WITHOUT_PARAMS_AND_RETURN_VAL: /* function name when function has no paramaters and return value */
			/* lineBuffer can't be full at this stage ==> append new string & sign character and flush */
			sprintf(lineBuffer,"%s%s%c",lineBuffer,str,'.');
			sprintf(temp_buffer, "NDSQC.%s\n", lineBuffer); /* flush lineBuffer */
#ifdef PRINT_DEBUG_TASK
			DFG_SendMessage(temp_buffer);
#else
			DFGCaDebugPrintLine(temp_buffer);
#endif
			memset(lineBuffer,'\0',strlen(lineBuffer)); /* clean lineBuffer */
			break;


		case LAST_PARAM_WITHOUT_RETURN_VAL: /* last parameter + function doesn't have a return value */
			/* identical to next case besides the sign added to the end of the output */

		case LAST_PARAM_WITH_RETURN_VAL: /* last parameter + function has a return value */
			if ( (strlen(lineBuffer) + strlen(str)) >= MAX_DEBUG_LINE_SIZE - 3 ) /* if lineBuffer is full */
			{ /* flush lineBuffer and prepare clean lineBuffer with new string & sign character */
				sprintf(temp_buffer, "NDSQC.%s\n", lineBuffer);
#ifdef PRINT_DEBUG_TASK
				DFG_SendMessage(temp_buffer);
#else
				DFGCaDebugPrintLine(temp_buffer);
#endif
				memset(lineBuffer,'\0',strlen(lineBuffer));
				if (flag == LAST_PARAM_WITHOUT_RETURN_VAL)
					sprintf(lineBuffer,"%s%c",str,'.'); /* add new string & sign character to lineBuffer */
				if (flag == LAST_PARAM_WITH_RETURN_VAL)
					sprintf(lineBuffer,"%s%c",str,'~'); /* add new string & sign character to lineBuffer */
			}
			else /* lineBuffer isn't full ==> append new string & sign character to lineBuffer */
			{
				if (flag == LAST_PARAM_WITHOUT_RETURN_VAL)
				{
					sprintf(temp_buffer,"%s%s%c",lineBuffer,str,'.'); /* add new string & sign character to lineBuffer */
					sprintf(lineBuffer,"%s",temp_buffer);
				}
				if (flag == LAST_PARAM_WITH_RETURN_VAL)
				{
					sprintf(temp_buffer,"%s%s%c",lineBuffer,str,'~'); /* add new string & sign character to lineBuffer */
					sprintf(lineBuffer,"%s",temp_buffer);
				}
			}
			sprintf(temp_buffer, "NDSQC.%s\n", lineBuffer); /* flush lineBuffer */
/* flush lineBuffer */
#ifdef PRINT_DEBUG_TASK
			DFG_SendMessage(temp_buffer);
#else
			DFGCaDebugPrintLine(temp_buffer);
#endif
			memset(lineBuffer,'\0',strlen(lineBuffer)); /* clean lineBuffer */
			break;

		case EXIT_FUNCTION: /* return value */
			/* lineBuffer is empty at this stage ==> flush string & sign character */
			sprintf(lineBuffer,"%s",str); 
			sprintf(temp_buffer, "NDSQC.%s\n", lineBuffer); /* flush lineBuffer */
#ifdef PRINT_DEBUG_TASK
			DFG_SendMessage(temp_buffer);
#else
			DFGCaDebugPrintLine(temp_buffer);
#endif
			memset(lineBuffer,'\0',strlen(lineBuffer)); /* clean lineBuffer */
			break;

		default: 
			sprintf(temp_buffer, "NDSQC.%s\n", "If you reached this point something is terribly wrong. Exiting...");
			DFGCaDebugPrintLine(temp_buffer);
			return X_ERROR;
	}
	return XSTATUS_OK;
}


/*****************************************************************************\
\Implementation of DFG_init function
\*****************************************************************************/


XSTATUS DFG_init()
{
	XSTATUS status;

	X_NDS_OS_CreateSemaphore (&DFGFireUpSem, 0);

	status = DFG_debug_Init(MAX_DEBUG_LINE_SIZE);
	if(status != X_OK)
	{
        DFGDBG(("DFG_Init: DFG_Init failed!!!\n\r"));
		return X_ERROR;
	}
	
	if (initBufferArray())
		return X_ERROR;
	
	X_NDS_OS_ReleaseSemaphore(DFGFireUpSem);

	return XSTATUS_OK;

}


/*****************************************************************************\
\Implementation of initBufferArray function
\*****************************************************************************/

/*  this function is called from the icam3 software */
XSTATUS initBufferArray()
{
	int i;
	buffersCounter = 0;
	for (i = 0; i<MAX_NUM_OF_BUFFERS; i++)
	{
		buffersInUse[i] = 0;
		memset(lineBuffer[i],'\0',MAX_DEBUG_LINE_SIZE);
	}
	return XSTATUS_OK;
}


/*****************************************************************************\
\Implementation of getBuffer function
\*****************************************************************************/

XSTATUS getBuffer(char** lineBuf)
{
	int i;

	if (buffersCounter == MAX_NUM_OF_BUFFERS)
	{
		*lineBuf = NULL;
		return XSTATUS_ERROR;
	}
	else
	{
		for (i = 0; i<MAX_NUM_OF_BUFFERS; i++)
		{
			if (!buffersInUse[i])
			{
				buffersCounter ++;
				buffersInUse[i] = 1;
				*lineBuf = lineBuffer[i];
				break;
			}
		}
		if (i == MAX_NUM_OF_BUFFERS)
		{
			*lineBuf = NULL;
			return XSTATUS_ERROR;
		}
	}
	return XSTATUS_OK;
}


/*****************************************************************************\
\Implementation of freeBuffer function
\*****************************************************************************/

XSTATUS freeBuffer(char* buffer)
{
	static char temp_buffer[75];
	int i;
	for (i = 0; i<MAX_NUM_OF_BUFFERS; i++)
	{
		if (lineBuffer[i] == buffer)
		{
			memset(lineBuffer[i],'\0',MAX_DEBUG_LINE_SIZE);
			buffersInUse[i] = 0;
			buffersCounter --;
			return X_OK;
		}
	}
	if (i == MAX_NUM_OF_BUFFERS)
	{
		sprintf(temp_buffer, "NDSQC.%s\n", "freeBuffer: Error freeing buffer. Exiting...");
		DFGCaDebugPrintLine(temp_buffer);
		return XSTATUS_ERROR;
	}
	return X_OK;
}


/*****************************************************************************\
\Implementation of DFGCaDebugPrintLine function
\*****************************************************************************/

void DFGCaDebugPrintLine(char *text)
{
	CaDebugPrintLine(text);
}


/*****************************************************************************\
\Implementation of DFG_WaitFireUp function
\*****************************************************************************/

XSTATUS DFG_WaitFireUp(void)
{
    if(X_NDS_OS_RequestSemaphore(DFGFireUpSem) != NDS_OS_STATUS_OK)
	{
        DFGDBG(("XCOM_WaitFireUp: NDS_OS_RequestSemaphore failed!!!\n\r"));
		return X_ERROR;
	}
    if(X_NDS_OS_ReleaseSemaphore(DFGFireUpSem) != NDS_OS_STATUS_OK)
	{
        DFGDBG(("XCOM_WaitFireUp: NDS_OS_ReleaseSemaphore failed!!!\n\r"));
		return X_ERROR;
	}
    return X_OK;

}

/*****************************************************************************\
\Implementation of CaDebugPrintLine function
\*****************************************************************************/

void CaDebugPrintLine(char *text)
{
/*	char temp[MAX_DEBUG_LINE_SIZE+15];	*/
/*	static unsigned long QCcounter = 0; */
/*	sprintf(temp,"*%u %s",QCcounter++,text); */
/*	OutputDebugString((char *)temp); */
#ifndef __LINUX__
	OutputDebugString((char *)text);
	OutputDebugString("\n");
#else
	printf("%s\n",text);
#endif
}
