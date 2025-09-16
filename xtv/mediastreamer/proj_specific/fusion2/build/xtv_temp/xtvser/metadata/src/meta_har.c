/******************************************************************************
 *
 * meta_har.c -- XTV Services (Metadata) interface to Harmonizer
 *
 * This file contains TV Core specific functions required by XTV Services
 * (Metadata).  The functions are defined in platform-independent file
 * meta_tvc.h, and a source file implementing these functions is provided for
 * each TV Core.  This file contains the implementation for
 *		Harmonizer
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 *	last modified by Yair Mirsky
 *					 $Date: 9/18/03 11:05a $
 *					 $Revision: 1 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_har.c $"


static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_tvc.h"


/******************** TYPE DEFINITIONS ****************************************/

XSTATUS Harm_getVideoPid(XCONNECTION connectionHandle, XUSHORT *pPid);


/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;


/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaTvCoreInit -- module initialization
 *
 * This function is called, as part of XTV Services (Metadata) startup, to
 * initialize these Services.  This involves any required initialization of
 * static data within this module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaTvCoreInit	(void)
{
	MetaUtlPrintf(moduleDebug, helloString);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaTvCorePostInit -- module initialization
 *
 * This function is called to perform initialization that may have to be done
 * after MetaTvCoreInit is called.  It may be called repeatedly, during STB
 * initialization, to ensure that it eventually executes successfully.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaTvCorePostInit	(void)
{

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaTvCoreGetXconPid -- get a PID for an XConnection
 *
 * This function is called to get the value of a particular PID in an active
 * XConnection.
 *
 * INPUTS
 *		connectionHandle		XConnection for which to get the PID
 *		pidType					the type of PID to return
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPid					-> returned PID, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaTvCoreGetXconPid	(XCONNECTION			connectionHandle,
									 META_PID_TYPE			pidType,
									 META_PID			   *pPid)
{
	XUSHORT harmPid;

	*pPid = META_INVALID_PID;

	switch (pidType)
	{
		case META_VIDEO_PID:
			if (Harm_getVideoPid(connectionHandle, &harmPid) == X_OK)
			{
				*pPid = harmPid;
			}
			else
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetXconPid(xcon=%u): Harmnonizer pid call failed !",
						  connectionHandle);
				return (META_FAILURE);
			}
			break;

		case META_PCR_PID:
			return (META_FAILURE);
			break;

		default:
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetXconPid(xcon=%u): invalid Pid type %u!",
						  connectionHandle,
						  pidType);
			return(META_FAILURE);
	}

	MetaUtlPrintf(moduleDebug, "MetaTvCoreGetXconPid(xcon=%u pidType=%d): PID = %u.",
				  connectionHandle,
				  pidType,
				  *pPid );

	return(META_SUCCESS);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaTvCorePrintStatus -- show status for a Metadata Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		contextHandle			Metadata Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaTvCorePrintStatus	(META_CONTEXT			contextHandle,
									 int					fullStat)
{

	MetaUtlPrintf(moduleDebug, helloString);

	return(META_SUCCESS);
}
