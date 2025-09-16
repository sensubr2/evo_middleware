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
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_mw.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
#include "xtvporting.h"		/* for call to NDS_OS_Print10 */

#ifdef META_BUILD_IXTV
/*#include "xtv1_037.h"*/		/* for calls to PVR functions */
#endif

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_stb.h"
#include "meta_sup.h"


#include "meta_tvc.h"



/******************** TYPE DEFINITIONS ****************************************/
#ifndef META_NON_DEBUG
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
	"ENCODING_STREAM_AVC",
	"ENCODING_STREAM_AUDIO",
	"ENCODING_STREAM_HEVC"
};
#endif
typedef struct _MW_CONTEXT
{
    META_CONTEXT                contextHandle;          /* Metadata context */
	XCONNECTION					connectionHandle;
	META_TRANSPORT_STREAM_TYPE	transportStreamType;
	META_ENCODING_STREAM_TYPE	encodingStreamType;
	META_STREAM_PROPERTIES		streamProperties;
	META_PID					videoPid;
	META_PID					audioPid;
	META_PID					pcrPid;
} MW_CONTEXT;

/*
  Define the different states which a MW_PRE_CONTEXT 
  can be during the recored.
 */
typedef enum
{
	MW_PRE_CONTEXT_UNUSED,
	MW_PRE_CONTEXT_SET,
	MW_PRE_CONTEXT_RECORD_STARTED,
	MW_PRE_CONTEXT_RECORD_STOPPED
}MW_PRE_CONTEXT_STATE;

/*
  A structure to temp stores the MW context info, before recording start.
*/
typedef struct _MW_PRE_CONTEXT
{
	MW_PRE_CONTEXT_STATE		state;
	META_CONTEXT                contextHandle;
	XCONNECTION					connectionHandle;
	META_TRANSPORT_STREAM_TYPE	transportStreamType;
	META_ENCODING_STREAM_TYPE	encodingStreamType;
	META_STREAM_PROPERTIES		streamProperties;
	META_PID					esPid;
} MW_PRE_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			directoryHandle);

static void stopRecordNotify  (META_CONTEXT           masterConHandle);

static void startPlayNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 META_FILE_DIR			directoryHandle,
							 const char			   *dest_url);

static void stopPlayNotify  (META_CONTEXT           playConHandle);

static META_STATUS getPlayContextByMeta	(META_CONTEXT		playConHandle,
										 MW_CONTEXT		  **ppPlayContext);

static META_STATUS getRecordContextByMeta	(META_CONTEXT		recConHandle,
											 MW_CONTEXT		  **ppRecContext);

#ifdef XTVSER_FEATURE_MDI_C2S
static META_STATUS allocPreRecContext(MW_PRE_CONTEXT **ppPreRecordContext);

static META_STATUS getPreRecContextByXconn (XCONNECTION		 connectionHandle, 
											MW_PRE_CONTEXT **ppPreRecordContext);

static META_STATUS getPreRecContextByMeta (META_CONTEXT		masterConHandle,
										   MW_PRE_CONTEXT **ppPreRecordContext);
#endif

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

/*
  These variables maintain the Memory Allocation Pool.  The Pool is longword-
  aligned, so that data within an allocation will be properly aligned (we hope).
 */
static XULONG				   *MemAllocPool;
static XULONG					FreeLongsInPool;

static MW_CONTEXT				playContext[META_MAX_CONTEXTS];
static MW_CONTEXT				recordContext[META_MAX_CONTEXTS];

#ifdef XTVSER_FEATURE_MDI_C2S
/*
  An array to temp stores the MW context info, before recording start.
*/
static MW_PRE_CONTEXT			preRecordContext[META_MAX_CONTEXTS];
#endif

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaMwInit	(XULONG				   *memAllocPool,
						 XULONG					poolLongs)
{
	XULONG			tempMemAllocAddress;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Initialize the Memory Allocation Pool.
	 */
	tempMemAllocAddress = (XULONG)memAllocPool;

	/*	
		The address of MemAllocPool should be aligned to DISK_SECTOR_UNIT.
		The buffer allocations from the array should also be aligned.
	*/
	/* round down to multiple of 512 */	 
	tempMemAllocAddress = tempMemAllocAddress / DISK_SECTOR_UNIT; 
	tempMemAllocAddress = tempMemAllocAddress * DISK_SECTOR_UNIT; 
	/* adding 512 so the address will be in the array */
	tempMemAllocAddress = tempMemAllocAddress + DISK_SECTOR_UNIT; 
	 
	MemAllocPool = (XULONG*)tempMemAllocAddress;

	FreeLongsInPool	= poolLongs;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaMwPostInit	(void)
{
	META_STATUS			metaStatus;
	MW_CONTEXT		   *pContext;
#ifdef XTVSER_FEATURE_MDI_C2S
	MW_PRE_CONTEXT	   *pPreRecordContext;
#endif


	/*
	  Register for notification of record/play start and stop.
	 */
    if ((metaStatus = MetaRegAppRecordNotify(startRecordNotify, stopRecordNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}

    if ((metaStatus = MetaRegAppPlayNotify(startPlayNotify, stopPlayNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	for (pContext = &playContext[0];
		 pContext < &playContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->contextHandle         = META_NULL_HANDLE;
		pContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
		pContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pContext->videoPid				= META_INVALID_PID;
		pContext->audioPid				= META_INVALID_PID;
		pContext->pcrPid				= META_INVALID_PID;
	}

	for (pContext = &recordContext[0];
		 pContext < &recordContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->contextHandle         = META_NULL_HANDLE;
		pContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
		pContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pContext->videoPid				= META_INVALID_PID;
		pContext->audioPid				= META_INVALID_PID;
		pContext->pcrPid				= META_INVALID_PID;
	}

#ifdef XTVSER_FEATURE_MDI_C2S
	for (pPreRecordContext = &preRecordContext[0];
		 pPreRecordContext < &preRecordContext[META_MAX_CONTEXTS];
		 pPreRecordContext++)
	{
		pPreRecordContext->state				= MW_PRE_CONTEXT_UNUSED;
		pPreRecordContext->contextHandle        = META_NULL_HANDLE;
		pPreRecordContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pPreRecordContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
		pPreRecordContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pPreRecordContext->esPid				= META_INVALID_PID;
	}
#endif

	return(META_SUCCESS);
}

#ifdef META_BUILD_IXTV

/*===========================================================================*/
META_STATUS MetaMwSetPositionByTime	(XCONNECTION			connectionHandle,
									 META_TIME				time)
{
	XLONG						timeHigh;
	XULONG						timeLow;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	META_PRINT_2  (moduleDebug, "MetaMwSetPositionByTime(xcon=%u, time=%s) ...\n",
				  connectionHandle,
				  MetaUtlXi64ToHex(time, hex64Buffer));

    XI64GetLong(&time, &timeHigh, &timeLow);
	if ((timeHigh != 0) || ((XLONG) timeLow < 0))
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaMwSetPositionByTime: Time %s too large for PSC!",
					  MetaUtlXi64ToHex(time, hex64Buffer));
		return(META_FAILURE);
	}

#if UNTIL_WE_NEED_IXTV_TO_WORK
	if ((xStatus = XPVR_SetPosition(connectionHandle, XPOSITION_OFFSET_START, (XLONG) timeLow)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaMwSetPositionByTime: XPVR_SetPosition returned status %u!",
					  xStatus);
		return(META_FAILURE);
	}
#endif

#if 0
	/*
	   PVR_GetSpeed/PVR_SetSpeed are put in to handle a bug in playback
	   where the picture freezes for 2 seconds after calling PVR_SetPosition
	 */
	if ((xStatus = PVR_GetSpeed (XCONNID_PLAY1, &speed)) != XSTATUS_OK) {
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaMwSetPositionByTime: PVR_GetSpeed returned status %u!",
					  xStatus);
		return(META_FAILURE);
	}
	if ((xStatus = PVR_SetSpeed (XCONNID_PLAY1, &speed)) != XSTATUS_OK) {
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaMwSetPositionByTime: PVR_SetSpeed returned status %u!",
					  xStatus);
		return(META_FAILURE);
	}
#endif

	return(META_SUCCESS);
}

#endif

/*===========================================================================*/
META_STATUS MetaMwGetPid	(META_CONTEXT			contextHandle,
							 META_PID_TYPE			pidType,
							 META_PID			   *pPid)
{


	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

        /*
        Set default PID value to INVALID.
		*/
        *pPid = META_INVALID_PID;


		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetTransportStreamType can't find record Descriptor for con %#x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetTransportStreamType can't find play Descriptor for con %#x!",
							contextHandle);
				return(metaStatus);
			}
		}


		switch (pidType)
		{
			case META_VIDEO_PID:
				if (pContext->videoPid != META_INVALID_PID)
				{
					*pPid = pContext->videoPid;
				}
				break;
			case META_AUDIO_PID:
				if (pContext->audioPid != META_INVALID_PID)
				{
					*pPid = pContext->audioPid;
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
						pContext->videoPid = *pPid;
						break;
					case META_AUDIO_PID:
						/* 
							Note that MetaTvCoreGetXconPid gets only the FIRST 
							audio pid, even if there are multiple audio pids!
						*/
						pContext->audioPid = *pPid;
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
}


/*===========================================================================*/
META_STATUS MetaMwGetAnsiTime	(XULONG				   *pAnsiTime)
{

	*pAnsiTime = 0;

	return(MetaTvCoreGetAnsiTime(pAnsiTime));
}


/*===========================================================================*/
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaMwMemAlloc: Can't allocate %u bytes; only %u available!",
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

#ifndef META_NON_DEBUG
#ifdef HR20
/*===========================================================================*/
META_STATUS MetaMwSysLog	(int		sysLogLevel,
							 char	   *printString)
{
	V10				printParms;

	printParms[0] = printString;
	NDS_OS_Sys_Log10(sysLogLevel, "%s\r\n", printParms);

	return(META_SUCCESS);
}

#elif !((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL))
/*===========================================================================*/
META_STATUS MetaMwPrint	(char				   *printString)
{
	V10				printParms;

	printParms[0] = printString;
	NDS_OS_Print10("%s\r\n", printParms);

	return(META_SUCCESS);
}
#endif
#endif

/*===========================================================================*/
META_STATUS MetaMwGetTransportStreamType (
								META_CONTEXT					contextHandle,
    							META_TRANSPORT_STREAM_TYPE	   *pTSType)
{
	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO		masterConInfo;
	MW_CONTEXT				*pContext;

		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetTransportStreamType can't find record Descriptor for con %#x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetTransportStreamType can't find play Descriptor for con %#x!",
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
			metaStatus = MetaUtlGetMasterContextInfo (contextHandle, XTRUE, &masterConInfo);
			if ( META_SUCCESS != metaStatus)
			{
				META_PRINT_2 (
							META_MESSAGE_ERROR,
							"MetaMwGetTransportStreamType: [con %#x] MetaUtlGetMasterContextInfo "
							"failed. return statue %#x",
							contextHandle,
							metaStatus);
				return META_FAILURE;
			}

			/*
				The action type is needed for supporting BDL.
				NOTE: only meta_core support BDL (but not meta_otv)
			*/
			metaStatus = MetaTvCoreGetTransportStreamType(
													pContext->connectionHandle, 
													masterConInfo.actionType,
													pTSType);

			if(metaStatus == META_SUCCESS)
			{
				META_PRINT_1  (moduleDebug, "meta_mw: Transport Stream Type = %s.",
						TRANSPORT_STREAM_TYPE[*pTSType]);
				pContext->transportStreamType = *pTSType;
			}
		}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMwGetEncodingStreamType	(
								 META_CONTEXT					contextHandle,
    							 META_ENCODING_STREAM_TYPE	   *pEncType)
{
	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;


		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetEncodingStreamType can't find record Descriptor for con %#x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetEncodingStreamType can't find play Descriptor for con %#x!",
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
				META_PRINT_1  (moduleDebug, "meta_mw: Encoding Stream Type = %s.",
						ENCODING_STREAM_TYPE[*pEncType]);
				pContext->encodingStreamType = *pEncType;
			}
		}


	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMwGetStreamProperties   (
									 META_CONTEXT				contextHandle,
    						         META_STREAM_PROPERTIES	   *pProperties)
{
	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetStreamProperties can't find record Descriptor for con %#x!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw MetaMwGetStreamProperties can't find play Descriptor for con %#x!",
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
				META_PRINT_1  (moduleDebug, "meta_mw: obtained stream properties = %d",
						pProperties);
				pContext->streamProperties = *pProperties;
			}
		}

	return(metaStatus);
}

#ifdef XTVSER_FEATURE_MDI_C2S
/*===========================================================================*/
META_STATUS MetaMwTranslateEsPids(XCONNECTION		connectionHandle,
								  PID_ENTRY			*pPidEntry,
								  int 				numberOfPids,
								  META_PID_ENTRY	*pMainMetaPidEntry)
{
	META_STATUS		metaStatus;

	META_PRINT_1(moduleDebug, 
				 "MetaMwTranslateEsPids(xcon=%u)",
				 connectionHandle);

	metaStatus = MetaTvCoreTranslateEsPids (connectionHandle, 
											pPidEntry, 
											numberOfPids, 
											pMainMetaPidEntry);

	return (metaStatus);	
}
#endif

#ifdef XTVSER_FEATURE_MDI_C2S
/*===========================================================================*/
META_STATUS MetaMwSetPidInfo(XCONNECTION		connectionHandle,
							 META_PID_ENTRY	   *pMainMetaPidEntry)
{
	META_STATUS		metaStatus;
	MW_PRE_CONTEXT	*pPreRecordContext;

	META_PRINT_1(moduleDebug, 
				 "MetaMwSetPidInfo(xcon=%u)",
				 connectionHandle);
	
	metaStatus = allocPreRecContext(&pPreRecordContext);

	if (metaStatus == META_SUCCESS)
	{
		pPreRecordContext->state				= MW_PRE_CONTEXT_SET;
		pPreRecordContext->connectionHandle		= connectionHandle;
		pPreRecordContext->transportStreamType	= pMainMetaPidEntry->tsType;
		pPreRecordContext->encodingStreamType	= pMainMetaPidEntry->encType;
		pPreRecordContext->streamProperties		= pMainMetaPidEntry->esProperties;
		pPreRecordContext->esPid				= pMainMetaPidEntry->esPid;
	}
	else
	{
		META_PRINT_1(META_MESSAGE_FATAL, 
					 "MetaMwSetPidInfo(xcon=%u): allocPreRecContext failed",
					 connectionHandle);
	}
	return (metaStatus);	
}
#endif

#ifdef XTVSER_FEATURE_MDI_C2S
/*===========================================================================*/
META_STATUS MetaMwUnSetPidInfo(XCONNECTION		connectionHandle)
{
	META_STATUS		metaStatus;
	MW_PRE_CONTEXT	*pPreRecordContext;
	
	META_PRINT_1(moduleDebug, 
				 "MetaMwUnSetPidInfo(xcon=%u)",
				 connectionHandle);
	
	metaStatus = getPreRecContextByXconn(connectionHandle, 
										 &pPreRecordContext);

	if (metaStatus == META_SUCCESS)
	{
		pPreRecordContext->state				= MW_PRE_CONTEXT_UNUSED;
		pPreRecordContext->contextHandle        = META_NULL_HANDLE;
		pPreRecordContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pPreRecordContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
		pPreRecordContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pPreRecordContext->esPid				= META_INVALID_PID;
	}
	else
	{
		META_PRINT_1(META_MESSAGE_FATAL, 
					 "MetaMwUnSetPidInfo(xcon=%u): getPreRecContextByXconn failed",
					 connectionHandle);
	}
	return (metaStatus);	
}
#endif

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
	META_STATUS				metaStatus;
	MW_CONTEXT			   *pRecContext;
	MASTER_CONTEXT_INFO		masterConInfo;
#ifdef XTVSER_FEATURE_MDI_C2S
	MW_PRE_CONTEXT		   *pPreRecordContext;
#endif

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(src_url);

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING))
		{
			return;
		}
	}
	else
	{
		return;
	}

	/*
	Get the Descriptor for the Context.
	*/
	if (getRecordContextByMeta(masterConHandle, &pRecContext) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_mw startRecordNotify can't find record Descriptor for con %#x!",
					masterConHandle);
		return;
	}

	pRecContext->contextHandle          = masterConHandle;
	pRecContext->connectionHandle		= connectionHandle;
	pRecContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
	pRecContext->encodingStreamType		= META_ENCODING_STREAM_UNDEF;
	pRecContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
	pRecContext->videoPid				= META_INVALID_PID;
	pRecContext->pcrPid					= META_INVALID_PID;

#ifdef XTVSER_FEATURE_MDI_C2S
	/*
	  If MetaMwSetPidInfo has been called, 
	  the context info is in the pPreRecordContext
	*/
	if (getPreRecContextByXconn(connectionHandle, 
								&pPreRecordContext) == META_SUCCESS)
	{
		/*retrieve the information from the preRecordContext*/
		pRecContext->transportStreamType	= pPreRecordContext->transportStreamType;
		pRecContext->encodingStreamType		= pPreRecordContext->encodingStreamType;
		pRecContext->streamProperties		= pPreRecordContext->streamProperties;
		/*update the pid only if it is indeed a video (not an audio or undef)*/ 
		if (	(pRecContext->encodingStreamType == META_ENCODING_STREAM_MPEG2)
			||	(pRecContext->encodingStreamType == META_ENCODING_STREAM_AVC)
			|| (pRecContext->encodingStreamType == META_ENCODING_STREAM_HEVC)
			)
		{
			pRecContext->videoPid				= pPreRecordContext->esPid;
		}

		/*link pPreRecordContext to the masterContext*/
		pPreRecordContext->contextHandle         = masterConHandle;
		
		if (pPreRecordContext->state != MW_PRE_CONTEXT_RECORD_STARTED)
		{
			pPreRecordContext->state = MW_PRE_CONTEXT_RECORD_STARTED;
		}
		else
		{
			META_PRINT_1 (META_MESSAGE_FATAL,
						  "meta_mw startRecordNotify (con=%#x) record is already started!",
						  masterConHandle);
		}
	}
	else
	{
		META_PRINT_2(moduleDebug, 
					 "meta_mw startRecordNotify(con=%#x): "
					 "getPreRecContextByXconn(xcon=%u) failed",
					 masterConHandle,
					 connectionHandle);
	}
#endif

	return;
}

/******************************************************************************
 *
 * stopRecordNotify -- Stop processing for a recording session
 *
 * This function is called when the metadata stops a recording
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *
 * OUTPUTS
 *		returns			none
 *
 *      record context is freed
 *
 ******************************************************************************/

static void stopRecordNotify  (META_CONTEXT           masterConHandle)
{
	META_STATUS				metaStatus;
    MW_CONTEXT			   *pContext;
	MASTER_CONTEXT_INFO		masterConInfo;
#ifdef XTVSER_FEATURE_MDI_C2S
	MW_PRE_CONTEXT		   *pPreRecordContext;
#endif

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no un-configuration is needed here */
		if	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING))
		{
			return;
		}
	}
	else
	{
		return;
	}

	/*
	  Get the Context, returning failure on error.
	 */
    if (getRecordContextByMeta(masterConHandle, &pContext) != META_SUCCESS)
	{
        META_PRINT_1  (
			META_MESSAGE_ERROR, 
			"meta_mw stopRecordNotify failed on context %#x", 
			masterConHandle);
		return;
	}

    if(pContext->contextHandle != masterConHandle)
	{
        META_PRINT_1  (
			META_MESSAGE_ERROR, 
			"meta_mw stopRecordNotify failed on context %#x", 
			masterConHandle);
		return;
	}

    META_PRINT_1  (
		moduleDebug, 
		"meta_mw stopRecordNotify Stopping record on context %#x", 
		masterConHandle);

    pContext->contextHandle = META_NULL_HANDLE;

#ifdef XTVSER_FEATURE_MDI_C2S
	/*
	  If MetaMwSetPidInfo has been called (c2s enabled), 
	  the context info is in the pPreRecordContext
	*/
	if (getPreRecContextByMeta(masterConHandle, 
							   &pPreRecordContext) == META_SUCCESS)
	{
		if (pPreRecordContext->state == MW_PRE_CONTEXT_RECORD_STARTED)
		{
			pPreRecordContext->state = MW_PRE_CONTEXT_RECORD_STOPPED;
		}
		else
		{
			META_PRINT_1(
				META_MESSAGE_FATAL,
				"meta_mw stopRecordNotify (con=%#x) record is not started!",
				masterConHandle);
		}
	}
	else
	{
		META_PRINT_1(moduleDebug, 
					"meta_mw stopRecordNotify(con=%#x): "
					"getPreRecContextByMeta failed",
					masterConHandle);
	}
#endif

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

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(directoryHandle);
	UNUSED_ARGUMENT(dest_url);

	/*
	Get the Descriptor for the Context.
	*/
	if (getPlayContextByMeta(playConHandle, &pPlayContext) != META_SUCCESS)
	{
		META_PRINT_1  (
			META_MESSAGE_FATAL, 
			"meta_mw startPlayNotify can't find play Descriptor for con %#x!",
			playConHandle);
		return;
	}

	pPlayContext->contextHandle         = playConHandle;
	pPlayContext->connectionHandle		= connectionHandle;
	pPlayContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
	pPlayContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
	pPlayContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
	pPlayContext->videoPid				= META_INVALID_PID;
	pPlayContext->pcrPid				= META_INVALID_PID;

	return;
}

/******************************************************************************
 *
 * stopPlayNotify -- Stop processing for a playback session
 *
 * This function is called when the metadata stops a recording
 *
 * INPUTS
 *		playConHandle		Metadata Context for the recording
 *
 * OUTPUTS
 *		returns			none
 *
 *      playback context is freed
 *
 ******************************************************************************/

static void stopPlayNotify  (META_CONTEXT           playConHandle)
{
    MW_CONTEXT         *pContext;

	/*
	  Get the Context, returning failure on error.
	 */
    if (getPlayContextByMeta(playConHandle, &pContext) != META_SUCCESS)
	{
        META_PRINT_1  (
			META_MESSAGE_ERROR, 
			"meta_mw stopPlayNotify failed on context %#x", 
			playConHandle);
		return;
	}

    if(pContext->contextHandle != playConHandle)
	{
        META_PRINT_1  (
			META_MESSAGE_ERROR, 
			"meta_mw stopPlayNotify failed on context %#x", 
			playConHandle);
		return;
	}

    META_PRINT_1  (
		moduleDebug, 
		"meta_mw stopPlayNotify Stopping playback on context %#x", 
		playConHandle);

    pContext->contextHandle = META_NULL_HANDLE;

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
static META_STATUS getPlayContextByMeta	(META_CONTEXT		playConHandle,
										 MW_CONTEXT		  **ppPlayContext)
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
 * getRecordContextByMeta -- get Metadata's Context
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
static META_STATUS getRecordContextByMeta	(META_CONTEXT		recConHandle,
											 MW_CONTEXT		  **ppRecContext)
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

#ifdef XTVSER_FEATURE_MDI_C2S
/******************************************************************************
 *
 * allocPreRecContext -- get the first available pre record context 
 *
 * This function returns a pointer to the first available 
 * Pre Record Context Descriptor in the Pre Record Context Descriptor Array.  
 * If it isn't found, an error status is returned.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPreRecordContext	-> Pre Record Context Descriptor if successful
 *
 ******************************************************************************/
 static META_STATUS allocPreRecContext(MW_PRE_CONTEXT **ppPreRecordContext)
 {
	META_STATUS				metaStatus;
	unsigned int			i;
	XBOOL					found;

	metaStatus	= META_SUCCESS;
	found		= XFALSE;

	for (i = 0; (i < META_MAX_CONTEXTS) && (found == XFALSE); i++)
	{
		if (preRecordContext[i].state == MW_PRE_CONTEXT_UNUSED)
		{
			*ppPreRecordContext = &preRecordContext[i];
			found = XTRUE;
		}
	}
	if (found == XFALSE)
	{
		metaStatus = META_FAILURE;
	}
	return (metaStatus);
 }
#endif

#ifdef XTVSER_FEATURE_MDI_C2S
/******************************************************************************
 *
 * getPreRecContextByXconn -- get the pre record context for a given XCONNECTION
 *
 * This function returns a pointer to Pre Record Context Descriptor, using a 
 * Connection Handle to find it in the Pre Record Context Descriptor Array.  
 * If it isn't found, an error status is returned.
 *
 * INPUTS
 *		connectionHandle			the XCONNECTION
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pPreRecordContext	-> Pre Record Context Descriptor if successful
 *
 ******************************************************************************/
 static META_STATUS getPreRecContextByXconn(XCONNECTION connectionHandle, 
									 MW_PRE_CONTEXT **ppPreRecordContext)
 {
 	META_STATUS				metaStatus;
	unsigned int			i;
	XBOOL					found;

	metaStatus	= META_SUCCESS;
	found		= XFALSE;

	for (i = 0; (i < META_MAX_CONTEXTS) && (found == XFALSE); i++)
	{
		if (	(preRecordContext[i].connectionHandle == connectionHandle)
			&&	(preRecordContext[i].state != MW_PRE_CONTEXT_UNUSED)
			)
		{
			*ppPreRecordContext = &preRecordContext[i];
			found = XTRUE;
		}
	}
	if (found == XFALSE)
	{
		metaStatus = META_FAILURE;
	}
	return (metaStatus);
 }
#endif

#ifdef XTVSER_FEATURE_MDI_C2S
/******************************************************************************
 *
 * getPreRecContextByMeta -- get the pre record context 
 *							 for a given Metadata's Context
 *
 * This function returns a pointer to Pre Record Context Descriptor, using a 
 * Metadata's Contextto find it in the Pre Record Context Descriptor Array.  
 * If it isn't found, an error status is returned.
 *
 * INPUTS
 *		masterConHandle			the Metadata Context Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pPreRecordContext	-> Pre Record Context Descriptor if successful
 *
 ******************************************************************************/
 static META_STATUS getPreRecContextByMeta (META_CONTEXT	 masterConHandle,
											MW_PRE_CONTEXT **ppPreRecordContext)
 {
 	META_STATUS				metaStatus;
	unsigned int			i;
	XBOOL					found;

	metaStatus	= META_SUCCESS;
	found		= XFALSE;

	for (i = 0; (i < META_MAX_CONTEXTS) && (found == XFALSE); i++)
	{
		if (preRecordContext[i].contextHandle == masterConHandle)
		{
			*ppPreRecordContext = &preRecordContext[i];
			found = XTRUE;
		}
	}
	if (found == XFALSE)
	{
		metaStatus = META_FAILURE;
	}
	return (metaStatus);
 }
#endif

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaMwPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat)
{

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO		masterConInfo;


	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no un-configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(META_SUCCESS);
		}
	}
	else
	{
		return(META_SUCCESS);
	}

	META_PRINT_1  (moduleDebug, "%s", helloString);

	META_PRINT_1  (
		moduleDebug, 
		"MetaMwPrintStatus: %u bytes in Memory Allocation Pool.",
		(FreeLongsInPool * sizeof(XULONG)));


	return(MetaTvCorePrintStatus(contextHandle, fullStat));
}
