/******************************************************************************
 *
 * meta_voo_har.c -- XTV Services (Metadata) interface to voom project, based
 * 					 on meta_har.c, the interface for the Harmonizer
 *
 * This file contains TV Core specific functions required by XTV Services
 * (Metadata).  The functions are defined in platform-independent file
 * meta_tvc.h, and a source file implementing these functions is provided for
 * each TV Core.  This file contains the implementation for
 *		Harmonizer
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 *	last modified by Barak Ginat
 *					 $Date: 28.11.04 14:50 $
 *					 $Revision: 1 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_voo.c $"

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_voo.h"

#define ILLEGAL_XCONNECTION		-1

/******************** TYPE DEFINITIONS ****************************************/

XSTATUS Harm_getVideoPid(XCONNECTION connectionHandle, XUSHORT *pPid);

typedef struct
{
	XCONNECTION					xCon;
	META_PID					videoPid;
} XCON_PID;


/*
typedef struct
{
    META_PID_TYPE   type;
    META_PID        pid;
} PID_DESC;

*/


/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS getiFramePidsEntry(XCONNECTION xcon, XCON_PID ** entry);


/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

static XCON_PID					iFramePids[META_MAX_CONTEXTS];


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
	int		j;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
		Need to intialize the array of video PIDs.
	 */
	for (j=0; j<META_MAX_CONTEXTS; ++j)
	{
		iFramePids[j].xCon = ILLEGAL_XCONNECTION;
		iFramePids[j].videoPid = 0;
	}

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
	XCON_PID 	*xconEntry;

	*pPid = META_INVALID_PID;

	switch (pidType)
	{
		case META_VIDEO_PID:
			if ((getiFramePidsEntry(connectionHandle, &xconEntry)) == META_SUCCESS)
			{
				*pPid = xconEntry->videoPid;
			}
			else
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetXconPid(xcon=%u): No PID found - action failed!",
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

/******************************************************************************
 *
 * MetaTvCoreGetXconPid -- set PIDs for an XConnection
 *
 * This function is called to set the value of different PIDs in an active
 * XConnection.
 *
 * aPidDesc will include an element for each of the PIDs being recorded.
 * The pid in the first PID_TYPE_VIDEO element will be used to generate
 * I-frame indexes.
 *
 * New call to this function will overwrite old values!
 *
 * INPUTS
 *      connectionHandle	- XConnection for which to set the PIDs.
 *      aPidDesc            - array of PID descriptors
 *      numPids             - number of descriptors in aPidDesc
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, META_FAILURE otherwise
 *
 ******************************************************************************/

META_STATUS MetaSetRecordingPids (XCONNECTION   connectionHandle,
                                  PID_DESC      aPidDesc[],
                                  unsigned int  numPids)
{
	int		i;
	int		j;

	/*
		Check that an array was received.
	 */
	if (aPidDesc == NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSetRecordingPids (xcon=%d): NULL pointer iso of array.",
										  connectionHandle);
		return META_FAILURE;
	}

	/*
		Check validity of numPids.
	 */
	if (numPids <= 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSetRecordingPids (xcon=%d): Illegal number of entries (%d).",
										  connectionHandle,
									numPids);
		return META_FAILURE;
	}

	/*
		Find an empty or an entry used for this xconnection.
	 */
	j=0;
	while ( (j < META_MAX_CONTEXTS) &&
			( (iFramePids[j].xCon != connectionHandle) &&
			  (iFramePids[j].xCon != ILLEGAL_XCONNECTION) ) )
	{
		/*
			check next entry.
		 */
		++j;
	}

	if (j >= META_MAX_CONTEXTS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSetRecordingPids (xcon=%d): No more free entries, cannot store more PIDS.",
										  connectionHandle);
		return META_FAILURE;
	}

	/*
		Copy the 1st video pid to the array.
	 */
	for (i=0; i<numPids; ++i)
	{
		if (aPidDesc[i].type == META_VIDEO_PID)
		{
			iFramePids[j].xCon = connectionHandle;
			iFramePids[j].videoPid = aPidDesc[i].pid;

			/*
				clear more entries of the same xconnection (if any).
			 */
			for (j+=1; j<META_MAX_CONTEXTS; ++j)
				if (iFramePids[j].xCon == connectionHandle)
				{
					iFramePids[j].xCon = ILLEGAL_XCONNECTION;
					iFramePids[j].videoPid = 0;
				}

			return META_SUCCESS;
		}
	}

	MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSetRecordingPids (xcon=%d): No Video PID found in array.",
									  connectionHandle);

	return META_FAILURE;
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * getiFramePidsEntry -- get a pointer to the entry of this xconnection
 *
 * INPUTS
 *      xcon	- XConnection for which to set the PIDs.
 *
 * OUTPUTS
 *		entry	- if success, pointer to the entry in iFramePids array of this
 *					xconnection.
 *
 *		returns	META_SUCCESS if successful, META_FAILURE otherwise
 *
 ******************************************************************************/
static META_STATUS getiFramePidsEntry(XCONNECTION xcon, XCON_PID ** entry)
{
	int 	i;

	for (i=0; i<META_MAX_CONTEXTS; ++i)
	{
		if (iFramePids[i].xCon == xcon)
		{
			*entry = &iFramePids[i];

			return META_SUCCESS;
		}
	}

	return META_FAILURE;
}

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
