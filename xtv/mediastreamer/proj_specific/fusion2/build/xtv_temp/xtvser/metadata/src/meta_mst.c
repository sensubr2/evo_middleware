/******************************************************************************
 *
 * meta_mst.c -- API MetaData Indexer / MediaStreamer source code
 *
 * This file contains the source code that implements the interface between the 
 * MetaData Indexer and the MediaStreamer.
 *
 * 
 *	last modified by Stephane Khelifi
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"meta_mst.c"

static const char *helloString		= FILE_NAME;


#include <string.h>
#include <stdio.h>		/* to call data formatting functions */

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_mst.h"


/******************** TYPE DEFINITIONS ****************************************/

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
 * MetaMstInit -- MediaStreamer Interface Initialization
 *
 * This function is called at initialization time, to perform all necessary
 * initialization of this module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaMstInit	(void)
{

	MetaUtlPrintf(moduleDebug, helloString);

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaConvertPacketToTime -- Convert Packet to Time
 *
 * This function converts packet number to time.
 *
 * INPUTS
 *		contextHandle   Handle of the Playing Context
 *		packetNumber    The packet number requested to convert to time	
 *
 * OUTPUTS
 *      pTime           -> the time according to the packet number.
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaConvertPacketToTime	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime,
									 META_PACKET_NUM       *pPktNum)
{
	META_TIME				absoluteTime;
	META_STATUS             status;
	META_STATUS             endStatus;

	status = MetaIndexGetTime(contextHandle, packetNumber, &absoluteTime);
	
	if ( (status != META_SUCCESS) 
		&& (status != META_WARN_AFTER_END) 
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}
	endStatus = status;

	*pTime = absoluteTime;

	if (status != META_SUCCESS)
	{
		status = MetaIndexGetOffset(contextHandle, absoluteTime, pPktNum);
	
		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END) 
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
	}
	else
	{
		*pPktNum = packetNumber;
	}

	return(endStatus);
	
}