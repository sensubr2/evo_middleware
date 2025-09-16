/******************************************************************************
 *
 * meta_mw.c -- Middleware services for Metadata
 *
 * This file contains functions that provide Middleware (PSC, Core) services for
 * XTV Services (Metadata).
 *
 * The interface to PVR functions is available only for iXTV builds, as
 * specified by the META_BUILD_IXTV definition.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 7-12-04 15:16 $
 *					 $Revision: 16 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_mw.c $"

#if (defined(META_BUILD_IXTV) || defined(META_BUILD_IFRAME_DET) || defined(META_BUILD_IFRAME_DSS))
#define INCLUDE_TVC
#endif

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include "xtvporting.h"		/* for call to NDS_OS_Print10 */

#ifdef META_BUILD_IXTV
//#include "xtv1_037.h"		/* for calls to PVR functions */
#endif

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_stb.h"
#include "meta_sup.h"


#ifdef INCLUDE_TVC
#include "meta_tvc.h"
#endif



/******************** TYPE DEFINITIONS ****************************************/

static char *TRANSPORT_STREAM_TYPE[] =
{
	"TRANSPORT_STREAM_UNDEF",
	"TRANSPORT_STREAM_DSS",
	"TRANSPORT_STREAM_MPEG2"	
};

static char *ENCODING_STREAM_TYPE[] =
{
	"ENCODING_STREAM_UNDEF",
	"ENCODING_STREAM_MPEG2",
	"ENCODING_STREAM_AVC"	
};

typedef struct
{
	XCONNECTION					connectionHandle;
	META_TRANSPORT_STREAM_TYPE	transportStreamType;
	META_ENCODING_STREAM_TYPE	encodingStreamType;
	META_STREAM_PROPERTIES		streamProperties;
	META_PID					vidoePid;
	META_PID					pcrPid;
} MW_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			directoryHandle);

static void startPlayNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 META_FILE_DIR			directoryHandle,
							 const char			   *dest_url);

static META_STATUS getPlayContextByMeta	(META_CONTEXT				playConHandle,
										MW_CONTEXT				  **ppPlayContext);

static META_STATUS getRecordContextByMeta	(META_CONTEXT				recConHandle,
											 MW_CONTEXT				  **ppRecContext);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

/*
  These variables maintain the Memory Allocation Pool.  The Pool is longword-
  aligned, so that data within an allocation will be properly aligned (we hope).
 */
static XULONG				   *MemAllocPool;
static XULONG					FreeLongsInPool;

static MW_CONTEXT				playContext[META_MAX_CONTEXTS];
static MW_CONTEXT				recordContext[META_MAX_CONTEXTS];

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaMwInit -- module initialization
 *
 * This function is called, as part of XTV Services (Metadata) startup, to
 * initialize this module.
 *
 * We also initialize the TV Core interface functions, if we'll need them.
 *
 * INPUTS
 *		memAllocPool			-> longword-aligned Memory Allocation Pool
 *		poolLongs				length of pool, in longwords
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaMwInit	(XULONG				   *memAllocPool,
						 XULONG					poolLongs)
{
	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Initialize the Memory Allocation Pool.
	 */
	MemAllocPool	= memAllocPool;
	FreeLongsInPool	= poolLongs;

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaMwPostInit -- continue module initialization
 *
 * This function is called, as part of XTV Services (Metadata) startup, to
 * initialize this module.
 *
 * We also initialize the TV Core interface functions, if we'll need them.
 *
 * INPUTS
 *		memAllocPool			-> longword-aligned Memory Allocation Pool
 *		poolLongs				length of pool, in longwords
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaMwPostInit	(void)
{
	MW_CONTEXT		   *pContext;
	META_STATUS			metaStatus;

	/* 
	  Register for notification of record/play start and stop.
	 */
	if ((metaStatus = MetaRegAppRecordNotify(startRecordNotify, NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if ((metaStatus = MetaRegAppPlayNotify(startPlayNotify, NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	for (pContext = &playContext[0];
		 pContext < &playContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->connectionHandle		= XCONNECTION_INVALID;
		pContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
		pContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pContext->vidoePid				= META_INVALID_PID;
		pContext->pcrPid				= META_INVALID_PID;
	}

	for (pContext = &recordContext[0];
		 pContext < &recordContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->connectionHandle		= XCONNECTION_INVALID;
		pContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
		pContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pContext->vidoePid				= META_INVALID_PID;
		pContext->pcrPid				= META_INVALID_PID;
	}

	return(META_SUCCESS);
}


/******************************************************************************
 * MetaMwSetPositionByTime -- Set Playback Position by Time
 *
 * This function is called to jump forward or backward, to a specified position,
 * within the current playback.
 *
 * This is done by calling the PSC.
 *
 * INPUTS
 *		connectionHandle		XConnection of the playback
 *		time					jump position, in milliseconds from the start
 *
 * OUTPUTS
 *		returns				META_SUCCESS if initialization successful,
 *							failure status if not
 *
 ******************************************************************************/

#ifdef META_BUILD_IXTV

META_STATUS MetaMwSetPositionByTime	(XCONNECTION			connectionHandle,
									 META_TIME				time)
{
	XLONG						timeHigh;
	XULONG						timeLow;
	META_HEX64					hex64Buffer;	

	MetaUtlPrintf(moduleDebug, "MetaMwSetPositionByTime(xcon=%u, time=%s) ...\n",
				  connectionHandle,
				  MetaUtlXi64ToHex(time, hex64Buffer));

    XI64GetLong(&time, &timeHigh, &timeLow);
	if ((timeHigh != 0) || ((XLONG) timeLow < 0))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMwSetPositionByTime: Time %s too large for PSC!",
					  MetaUtlXi64ToHex(time, hex64Buffer));
		return(META_FAILURE);
	}

#if UNTIL_WE_NEED_IXTV_TO_WORK
	if ((xStatus = XPVR_SetPosition(connectionHandle, XPOSITION_OFFSET_START, (XLONG) timeLow)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMwSetPositionByTime: XPVR_SetPosition returned status %u!",
					  xStatus);
		return(META_FAILURE);
	}
#endif

#if 0
	/* 
	   PVR_GetSpeed/PVR_SetSpeed are put in to handle a bug in playback
	   where the picture freezes for 2 seconds after calling PVR_SetPosition
	 */
	if ((xStatus = PVR_GetSpeed (XCONNID_PLAY1, &speed)) != X_OK) {
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMwSetPositionByTime: PVR_GetSpeed returned status %u!",
					  xStatus);
		return(META_FAILURE);
	}
	if ((xStatus = PVR_SetSpeed (XCONNID_PLAY1, &speed)) != X_OK) {
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMwSetPositionByTime: PVR_SetSpeed returned status %u!",
					  xStatus);
		return(META_FAILURE);
	}
#endif

	return(META_SUCCESS);
}

#endif


/******************************************************************************
 *
 * MetaMwGetPid -- get a PID for an XConnection
 *
 * This function is called to get the value of a particular PID in an active
 * XConnection.
 *
 * The standard XTV middleware does not support this function, so we call a TV
 * Core interface function to do the work.  If no such function is available, we
 * return an invalid value, indicating that the PID is unknown.
 *
 * INPUTS
 *		connectionHandle		XConnection for which to get the PID
 *		pidType					the type of PID to return
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPid					-> returned PID, if META_SUCCESS
 *								-> invalid value, otherwise
 *
 ******************************************************************************/

META_STATUS MetaMwGetPid	(META_CONTEXT			contextHandle,
							 META_PID_TYPE			pidType,
							 META_PID			   *pPid)
{

#ifdef INCLUDE_TVC
	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetTransportStreamType can't find record Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetTransportStreamType can't find play Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}

		*pPid = META_INVALID_PID;
		switch (pidType)
		{
			case META_VIDEO_PID:
				if (pContext->vidoePid != META_INVALID_PID)
				{
					*pPid = pContext->vidoePid;
				}
				break;
			case META_PCR_PID:
				if (pContext->pcrPid != META_INVALID_PID)
				{
					*pPid = pContext->pcrPid;
				}
				break;
			default:
				break;
		}

		if (*pPid != META_INVALID_PID)
		{
			return(META_SUCCESS);
		}
		else
		{	
			metaStatus = MetaTvCoreGetXconPid(pContext->connectionHandle, pidType, pPid);
			if (metaStatus == META_SUCCESS)
			{
				switch (pidType)
				{
					case META_VIDEO_PID:
						pContext->vidoePid = *pPid;
						break;
					case META_PCR_PID:
						pContext->pcrPid = *pPid;
						break;
					default:
						break;
				}
			}
			return (metaStatus);
		}
#else
	*pPid = META_INVALID_PID;
	return(META_FAIL_INVALID_PID);
#endif
}


/******************************************************************************
 *
 * MetaMwGetAnsiTime -- get time in ANSI format
 *
 * This function is called to get the current time in ANSI format, i.e., seconds
 * since 1-Jan-1970 0:00.
 *
 * Because not every middleware configuration supports such a function, and not
 * in the same way, we call a TV Core interface function to do the work.  If no
 * such function is available, we return an error status.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pAnsiTime				-> returned time, if META_SUCCESS
 *								-> 0, otherwise
 *
 ******************************************************************************/

META_STATUS MetaMwGetAnsiTime	(XULONG				   *pAnsiTime)
{

	*pAnsiTime = 0;

	/*
	  Temporarily, we call MetaTvCoreGetAnsiTime only in DirecTV configurations.
	  Once we have this function defined in other implementations of meta_tvc.h,
	  we will call it for all of them.
	 */
#ifdef META_BUILD_IXTV
	return(MetaTvCoreGetAnsiTime(pAnsiTime));
#else
	return(META_FAIL_INVALID_TIME);
#endif
}


/******************************************************************************
 *
 * MetaMwMemAlloc -- allocate memory
 *
 * This function is called to allocate a block of memory, for use by the
 * Metadata.  This is classified as a Middleware service; at present, however,
 * the allocation is done from a private Memory Allocation Pool.
 *
 * INPUTS
 *		bytesToAlloc			number of bytes to allocate
 *
 * OUTPUTS
 *		returns				META_SUCCESS if memory allocated,
 *							failure status if not
 *		ppBuffer				-> location to store pointer to block
 *
 ******************************************************************************/

META_STATUS MetaMwMemAlloc	(XULONG					bytesToAlloc,
							 void				  **ppBuffer)
{
	XULONG						longsToAlloc;

	/*
	  Round the allocation up to a longword boundary, and check that we have
	  enough available.
	 */
	longsToAlloc = (bytesToAlloc + sizeof(XULONG) - 1) / sizeof(XULONG);
	if (longsToAlloc > FreeLongsInPool)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMwMemAlloc: Can't allocate %u bytes; only %u available!",
					  bytesToAlloc,
					  (FreeLongsInPool * sizeof(XULONG)));
		*ppBuffer = NULL;
		return(META_FAILURE);
	}

	/*
	  Allocate the memory, updating the Pool.
	 */
	*ppBuffer		 = MemAllocPool;
	MemAllocPool	+= longsToAlloc;
	FreeLongsInPool	-= longsToAlloc;

	return(META_SUCCESS);
}
#ifdef XHN_DEMO
/******************************************************************************
 *
 * MetaMwPrint -- print a string, for debug or error purposes
 *
 * This function prints a string on the debug console, using an XTV Services
 * function defined for that purpose.
 *
 * INPUTS
 *		printString			string to be printed, excluding new-line control
 *
 * OUTPUTS
 *		returns			META_SUCCESS if string printed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaMwPrint	(char				   *printString)
{
	V10				printParms;

	printParms[0] = printString;
	NDS_OS_Print10("%s\r\n", printParms);

	return(META_SUCCESS);
}
#else
/******************************************************************************
 *
 * MetaMwLog -- print a string, for debug or error purposes
 *
 * This function prints a string on the debug console, using an XTV Services
 * function defined for that purpose.
 *
 * INPUTS
 *		printString			string to be printed, excluding new-line control
 *
 * OUTPUTS
 *		returns			META_SUCCESS if string printed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaMwSysLog	(int		sysLogLevel,
							 char	   *printString)
{
	V10				printParms;

	printParms[0] = printString;
	NDS_OS_Sys_Log10(sysLogLevel, "%s\r\n", printParms);

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaMwGetTransportStreamType -- get the Transport Stream type for an 
 *                                 XConnection
 *
 * 
 * The standard XTV middleware does not support this function, so we call a TV
 * Core interface function to do the work.  If no such function is available, we
 * return an undefined value, indicating that the TS type is unknown.
 *
 * INPUTS
 *		contextHandle			META_CONTEXT of the context.  May be record (master) or playback context.
 *		connectionHandle		XConnection for which to get the TS type
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTSType					-> returned TS type, if META_SUCCESS
 *								-> undefined value, otherwise
 *
 ******************************************************************************/

META_STATUS MetaMwGetTransportStreamType (META_CONTEXT			contextHandle,
										  META_TRANSPORT_STREAM_TYPE		*pTSType)
{
	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

	#ifdef INCLUDE_TVC

		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetTransportStreamType can't find record Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetTransportStreamType can't find play Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}

		/* if stream type was successfully obtained previously, reuse it */
		if (pContext->transportStreamType != META_TRANSPORT_STREAM_UNDEF)
		{
			*pTSType = pContext->transportStreamType;
			metaStatus = META_SUCCESS;
		}
		else
		{
			metaStatus = MetaTvCoreGetTransportStreamType(pContext->connectionHandle, pTSType);
			
			if(metaStatus == META_SUCCESS)
			{
				MetaUtlPrintf(moduleDebug, "meta_mw: Transport Stream Type = %s.",
						TRANSPORT_STREAM_TYPE[*pTSType]);	
				pContext->transportStreamType = *pTSType;
			}
		}

	#else

		metaStatus = META_FAILURE;

		*pTSType = META_TRANSPORT_STREAM_UNDEF;
		
	#endif

	return(metaStatus);
}

/******************************************************************************
 *
 * MetaMwGetEncodingStreamType -- get the Encoding Stream type for an 
 *                                 XConnection
 *
 * 
 * The standard XTV middleware does not support this function, so we call a TV
 * Core interface function to do the work.  If no such function is available, we
 * return an undefined value, indicating that the encoding type is unknown.
 *
 * INPUTS
 *		contextHandle			META_CONTEXT of the context.  May be record (master) or playback context.
 *		connectionHandle		XConnection for which to get the encoding type
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pEncType				-> returned Encoding type, if META_SUCCESS
 *								-> undefined value, otherwise
 *
 ******************************************************************************/

META_STATUS MetaMwGetEncodingStreamType	(META_CONTEXT			contextHandle,
    							         META_ENCODING_STREAM_TYPE		*pEncType)
{
	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

	#ifdef INCLUDE_TVC

		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetEncodingStreamType can't find record Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetEncodingStreamType can't find play Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}

		/* if transport stream type was successfully obtained previously, reuse it */
		if (pContext->encodingStreamType != META_ENCODING_STREAM_UNDEF)
		{
			*pEncType = pContext->encodingStreamType;
			metaStatus = META_SUCCESS;
		}
		else
		{
			metaStatus = MetaTvCoreGetEncodingStreamType (pContext->connectionHandle, pEncType);

			if(metaStatus == META_SUCCESS)
			{
				MetaUtlPrintf(moduleDebug, "meta_mw: Encoding Stream Type = %s.",
						ENCODING_STREAM_TYPE[*pEncType]);	
				pContext->encodingStreamType = *pEncType;
			}
		}
		
	#else

		metaStatus = META_FAILURE;

		*pEncType = META_ENCODING_STREAM_UNDEF;
		
	#endif
		
	return(metaStatus);
}



/******************************************************************************
 *
 * MetaMwGetStreamProperties -- get Stream properties for an XConnection
 *
 * 
 * The standard XTV middleware does not support this function, so we call a TV
 * Core interface function to do the work.  If no such function is available 
 * or there isn't any property, we return an undefined value.
 *
 * INPUTS
 *		contextHandle			META_CONTEXT of the context.  May be record (master) or playback context.
 *		connectionHandle		XConnection for which to the stream properties
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pProperties				-> returned stream properties, if META_SUCCESS
 *								-> undefined value, otherwise
 *
 ******************************************************************************/

META_STATUS MetaMwGetStreamProperties   (META_CONTEXT			contextHandle,
										 META_STREAM_PROPERTIES		*pProperties)
{
	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

	#ifdef INCLUDE_TVC
		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetStreamProperties can't find record Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw MetaMwGetStreamProperties can't find play Descriptor for con %x!",
							contextHandle);
				return(metaStatus);
			}
		}

		/* if transport stream type was successfully obtained previously, reuse it */
		if (pContext->streamProperties != META_STREAM_PROPERTIES_NONE)
		{
			*pProperties = pContext->streamProperties;
			metaStatus = META_SUCCESS;
		}
		else
		{
			metaStatus = MetaTvCoreGetStreamProperties (pContext->connectionHandle, pProperties);

			if(metaStatus == META_SUCCESS)
			{
				MetaUtlPrintf(moduleDebug, "meta_mw: obtained stream properties = %d",
						pProperties);	
				pContext->streamProperties = *pProperties;
			}
		}
	#else
		metaStatus = META_FAILURE;
		*pProperties = META_ENCODING_STREAM_UNDEF;
	#endif

	return(metaStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/
/******************************************************************************
 *
 * startRecordNotify -- start processing for a recording
 *
 * This function is called at the start of record. 
 *
 * We assume that if any start notification function must be called after 
 * meta_mw is start notified.
 *
 * INPUTS
 *		masterConHandle		record context handle
 *		connectionHandle	xconn
 *		src_url				source of data
 *
 * OUTPUTS
 *		returns			META_SUCCESS if processing started,
 *						failure status if not
 *
 ******************************************************************************/

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			src_url)
{
	MW_CONTEXT	   *pRecContext;
	META_STATUS		metaStatus;

	/*
	Get the Descriptor for the Context.
	*/
	if ((metaStatus = getRecordContextByMeta(masterConHandle, &pRecContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw startRecordNotify can't find record Descriptor for con %x!",
					masterConHandle);
		return;
	}

	pRecContext->connectionHandle		= connectionHandle;
	pRecContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
	pRecContext->encodingStreamType		= META_ENCODING_STREAM_UNDEF;
	pRecContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
	pRecContext->vidoePid				= META_INVALID_PID;
	pRecContext->pcrPid					= META_INVALID_PID;

	return;
}

/******************************************************************************
 *
 * startPlayNotify -- notification function for start of Playback
 *
 * This function is called at the start of Playback. 
 *
 * We assume that if any start notification function must be called after 
 * meta_mw is start notified.
 *
 * INPUTS
 *		playConHandle		Metadata Context for the playback
 *		connectionHandle	X-Connection for the Play
 *		directoryHandle		platform-specific handle for opening files, or NULL
 *		Context semaphore	available
 *
 * OUTPUTS
 *		returns			void
 *
 ******************************************************************************/

static void startPlayNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 META_FILE_DIR			directoryHandle,
							 const char			   *dest_url)
{
	MW_CONTEXT	   *pPlayContext;
	META_STATUS		metaStatus;

	/*
	Get the Descriptor for the Context.
	*/
	if ((metaStatus = getPlayContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_mw startPlayNotify can't find play Descriptor for con %x!",
					playConHandle);
		return;
	}

	pPlayContext->connectionHandle		= connectionHandle;
	pPlayContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
	pPlayContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
	pPlayContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
	pPlayContext->vidoePid				= META_INVALID_PID;
	pPlayContext->pcrPid				= META_INVALID_PID;

	return;
}

/******************************************************************************
 *
 * getPlayContextByMeta -- get Metadata's Context
 *
 * This function returns a pointer to a Context Descriptor, using a Metadata
 * Context Handle to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned.
 *
 * INPUTS
 *		playConHandle			the Metadata Context Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getPlayContextByMeta	(META_CONTEXT				playConHandle,
										 MW_CONTEXT				  **ppPlayContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	*ppPlayContext = &playContext[contextOff];
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getPRecordContextByMeta -- get Metadata's Context
 *
 * This function returns a pointer to a Context Descriptor, using a Metadata
 * Context Handle to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned.
 *
 * INPUTS
 *		recConHandle			the Metadata Context Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getRecordContextByMeta	(META_CONTEXT				recConHandle,
											 MW_CONTEXT				  **ppRecContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(recConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	*ppRecContext = &recordContext[contextOff];
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaMwPrintStatus -- print status for a Metadata Context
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

META_STATUS MetaMwPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat)
{

	MetaUtlPrintf(moduleDebug, helloString);

	MetaUtlPrintf(moduleDebug, "MetaMwPrintStatus: %u bytes in Memory Allocation Pool.\n",
				  (FreeLongsInPool * sizeof(XULONG)));

#ifdef INCLUDE_TVC
	return(MetaTvCorePrintStatus(contextHandle, fullStat));
#else
	return(META_SUCCESS);
#endif
}
