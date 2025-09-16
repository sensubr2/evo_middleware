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
#include "meta_params.h"
#include "meta_mem.h"


#include "meta_tvc.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_MW_FILE_ID, "META_MW");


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
	"ENCODING_STREAM_AUDIO"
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

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			directoryHandle);

static META_STATUS closeRecordNotify  (META_CONTEXT           masterConHandle);


static META_STATUS openPlayNotify	(META_CONTEXT			playConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			directoryHandle,
									 const char			   *dest_url);

static META_STATUS closePlayNotify  (META_CONTEXT           playConHandle);

static META_STATUS getPlayContextByMeta	(META_CONTEXT				playConHandle,
										MW_CONTEXT				  **ppPlayContext);

static META_STATUS getRecordContextByMeta	(META_CONTEXT				recConHandle,
											 MW_CONTEXT				  **ppRecContext);

/******************** MODULE-LEVEL DATA ***************************************/
static META_REC_STATE_NOTIFY_FUNCS	recNotifyFuncs	= {
															openRecordNotify,
															NULL,
															NULL,
															NULL,
															NULL,
															closeRecordNotify,
															XFALSE /* Do not wait for callback */
														   };

static META_PLAY_STATE_NOTIFY_FUNCS	playNotifyFuncs	= {
																openPlayNotify,
																NULL,
																NULL,
																NULL,
																NULL,
																closePlayNotify,
																XFALSE /* Do not wait for callback */
															   };

/*
  These variables maintain the Memory Allocation Pool.  The Pool is longword-
  aligned, so that data within an allocation will be properly aligned (we hope).
 */
static XULONG				   *MemAllocPool = NULL;

static XULONG					FreeLongsInPool;

static MW_CONTEXT				*playContext;
static MW_CONTEXT				*recordContext;
static XULONG					*PMaxContexts;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaMwInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMwInit");

	META_STATUS				metaStatus;

	META_PRINT_DEBUG_1( "%s", helloString);

#if 0
	MemAllocPool = NULL;
#endif
	FreeLongsInPool = 0U;

#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
	UNUSED_ARGUMENT(TRANSPORT_STREAM_TYPE);
	UNUSED_ARGUMENT(ENCODING_STREAM_TYPE);
#endif

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);


	/*	  Request memory block for palyContext and recordContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(MW_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(MW_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(MW_CONTEXT), (*PMaxContexts * sizeof(MW_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(MW_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(MW_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(MW_CONTEXT), (*PMaxContexts * sizeof(MW_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
#if 0
META_STATUS MetaMwInitMemPool (XULONG allocationSize)
#else
META_STATUS MetaMwInitMemPool (XULONG *memAllocPool, XULONG size)
#endif
{
	META_DEBUG_DEFINE_FUNC("MetaMwInitMemPool");

	META_STATUS metaStatus = META_SUCCESS;
	XULONG			tempMemAllocAddress;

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

#if 0
	metaStatus = MetaTvCoreAllocAllTheMemory(allocationSize, (void**)(&MemAllocPool));
#endif
	MemAllocPool = (XULONG*)tempMemAllocAddress;

	FreeLongsInPool	= size / sizeof(XULONG);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaTvCoreAllocAllTheMemory returned status %d", metaStatus);

META_EXIT_POINT:
	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaMwFreeMemPool (void)
{
	META_STATUS metaStatus;
	metaStatus = META_SUCCESS;

	if (MemAllocPool)
	{
		metaStatus = MetaTvCoreDeallocMemory();
	}

	return metaStatus;
}
/*===========================================================================*/
META_STATUS MetaMwSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMwSecondInit");

	unsigned int		contextIndex;
	MW_CONTEXT		   *pPlayContext;
	MW_CONTEXT		   *pRecordContext;
	META_STATUS			metaStatus;
	unsigned int				i;

	/*	  Allocate and initialize the playContext and recordContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(MW_CONTEXT)), META_NULL_HANDLE, (void **) &playContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(MW_CONTEXT)), META_NULL_HANDLE, (void **) &recordContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for (i = 0U; i < *PMaxContexts; i++)
	{
		playContext[i].contextHandle = META_NULL_HANDLE;
		recordContext[i].contextHandle = META_NULL_HANDLE;
	}

	/*
	  Register for notification of record/play start and stop.
	 */
	metaStatus = MetaRegAppRecordNotify(&recNotifyFuncs);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaRegAppRecordNotify returned status %d", metaStatus);

	metaStatus = MetaRegAppPlayNotify(&playNotifyFuncs);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaRegAppPlayNotify returned status %d", metaStatus);

	for (contextIndex = 0U;
		 contextIndex < *PMaxContexts;
		 contextIndex++)
	{
		pPlayContext = &(playContext[contextIndex]);
		pRecordContext = &(recordContext[contextIndex]);

		pPlayContext->contextHandle         = META_NULL_HANDLE;
		pPlayContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pPlayContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
		pPlayContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pPlayContext->videoPid				= META_INVALID_PID;
		pPlayContext->audioPid				= META_INVALID_PID;
		pPlayContext->pcrPid				= META_INVALID_PID;

		pRecordContext->contextHandle			= META_NULL_HANDLE;
		pRecordContext->transportStreamType		= META_TRANSPORT_STREAM_UNDEF;
		pRecordContext->encodingStreamType		= META_ENCODING_STREAM_UNDEF;
		pRecordContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pRecordContext->videoPid				= META_INVALID_PID;
		pRecordContext->audioPid				= META_INVALID_PID;
		pRecordContext->pcrPid					= META_INVALID_PID;
	}

META_EXIT_POINT:
	return(metaStatus);
}

#ifdef META_BUILD_IXTV

/*===========================================================================*/
META_STATUS MetaMwSetPositionByTime	(XCONNECTION			connectionHandle,
									 META_TIME				timeMilli)
{
	META_DEBUG_DEFINE_FUNC("MetaMwSetPositionByTime");

	XLONG						timeHigh;
	XULONG						timeLow;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	META_PRINT_DEBUG_2( "MetaMwSetPositionByTime(xcon=%u, time=%s) ...\n",
				  connectionHandle,
				  MetaUtlXi64ToHex(timeMilli, hex64Buffer));

    XI64GetLong(&timeMilli, &timeHigh, &timeLow);
	if ((timeHigh != 0) || ((XLONG) timeLow < 0))
	{
		META_PRINT_FATAL_1( "MetaMwSetPositionByTime: Time %s too large for PSC!",
					  MetaUtlXi64ToHex(timeMilli, hex64Buffer));
		return(META_FAILURE);
	}

#if UNTIL_WE_NEED_IXTV_TO_WORK
	if ((xStatus = XPVR_SetPosition(connectionHandle, XPOSITION_OFFSET_START, (XLONG) timeLow)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_1( "MetaMwSetPositionByTime: XPVR_SetPosition returned status %u!",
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
		META_PRINT_FATAL_1( "MetaMwSetPositionByTime: PVR_GetSpeed returned status %u!",
					  xStatus);
		return(META_FAILURE);
	}
	if ((xStatus = PVR_SetSpeed (XCONNID_PLAY1, &speed)) != XSTATUS_OK) {
		META_PRINT_FATAL_1( "MetaMwSetPositionByTime: PVR_SetSpeed returned status %u!",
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
	META_DEBUG_DEFINE_FUNC("MetaMwGetPid");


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
			META_PRINT_FATAL_1( "meta_mw MetaMwGetPid can't find record Descriptor for con 0x%lx!",
						contextHandle);
			return(metaStatus);
		}
	}
	else
	{
		if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "meta_mw MetaMwGetPid can't find play Descriptor for con 0x%lx!",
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
			/*
				Note that this gets only the FIRST audio pid, even if there are
				multiple audio pids!
			*/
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
						Note that MetaTvCoreGetXconPid gets only the FIRST audio pid,
						even if there are multiple audio pids!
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
META_STATUS MetaMwSetPid	(META_CONTEXT			masterConHandle,
							 META_PID_TYPE			pidType,
							 META_PID			    pid)
{
	META_DEBUG_DEFINE_FUNC("MetaMwSetPid");

	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

	/*
	Get the Descriptor for the Context.
	*/
	metaStatus = META_SUCCESS;

	if (META_IS_MASTER_HANDLE(masterConHandle))
	{
		if ((metaStatus = getRecordContextByMeta(masterConHandle, &pContext)) != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"meta_mw MetaMwSetPid can't find record "
						"descriptor for con 0x%lx, status=%d",
						masterConHandle,
						metaStatus
						);
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}
	}
	else
	{
		/*
			Should never arrive here b/c this function is only called in
			record, and thus must be called with the master context handle
		*/
		META_PRINT_FATAL_1( "meta_mw MetaMwSetPid "
						"called with context 0x%lx that is not master",
							masterConHandle);
		metaStatus = META_FAIL_INVALID_CONTEXT;
	}

	if (metaStatus == META_SUCCESS)
	{
		switch (pidType)
		{
			case META_VIDEO_PID:
				/* The variable pContext was been initialized */
				/*lint -save -e644 */
				pContext->videoPid = pid;
				/*lint +e644 */
				break;
			case META_AUDIO_PID:
				/* The variable pContext was been initialized */
				/*lint -save -e644 */
				pContext->audioPid = pid;
				/*lint +e644 */
				break;
			case META_PCR_PID:
				pContext->pcrPid = pid;
				break;
			default:
				META_PRINT_FATAL_2(
							"meta_mw MetaMwSetPid got invalid pid type %d for con 0x%lx!",
							pidType,
							masterConHandle
							);
				metaStatus = META_FAILURE;
				break;
		}
	}

	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMwGetTimeSec	(XULONG                *pTimeSec)
{
	return(MetaTvCoreGetTimeSec(pTimeSec));
}


/*===========================================================================*/
META_STATUS MetaMwGetAnsiTime	(void				   *pAnsiTimeData,
								 XULONG                *pDataLen,
								 META_ANSI_TYPE_DATA   *pdataType)
{
	return(MetaTvCoreGetAnsiTime(pAnsiTimeData, pDataLen, pdataType));
}


/*===========================================================================*/
META_STATUS MetaMwMemAlloc	(XULONG					bytesToAlloc,
							 void				  **ppBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaMwMemAlloc");

	XULONG						longsToAlloc;

	/*
	  Round the allocation up to a longword boundary, and check that we have
	  enough available.
	 */
	longsToAlloc = (bytesToAlloc + (sizeof(XULONG) - 1U)) / sizeof(XULONG);
	if (longsToAlloc > FreeLongsInPool)
	{
		META_PRINT_FATAL_2( "MetaMwMemAlloc: Can't allocate %lu bytes; only %lu available!",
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
/*Added the definition of print10 since compiling in debug mode will give a compilation error for the reason that
definition of NDS_OS_Print10 when called from MetaMwPrint will not be found; As such MetaMwPrint is not at all used
in our case since we will be using xdebugs for all logging purposes rather than using MetaUtlPrintf*/
int NDS_OS_Print10(char* format, V10 parm)
{
    printf(format, parm);
}


/*===========================================================================*/
META_STATUS MetaMwPrint	(char				   *printString)
{
	V10				printParms;

	printParms[0] = printString;
	NDS_OS_Print10("%s\r\n", printParms);

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaMwGetTransportStreamType (META_CONTEXT			contextHandle,
										  META_TRANSPORT_STREAM_TYPE		*pTSType)
{
	META_DEBUG_DEFINE_FUNC("MetaMwGetTransportStreamType");

	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "meta_mw MetaMwGetTransportStreamType can't find record Descriptor for con 0x%lx!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "meta_mw MetaMwGetTransportStreamType can't find play Descriptor for con 0x%lx!",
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
				META_PRINT_DEBUG_1( "meta_mw: Transport Stream Type = %s.",
						TRANSPORT_STREAM_TYPE[*pTSType]);
				pContext->transportStreamType = *pTSType;
			}
		}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMwGetEncodingStreamType	(META_CONTEXT			contextHandle,
    							         META_ENCODING_STREAM_TYPE		*pEncType)
{
	META_DEBUG_DEFINE_FUNC("MetaMwGetEncodingStreamType");

	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;


		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "meta_mw MetaMwGetEncodingStreamType can't find record Descriptor for con 0x%lx!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "meta_mw MetaMwGetEncodingStreamType can't find play Descriptor for con 0x%lx!",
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
				META_PRINT_DEBUG_1( "meta_mw: Encoding Stream Type = %s.",
						ENCODING_STREAM_TYPE[*pEncType]);
				pContext->encodingStreamType = *pEncType;
			}
		}

	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMwSetEncodingStreamType	(META_CONTEXT			masterConHandle,
    							         META_ENCODING_STREAM_TYPE	 encType)
{
	META_DEBUG_DEFINE_FUNC("MetaMwSetEncodingStreamType");

	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

	metaStatus = META_SUCCESS;

	/*
	Get the Descriptor for the Context.
	*/
	if (META_IS_MASTER_HANDLE(masterConHandle))
	{
		if ((metaStatus = getRecordContextByMeta(masterConHandle, &pContext)) != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"meta_mw MetaMwGetEncodingStreamType can't find record "
						"descriptor for con 0x%lx, status=%d",
						masterConHandle,
						metaStatus
						);
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}
	}
	else
	{
		/*
			Should never arrive here b/c this function is only called in
			record, and thus must be called with the master context handle
		*/
		META_PRINT_FATAL_1( "meta_mw MetaMwSetEncodingStreamType "
						"called with context 0x%lx that is not master",
							masterConHandle);
		metaStatus = META_FAIL_INVALID_CONTEXT;
	}

	/*
		Set the stream type in context handle
	*/
	if (metaStatus == META_SUCCESS)
	{
		/* the variable pContext was been initialized */
		/*lint -save -e644*/
		pContext->encodingStreamType = encType;
		/*lint +e644 */
		META_PRINT_DEBUG_1( "meta_mw: Encoding Stream Type = %s.",
						ENCODING_STREAM_TYPE[encType]);
	}

	return(metaStatus);
}



/*===========================================================================*/
META_STATUS MetaMwGetStreamProperties   (META_CONTEXT			contextHandle,
										 META_STREAM_PROPERTIES		*pProperties)
{
	META_DEBUG_DEFINE_FUNC("MetaMwGetStreamProperties");

	META_STATUS		metaStatus;
	MW_CONTEXT	   *pContext;

		/*
		Get the Descriptor for the Context.
		*/
		if (META_IS_MASTER_HANDLE(contextHandle))
		{
			if ((metaStatus = getRecordContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "meta_mw MetaMwGetStreamProperties can't find record Descriptor for con 0x%lx!",
							contextHandle);
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = getPlayContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "meta_mw MetaMwGetStreamProperties can't find play Descriptor for con 0x%lx!",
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
				META_PRINT_DEBUG_1( "meta_mw: obtained stream properties = %d",
						*pProperties);
				pContext->streamProperties = *pProperties;
			}
		}

	return(metaStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * openRecordNotify -- start processing for a recording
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

static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url)
{
	META_DEBUG_DEFINE_FUNC("openRecordNotify");

	MW_CONTEXT				*pRecContext;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_STATUS				metaStatus;

	META_PRINT_DEBUG_1( "meta_mw openRecordNotify (con=0x%lx) ...",
				  masterConHandle);

	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
											masterConHandle,
											XTRUE,
											&masterConInfo);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_mw openRecordNotify can't get master context info for con 0x%lx!",
					masterConHandle);
	}

	/*
	Get the Descriptor for the Context.
	*/
	if(		(metaStatus == META_SUCCESS)
		&&	(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
	  )
	{
		metaStatus = getRecordContextByMeta(masterConHandle, &pRecContext);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "meta_mw openRecordNotify can't find record Descriptor for con 0x%lx!",
						masterConHandle);
		}
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
	  )
	{

		/* the variable pRecContext was been initialized */
		/*lint -save -e644*/
		pRecContext->contextHandle          = masterConHandle;
		/*lint +e644 */
		pRecContext->connectionHandle		= connectionHandle;
		pRecContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
		pRecContext->encodingStreamType		= META_ENCODING_STREAM_UNDEF;
		pRecContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
		pRecContext->videoPid				= META_INVALID_PID;
		pRecContext->pcrPid					= META_INVALID_PID;
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * closeRecordNotify -- Stop processing for a recording session
 *
 * This function is called when the metadata stops a recording
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *
 *		actionType		    action type for this context
 *
 * OUTPUTS
 *		returns			none
 *
 *      record context is freed
 *
 ******************************************************************************/

static META_STATUS closeRecordNotify  (META_CONTEXT           masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("closeRecordNotify");

    MW_CONTEXT				*pContext;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_STATUS				metaStatus;

	META_PRINT_DEBUG_1( "meta_mw closeRecordNotify (con=0x%lx) ...",
				  masterConHandle);

	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
											masterConHandle,
											XTRUE,
											&masterConInfo);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_mw closeRecordNotify can't get master context info for con 0x%lx!",
					masterConHandle);
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if(		(metaStatus == META_SUCCESS)
		&&	(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
	  )
	{
		metaStatus = getRecordContextByMeta(masterConHandle, &pContext);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "meta_mw closeRecordNotify failed on context 0x%lx", masterConHandle);
		}
	}

	/* the variable pContext was been initialized */
	/*lint -save -e644*/
	if(		(metaStatus == META_SUCCESS)
		&&	(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
		&&	(pContext->contextHandle != masterConHandle)
	  )
	/*lint +e644 */
	{
        META_PRINT_DEBUG_1( "meta_mw closeRecordNotify failed on context 0x%lx", masterConHandle);
		metaStatus = META_FAILURE;
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
	  )
	{
		META_PRINT_DEBUG_1( "meta_mw closeRecordNotify Stopping record on context 0x%lx", masterConHandle);

	    pContext->contextHandle = META_NULL_HANDLE;
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * openPlayNotify -- notification function for start of Playback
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

static META_STATUS openPlayNotify	(META_CONTEXT			playConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			directoryHandle,
									 const char			   *dest_url)
{
	META_DEBUG_DEFINE_FUNC("openPlayNotify");

	MW_CONTEXT	   *pPlayContext;
	META_STATUS		metaStatus;

	META_PRINT_DEBUG_1( "meta_mw openPlayNotify context 0x%lx", playConHandle);
	/*
	Get the Descriptor for the Context.
	*/
	if ((metaStatus = getPlayContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_mw openPlayNotify can't find play Descriptor for con 0x%lx!",
					playConHandle);
		return(metaStatus);
	}

	pPlayContext->contextHandle         = playConHandle;
	pPlayContext->connectionHandle		= connectionHandle;
	pPlayContext->transportStreamType	= META_TRANSPORT_STREAM_UNDEF;
	pPlayContext->encodingStreamType	= META_ENCODING_STREAM_UNDEF;
	pPlayContext->streamProperties		= META_STREAM_PROPERTIES_NONE;
	pPlayContext->videoPid				= META_INVALID_PID;
	pPlayContext->pcrPid				= META_INVALID_PID;

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * closePlayNotify -- Stop processing for a playback session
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

static META_STATUS closePlayNotify  (META_CONTEXT           playConHandle)
{
	META_DEBUG_DEFINE_FUNC("closePlayNotify");

    MW_CONTEXT         *pContext;
	META_STATUS			metaStatus;

	META_PRINT_DEBUG_1( "meta_mw closePlayNotify context 0x%lx", playConHandle);
	/*
	  Get the Context, returning failure on error.
	*/
	if ((metaStatus = getPlayContextByMeta(playConHandle, &pContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "meta_mw closePlayNotify failed on context 0x%lx", playConHandle);
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(pContext->contextHandle != playConHandle)
	  )
	{
        META_PRINT_DEBUG_1( "meta_mw closePlayNotify failed on context 0x%lx", playConHandle);
		metaStatus = META_FAILURE;
	}

	if(metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_1( "meta_mw closePlayNotify Stopping playback on context 0x%lx", playConHandle);

		pContext->contextHandle = META_NULL_HANDLE;
	}

	return(metaStatus);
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

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaMwPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaMwPrintStatus");


	META_PRINT_DEBUG_1( "%s", helloString);

	META_PRINT_DEBUG_1( "MetaMwPrintStatus: %lu bytes in Memory Allocation Pool.\n",
				  (FreeLongsInPool * sizeof(XULONG)));


	return(MetaTvCorePrintStatus(contextHandle, fullStat));
}
#endif

