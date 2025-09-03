/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XDFG_Debug.h $
 * $brcm_Revision: M3_NDS_HDI4/1 $
 * $brcm_Date: 2/10/09 11:44a $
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
 *   Declaration of Debug functions.
 *
 * ===========================================================================
 *
 * File name:
 *	  XDFG_Debug.h
 * 
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/server/XDFG_Debug.h $
 * 
 * M3_NDS_HDI4/1   2/10/09 11:44a agadre
 * CSP208604: Add SVP Harmonizer within our build system.
 * 
 * yonglu_97454_NDS_HDI4/1   11/15/07 3:00p yonglu
 * CSP142245:
 *
 *
 ***************************************************************************/

/*****************************************************************************\
\INCLUDE FILES
\*****************************************************************************/

#if 0  /* uCOS porting */
#ifndef __LINUX__
#include <windows.h>
#endif
#endif
#include <string.h>
#include <stdio.h>
#include "XtvTypes.h"
#include "xporting.h"


/*****************************************************************************\
\GLOBAL DEFINITIONS AND VARIABLES
\*****************************************************************************/


#define MAX_DEBUG_PARAM_SIZE	4096 /* used for each parameter */
#define MAX_DEBUG_LINE_SIZE		4096 /* used for a line of parameters */
#define MAX_NUM_OF_BUFFERS		25 /* indicates max number of buffers that can be used at once */
#define DFG_TASK_STACK_SIZE		0x1800
#define	DFG_TASK_QUEUE_SIZE		0x40U

#define SIMPLE_PARAMETER							0
#define MODULE_NAME									1
#define FUNCTION_NAME								2
#define FUNCTION_NAME_WITHOUT_PARAMS_AND_RETURN_VAL	3
#define LAST_PARAM_WITHOUT_RETURN_VAL				4
#define LAST_PARAM_WITH_RETURN_VAL					5
#define EXIT_FUNCTION								6
#define FREE_BUFFER									7

/* #define PRINT_DEBUG_TASK */

char lineBuffer[MAX_NUM_OF_BUFFERS][MAX_DEBUG_LINE_SIZE]; /* array of buffers */
int buffersInUse[MAX_NUM_OF_BUFFERS]; /* indicates which buffers are currently in use */
int buffersCounter; /* indicates how many buffers are currently in use */
#ifdef __LINUX__
#define DFGDBG(x) printf x
#else
#define DFGDBG(x) printf##x
#endif
/*****************************************************************************\
\FUNCTIONS
\*****************************************************************************/


/*===========================================================================*/
XSTATUS PrintToDebug(
	char* str,
	int flag,
	char* lineBuffer
);
/*
\Description: Adds str to lineBuffer in proper format depending on flag 
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/


/*===========================================================================*/
XSTATUS DFG_init(
	void
);
/*
\Description: Initialized the DFG print task and calls function to initialize
			  array of buffers. 
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/


/*===========================================================================*/
XSTATUS initBufferArray(
	void
);
/*
\Description: Initializes an array of buffers
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/


/*===========================================================================*/
XSTATUS getBuffer(
	char** lineBuf
);
/*
\Description: Allocates a buffer
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/


/*===========================================================================*/
XSTATUS freeBuffer(
	char* buffer
);
/*
\Description: Frees memory allocated for buffer
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/


/*===========================================================================*/
void DFGCaDebugPrintLine(
	char *text
);
/*
\Description: Prints text to the debug output.
\			  This function was redefined to avoid problems caused by the 
\			  normal implementation of the function.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/


/*===========================================================================*/
XSTATUS DFG_WaitFireUp(
	void
);
/*
\Description: Runs the DFG print task
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/


/*===========================================================================*/
void CaDebugPrintLine(
	char *text
);
/*
\Description: Prints text to the debug output.
\			  This function was redefined to avoid problems caused by the 
\			  normal implementation of the function.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/
