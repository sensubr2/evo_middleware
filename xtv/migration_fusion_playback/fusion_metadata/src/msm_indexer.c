/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"msm_indexer.c"
#endif

/******************************************************************************\
\Include files
\******************************************************************************/
#include <string.h>
#include "porting.h"
#include "msm_indexer.h"
#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_var.h"
#include "meta_prp.h"
#include "meta_sup.h"
#include "meta_mw.h" /* for meta_ind.h */
#include "meta_ind.h"
#include "msm_indexer_int.h"
#ifndef META_BUILD_CUNIT
#include "msm_control.h"
#endif
#include "meta_mfs_int.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_MSM_INDEXER_FILE_ID, "MSM_INDEXER");

/* in order to enable full module debug (trace)*/
#if 0
#define META_FULL_MODULE_DEBUG
#undef META_PRINT_TRACE_0
#undef META_PRINT_TRACE_1
#undef META_PRINT_TRACE_2
#undef META_PRINT_TRACE_3
#undef META_PRINT_TRACE_4
#undef META_PRINT_TRACE_5
#undef META_PRINT_TRACE_6
#undef META_PRINT_TRACE_7
#undef META_PRINT_TRACE_8
#define META_PRINT_TRACE_0(text)									XDEBUG_TRACE1_0(text)
#define META_PRINT_TRACE_1(text, p1)								XDEBUG_TRACE1_1(text, p1)
#define META_PRINT_TRACE_2(text, p1, p2)							XDEBUG_TRACE1_2(text, p1, p2)
#define META_PRINT_TRACE_3(text, p1, p2, p3)						XDEBUG_TRACE1_3(text, p1, p2, p3)
#define META_PRINT_TRACE_4(text, p1, p2, p3, p4)					XDEBUG_TRACE1_4(text, p1, p2, p3, p4)
#define META_PRINT_TRACE_5(text, p1, p2, p3, p4, p5)				XDEBUG_TRACE1_5(text, p1, p2, p3, p4, p5)
#define META_PRINT_TRACE_6(text, p1, p2, p3, p4, p5, p6)			XDEBUG_TRACE1_6(text, p1, p2, p3, p4, p5, p6)
#define META_PRINT_TRACE_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_TRACE1_7(text, p1, p2, p3, p4, p5, p6, p7)
#define META_PRINT_TRACE_8(text, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_TRACE1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#endif

#define INVALID_OFFSET	(-1)

#define MASTER_PLAY_BIT	(0x00008000U)  /* If this bit in 1 in the index handle then
it is a play index, otherwise it is a master
index
*/

#define IS_MASTER_CONTEXT(index_handle)	(((index_handle) & MASTER_PLAY_BIT) == 0x0U)

#define IS_PLAY_CONTEXT(index_handle)	(((index_handle) & MASTER_PLAY_BIT) == MASTER_PLAY_BIT)

#define DATA_SIZE		(1000U)

typedef enum _ASSIGNMET_NOTIFICATION_TYPE
{
	ASSIGNMET_NOTIFICATION_TYPE_INVALID = 0,
	ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT,
	ASSIGNMET_NOTIFICATION_TYPE_STORED,
	ASSIGNMET_NOTIFICATION_TYPE_LAST
} ASSIGNMET_NOTIFICATION_TYPE;

typedef enum SRC_TYPE_TAG
{
	SRC_TYPEUndefined	= 0,
	SRC_TYPEMcmMediaconnHandle,
	SRC_TYPEMsmMfsShrecHandle,
	SRC_TYPERelativeLastValue
} SRC_TYPE;

typedef union SRC_TAG
{
	MCM_MEDIACONN_HANDLE	MCMHandle;
	MSM_MFS_SHREC_HANDLE	shrecHandle;
} SRC;

typedef struct INDEX_MASTER_DATA_TAG
{
	MSM_INDEXER_HANDLE			indexHandle;
	META_VARIABLE				varHandle;
	MSM_INDEXER_CLOSE_LISTENER	closeListener;
	MSM_INDEXER_USER_COOKIE     cookie;
	MSM_INDEXER_INDEX_TYPE		indexType;
	META_PACKET_NUM				lastPktBeforePadding;
	META_PACKET_NUM				recordInitialPacket;
	META_PACKET_NUM				truncatePacket;
	uint32_t					onHoldDataLength;
	uint8_t						*pOnHoldData;
		/*
			the onHold is used to cache the assignment data before the streaming
			is started, and enable storing only last assignment that received
			at the prepare stage.
		*/
} INDEX_MASTER_DATA;

typedef struct INDEX_PLAY_DATA_TAG
{
	MSM_INDEXER_HANDLE				indexHandle;
	META_VARIABLE					varHandle;
	MSM_INDEXER_ASSIGNMENT_LISTENER assignInEffectListener;
	MSM_INDEXER_USER_COOKIE         assignInEffectCookie;
	MSM_INDEXER_ASSIGNMENT_LISTENER newAssignStoredListener;
	MSM_INDEXER_USER_COOKIE         newAssignStoredCookie;
#ifdef META_AD_SMART
	MSM_INDEXER_CACHE_WINDOW_LISTENER	cacheWindowListener;
	MSM_INDEXER_USER_COOKIE				cacheWindowCookie;
#endif
} INDEX_PLAY_DATA;

typedef struct
{
	META_CONTEXT			masterConHandle;    /* The master context handle */
	SRC_TYPE				srcType;
	SRC						src;
	INDEX_MASTER_DATA	   *aIndexMasterData;
	MSM_INDEXER_HANDLE      handleCount;
	XBOOL					shouldCloseDescriptor; /* Used to synchronize between MSMIndexerCloseRecord
												   and MSM_INDEXER_CloseIndex */
	XBOOL					bStreamingStarted;
} INDEXER_MASTER_CONTEXT;

typedef struct
{
	META_CONTEXT					playConHandle;		/* The play context handle */
	SRC_TYPE						srcType;
	SRC								src;
	INDEX_PLAY_DATA		   		   *aIndexPlayData;
	MSM_INDEXER_HANDLE      		handleCount;
	XBOOL							shouldCloseDescriptor; /* Used to synchronize between MSMIndexerClosePlayback
												   and MSM_INDEXER_CloseIndex */
} INDEXER_PLAY_CONTEXT;

#ifndef META_NON_DEBUG
static const char	*gaIndextypesStrings[] = {
	"MSM_INDEXER_INDEX_TYPE_INVALID",
		"MSM_INDEXER_INDEX_TYPE_GENERAL",
		"MSM_INDEXER_INDEX_TYPE_PACKET_TIME_NOT_AWARE",
		"MSM_INDEXER_INDEX_TYPE_LAST"};
#endif

/******************************************************************************\
\LOCAL FUNCTION PROTOTYPES
\******************************************************************************/
static META_STATUS memoryRequest 		(void);

static META_STATUS allocPlayContext (	META_CONTEXT				playConHandle,
										MCM_MEDIACONN_HANDLE		MCMHandle,
										INDEXER_PLAY_CONTEXT	   *pPlayContext);

static SYSTEM_STATUS openOrCreateRecordIndex (
		INDEXER_MASTER_CONTEXT	*pMasterContext,
		const uint8_t			*pIndex_name,
		MSM_INDEXER_INDEX_TYPE  indexType,
		MSM_INDEXER_HANDLE		*pIndex_handle);

static SYSTEM_STATUS setNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
	uint32_t				dataLength,
	const uint8_t	   		*pData,
	xint64_t				positionByPacket,
	bool					bCheckIndexType);

static SYSTEM_STATUS setAssignmentByPacketNotAbsolute
	(MSM_INDEXER_HANDLE	index_handle,
	XI64				positionByPacket,
	uint32_t			dataLength,
	const uint8_t	   *pData);

SYSTEM_STATUS getAssignmentsByPacket (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool						bSkipAssignInEffect,
	bool						bDirectionForward,
	bool						bRetriveAssignmentsTime,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturnedAssignmentsCount);

SYSTEM_STATUS getAssignmentByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			indexHandle,
	META_PACKET_NUM				positionByPacket,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment);

SYSTEM_STATUS getAssignmentAndTimeByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			indexHandle,
	META_PACKET_NUM				positionByPacket,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment);

static META_STATUS handleRecordCloseIndex(MSM_INDEXER_HANDLE	index_handle);

static META_STATUS handleRecordCloseIndexByCon(
	INDEXER_MASTER_CONTEXT *pMasterContext,
	int						indexOffset);

static void resetRecordCloseIndex(
	const INDEXER_MASTER_CONTEXT *pMasterContext,
	int						indexOffset);

static META_STATUS handlePlayCloseIndex(MSM_INDEXER_HANDLE	indexHandle);

static void initIndexHandleCount(META_CONTEXT		  contextHandle,
	MSM_INDEXER_HANDLE  *pIndexHandle);

static SYSTEM_STATUS getAssignmentByPacket (
	const META_CONTEXT			playConHandle,
	META_VARIABLE				varHandle,
	META_PACKET_NUM				assignPacket,
	MSM_INDEXER_ASSIGNMENT		*pAssignment);

#ifdef META_AD_SMART
static META_STATUS getAssignDataByAssignHandle(
						const INDEXER_PLAY_CONTEXT *const pPlayContext,
						META_ASSIGNMENT 				assignHandle,
						XBOOL							bReadFromDiskAllowed,
						SYSTEM_STATUS					*pMsmStatus,
						META_PACKET_NUM 				*pPositionByPacket,
						uint32_t						*pDataLength,
						uint8_t 						*pData);
#endif

static META_STATUS getAssignmentData(
					const META_CONTEXT		playConHandle,
					META_ASSIGNMENT			assignHandle,
					bool					bGetAssignmentTime,
					SYSTEM_STATUS			*pMsmStatus,
					MSM_INDEXER_ASSIGNMENT	*pAssignment);

static META_STATUS getVarNameAndGroupFromOldFormat(
									META_CONTEXT		 playConHandle,
									uint8_t				*pOldIndexName,
									uint8_t				 aNewIndexName[],
									META_GROUP  		*pParentGroup);

static SYSTEM_STATUS registerAssignmentListenerByType(
									MSM_INDEXER_HANDLE					indexHandle,
									MSM_INDEXER_ASSIGNMENT_LISTENER		assignListener,
									MSM_INDEXER_USER_COOKIE				cookie,
									ASSIGNMET_NOTIFICATION_TYPE			notificationType);

static SYSTEM_STATUS unRegisterAssignmentListenerByType(
									MSM_INDEXER_HANDLE					indexHandle,
									ASSIGNMET_NOTIFICATION_TYPE			notificationType);

static void fnVarAssignInEffectNotify	(	META_CONTEXT		playConHandle,
											META_VARIABLE		variableHandle,
											META_ASSIGNMENT		assignHandle);

static void fnVarNewAssignStoredNotify	(	META_CONTEXT		playConHandle,
											META_VARIABLE		variableHandle,
											META_ASSIGNMENT		assignHandle);

#ifdef META_AD_SMART
static void fnVarBufferNotify	(META_CONTEXT playConHandle, META_VARIABLE variableHandle);
#endif

static void fnVarAssignInEffectNotifyCallback(	META_CONTEXT				playConHandle,
												META_VARIABLE				variableHandle,
												META_ASSIGNMENT				assignHandle);

static void fnVarNewAssignStoredCallback(	META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle,
											META_ASSIGNMENT				assignHandle);

static void handleAssignNotifyCallback(	META_CONTEXT				playConHandle,
										META_VARIABLE				variableHandle,
										META_ASSIGNMENT				assignHandle,
										ASSIGNMET_NOTIFICATION_TYPE	notificationType);

#ifdef META_AD_SMART
static void fnBufWindowNotifyCallback(	META_CONTEXT			playConHandle,
										META_VARIABLE			variableHandle);
#endif

static META_STATUS opMasterContextArrays	(INDEXER_MASTER_CONTEXT	   *pMasterContext,
	OP_CONTEXT_ARRAY			op);

static META_STATUS opPlayContextArrays	(INDEXER_PLAY_CONTEXT	   *pPlayContext,
	OP_CONTEXT_ARRAY			op);

static META_STATUS getMasterContextByMetaContext	(META_CONTEXT			  masterConHandle,
	INDEXER_MASTER_CONTEXT **ppMasterContext);

static META_STATUS getPlayContextByMetaContext	(META_CONTEXT			  playConHandle,
	INDEXER_PLAY_CONTEXT   **ppPlayContext);

static META_STATUS getMasterContextByIndexHandle	(MSM_INDEXER_HANDLE		  indexHandle,
	INDEXER_MASTER_CONTEXT **ppMasterContext,
	int					 *pIndexOffset,
	XBOOL				 *bRecordIndexOpened);

static META_STATUS getPlayContextByIndexHandle	(MSM_INDEXER_HANDLE		  indexHandle,
	INDEXER_PLAY_CONTEXT   **ppPlayContext,
	int					 *pIndexOffset);
static int getIndexOffsetByVarHandleAndMasterCon	(
	META_VARIABLE						varHandle,
	const INDEXER_MASTER_CONTEXT *const	pMasterContext);


static int getIndexOffsetByIndexHandleAndMasterCon(
	MSM_INDEXER_HANDLE						indexHandle,
	const INDEXER_MASTER_CONTEXT *const	pMasterContext);

static int getIndexOffsetByIndexHandleAndPlayCon
	(MSM_INDEXER_HANDLE					indexHandle,
	const INDEXER_PLAY_CONTEXT *const	pPlayContext);

#ifdef META_AD_SMART
static int getIndexOffsetByVarHandleAndPlayCon
	(META_VARIABLE						varHandle,
	const INDEXER_PLAY_CONTEXT *const	pPlayContext);
#endif

void fnTruncateNotify	(META_CONTEXT			masterConHandle,
					 	 META_PACKET_NUM		truncatePacket);

#ifdef META_AD_SMART
static SYSTEM_STATUS getNextAssignmentDataAfterPacket(
							MSM_INDEXER_HANDLE			index_handle,
							META_PACKET_NUM				currentAssignPacket,
							META_PACKET_NUM				*pNextAssignPacket,
							META_VALUE_LENGTH			*pValueLength,
							void						*pValueBuffer);
#endif

#ifdef META_AD_SMART
static SYSTEM_STATUS getPrevAssignmentDataBeforePacket (
						MSM_INDEXER_HANDLE			index_handle,
						META_PACKET_NUM				currentAssignPacket,
						META_PACKET_NUM				*pPrevAssignPacket,
						META_VALUE_LENGTH			*pValueLength,
						void						*pValueBuffer);
#endif

#ifdef META_AD_SMART
static SYSTEM_STATUS getAssignmentDataAtPacket (
						MSM_INDEXER_HANDLE			index_handle,
						META_PACKET_NUM				currentAssignPacket,
						META_PACKET_NUM				*pReturnedAssignPacket,
						META_VALUE_LENGTH			*pValueLength,
						void						*pValueBuffer);
#endif

static SYSTEM_STATUS getBoundariesByHandle(	const MSM_INDEXER_HANDLE		indexHandle,
											const MSM_INDEXER_ASSIGN_HANDLE	*pAssignHandle,
											const bool						bBeforeHandle,
											MSM_INDEXER_BOUNDARY			*pEndBoundary,
											MSM_INDEXER_BOUNDARY			*pStartBoundary);

static META_STATUS recordRunningNotify	(META_CONTEXT		masterConHandle);

static META_STATUS storeOnHoldAssignments(
						const INDEXER_MASTER_CONTEXT	   *pMasterContext);

#ifdef META_AD_SMART
static META_STATUS isInPlayBoundaries(	META_CONTEXT			playConHandle,
										META_PACKET_NUM 		requestedPacket);
#endif

#ifdef META_AD_SMART
static SYSTEM_STATUS getSegmentBoundary(META_CONTEXT			playConHandle,
										const bool					*pbStartSegmentSuspected,
										const META_PACKET_NUM 		*pRequestedPacket,
										META_PACKET_NUM 			*pBoundaryPacket);
#endif

/******************************************************************************\
\MODULE-LEVEL DATA
\******************************************************************************/

static INDEXER_MASTER_CONTEXT		*IndexerMasterContext;
static INDEXER_PLAY_CONTEXT			*IndexerPlayContext;
static XULONG						*PMaxContexts;

static META_OS_SEMAPHORE	semaphore = NULL;
static META_VARIABLE		MaxNumOfVars;
static XULONG				MaxAssignSize;  /* maximum size of assignment (ValueWinWid in meta_var)*/

static uint8_t				dataBuffer[DATA_SIZE];

static META_REC_RUNNING_NOTIFY_FUNCS	recRunningNotifyFuncs = {
	recordRunningNotify
};

/******************************************************************************\
\Functions bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
msm_indexer_int.h functions
\*----------------------------------------------------------------------------*/
#ifdef META_BUILD_CUNIT
static void xint64_t_to_XI64(XI64 * a,XI64 *  b )
{
	*b=*a;
}

static void XI64_to_xint64_t(XI64 * a,XI64 *  b )
{
	*b=*a;
}

static int xint64_t_cmp(XI64 * a,XI64 *  b )
{
	return memcmp(a, b, sizeof(XI64));
}

#endif

/******************************************************************************
*
* MSMIndexerInit --
*
* This function is called at init
*
* INPUTS
*		maxVars			maximum number or variable (per recording)
*		maxAssignSize	maximum size of assignment
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

META_STATUS	MSMIndexerInit(META_VARIABLE	maxVars, XULONG maxAssignSize)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerInit");
	META_STATUS		metaStatus;

	META_PRINT_DEBUG_0 ("starting...");

	MaxNumOfVars	= maxVars;
	MaxAssignSize	= maxAssignSize;

	metaStatus = MetaRegAppRecordRunningNotify	(&recRunningNotifyFuncs);

	metaStatus = MetaRegTruncateNotify(fnTruncateNotify);

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for IndexerMasterContext and IndexerPlayContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(INDEXER_MASTER_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(INDEXER_MASTER_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(INDEXER_MASTER_CONTEXT), (*PMaxContexts * sizeof(INDEXER_MASTER_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(INDEXER_PLAY_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(INDEXER_PLAY_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(INDEXER_PLAY_CONTEXT), (*PMaxContexts * sizeof(INDEXER_PLAY_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	/* Create semaphore */
	if (NDS_OS_CreateSemaphore (&semaphore, 1) != NDS_OS_STATUS_OK)
	{
		metaStatus = META_FAIL_RTOS;
	}

	/* mark the needed memory per connection type*/
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = memoryRequest();

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_0 ("memoryRequest failed");
		}
	}

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MSMIndexerSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerSecondInit");

	META_STATUS 				status;
	unsigned int				i;

	/*	  Allocate and initialize the IndexerMasterContext & IndexerPlayContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(INDEXER_MASTER_CONTEXT)), META_NULL_HANDLE, (void **) &IndexerMasterContext);
	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	status = META_MEM_ALLOC((*PMaxContexts * sizeof(INDEXER_PLAY_CONTEXT)), META_NULL_HANDLE, (void **) &IndexerPlayContext);
	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for (i = 0U; i < (*PMaxContexts); i++)
	{
		IndexerMasterContext[i].masterConHandle 		= META_NULL_HANDLE;
		IndexerMasterContext[i].srcType 				= SRC_TYPEUndefined;
		IndexerMasterContext[i].handleCount 			= 0U;
		IndexerMasterContext[i].shouldCloseDescriptor	= XFALSE;
		IndexerMasterContext[i].bStreamingStarted		= XFALSE;
		IndexerMasterContext[i].aIndexMasterData		= NULL;


		IndexerPlayContext[i].playConHandle 		= META_NULL_HANDLE;
		IndexerPlayContext[i].srcType				= SRC_TYPEUndefined;
		IndexerPlayContext[i].handleCount			= 0U;
		IndexerPlayContext[i].shouldCloseDescriptor = XFALSE;
		IndexerPlayContext[i].aIndexPlayData		= NULL;
	}

META_EXIT_POINT:
	return (status);
}

/*===========================================================================*/
/** MetaServicesShutdown-  release resources at shut down
 *
 *
 * OUTPUTS
 *   return META_SUCCESS
 *
 */
/*===========================================================================*/
META_STATUS MSMIndexerShutdown(void)
{
	if (semaphore)
	{
		NDS_OS_DestroySemaphore(semaphore);
	}
	return META_SUCCESS;
}

/******************************************************************************
*
* MSMIndexerOpenRecord --
*
*
* INPUTS
*		masterConHandle
*		MCMHandle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

META_STATUS MSMIndexerOpenRecord(META_CONTEXT				masterConHandle,
	MCM_MEDIACONN_HANDLE		MCMHandle)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerOpenRecord");

	META_STATUS					metaStatus;
	INDEXER_MASTER_CONTEXT	   *pMasterContext;

	META_PRINT_DEBUG_2( "masterConHandle 0x%lx, MCM handle %#x",
		masterConHandle,
		MCMHandle);

	if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	{
		/*
		Get an available Master Context Descriptor, returning error if none.
		*/
		metaStatus = getMasterContextByMetaContext(masterConHandle, &pMasterContext);

		/*
		This is always done if there is no error.
		Allocate resources for the master context.
		*/
		if (metaStatus == META_SUCCESS)
		{
			/* the masterConHandle is set before calling the function opMasterContextArrays,
				since the function use it */
			pMasterContext->masterConHandle 		= masterConHandle;

			if ((metaStatus = opMasterContextArrays(pMasterContext, OP_ALLOC)) == META_SUCCESS)
			{
				pMasterContext->srcType					= SRC_TYPEMcmMediaconnHandle;
				pMasterContext->src.MCMHandle			= MCMHandle;
				pMasterContext->shouldCloseDescriptor	= XFALSE;
				pMasterContext->bStreamingStarted		= XFALSE;
				initIndexHandleCount(masterConHandle, &(pMasterContext->handleCount));
			}
			else
			{
				/* rollback */
				pMasterContext->masterConHandle = META_NULL_HANDLE;
			}
		}

		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0( "failed to release semaphore");
			metaStatus	= META_FAIL_RTOS;
		}
	}
	else
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus		= META_FAIL_RTOS;
	}

	return(metaStatus);
}

/******************************************************************************
*
* MSMIndexerRecordForceClose --
*
*
* INPUTS
*		masterConHandle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

META_STATUS MSMIndexerRecordForceClose(META_CONTEXT	masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerRecordForceClose");

	META_STATUS					metaStatus;
	INDEXER_MASTER_CONTEXT	   *pMasterContext;
	int							i;

	META_PRINT_DEBUG_1( "masterConHandle 0x%lx", masterConHandle);

	if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	{
		/*
		Get an available Master Context Descriptor, returning error if none.
		*/
		metaStatus = getMasterContextByMetaContext(masterConHandle, &pMasterContext);

		if(		(metaStatus == META_SUCCESS)
			&&	(pMasterContext->masterConHandle == META_NULL_HANDLE))
		{
			metaStatus = META_FAILURE;

			META_PRINT_WARN_1(
				"masterConHandle 0x%lx "
				"pMasterContext->masterConHandle == NULL",
				masterConHandle);
		}

		if (metaStatus == META_SUCCESS)
		{
			for(i = 0 ; i < (int)(MaxNumOfVars); ++i)
			{
				if (META_NULL_HANDLE != pMasterContext->aIndexMasterData[i].varHandle)
				{
					/* if this index need to be close in force close */
					if (pMasterContext->aIndexMasterData[i].indexType
						!= MSM_INDEXER_INDEX_TYPE_PACKET_TIME_NOT_AWARE )
					{
						/*
						If a close listener has been registered, notify the client,
						else this is an error, there must be a registration
						function for such indices. Close the index anyway.
						*/
						if (pMasterContext->aIndexMasterData[i].closeListener != NULL)
						{
							META_PRINT_DEBUG_3(
								"masterConHandle 0x%lx"
								" indexHandle=%#x for varHandle=%#x close index",
								masterConHandle,
								pMasterContext->aIndexMasterData[i].indexHandle,
								pMasterContext->aIndexMasterData[i].varHandle);

							(*pMasterContext->aIndexMasterData[i].closeListener) (
								pMasterContext->aIndexMasterData[i].indexHandle,
								pMasterContext->aIndexMasterData[i].cookie);

							metaStatus = handleRecordCloseIndexByCon(pMasterContext,i);
						}
						else
						{
							META_PRINT_WARN_3(
								"masterConHandle 0x%lx"
								" indexHandle=%#x  no close listener is "
								"registered, not closing index=%#x",
								masterConHandle,
								pMasterContext->aIndexMasterData[i].indexHandle,
								pMasterContext->aIndexMasterData[i].varHandle);
						}

					}
					else
					{
						META_PRINT_DEBUG_3(
							"masterConHandle 0x%lx"
							" indexHandle=%#x for varHandle=%#x, ignore force close",
							masterConHandle,
							pMasterContext->aIndexMasterData[i].indexHandle,
							pMasterContext->aIndexMasterData[i].varHandle);
					}
				}
			} /* for */

		}

		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0( "failed to release semaphore");
			metaStatus = META_FAIL_RTOS;
		}
	}
	else
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}

/******************************************************************************
*
* MSMIndexerOpenPlayback --
*
*
* INPUTS
*		playConHandle
*		MCMHandle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

META_STATUS MSMIndexerOpenPlayback(META_CONTEXT				playConHandle,
	MCM_MEDIACONN_HANDLE		MCMHandle)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerOpenPlayback");

	META_STATUS					metaStatus;
	INDEXER_PLAY_CONTEXT	   *pPlayContext;

	META_PRINT_DEBUG_2( "playConHandle 0x%lx, MCM handle %#x",
		playConHandle,
		MCMHandle);

	if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	{
		/*
		Get the Play Context
		*/
		metaStatus = getPlayContextByMetaContext(playConHandle, &pPlayContext);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_0(	"failed to get play context !");
		}

		/*
		This is always done if there is no error.
		Allocate resources for the play context
		*/
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = allocPlayContext (	playConHandle,
											MCMHandle,
											pPlayContext);
		}

		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0( "failed to release semaphore");
			metaStatus	= META_FAIL_RTOS;
		}
	}
	else
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus		= META_FAIL_RTOS;
	}

	return(metaStatus);
}

/******************************************************************************
*
* MSMIndexerCloseRecord --
*
*
* INPUTS
*		masterConHandle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

META_STATUS MSMIndexerCloseRecord(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerCloseRecord");

	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	uint32_t				i;
	XBOOL					indexStillActive;

	META_PRINT_DEBUG_1( "masterConHandle 0x%lx", masterConHandle);

	indexStillActive	= XFALSE;
	tempMetaStatus	= META_SUCCESS;

	if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	{
		/*
		Get an available Master Context Descriptor.
		*/
		metaStatus = getMasterContextByMetaContext(masterConHandle, &pMasterContext);

		if (metaStatus == META_SUCCESS)
		{
			if (pMasterContext->aIndexMasterData != NULL)
			{
				for(i = 0U; (i < MaxNumOfVars) && (indexStillActive == XFALSE); i++)
				{
					if (   (pMasterContext->aIndexMasterData[i].indexHandle != MSM_INDEXER_ILLEGAL_HANDLE)
						|| (pMasterContext->aIndexMasterData[i].varHandle	!= META_NULL_HANDLE))
					{
						META_PRINT_WARN_3( "(Context 0x%lx) not all indecies are closed, index_handle %u, var_handle %u",
							masterConHandle,
							pMasterContext->aIndexMasterData[i].indexHandle,
							pMasterContext->aIndexMasterData[i].varHandle);
						indexStillActive	= XTRUE;
					}
				}
			}

			/*
			If there are no allocated indices, clear resources.
			*/
			if(indexStillActive == XFALSE)
			{
				if ((tempMetaStatus = opMasterContextArrays(pMasterContext, OP_DEALLOC)) != META_SUCCESS)
				{
					metaStatus = tempMetaStatus;
				}
				META_PRINT_DEBUG_1( "deallocating context 0x%lx",
					pMasterContext->masterConHandle);
				pMasterContext->masterConHandle = META_NULL_HANDLE;

			}
			/*
			The last close index operation will close the descriptor
			*/
			else
			{
				pMasterContext->shouldCloseDescriptor = XTRUE;
			}
		}

		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0( "failed to release semaphore");
			metaStatus	= META_FAIL_RTOS;
		}
	}
	else
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus		= META_FAIL_RTOS;
	}

	return(metaStatus);
}

/******************************************************************************
*
* MSMIndexerClosePlayback --
*
*
* INPUTS
*		playConHandle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

META_STATUS MSMIndexerClosePlayback(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerClosePlayback");

	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	uint32_t				i;
	XBOOL					indexStillActive;

	META_PRINT_DEBUG_1( "playConHandle 0x%lx",
		playConHandle);

	indexStillActive	= XFALSE;
	tempMetaStatus	= META_SUCCESS;

	if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	{
		/*
		Get Play Context Descriptor.
		*/
		metaStatus = getPlayContextByMetaContext(playConHandle, &pPlayContext);

		if (metaStatus == META_SUCCESS)
		{
			for(i = 0U; (i < MaxNumOfVars) && (indexStillActive == XFALSE); i++)
			{
				if (   (pPlayContext->aIndexPlayData[i].indexHandle != MSM_INDEXER_ILLEGAL_HANDLE)
					|| (pPlayContext->aIndexPlayData[i].varHandle	!= META_NULL_HANDLE))
				{
					META_PRINT_DEBUG_1( "(Context 0x%lx) not all indecies are closed!",
						playConHandle);
					indexStillActive	= XTRUE;
				}
			}

			/*
			If there are no allocated indices, clear resources.
			*/
			if(indexStillActive == XFALSE)
			{
				if ((tempMetaStatus = opPlayContextArrays(pPlayContext, OP_DEALLOC)) != META_SUCCESS)
				{
					metaStatus = tempMetaStatus;
				}
				META_PRINT_DEBUG_1( "deallocating context 0x%lx",
					pPlayContext->playConHandle);
				pPlayContext->playConHandle = META_NULL_HANDLE;
			}
			/*
			The last close index operation will close the descriptor
			*/
			else
			{
				pPlayContext->shouldCloseDescriptor = XTRUE;
			}
		}

		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0( "failed to release semaphore");
			metaStatus	= META_FAIL_RTOS;
		}
	}
	else
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus		= META_FAIL_RTOS;
	}

	return(metaStatus);
}

/******************************************************************************
*
* MSMIndexerNotifingFree -- handling free
*
*	storing the onHold assignments (for free without streaming)
*	and update the descriptor that there is no streaming (for signal loss)
*
* INPUTS
*		masterConHandle		master context handle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

META_STATUS MSMIndexerNotifingFree(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MSMIndexerNotifingFree");

	INDEXER_MASTER_CONTEXT	   *pMasterContext;
	META_STATUS					metaStatus;
	MASTER_CONTEXT_INFO 		masterConInfo;

	META_PRINT_DEBUG_1( "masterConHandle 0x%lx", masterConHandle);

	metaStatus = META_SUCCESS;

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_WARN_3  ("MetaUtlGetMasterContextInfo failed (status= %d %s), context 0x%lx",
							metaStatus,
							MetaUtlStatusToString(metaStatus),
							masterConHandle);
		return(metaStatus);
	}

	if	(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
	    if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	    {
		    metaStatus = getMasterContextByMetaContext(masterConHandle, &pMasterContext);

		    if (metaStatus == META_SUCCESS)
		    {
			    metaStatus = storeOnHoldAssignments	(pMasterContext);
			    pMasterContext->bStreamingStarted = XFALSE;
		    }

		    if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		    {
			    META_PRINT_FATAL_0(
				    "failed to release semaphore");
			    metaStatus	= META_FAIL_RTOS;
		    }
	    }
	    else
	    {
		    META_PRINT_FATAL_0(
			    "failed to acquire semaphore");
		    metaStatus		= META_FAIL_RTOS;
	    }
	}

	return metaStatus;
}
/*----------------------------------------------------------------------------*\
msm_indexer.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_Init (void)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_Init");

	META_PRINT_DEBUG_0("Was called");

	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_Terminate (void)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_Terminate");

	META_PRINT_DEBUG_0("Was called");

	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
/*
The variable pIndex_name isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_CreateIndexByMCMHandle (
	MCM_MEDIACONN_HANDLE	MCM_handle,
	uint8_t					*pIndex_name,
	MSM_INDEXER_INDEX_TYPE  index_type,
	MSM_INDEXER_HANDLE		*pIndex_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CreateIndexByMCMHandle");

	META_CONTEXT			masterConHandle;
	META_STATUS				metaStatus;
	META_STATUS				metaTempStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	XBOOL					isSemAcquired;
	XBOOL					bRecordAttached;

	META_PRINT_DEBUG_2(
		"MCM_handle %#x index name %s",
		MCM_handle,
		pIndex_name);


	metaStatus		= META_SUCCESS;
	msmStatus	   = MSM_INDEXER_STATUS_OK;
	*pIndex_handle = MSM_INDEXER_ILLEGAL_HANDLE;
	isSemAcquired	= XFALSE;
	bRecordAttached  = XFALSE;

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if (strlen((const char*)pIndex_name) > (size_t)MSM_INDEXER_MAX_NAME_SIZE)
			{
				META_PRINT_WARN_2(
					"Index Max Size Exceeded ,MCM_handle %#x, ,index name = %s",
					MCM_handle,
					pIndex_name);

				msmStatus	= MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED;
				metaStatus	= META_FAILURE;
			}

			if (metaStatus == META_SUCCESS)
			{
				if ((metaStatus = MetaGetContext(MCM_handle, &masterConHandle)) != META_SUCCESS)
				{
					META_PRINT_ERROR_1(
						"MetaGetContext for MCM_handle %#x failed",
						MCM_handle);
					msmStatus = MSM_INDEXER_STATUS_INVALID_MCM_HANDLE;
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				/* the variable masterConHandle was initialized */
				/*lint -save -e644 */
				if ((metaStatus = getMasterContextByMetaContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
					/*lint +e644 */
				{
					META_PRINT_ERROR_1(
						"getMasterContextByMetaContext for con=0x%lx failed",
						masterConHandle);
					msmStatus = MSM_INDEXER_STATUS_INVALID_MCM_HANDLE;
				}
			}

			/*
			Now Attach this index to the Recording.  This ensures that
			the Metadata Context will remain until we've Detached from it, even after
			the Recording or Playback has stopped. The call to MetaRecordAttach
			requires acquisition of the Start/Stop semaphore.
			*/
			if (metaStatus == META_SUCCESS)
			{
				if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
				{
					META_PRINT_ERROR_1(
						"MetaUtlAcquireContextSem META_NULL_HANDLE for con=0x%lx failed",
						masterConHandle);
					msmStatus		= MSM_INDEXER_STATUS_ERROR;
				}
				else
				{
					isSemAcquired	= XTRUE;
					if ((metaStatus = MetaRecordAttach(masterConHandle)) != META_SUCCESS)
					{
						META_PRINT_ERROR_1(
							"MetaRecordAttach for con=0x%lx failed",
							masterConHandle);
						msmStatus = MSM_INDEXER_STATUS_ERROR;
					}
					else
					{
						bRecordAttached = XTRUE;
					}
				}
			}

			if (isSemAcquired == XTRUE)
			{
				if ((metaTempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
				{
					META_PRINT_ERROR_1(
						"MetaUtlReleaseContextSem(META_NULL_HANDLE) for con=0x%lx failed",
						masterConHandle);
					bRecordAttached = XFALSE; /* if release semaphore fails we will not call to metaReordDettach */
					metaStatus	= metaTempStatus;
					msmStatus	= MSM_INDEXER_STATUS_ERROR;
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				msmStatus = openOrCreateRecordIndex(pMasterContext,
													pIndex_name,
													index_type,
													pIndex_handle); /*lint !e644 variable pMasterContext has been initialized */

				if (msmStatus != MSM_INDEXER_STATUS_OK)
				{
					META_PRINT_ERROR_3(
						"openOrCreateRecordIndex for con=0x%lx failed with status=%#x "
						"index name is %s",
						masterConHandle,
						msmStatus,
						pIndex_name);
					metaStatus = META_FAILURE;
				}
			}

			if (	(metaStatus != META_SUCCESS)
				&&	(bRecordAttached == XTRUE)
			   )
			{
				/*
				 TBD: Is it correct to assume that if we got here it is only for
				ACTION_TYPE_RECORD and not any other action type???
				 */

				/* We don't need the function's return value, so we ignore it */
				/*lint -save -e534 */
				MetaRecordDetach(masterConHandle, META_ACTION_TYPE_RECORD);
				/*lint +e534 */
			}
			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	META_PRINT_DEBUG_1(
		"returning msmStatus =%#x",
		msmStatus);

	return(msmStatus);
}
/*lint -save +e818 */

/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_CreateIndexByShrecHandle (MSM_MFS_SHREC_HANDLE	shrec_handle,
	uint8_t				   *pIndex_name,
	MSM_INDEXER_INDEX_TYPE  index_type,
	MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CreateIndexByShrecHandle");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint +e818 */
/*===========================================================================*/
/*
The variable pPlayContext isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_OpenIndexByMCMHandle (
	MCM_MEDIACONN_HANDLE				MCM_handle,
	uint8_t				   *pIndex_name,
	MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_OpenIndexByMCMHandle");

	META_CONTEXT			playConHandle;
	META_CONTEXT			metaConHandle;
	META_STATUS				metaStatus;
	META_STATUS				metaTempStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	META_VARIABLE			varHandle;
	XBOOL					isSemAcquired;
	META_GROUP				parentGroup;
	uint8_t					newIndexName[MSM_INDEXER_MAX_NAME_SIZE];
	XBOOL					bIsLegacy;
	XBOOL					bPlayAttached;
	XBOOL					bMinPlayAllocated;
	MASTER_CONTEXT_INFO		masterConInfo;

	playConHandle		= META_NULL_HANDLE;
	pPlayContext		=	NULL;
	bMinPlayAllocated	=	XFALSE;
	bPlayAttached 		= XFALSE;
	metaStatus			= META_SUCCESS;
	msmStatus			= MSM_INDEXER_STATUS_OK;
	isSemAcquired		= XFALSE;
	parentGroup			= META_NULL_HANDLE;
	metaConHandle		= META_NULL_HANDLE;
	strcpy((char*)newIndexName,"\0");

	if( (pIndex_name==NULL) ||(pIndex_handle==NULL) )
	{
		META_PRINT_FATAL_2( "pIndex_handle (0x%p) or pIndex_name (0x%p) is null",
		pIndex_handle,
		pIndex_name);
		msmStatus = MSM_INDEXER_STATUS_ERROR;
	}
	else
	{
		META_PRINT_DEBUG_2( "MCM_handle %#x index name %s",
			MCM_handle,
			pIndex_name);
			*pIndex_handle	= MSM_INDEXER_ILLEGAL_HANDLE;
	}

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			/* the variable pIndex_name isn't null */
			/*lint -save -e668*/
			if (strlen((const char*)pIndex_name) > MSM_INDEXER_MAX_PATH_SIZE) /* PATH SIZE to support legacy names */
			{
				/*lint +e645 +e668 */
				META_PRINT_WARN_2(
					"Index Max Size Exceeded ,MCM_handle %#x, index name = %s",
					MCM_handle,
					pIndex_name);

				msmStatus	= MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED;
				metaStatus	= META_FAILURE;
			}

			if (metaStatus == META_SUCCESS)
			{
				if ((metaStatus = MetaGetContext(MCM_handle, &metaConHandle)) != META_SUCCESS)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_MCM_HANDLE;
				}
			}

			/*
				Add support to call MSM_INDEXER_OpenIndexByMCMHandle
				with record handle. In case it is a master handle, find the
				play context used by the master context for minimal playback
			*/
			if (metaStatus == META_SUCCESS)
			{
				if (META_IS_MASTER_HANDLE(metaConHandle))
				{
					metaStatus = MetaUtlGetMasterContextInfo(metaConHandle, XTRUE, &masterConInfo);
					if (metaStatus == META_SUCCESS)
					{
						playConHandle = masterConInfo.playConHandle;
					}
				}
				else
				{
					playConHandle = metaConHandle;
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				/* the variable playConHandle was initialized */
				/*lint -save -e644 */
				if ((metaStatus = getPlayContextByMetaContext(playConHandle, &pPlayContext)) != META_SUCCESS)
					/*lint +e644 */
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_MCM_HANDLE;
				}
				else
				{
					/*
						if the minimal play descriptor hasn't allocated.
						allocate him now.
					*/
					if	(	(META_IS_MASTER_HANDLE(metaConHandle))
						&&	(META_NULL_HANDLE == pPlayContext->playConHandle)
						)
					{
						META_PRINT_DEBUG_2(
							"The mcm [0x%x] handle is recored handle. the minimal play "
							"descriptor [0x%lx] wasn't allocated. allocating now.",
							MCM_handle,
							pPlayContext->playConHandle);

						metaStatus = allocPlayContext (
												masterConInfo.playConHandle,
												MCM_handle,
												pPlayContext); /*lint !e644 variable masterConInfo has been initialized */

						/*
							since MSMIndexerClosePlayback won't call,
							MSM_INDEXER_CloseIndex will close the playback descriptor
						*/
						if (META_SUCCESS == metaStatus)
						{
							/* this flag is used to know to free the memory when index is closed */
							pPlayContext->shouldCloseDescriptor	= XTRUE;

							/* this flag is used to know to free the memory in case of failure in this func	*/
							bMinPlayAllocated = XTRUE;
						}
					}
				}
			}

			/*
			Now Attach this index to the Playback.  This ensures that
			the Metadata Context will remain until we've Detached from it, even after
			the Recording or Playback has stopped. The call to MetaRecordAttach
			requires acquisition of the Start/Stop semaphore.
			*/
			if (metaStatus == META_SUCCESS)
			{
				if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
				{
					msmStatus		= MSM_INDEXER_STATUS_ERROR;
				}
				else
				{
					isSemAcquired	= XTRUE;
					if ((metaStatus = MetaPlayAttach(playConHandle)) != META_SUCCESS)
					{
						msmStatus = MSM_INDEXER_STATUS_ERROR;
					}
					else
					{
						bPlayAttached = XTRUE;
					}
				}
			}

			if (isSemAcquired == XTRUE)
			{
				if ((metaTempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
				{
					bPlayAttached = XFALSE; /* if release semaphore fails we will not call to metaReordDttach */
					metaStatus	= metaTempStatus;
					msmStatus	= MSM_INDEXER_STATUS_ERROR;
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				if (META_IS_MASTER_HANDLE(metaConHandle))
				{
					bIsLegacy = XFALSE;
					META_PRINT_DEBUG_1("received record handle [MCM_handle=%#x], using minimal playback  handle, "
										"assuming that is non legacy recording",
										MCM_handle);
				}
#ifdef META_BUILD_FUSION
				else
				{
					metaStatus = MetaMfsIsLegacyRecording(playConHandle,&bIsLegacy);
					if(metaStatus != META_SUCCESS)
					{
						META_PRINT_ERROR_1(
							"MetaMfsIsLegacyRecording failed, stat = %s",
							MetaUtlStatusToString(metaStatus));
						msmStatus = MSM_INDEXER_STATUS_ERROR;
					}
				}
#endif
				if (metaStatus == META_SUCCESS)
				{
					if(bIsLegacy == XTRUE)
					{
						metaStatus = getVarNameAndGroupFromOldFormat(
											playConHandle,
											pIndex_name,
											newIndexName,
											&parentGroup);
						if(metaStatus != META_SUCCESS)
						{
							msmStatus = MSM_INDEXER_STATUS_ERROR;

							if(metaStatus == META_FAIL_INVALID_STRING)
							{
								msmStatus = MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST;
							}
							META_PRINT_WARN_3(
								"getVarNameAndGroupFromOldFormat failed, "
								"playConHandle 0x%lx, metaStatus = %s,pIndex_name = %s",
								playConHandle,
								MetaUtlStatusToString(metaStatus),
								pIndex_name);
						}
					}
					else
					{
						if (strlen((const char*)pIndex_name) > (size_t)MSM_INDEXER_MAX_NAME_SIZE) /* NAME SIZE to support legacy names */
						{
							META_PRINT_WARN_2(
								"Index Max Size Exceeded MCM_handle %#x, index name = %s",
								MCM_handle,
								pIndex_name);

							msmStatus	= MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED;
							metaStatus	= META_FAILURE;
						}
						else
						{
							strncpy((char*)newIndexName,(char*)pIndex_name,MSM_INDEXER_MAX_NAME_SIZE);
						}
					}
				}
				if(metaStatus == META_SUCCESS)
				{
					/*lint -save -e645 -e644 the variable newIndexName was initialized*/
					metaStatus = MetaGetVariableHandle(playConHandle,
						(META_NAME_LENGTH)(strnlen ((const char *)newIndexName,MSM_INDEXER_MAX_NAME_SIZE)),
						(const char *)newIndexName,
						parentGroup,
						&varHandle);
					/*lint +e645 +e644 */

					if(metaStatus != META_SUCCESS)
					{
						META_PRINT_WARN_3(
							"MetaGetVariableHandle failed ,playConHandle 0x%lx, "
							"IndexName = %s, metaStatus = %d",
							playConHandle,
							newIndexName,
							metaStatus);


						if (metaStatus == META_FAIL_INVALID_VARIABLE)
						{
							msmStatus = MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST;
						}
						else
						{
							msmStatus = MSM_INDEXER_STATUS_ERROR;
						}
					}
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				/*
					The variable handle is +META_BASE_HANDLE to the offset in the array
				*/

				/* the variables pPlayContext and varHandle were initialized */
				/*lint -save -e644 */
				pPlayContext->aIndexPlayData[varHandle-META_BASE_HANDLE].varHandle = varHandle; /*lint !e613 pPlayContext cannot be null */
				/*lint +e644 */
				pPlayContext->handleCount++; /*lint !e613 pPlayContext cannot be null */
				pPlayContext->aIndexPlayData[varHandle-META_BASE_HANDLE].indexHandle = pPlayContext->handleCount; /*lint !e613 pPlayContext cannot be null */
				/* The variable pIndex_handle isn’t null if we pass the condition above */
				/*lint -save -e613 */
				*pIndex_handle = pPlayContext->handleCount;
				/*lint +e613 */
				META_PRINT_DEBUG_1( "returned index handle %#x",
					pPlayContext->handleCount);
			}

			if	(metaStatus != META_SUCCESS)
			{
				if	(bMinPlayAllocated == XTRUE)
				{
					/* if memory was allocated for minimal play, free it */
					META_PRINT_DEBUG_2(
						"(mcm [0x%x] playConHandle[0x%lx])Free the minimal playback "
						"since the open of the playback was failed.",
						MCM_handle,
						pPlayContext->playConHandle);

					metaTempStatus = opPlayContextArrays(pPlayContext, OP_DEALLOC);

					if (metaTempStatus != META_SUCCESS)
					{
						META_PRINT_ERROR_4(
							"(mcm [0x%x] playConHandle[0x%lx]) opPlayContextArrays(OP_DEALLOC) "
							"failed, status %s [%d]",
							MCM_handle,
							pPlayContext->playConHandle,
							MetaUtlStatusToString(metaTempStatus),
							metaTempStatus);
					}

					/* reset playConHandle after OP_DEALLOC sice it is used at OP_DEALLOC */
					pPlayContext->playConHandle 		= META_NULL_HANDLE; /*lint !e613 pPlayContext cannot be null */
					pPlayContext->srcType				= SRC_TYPEUndefined; /*lint !e613 pPlayContext cannot be null */
					pPlayContext->handleCount			= 0U; /*lint !e613 pPlayContext cannot be null */
					pPlayContext->shouldCloseDescriptor = XFALSE; /*lint !e613 pPlayContext cannot be null */
				}

				if (bPlayAttached == XTRUE)
				{
					/*lint -save -e534 We don't need the function's return value, so we ignore it */
					MetaPlayDetach(playConHandle);
					/*lint +e534 */
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}
/*lint -save +e818 */

/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_OpenIndexByShrecHandle (MSM_MFS_SHREC_HANDLE		shrec_handle,
	uint8_t				   *pIndex_name,
	MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_OpenIndexByShrecHandle");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint +e818 */

/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_OpenIndexByVFileHandle (MSM_MFS_VFILE_HANDLE		vfile_handle,
	uint8_t				   *pIndex_name,
	MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_OpenIndexByVFileHandle");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint +e818 */

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CloseIndex (MSM_INDEXER_HANDLE	index_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CloseIndex");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;

	META_PRINT_DEBUG_1( "index handle %#x",
		index_handle);

	msmStatus			= MSM_INDEXER_STATUS_OK;

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			/* if this index handle is an index handle of a master context */
			if (IS_MASTER_CONTEXT(index_handle))
			{
				if ((metaStatus = handleRecordCloseIndex(index_handle)) == META_FAIL_INVALID_VARIABLE)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
				else if (metaStatus == META_FAIL_DISK_WRITE)
				{
					msmStatus = MSM_INDEXER_STATUS_DISK_WRITE_FAILURE;
				}
				else if (metaStatus == META_FAIL_DISK_OUT_OF_SPACE)
				{
					msmStatus = MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE;
				}
				else if (metaStatus != META_SUCCESS)
				{
					msmStatus	= MSM_INDEXER_STATUS_ERROR;
				}
				else
				{
					/*
					There is no any special care for this case, But
					Misra demands to add else after if-else-if statement
					*/
				}
			}
			/* this is an index handle of a play context */
			else
			{
				if ((metaStatus = handlePlayCloseIndex(index_handle)) == META_FAIL_INVALID_VARIABLE)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
				else if (metaStatus == META_FAIL_DISK_READ)
				{
					msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
				}
				else if (metaStatus != META_SUCCESS)
				{
					msmStatus = MSM_INDEXER_STATUS_ERROR;
				}
				else
				{
					/*
					There is no any special care for this case, But
					Misra demands to add else after if-else-if statement
					*/
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}
/*===========================================================================*/
#ifdef META_BUILD_FUSION
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByLocatorByTime (
				            SYSTEMLOCATOR_Handle			locator, /*vfile or shrec locator*/
				            uint8_t							*pIndex_name,
				            xint64_t						position_by_time,
				            MSM_INDEXER_ASSIGNMENT			*pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetAssignmentByLocatorByTime");

	META_URL				dest_url;
	META_STATUS				metaStatus;
	META_MFS_FILE_PATH	 	dirPath;
	XI64					requestedTime;
	XI64					invalid64;
	META_CONTEXT			playConHandle;
	XBOOL					bNewPlayOpened;
	META_VARIABLE			varHandle;
	SYSTEM_STATUS			msmStatus;
	META_PACKET_NUM			requestedPacket;
	XBOOL					bSemaAcquired;
	XBOOL					bSeesionOpened;
	int						osStatus;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;
	bSeesionOpened = XFALSE;

	MetaUtlSetInvalidUI64(&invalid64);
	strcpy(dest_url, "localhost");
	xint64_t_to_XI64(&position_by_time, &requestedTime);/*lint !e534 ignoring the function return value */

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus ,MSM_INDEXER_STATUS_MSM_NOT_READY, "msm is not ready");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_0(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR, "failed to acquire semaphore");
	bSemaAcquired = XTRUE;

 	metaStatus = MetaMfsGetDirPathByLocator(locator, dirPath, NULL);
	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_ERROR, "MetaMfsGetDirPathByLocator failed for locator %d", locator);

	metaStatus = MetaSupGetPlaybackByDirByTimeOrBytes(
											(META_FILE_DIR) dirPath,
											dest_url,
											requestedTime,
											invalid64,
											&playConHandle,
											&bNewPlayOpened);
	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_ERROR, "MetaSupGetPlaybackByDirByTimeOrBytes failed for dir %s", dirPath);
	bSeesionOpened = XTRUE;

	metaStatus = MetaIndexGetOffset(playConHandle,
									requestedTime,
									&requestedPacket);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3(	"MetaIndexGetOffset failed for time %s, status %s [%u]",
							MetaUtlXi64ToHex(requestedTime, hex64Buffer),
							MetaUtlStatusToString(metaStatus),
							metaStatus);

		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		META_GO_IMMEDIATE();
	}

	/* assuming non legacy variable */
	metaStatus = MetaGetVariableHandle(
						playConHandle,
						(META_NAME_LENGTH)(strlen((const char *)pIndex_name)),
						(const char *)pIndex_name,
						META_NULL_HANDLE, /*parentGroup*/
						&varHandle);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_WARN_3(
			"MetaGetVariableHandle failed ,playConHandle 0x%lx, IndexName = %s, metaStatus = %d",
			playConHandle,
			pIndex_name,
			metaStatus);

		if (metaStatus == META_FAIL_INVALID_VARIABLE)
		{
			msmStatus = MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST;
		}
		else
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}

		META_GO_IMMEDIATE();
	}
	msmStatus = getAssignmentByPacket(playConHandle, varHandle, requestedPacket, pAssignment);
	META_GO_ERROR_1(msmStatus == MSM_INDEXER_STATUS_OK, "getAssignmentByPacket failed for varHandle %d", varHandle);

META_EXIT_POINT:

	if (bSeesionOpened == XTRUE)
	{
		metaStatus = MetaSupReleasePlayback(playConHandle, bNewPlayOpened);
		if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
			META_PRINT_ERROR_1 ("MetaSupReleasePlayback failed for dir %s", dirPath);
		}
	}

	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0("failed to release semaphore");
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
	}

	return msmStatus;
}
#endif

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetCurrentAssignment (MSM_INDEXER_HANDLE	index_handle,
	uint32_t			data_length,
	const uint8_t	   *pData)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_SetCurrentAssignment");

	XI64					invalid64;

	META_PRINT_DEBUG_1("index handle %#x", index_handle);

	MetaUtlSetInvalidUI64(&invalid64);

	return(setAssignmentByPacketNotAbsolute(
											index_handle,
											invalid64,
											data_length,
											pData));

}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentAtLastStartPosition (
	MSM_INDEXER_HANDLE	index_handle,
	uint32_t			data_length,
	const uint8_t	   *pData)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_SetNewAssignmentAtLastStartPosition");

	META_PRINT_DEBUG_1("index handle %#x", index_handle);

	return (setAssignmentByPacketNotAbsolute(index_handle,
		Zero64,
		data_length,
		pData));
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByTime (MSM_INDEXER_HANDLE	index_handle,
	uint32_t				data_length,
	const uint8_t		   *pData,
	xint64_t				position_by_time)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_SetNewAssignmentByTime");

	META_PRINT_WARN_0("Not Implemented!");

	return(MSM_INDEXER_STATUS_NOT_IMPLEMENTED);
}
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
	uint32_t			data_length,
	const uint8_t	   *pData,
	xint64_t			position_by_packet)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_SetNewAssignmentByPacket");

	META_PRINT_DEBUG_1("index handle %#x", index_handle);

	return (setNewAssignmentByPacket (index_handle,
		data_length,
		pData,
		position_by_packet,
		true));

}

/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetCurrentAssignment (MSM_INDEXER_HANDLE			index_handle,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetCurrentAssignment");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;

	msmStatus = MSM_INDEXER_STATUS_OK;
	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if ((metaStatus = getPlayContextByIndexHandle(
				index_handle,
				&pPlayContext,
				&indexOffset)) != META_SUCCESS)
			{
				msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;

				META_PRINT_FATAL_1(
					"can't get"
					"play context for index handle %#x!",
					index_handle);
			}

			if (metaStatus == META_SUCCESS)
			{
				/* Get the assignment that is in effect in the current packet	*/
				metaStatus = MetaVariableCurrentAssign	(
									pPlayContext->playConHandle,
									pPlayContext->aIndexPlayData[indexOffset].varHandle,
									&assignHandle);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_1(
						"can't get"
						"assignment for index handle %#x!",
						index_handle);

					if (metaStatus == META_FAIL_DISK_READ)
					{
						msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
					}
					else
					{
						msmStatus = MSM_INDEXER_STATUS_ERROR;
					}
				}
			}

			/* Get the Assignment's data */
			if (metaStatus == META_SUCCESS)
			{
				/* the variable assignHandle was initialized */
				/*lint -save -e645 -e644 */
				if (assignHandle != META_NULL_HANDLE)
					/*lint +e645 +e644 */
				{
					metaStatus = getAssignmentData (pPlayContext->playConHandle,
						assignHandle,
						true,
						&msmStatus,
						pAssignment);

					if(metaStatus != META_SUCCESS)
					{
						if (metaStatus == META_FAIL_DISK_READ)
						{
							msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
						}
						else
						{
							msmStatus = MSM_INDEXER_STATUS_ERROR;
						}
						META_PRINT_FATAL_1(
							"failed"
							"on getAssignmentData for assign handle %lu",
							assignHandle);
					}
				}
				else
				{
					msmStatus = MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT;
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0(
					"failed to"
					"release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0(
				"failed to"
				"acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}
/*lint +e818 */

/*===========================================================================*/
/*===========================================================================*/
#ifdef META_BUILD_FUSION
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByTime (MSM_INDEXER_HANDLE			index_handle,
												xint64_t					position_by_time,
												MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetAssignmentByTime");

	INDEXER_PLAY_CONTEXT   *pPlayContext;
	META_STATUS				metaStatus;
	XI64					requestedTime;
	SYSTEM_STATUS			msmStatus;
	XBOOL					bSemaAcquired;
	int						osStatus;
	META_PACKET_NUM 		requestedPacket;
	int						indexOffset;

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;

	xint64_t_to_XI64(&position_by_time, &requestedTime);

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus ,MSM_INDEXER_STATUS_MSM_NOT_READY, "msm is not ready");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_0(osStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_ERROR, "failed to acquire semaphore");
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(index_handle, &pPlayContext, &indexOffset);
	META_GO_SET_ERROR_0(metaStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE, "failed to get Play Context By IndexH andle");

	metaStatus = MetaIndexGetOffset(pPlayContext->playConHandle,requestedTime, &requestedPacket);
	META_GO_SET_ERROR_0(metaStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE, "failed to get index offset");

	msmStatus = getAssignmentByPacket(pPlayContext->playConHandle, pPlayContext->aIndexPlayData[indexOffset].varHandle, requestedPacket, pAssignment);
	META_GO_ERROR_1(msmStatus == MSM_INDEXER_STATUS_OK, "getAssignmentByPacket failed for varHandle %d", pPlayContext->aIndexPlayData[indexOffset].varHandle);

META_EXIT_POINT:

	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0("failed to release semaphore");
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
	}

	return msmStatus;
}
#endif


/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByPacket (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetAssignmentByPacket");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_PACKET_NUM			assignPacket;
#ifndef META_NON_DEBUG
	META_PACKET_NUM 		returnedPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		/* We don't need the function's return value, so we ignore it */
		/*lint -save -e534 */
		xint64_t_to_XI64(&position_by_packet, &assignPacket);
		/*lint +e534 */

		META_PRINT_DEBUG_2(
			"index handle %#x pkt %s",
			index_handle,
			MetaUtlXi64ToHex(assignPacket, hex64Buffer));

		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if ((metaStatus = getPlayContextByIndexHandle(
				index_handle,
				&pPlayContext,
				&indexOffset)) != META_SUCCESS)
			{
				msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;

				META_PRINT_ERROR_1(
					"can't get play context for index handle %#x!",
					index_handle);
			}

			if (msmStatus == MSM_INDEXER_STATUS_OK)
			{
				msmStatus = getAssignmentByPacket(	pPlayContext->playConHandle,
													pPlayContext->aIndexPlayData[indexOffset].varHandle,
													assignPacket,
													pAssignment);

				if(msmStatus != MSM_INDEXER_STATUS_OK)
				{
					META_PRINT_ERROR_1(
						"failed on getAssignmentByPacket for var handle %u",
						pPlayContext->aIndexPlayData[indexOffset].varHandle);
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}

#ifndef META_NON_DEBUG
		xint64_t_to_XI64(&pAssignment->position_by_packet, &returnedPacket);
		META_PRINT_DEBUG_2( "return status=%#x, pkt %s",
							msmStatus,
							MetaUtlXi64ToHex(returnedPacket, hex64Buffer));
#endif
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentAndTimeByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetAssignmentByPacketIgnoreBoundary");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	META_PACKET_NUM			assignPacket;
#ifndef META_NON_DEBUG
	META_PACKET_NUM 		returnedPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		/* We don't need the function's return value, so we ignore it */
		/*lint -save -e534 */
		xint64_t_to_XI64(&position_by_packet, &assignPacket);
		/*lint +e534 */

		META_PRINT_DEBUG_2(
			"index handle %#x pkt %s",
			index_handle,
			MetaUtlXi64ToHex(assignPacket, hex64Buffer));

		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if (msmStatus == MSM_INDEXER_STATUS_OK)
			{
				msmStatus = getAssignmentAndTimeByPacketIgnoreBoundary(
													index_handle,
													assignPacket,
													pAssignment);

				if(msmStatus != MSM_INDEXER_STATUS_OK)
				{
					META_PRINT_ERROR_1(
						"failed on getAssignmentAndTimeByPacketIgnoreBoundary for index handle %u",
						index_handle);
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}

#ifndef META_NON_DEBUG
		xint64_t_to_XI64(&pAssignment->position_by_packet, &returnedPacket);
		META_PRINT_DEBUG_2( "return status=%#x, pkt %s",
							msmStatus,
							MetaUtlXi64ToHex(returnedPacket, hex64Buffer));
#endif
	}

	return(msmStatus);
}

/*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetAssignmentByPacketIgnoreBoundary");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	META_PACKET_NUM			assignPacket;
#ifndef META_NON_DEBUG
	META_PACKET_NUM 		returnedPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		/* We don't need the function's return value, so we ignore it */
		/*lint -save -e534 */
		xint64_t_to_XI64(&position_by_packet, &assignPacket);
		/*lint +e534 */

		META_PRINT_DEBUG_2(
			"index handle %#x pkt %s",
			index_handle,
			MetaUtlXi64ToHex(assignPacket, hex64Buffer));

		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if (msmStatus == MSM_INDEXER_STATUS_OK)
			{
				msmStatus = getAssignmentByPacketIgnoreBoundary(
													index_handle,
													assignPacket,
													pAssignment);

				if(msmStatus != MSM_INDEXER_STATUS_OK)
				{
					META_PRINT_ERROR_1(
						"failed on getAssignmentByPacketIgnoreBoundary for index handle %u",
						index_handle);
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}

#ifndef META_NON_DEBUG
		xint64_t_to_XI64(&pAssignment->position_by_packet, &returnedPacket);
		META_PRINT_DEBUG_2( "return status=%#x, pkt %s",
							msmStatus,
							MetaUtlXi64ToHex(returnedPacket, hex64Buffer));
#endif
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetNextAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReading_from_disk_allowed,
	const MSM_INDEXER_ASSIGN_HANDLE		*pAssign_handle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*pAssignment_data)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CACHE_GetNextAssignDataByHandle");

#ifdef META_AD_SMART
	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int 					indexOffset;
	META_PACKET_NUM 		requestedPacket;
	META_PACKET_NUM 		returnedPacket;
	META_PACKET_NUM 		segmentEndPacket;
	XBOOL					bReadFromDisk;	/* Make the uint8_t bReadFromDisk into XBOOL */
	XBOOL					bSemaAcquired;
	int 					osStatus;
	XBOOL					bIsEOF;
	bool					bAfterEnd;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;
	returnedPacket = Invalid64;
	bAfterEnd = false;
	pPlayContext = NULL;

	xint64_t_to_XI64(&(pAssign_handle->position_by_packet), &requestedPacket);
	MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));

	/* make the bool bReadFromDisk into XBOOL */
	bReadFromDisk = bReading_from_disk_allowed ? XTRUE : XFALSE;

	META_PRINT_DEBUG_3( "Starting for index handle %#x, packet=%s, readFromDisk=%u",
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bReadFromDisk);

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady() != XTRUE");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", index_handle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	index_handle,
												&pPlayContext,
												&indexOffset);
	META_GO_SET_ERROR_1(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!", index_handle);


	if (bReading_from_disk_allowed)
	{
		msmStatus = getNextAssignmentDataAfterPacket(index_handle,
													requestedPacket,
													&returnedPacket,
													(META_VALUE_LENGTH*)&pAssignment_data->data_length,
													pAssignment_data->pData);

		/* there is no more/any data in the segment, not an error */
		META_GO_SET(	(msmStatus != MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST)
					&&	(msmStatus != MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT),
					bAfterEnd, true);

		META_GO(msmStatus == MSM_INDEXER_STATUS_OK);
	}
	else
	{
		metaStatus = MetaVarGetNextCachedAssignByPacket(pPlayContext->playConHandle,
													pPlayContext->aIndexPlayData[indexOffset].varHandle,
													requestedPacket,
													&returnedPacket,
													(META_VALUE_LENGTH*)&pAssignment_data->data_length,
													pAssignment_data->pData);

		/* there is no more/any data in the segment, not an error */
		META_GO_SET(metaStatus != META_WARN_AFTER_END, bAfterEnd, true);

		if (metaStatus == META_FAIL_DATA_NOT_IN_BUFFER)
		{
			msmStatus = MSM_INDEXER_STATUS_DATA_NOT_CACHED;
			META_GO_IMMEDIATE();
		}
		else if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else if (metaStatus == META_FAIL_BUFFER_TOO_SHORT)
		{
			msmStatus = MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
		}
		else if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		else
		{
			/* MetaVarGetNextCachedAssignByPacket had returned  META_SUCCESS*/
		}
		META_GO_ERROR_2(metaStatus==META_SUCCESS,"metaStatus=%s [%u]",
						MetaUtlStatusToString(metaStatus),
						metaStatus);
	}

	XI64_to_xint64_t(&returnedPacket, &pAssignment_data->assign_handle.position_by_packet);
	XI64_to_xint64_t(&returnedPacket, &pAssignment_data->position_by_packet);
	pAssignment_data->assign_handle.bIs_dummy_handle = false;

META_EXIT_POINT:

	/* Check if we come across gc hole i.e. the request and the playback position are in different segments.
		The check done here since the playback position may move during this function since setPosition done on another thread */
	if (pPlayContext != NULL)
	{
		metaStatus = isInPlayBoundaries(pPlayContext->playConHandle, requestedPacket);

		if (metaStatus!=META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->assign_handle.position_by_packet));
			META_PRINT_ERROR_1("isInPlayBoundaries failed for index handle 0x%lx", index_handle);

			if (metaStatus == META_FAIL_OUT_OF_FILE_RANGE)
			{
				msmStatus = MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS;
			}
		}
	}

	/* end of file/segment */
	if ((bAfterEnd == true)	&& (msmStatus != MSM_INDEXER_STATUS_ERROR) && (msmStatus != MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS))
	{
		metaStatus = MetaMfsGetPlaySpan(pPlayContext->playConHandle,
										requestedPacket,
										NULL,
										NULL,
										NULL,
										&segmentEndPacket,
										NULL,
										NULL,
										&bIsEOF);

		if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
			META_PRINT_ERROR_2("MetaMfsGetPlaySpan failed, index handle 0x%lx, packet=%s",
								index_handle, MetaUtlXi64ToHex(requestedPacket, hex64Buffer));
		}
		else
		{
			XI64_to_xint64_t(&segmentEndPacket, &pAssignment_data->assign_handle.position_by_packet);
			XI64_to_xint64_t(&segmentEndPacket, &pAssignment_data->position_by_packet);
			returnedPacket = segmentEndPacket; /* use for printing */
			pAssignment_data->assign_handle.bIs_dummy_handle = true;
			pAssignment_data->data_length = 0u;

			if (bIsEOF == XTRUE)
			{
				msmStatus = MSM_INDEXER_STATUS_END_OF_FILE;
			}
			else
			{
				msmStatus = MSM_INDEXER_STATUS_END_OF_SEGMENT;
			}
		}
	}

	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", index_handle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	/* if there is no data update the data_length to 0. if the buffer is too small the length present the needed buffer */
	if (	(MSM_INDEXER_IsInvalid64(&pAssignment_data->position_by_packet))
		&&	(msmStatus != MSM_INDEXER_STATUS_BUFFER_TOO_SMALL))
	{
		pAssignment_data->data_length = 0u;
	}

	META_PRINT_DEBUG_5( "returning data at packt %s, for index handle %#x, requested packet=%s, readFromDisk=%u. status=0x%lx",
						MetaUtlXi64ToHex(returnedPacket, hex64Buffer1),
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bReadFromDisk,
						msmStatus);

	return (msmStatus);
#else
	META_PRINT_WARN_0("Not Implemented!");
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
#endif
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetPrevAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReading_from_disk_allowed,
	const MSM_INDEXER_ASSIGN_HANDLE		*pAssign_handle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*pAssignment_data)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CACHE_GetPrevAssignDataByHandle");

#ifdef META_AD_SMART
	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int 					indexOffset;
	META_PACKET_NUM 		requestedPacket;
	META_PACKET_NUM 		returnedPacket;
	META_PACKET_NUM 		segmentStartPacket;
	XBOOL					bReadFromDisk;	/* Make the uint8_t bReadFromDisk into XBOOL */
	XBOOL					bSemaAcquired;
	int 					osStatus;
	XBOOL					bIsBOF;
	bool					bBeforeBegin;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;
	returnedPacket = Invalid64;
	bBeforeBegin = false;
	pPlayContext = NULL;

	xint64_t_to_XI64(&(pAssign_handle->position_by_packet), &requestedPacket);
	MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));

	/* make the bool bReadFromDisk into XBOOL */
	bReadFromDisk = bReading_from_disk_allowed ? XTRUE : XFALSE;

	META_PRINT_DEBUG_3( "Starting for index handle %#x, packet=%s, readFromDisk=%u",
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bReadFromDisk);

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady() != XTRUE");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", index_handle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	index_handle,
												&pPlayContext,
												&indexOffset);
	META_GO_SET_ERROR_1(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!", index_handle);


	if (bReading_from_disk_allowed)
	{
		msmStatus = getPrevAssignmentDataBeforePacket(index_handle,
													requestedPacket,
													&returnedPacket,
													(META_VALUE_LENGTH*)&pAssignment_data->data_length,
													pAssignment_data->pData);

		/* there is no more/any data in the segment, not an error */
		META_GO_SET(	(msmStatus != MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST)
					&&	(msmStatus != MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT),
					bBeforeBegin, true);

		META_GO(msmStatus == MSM_INDEXER_STATUS_OK);
	}
	else
	{
		metaStatus = MetaVarGetPrevCachedAssignByPacket(pPlayContext->playConHandle,
													pPlayContext->aIndexPlayData[indexOffset].varHandle,
													requestedPacket,
													&returnedPacket,
													(META_VALUE_LENGTH*)&pAssignment_data->data_length,
													pAssignment_data->pData);

		/* there is no more/any data in the segment, not an error */
		META_GO_SET(metaStatus != META_WARN_BEFORE_BEGIN, bBeforeBegin, true);

		if (metaStatus == META_FAIL_DATA_NOT_IN_BUFFER)
		{
			msmStatus = MSM_INDEXER_STATUS_DATA_NOT_CACHED;
			META_GO_IMMEDIATE();
		}
		else if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else if (metaStatus == META_FAIL_BUFFER_TOO_SHORT)
		{
			msmStatus = MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
		}
		else if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		else
		{
			/* MetaVarGetPrevCachedAssignByPacket had returned META_SUCCESS */
		}
		META_GO_ERROR_2(metaStatus==META_SUCCESS,"metaStatus=%s [%u]",
						MetaUtlStatusToString(metaStatus),
						metaStatus);
	}

	msmStatus = getSegmentBoundary(	pPlayContext->playConHandle,
									NULL,
									&returnedPacket,
									&returnedPacket);

	META_GO (msmStatus != MSM_INDEXER_STATUS_ERROR);

	XI64_to_xint64_t(&returnedPacket, &pAssignment_data->assign_handle.position_by_packet);
	XI64_to_xint64_t(&returnedPacket, &pAssignment_data->position_by_packet);

	/* dummy will be updated later if needed */
	pAssignment_data->assign_handle.bIs_dummy_handle = false;

META_EXIT_POINT:
	/* Check if we come across gc hole i.e. the request and the playback position are in different segments.
		The check done here since the playback position may move during this function since setPosition done on another thread */
 	if (pPlayContext != NULL)
 	{
	 	metaStatus = isInPlayBoundaries(pPlayContext->playConHandle, requestedPacket);

		if (metaStatus!=META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->assign_handle.position_by_packet));
			META_PRINT_ERROR_1("isInPlayBoundaries failed for index handle 0x%lx", index_handle);

			if (metaStatus == META_FAIL_OUT_OF_FILE_RANGE)
			{
				msmStatus = MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS;
			}
		}
 	}


	if (	(msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_FILE)
		||	(msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT))
	{
		pAssignment_data->assign_handle.bIs_dummy_handle = true;
		pAssignment_data->data_length = 0u;
	}
	/* beginning of file/segment */
	else if ((bBeforeBegin == true) && (msmStatus != MSM_INDEXER_STATUS_ERROR) && (msmStatus != MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS))
	{
		pAssignment_data->data_length = 0u;
		pAssignment_data->assign_handle.bIs_dummy_handle = true;

		metaStatus = MetaMfsGetPlaySpan(pPlayContext->playConHandle,
										requestedPacket,
										NULL,
										&segmentStartPacket,
										NULL,
										NULL,
										NULL,
										&bIsBOF,
										NULL);

		if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
			META_PRINT_ERROR_2("MetaMfsGetPlaySpan failed, index handle 0x%lx, packet=%s",
								index_handle, MetaUtlXi64ToHex(requestedPacket, hex64Buffer));
		}
		else
		{
			XI64_to_xint64_t(&segmentStartPacket, &pAssignment_data->assign_handle.position_by_packet);
			XI64_to_xint64_t(&segmentStartPacket, &pAssignment_data->position_by_packet);
			returnedPacket = segmentStartPacket; /* use for printing */
			pAssignment_data->assign_handle.bIs_dummy_handle = true;
			pAssignment_data->data_length = 0u;

			if (bIsBOF == XTRUE)
			{
				msmStatus = MSM_INDEXER_STATUS_BEGINNING_OF_FILE;
			}
			else
			{
				msmStatus = MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT;
			}
		}
	}
	else
	{
		/* the request and the playback position are NOT in different segments.*/
	}

	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", index_handle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	/* if there is no data update the data_length to 0. if the buffer is too small the length present the needed buffer */
	if (	(MSM_INDEXER_IsInvalid64(&pAssignment_data->position_by_packet))
		&&	(msmStatus != MSM_INDEXER_STATUS_BUFFER_TOO_SMALL))
	{
		pAssignment_data->data_length = 0u;
	}

	META_PRINT_DEBUG_5( "returning data at packt %s, for index handle %#x, requested packet=%s, readFromDisk=%u. status=0x%lx",
						MetaUtlXi64ToHex(returnedPacket, hex64Buffer1),
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bReadFromDisk,
						msmStatus);

	return (msmStatus);
#else
	META_PRINT_WARN_0("Not Implemented!");
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
#endif
}
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReading_from_disk_allowed,
	const MSM_INDEXER_ASSIGN_HANDLE		*pAssign_handle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*pAssignment_data)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CACHE_GetAssignDataByHandle");

#ifdef META_AD_SMART
	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int 					indexOffset;
	META_PACKET_NUM 		requestedPacket;
	XBOOL					bReadFromDisk;	/* Make the uint8_t bReadFromDisk into XBOOL */
	XBOOL					bSemaAcquired;
	int 					osStatus;
	META_PACKET_NUM 		returnedPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;
	returnedPacket = Invalid64;
	pPlayContext = NULL;

	xint64_t_to_XI64(&(pAssign_handle->position_by_packet), &requestedPacket);
	MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));

	/* make the bool bReadFromDisk into XBOOL */
	bReadFromDisk = bReading_from_disk_allowed ? XTRUE : XFALSE;

	META_PRINT_DEBUG_3( "Starting for index handle %#x, packet=%s, readFromDisk=%u",
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bReadFromDisk);

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady() != XTRUE");
	META_GO_SET_ERROR_3(pAssign_handle->bIs_dummy_handle == false, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"pAssign_handle is dummy. index handle %#x, packet=%s, readFromDisk=%u",
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bReadFromDisk);

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", index_handle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	index_handle,
												&pPlayContext,
												&indexOffset);

	META_GO_SET_ERROR_1(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!", index_handle);
	if (bReading_from_disk_allowed)
	{
		msmStatus = getAssignmentDataAtPacket(	index_handle,
												requestedPacket,
												&returnedPacket,
												(META_VALUE_LENGTH*)&pAssignment_data->data_length,
												pAssignment_data->pData);

		XI64_to_xint64_t(&returnedPacket, &pAssignment_data->assign_handle.position_by_packet);
		XI64_to_xint64_t(&returnedPacket, &pAssignment_data->position_by_packet);
	}
	else
	{
		metaStatus = MetaVarGetCachedAssignByPacket(pPlayContext->playConHandle,
													pPlayContext->aIndexPlayData[indexOffset].varHandle,
													requestedPacket,
													(META_VALUE_LENGTH*)&pAssignment_data->data_length,
													pAssignment_data->pData);
		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else if (metaStatus == META_FAIL_BUFFER_TOO_SHORT)
		{
			msmStatus = MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
		}
		else if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		else
		{
			/* MetaVarGetCachedAssignByPacket had returned META_SUCCESS */
		}
		META_GO_ERROR_2(metaStatus==META_SUCCESS,"metaStatus=%s [%u]",
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		/* MetaVarGetCachedAssignByPacket returns the data AT the requested packet */
		pAssignment_data->assign_handle.position_by_packet = pAssign_handle->position_by_packet;
		pAssignment_data->position_by_packet = pAssign_handle->position_by_packet;

		/* for debug print only */
		returnedPacket = requestedPacket;
	}

META_EXIT_POINT:
	/* Check if we come across gc hole i.e. the request and the playback position are in different segments.
		The check done here since the playback position may move during this function since setPosition done on another thread */
	if (pPlayContext != NULL)
	{
		metaStatus = isInPlayBoundaries(pPlayContext->playConHandle, requestedPacket);

		if (metaStatus!=META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->assign_handle.position_by_packet));
			META_PRINT_ERROR_1("isInPlayBoundaries failed for index handle 0x%lx", index_handle);

			if (metaStatus == META_FAIL_OUT_OF_FILE_RANGE)
			{
				msmStatus = MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS;
			}
		}
	}

	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", index_handle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	/* if there is no data update the data_length to 0. if the buffer is too small the length present the needed buffer */
	if (	(MSM_INDEXER_IsInvalid64(&pAssignment_data->position_by_packet))
		&&	(msmStatus != MSM_INDEXER_STATUS_BUFFER_TOO_SMALL))
	{
		pAssignment_data->data_length = 0u;
	}

	META_PRINT_DEBUG_5( "returning data at packt %s, for index handle %#x, requested packet=%s, readFromDisk=%u. status=0x%lx",
						MetaUtlXi64ToHex(returnedPacket, hex64Buffer1),
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bReadFromDisk,
						msmStatus);

	return (msmStatus);
#else
	META_PRINT_WARN_0("Not Implemented!");
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
#endif
}
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataAtTime (
	   const MSM_INDEXER_HANDLE 	   index_handle,
	   const bool					   bReading_from_disk_allowed,
	   const xint64_t				   position_by_time,
	   MSM_INDEXER_LINKED_ASSIGNMENT   *pAssignment_data)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CACHE_GetAssignDataAtTime");

#ifdef META_AD_SMART
	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int 					indexOffset;
	META_ASSIGNMENT 		assignHandle;
	META_PACKET_NUM 		requestedPacket;
	META_PACKET_NUM 		returnedPacket;
	META_TIME				positionByTime;
	XBOOL					bReadFromDisk;
	XBOOL					bSemaAcquired;
	int 					osStatus;
	bool					bTimeValid;
	bool					bStartSegment;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	bTimeValid = false;
	returnedPacket = Invalid64;
	pPlayContext = NULL;
	xint64_t_to_XI64(&position_by_time, &positionByTime);
	MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));
	bReadFromDisk = bReading_from_disk_allowed ? XTRUE : XFALSE; /* make the bool bReadFromDisk into XBOOL */

	META_PRINT_DEBUG_3( "Starting for index handle %#x, time=%s, readFromDisk=%u",
						index_handle,
						MetaUtlXi64ToHex(positionByTime, hex64Buffer),
						bReadFromDisk);

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;
	XI64_to_xint64_t(&Invalid64, &pAssignment_data->position_by_packet);

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady() != XTRUE");
	META_GO_SET_ERROR_0(bReading_from_disk_allowed, msmStatus, MSM_INDEXER_STATUS_NOT_IMPLEMENTED, "bReading_from_disk_allowed is false. not supported");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", index_handle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	index_handle,
												&pPlayContext,
												&indexOffset);
	META_GO_SET_ERROR_1(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!", index_handle);

	/* Convert the time we have to a packet */
	metaStatus = MetaIndexGetOffset(pPlayContext->playConHandle,
									positionByTime,
									&requestedPacket);
	META_GO_SET( (metaStatus!=META_WARN_AFTER_END) && (metaStatus!=META_WARN_BEFORE_BEGIN),
				msmStatus, MSM_INDEXER_STATUS_REQUEST_NOT_IN_BOUNDARIES);

	META_GO_SET_ERROR_2(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"metaStatus=%s [%u]",
						MetaUtlStatusToString(metaStatus),
						metaStatus);
	bTimeValid = true;

	/* Get the assignment that is in effect in the given packet */
	metaStatus = MetaVariableGetAssignByPacket(
			pPlayContext->playConHandle,
			pPlayContext->aIndexPlayData[indexOffset].varHandle,
			requestedPacket,
			&assignHandle);
	if (metaStatus == META_FAIL_DISK_READ)
	{
		msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
	}
	else if (metaStatus != META_SUCCESS)
	{
		msmStatus = MSM_INDEXER_STATUS_ERROR;
	}
	else
	{
		/* MetaVariableGetAssignByPacket had returned META_SUCCESS */
	}
	META_GO_ERROR_2(metaStatus==META_SUCCESS,"metaStatus=%s [%u]",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	if (assignHandle != META_NULL_HANDLE)
	{
		/* Get the Assignment's data */
		metaStatus  = getAssignDataByAssignHandle(
								pPlayContext,
								assignHandle,
								bReadFromDisk,
								&msmStatus,
								&returnedPacket,
								&pAssignment_data->data_length,
								pAssignment_data->pData);

		META_GO_ERROR_2(metaStatus==META_SUCCESS,
						"metaStatus=%s [%u]",
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		msmStatus = getSegmentBoundary(	pPlayContext->playConHandle,
										NULL,
										&returnedPacket,
										&returnedPacket);

		META_GO (msmStatus != MSM_INDEXER_STATUS_ERROR);

		XI64_to_xint64_t(&returnedPacket, &pAssignment_data->assign_handle.position_by_packet);
		XI64_to_xint64_t(&returnedPacket, &pAssignment_data->position_by_packet);

		/* dummy will be updated later if needed */
		pAssignment_data->assign_handle.bIs_dummy_handle = false;
	}
	else /* there is no assign at all */
	{
		/* We got no assignment in effect. Check returen BOF or BOS */
		bStartSegment = true;
		msmStatus = getSegmentBoundary(	pPlayContext->playConHandle,
										&bStartSegment,
										NULL,
										&returnedPacket);

		META_GO_ERROR_2((msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_FILE) || (msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT),
						"unexpected status %d, p.Con=0x%lx",
						msmStatus,
						pPlayContext->playConHandle);

		XI64_to_xint64_t(&returnedPacket, &pAssignment_data->assign_handle.position_by_packet);
		XI64_to_xint64_t(&returnedPacket, &pAssignment_data->position_by_packet);
		/* dummy will be updated later to true */
	}

META_EXIT_POINT:
	/* Check if we come across gc hole i.e. the request and the playback position are in different segments.
		The check done here even it was done by MetaIndexGetOffset, since the playback position may move during
		this function since setPosition done on another thread */
	if ((bTimeValid == true) && (pPlayContext != NULL))
	{
		metaStatus = isInPlayBoundaries(pPlayContext->playConHandle, requestedPacket);

		if (metaStatus!=META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->position_by_packet));
			MSM_INDEXER_GetInvalid64(&(pAssignment_data->assign_handle.position_by_packet));
			META_PRINT_ERROR_1("isInPlayBoundaries failed for index handle 0x%lx", index_handle);

			if (metaStatus == META_FAIL_OUT_OF_FILE_RANGE)
			{
				msmStatus = MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS;
			}
		}
	}

	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", index_handle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	/* if there is no data update the data_length to 0. if the buffer is too small the length present the needed buffer */
	if (	(MSM_INDEXER_IsInvalid64(&pAssignment_data->position_by_packet))
		&&	(msmStatus != MSM_INDEXER_STATUS_BUFFER_TOO_SMALL))
	{
		pAssignment_data->data_length = 0u;
	}

	if ((msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_FILE) || (msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT))
	{
		pAssignment_data->data_length = 0u;
		pAssignment_data->assign_handle.bIs_dummy_handle = true;
	}

	META_PRINT_DEBUG_5( "returning data at packet %s, for index handle %#x, requested time=%s, readFromDisk=%u. status=0x%lx",
						MetaUtlXi64ToHex(returnedPacket, hex64Buffer1),
						index_handle,
						MetaUtlXi64ToHex(positionByTime, hex64Buffer),
						bReadFromDisk,
						msmStatus);

	return (msmStatus);
#else
	META_PRINT_WARN_0("Not Implemented!");
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
#endif
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetBoundariesBeforeHandle(const MSM_INDEXER_HANDLE		index_handle,
													const MSM_INDEXER_ASSIGN_HANDLE	*pAssign_handle,
													MSM_INDEXER_BOUNDARY			*pEnd_boundary,
													MSM_INDEXER_BOUNDARY			*pStart_boundary)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetBoundariesBeforeHandle");

	META_PACKET_NUM 		requestedPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	xint64_t_to_XI64(&pAssign_handle->position_by_packet, &requestedPacket);

	META_PRINT_DEBUG_2( "Starting for index handle %#x, packet=%s",
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer));

	return getBoundariesByHandle(	index_handle,
									pAssign_handle,
									true, /* boundaries before handle */
									pEnd_boundary,
									pStart_boundary);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetBoundariesAfterHandle(	const MSM_INDEXER_HANDLE		index_handle,
													const MSM_INDEXER_ASSIGN_HANDLE	*pAssign_handle,
													MSM_INDEXER_BOUNDARY			*pStart_boundary,
													MSM_INDEXER_BOUNDARY			*pEnd_boundary)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetBoundariesAfterHandle");

	META_PACKET_NUM 		requestedPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	xint64_t_to_XI64(&pAssign_handle->position_by_packet, &requestedPacket);

	META_PRINT_DEBUG_2( "Starting for index handle %#x, packet=%s",
						index_handle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer));

	return getBoundariesByHandle(	index_handle,
									pAssign_handle,
									false, /* boundaries after handle */
									pEnd_boundary,
									pStart_boundary);
}


/*===========================================================================*/
/*
The variables pAssignment_array and pReturned_assignments_count aren’t declare
as constant because this function has a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsAfterTime (
	MSM_INDEXER_HANDLE						index_handle,
	xint64_t					position_by_time,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT  *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetNextAssignmentsAfterTime");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint -save +e818 */

/*===========================================================================*/
/*
The variables pAssignment_array and pReturned_assignments_count aren’t declare
as constant because this function has a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsAfterPacket (
	MSM_INDEXER_HANDLE						index_handle,
	xint64_t						position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetNextAssignmentsAfterPacket");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint -save +e818 */

/*===========================================================================*/
/*
The variables pAssignment_array and pReturned_assignments_count aren’t declare
as constant because this function has a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsFromTime (
	MSM_INDEXER_HANDLE						index_handle,
	xint64_t					position_by_time,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint -save +e818 */

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsFromPacket (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
#ifndef META_NON_DEBUG
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetNextAssignmentsFromPacket");

	META_PACKET_NUM			positionByPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);

	xint64_t_to_XI64(&position_by_packet, &positionByPacket);
	META_PRINT_DEBUG_3( "Starting for for index handle %#x, packet=%s, requested_assignments=%u",
						index_handle,
						MetaUtlXi64ToHex(positionByPacket, hex64Buffer),
						requested_assignments_count);
#endif

	return getAssignmentsByPacket(
				index_handle,
				position_by_packet,
				requested_assignments_count,
				false, /* don't skip the assignment that in effect at the requested packet */
				true, /* forward*/
				true, /* retrieve time */
				pAssignment_array,
				pReturned_assignments_count);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssigFromPktOptTime(
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool						bRetrive_assignments_time,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
#ifndef META_NON_DEBUG
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetNextAssigFromPktOptTime");

	META_PACKET_NUM 		positionByPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);

	xint64_t_to_XI64(&position_by_packet, &positionByPacket);
	META_PRINT_DEBUG_3( "Starting for for index handle %#x, packet=%s, requested_assignments=%u",
						index_handle,
						MetaUtlXi64ToHex(positionByPacket, hex64Buffer),
						requested_assignments_count);
#endif

	return getAssignmentsByPacket(index_handle,
									position_by_packet,
									requested_assignments_count,
									false, /* don't skip the assignment that in effect at the requested packet */
									true, /* forward */
									bRetrive_assignments_time,
									pAssignment_array,
									pReturned_assignments_count);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssigAfterPktOptTime(
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool						bRetrive_assignments_time,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
#ifndef META_NON_DEBUG
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetNextAssigAfterPktOptTime");

	META_PACKET_NUM 		positionByPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);

	xint64_t_to_XI64(&position_by_packet, &positionByPacket);
	META_PRINT_DEBUG_3( "Starting for for index handle %#x, packet=%s, requested_assignments=%u",
						index_handle,
						MetaUtlXi64ToHex(positionByPacket, hex64Buffer),
						requested_assignments_count);
#endif

	return getAssignmentsByPacket(index_handle,
									position_by_packet,
									requested_assignments_count,
									true, /* skip the assignment that in effect at the requested packet */
									true, /* forward */
									bRetrive_assignments_time,
									pAssignment_array,
									pReturned_assignments_count);
}
/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsBeforeTime (MSM_INDEXER_HANDLE			index_handle,
	xint64_t						position_by_time,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetPreviousAssignmentsBeforeTime");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint +e818 */

/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsBeforePacket (MSM_INDEXER_HANDLE		index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetPreviousAssignmentsBeforePacket");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint +e818 */

/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsFromTime (MSM_INDEXER_HANDLE		index_handle,
	xint64_t					position_by_time,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetPreviousAssignmentsFromTime");

	META_PRINT_WARN_0("Not Implemented!");

	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
}
/*lint +e818 */

/*===========================================================================*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsFromPacket (MSM_INDEXER_HANDLE			index_handle,
	xint64_t						position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
#ifndef META_NON_DEBUG
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetPreviousAssignmentsFromPacket");

	META_PACKET_NUM 		positionByPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);

	xint64_t_to_XI64(&position_by_packet, &positionByPacket);
	META_PRINT_DEBUG_3( "Starting for for index handle %#x, packet=%s, requested_assignments=%u",
						index_handle,
						MetaUtlXi64ToHex(positionByPacket, hex64Buffer),
						requested_assignments_count);
#endif

	return getAssignmentsByPacket(
				index_handle,
				position_by_packet,
				requested_assignments_count,
				false, /* don't skip the assignment that in effect at the requested packet */
				false, /* backward*/
				true, /* retrieve time */
				pAssignment_array,
				pReturned_assignments_count);
}
/*lint +e818 */
/*===========================================================================*/

SYSTEM_STATUS MSM_INDEXER_GetPrevAssigFromPktOptTime(
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool						bRetrive_assignments_time,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
#ifndef META_NON_DEBUG
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetPrevAssigFromPktOptTime");

	META_PACKET_NUM 		positionByPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);

	xint64_t_to_XI64(&position_by_packet, &positionByPacket);
	META_PRINT_DEBUG_3( "Starting for for index handle %#x, packet=%s, requested_assignments=%u",
						index_handle,
						MetaUtlXi64ToHex(positionByPacket, hex64Buffer),
						requested_assignments_count);
#endif

	return getAssignmentsByPacket(index_handle,
									position_by_packet,
									requested_assignments_count,
									false, /* don't skip the assignment that in effect at the requested packet */
									false, /* backward */
									bRetrive_assignments_time,
									pAssignment_array,
									pReturned_assignments_count);
}
/*===========================================================================*/

SYSTEM_STATUS MSM_INDEXER_GetPrevAssigBeforePktOptTime(
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool						bRetrive_assignments_time,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
{
#ifndef META_NON_DEBUG
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetPrevAssigBeforePktOptTime");

	META_PACKET_NUM 		positionByPacket;
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);

	xint64_t_to_XI64(&position_by_packet, &positionByPacket);
	META_PRINT_DEBUG_3( "Starting for for index handle %#x, packet=%s, requested_assignments=%u",
						index_handle,
						MetaUtlXi64ToHex(positionByPacket, hex64Buffer),
						requested_assignments_count);
#endif

	return getAssignmentsByPacket(index_handle,
									position_by_packet,
									requested_assignments_count,
									true, /* skip the assignment that in effect at the requested packet */
									false, /* backward */
									bRetrive_assignments_time,
									pAssignment_array,
									pReturned_assignments_count);
}
/*===========================================================================*/

SYSTEM_STATUS MSM_INDEXER_GetFirstAssignment (MSM_INDEXER_HANDLE			index_handle,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetFirstAssignment");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			firstAssignHandle;

	META_PRINT_DEBUG_1( "index handle %#x",	index_handle);

	msmStatus = MSM_INDEXER_STATUS_OK;

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if ((metaStatus = getPlayContextByIndexHandle(
				index_handle,
				&pPlayContext,
				&indexOffset)) != META_SUCCESS)
			{
				msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
			}

			if (metaStatus == META_SUCCESS)
			{
				/* Get first assignment	*/
				if ((metaStatus = MetaVariableFirstAssign(
					pPlayContext->playConHandle,
					pPlayContext->aIndexPlayData[indexOffset].varHandle,
					&firstAssignHandle)) != META_SUCCESS)
				{
					META_PRINT_FATAL_1(
						"can't get first assignment for index handle %#x!",
						index_handle);
					if (metaStatus == META_FAIL_DISK_READ)
					{
						msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
					}
					else
					{
						msmStatus = MSM_INDEXER_STATUS_ERROR;
					}
				}
			}

			/* Get the Assignment's data */
			if (metaStatus == META_SUCCESS)
			{
				/* the variable firstAssignHandle was initialized */
				/*lint -save -e644 */
				if (firstAssignHandle != META_NULL_HANDLE)
					/*lint +e644 */
				{
					metaStatus = getAssignmentData (pPlayContext->playConHandle,
													firstAssignHandle,
													true,
													&msmStatus,
													pAssignment);
					if (metaStatus == META_FAIL_DISK_READ)
					{
						msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
					}
					else if (metaStatus != META_SUCCESS)
					{
						msmStatus = MSM_INDEXER_STATUS_ERROR;
					}
					else
					{
						/*
						There is no any special care for this case
						But Misra demands to add else after if-else-if statement
						*/
					}

				}
				else
				{
					msmStatus = MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST;
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetLastAssignment (
							MSM_INDEXER_HANDLE			index_handle,
							MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetLastAssignment");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_MASTER_CONTEXT  *pMasterContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;
	META_CONTEXT_OFF		contextOffset;
	XBOOL					bRealPlayback;
	XBOOL					bRecordIndexOpened;
	META_CONTEXT			playConHandle;

	META_PRINT_DEBUG_1("index handle %#x", index_handle);

	msmStatus 		= MSM_INDEXER_STATUS_OK;
	contextOffset	= 0U;
	bRecordIndexOpened	= XFALSE;

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			metaStatus = getMasterContextByIndexHandle(
								index_handle,
								&pMasterContext,
								&indexOffset,
								&bRecordIndexOpened);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1("getMasterContextByIndexHandle failed! stat = %s",
									MetaUtlStatusToString(metaStatus));
				msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
			}

			if (metaStatus == META_SUCCESS)
			{
				/* Get last assignment	*/
				metaStatus = MetaVariableLastAssignByMaster(
										pMasterContext->masterConHandle,
										pMasterContext->aIndexMasterData[indexOffset].varHandle,
										&assignHandle);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_1(
						"can't get last"
						" assignment for index handle %#x!",
						index_handle);
					if (metaStatus == META_FAIL_DISK_READ)
					{
						msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
					}
					else
					{
						msmStatus = MSM_INDEXER_STATUS_ERROR;
					}
				}
			}

			if (bRecordIndexOpened == XTRUE)
			{
				resetRecordCloseIndex (pMasterContext, indexOffset);
			}

			/* Get the Assignment's data */
			if (metaStatus == META_SUCCESS)
			{
				/* the variable assignHandle was initialized */
				/*lint -save -e644 */
				if (assignHandle != META_NULL_HANDLE)
					/*lint +e644 */
				{
					metaStatus = MetaUtlGetPlayOrMinPlayContext(
										pMasterContext->masterConHandle,
										&contextOffset,
										&playConHandle,
										&bRealPlayback);

					if (metaStatus == META_SUCCESS)
					{
						metaStatus = getAssignmentData (
							playConHandle,
							assignHandle,
							true,
							&msmStatus,
							pAssignment);
						if (metaStatus == META_FAIL_DISK_READ)
						{
							msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
						}
						else if (metaStatus != META_SUCCESS)
						{
							msmStatus = MSM_INDEXER_STATUS_ERROR;
						}
						else
						{
							/*
							There is no any special care for this case
							But Misra demands to add else after if-else-if statement
							*/
						}
					}
				}
				else
				{
					msmStatus = MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST;
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterAssignmentListener(
									MSM_INDEXER_HANDLE				index_handle,
									MSM_INDEXER_ASSIGNMENT_LISTENER	assign_listener,
									MSM_INDEXER_USER_COOKIE			cookie)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_RegisterAssignmentListener");

	SYSTEM_STATUS			msmStatus;

	META_PRINT_DEBUG_1( "index handle %#x", index_handle);

	msmStatus = registerAssignmentListenerByType(index_handle, assign_listener, cookie, ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT);

	if (msmStatus != MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_ERROR_2(	"failed, status=0x%x, index_handle=%u", msmStatus, index_handle);
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignmentListener(MSM_INDEXER_HANDLE		index_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_UnRegisterAssignmentListener");

	SYSTEM_STATUS			msmStatus;

	META_PRINT_DEBUG_1( "index handle %#x", index_handle);

	msmStatus = unRegisterAssignmentListenerByType(index_handle, ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT);

	if (msmStatus != MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_ERROR_2(	"failed, status=0x%x, index_handle=%u", msmStatus, index_handle);
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterNewAssignmentStoredListener(
													MSM_INDEXER_HANDLE					index_handle,
													MSM_INDEXER_ASSIGNMENT_LISTENER		assign_listener,
													MSM_INDEXER_USER_COOKIE				cookie)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_RegisterNewAssignmentStoredListener");

	SYSTEM_STATUS			msmStatus;

	META_PRINT_DEBUG_1( "index handle %#x", index_handle);

	msmStatus = registerAssignmentListenerByType(index_handle, assign_listener, cookie, ASSIGNMET_NOTIFICATION_TYPE_STORED);

	if (msmStatus != MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_ERROR_2(	"failed, status=0x%x, index_handle=%u", msmStatus, index_handle);
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterNewAssignmentStoredListener(MSM_INDEXER_HANDLE		index_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_UnRegisterNewAssignmentStoredListener");

	SYSTEM_STATUS			msmStatus;

	META_PRINT_DEBUG_1( "index handle %#x", index_handle);

	msmStatus = unRegisterAssignmentListenerByType(index_handle, ASSIGNMET_NOTIFICATION_TYPE_STORED);

	if (msmStatus != MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_ERROR_2(	"failed, status=0x%x, index_handle=%u", msmStatus, index_handle);
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterAssignCloseListener(
	MSM_INDEXER_HANDLE				index_handle,
	MSM_INDEXER_CLOSE_LISTENER		close_listener,
	MSM_INDEXER_USER_COOKIE        cookie)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_RegisterAssignCloseListener");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;


	META_PRINT_DEBUG_1( "index handle %#x",	index_handle);

	msmStatus = MSM_INDEXER_STATUS_OK;
	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if (IS_MASTER_CONTEXT(index_handle))
			{
				metaStatus = getMasterContextByIndexHandle(index_handle,
					&pMasterContext,
					&indexOffset,
					NULL /* relevant only for play index handle  */);

				if (metaStatus == META_SUCCESS)
				{
					if (pMasterContext->aIndexMasterData[indexOffset].indexType !=
						MSM_INDEXER_INDEX_TYPE_GENERAL)
					{
						META_PRINT_WARN_1(
							"the index was opened in %s mode and thus "
							"should not be aware of closing the recording",
							gaIndextypesStrings[pMasterContext->aIndexMasterData[indexOffset].indexType]);

						msmStatus = MSM_INDEXER_STATUS_INDEX_TYPE_NOT_ALLOWED;

						metaStatus = META_FAILURE;
					}
				}
				else
				{
					META_PRINT_ERROR_1("getMasterContextByIndexHandle failed! stat = %s",
										MetaUtlStatusToString(metaStatus));
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}

				if (metaStatus == META_SUCCESS)
				{
					pMasterContext->aIndexMasterData[indexOffset].closeListener
						= close_listener;
					pMasterContext->aIndexMasterData[indexOffset].cookie
						= cookie;
				}
			}
			else
			{
				metaStatus = getPlayContextByIndexHandle(index_handle,
					&pPlayContext,
					&indexOffset);

				if (metaStatus != META_SUCCESS)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
				/* Currently this callback is not needed in playback */
				else
				{
					msmStatus = MSM_INDEXER_STATUS_OK;
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0("failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0("failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignCloseListener(
	MSM_INDEXER_HANDLE		index_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_UnRegisterAssignCloseListener");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;


	META_PRINT_DEBUG_1("index handle %#x", index_handle);


	msmStatus = MSM_INDEXER_STATUS_OK;

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if (IS_MASTER_CONTEXT(index_handle))
			{
				metaStatus = getMasterContextByIndexHandle(index_handle,
					&pMasterContext,
					&indexOffset,
					NULL /* relevant only for play index handle  */);

				if (metaStatus == META_SUCCESS)
				{
					if (pMasterContext->aIndexMasterData[indexOffset].closeListener
						== NULL)
					{
						META_PRINT_WARN_1(
							"there is no close listner function for index handle %#x",
							index_handle);

						msmStatus = MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED;

					}
					pMasterContext->aIndexMasterData[indexOffset].closeListener
						= NULL;
				}
				else
				{
					META_PRINT_ERROR_1("getMasterContextByIndexHandle failed! stat = %s",
										MetaUtlStatusToString(metaStatus));
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
			}
			else
			{
				metaStatus = getPlayContextByIndexHandle(index_handle,
					&pPlayContext,
					&indexOffset);

				if (metaStatus != META_SUCCESS)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
				/* Currently this callback is not needed in playback */
				else
				{
					msmStatus = MSM_INDEXER_STATUS_OK;
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0("failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0("failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterCacheWindowListener(
								MSM_INDEXER_HANDLE					index_handle,
								MSM_INDEXER_CACHE_WINDOW_LISTENER	cache_window_listener,
								MSM_INDEXER_USER_COOKIE				cookie)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_RegisterCacheWindowListener");

#ifdef META_AD_SMART
	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	XBOOL 					bHasListener;
	XBOOL 					bSemAcquired;
	int						osStatus;
	int						indexOffset;

	META_PRINT_DEBUG_1("Starting for index handle %#x", index_handle);

	msmStatus    = MSM_INDEXER_STATUS_OK;
	bSemAcquired = XFALSE;
	META_GO_SET(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY);

	META_GO_SET_ERROR_0(cache_window_listener != NULL, msmStatus, MSM_INDEXER_STATUS_INVALID_LISTENER, "Null listener");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", index_handle);

	bSemAcquired = XTRUE;


	metaStatus = getPlayContextByIndexHandle(	index_handle,
												&pPlayContext,
												&indexOffset);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS,
					msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
					"failed on getPlayContextByIndexHandle for index handle %u", index_handle);

	META_GO_SET_ERROR_1(pPlayContext->aIndexPlayData[indexOffset].cacheWindowListener == NULL,
					msmStatus, MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED,
					"Listener already registered index handle %#x", index_handle);

	metaStatus = MetaVarCheckBufferListener(pPlayContext->playConHandle,
											pPlayContext->aIndexPlayData[indexOffset].varHandle,
											&bHasListener);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS,
					msmStatus, MSM_INDEXER_STATUS_ERROR,
					"Failed on MetaVarCheckBufferListener index handle %#x", index_handle);

	/* if no listener is registered on meta var, register listener */
	if ( !(bHasListener) )
	{
		metaStatus = MetaVarRegisterBufferListener(	pPlayContext->playConHandle,
													pPlayContext->aIndexPlayData[indexOffset].varHandle,
													fnVarBufferNotify);

		META_GO_SET_ERROR_1(metaStatus == META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"Failed on MetaVarRegisterBufferListener for playConHandle = %#x", pPlayContext->playConHandle);
	}

	pPlayContext->aIndexPlayData[indexOffset].cacheWindowListener = cache_window_listener;
	pPlayContext->aIndexPlayData[indexOffset].cacheWindowCookie	= cookie;

META_EXIT_POINT:
	if (bSemAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", index_handle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return (msmStatus);
#else
	META_PRINT_WARN_0("Not Implemented!");
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
#endif
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterCacheWindowListener(
								MSM_INDEXER_HANDLE		index_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_UnRegisterCacheWindowListener");

#ifdef META_AD_SMART
	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	XBOOL					bSemAcquired;
	int 					osStatus;
	int 					indexOffset;

	META_PRINT_DEBUG_1("Starting for index handle %#x", index_handle);

	msmStatus	 = MSM_INDEXER_STATUS_OK;
	bSemAcquired = XFALSE;
	META_GO_SET(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY);

 	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", index_handle);

	bSemAcquired = XTRUE;

 	metaStatus = getPlayContextByIndexHandle(	index_handle,
												&pPlayContext,
												&indexOffset);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS,
					msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
					"failed on getPlayContextByIndexHandle for index handle %u", index_handle);

	META_GO_SET_ERROR_1(pPlayContext->aIndexPlayData[indexOffset].cacheWindowListener != NULL,
					msmStatus, MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED,
					"Listener is not registered index handle %#x", index_handle);

#if 0
	/* not doing unregister to meta_var in order to avoid race condition of unregister during callback.
		The call to the callbeak from meta_var doesn't done under semaphore, so we can't avoid race codition
		if we do un register */
	metaStatus = MetaVarUnRegisterBufferListener( pPlayContext->playConHandle,
													pPlayContext->aIndexPlayData[indexOffset].varHandle);
#endif
	pPlayContext->aIndexPlayData[indexOffset].cacheWindowListener = NULL;
	pPlayContext->aIndexPlayData[indexOffset].cacheWindowCookie = 0U;

META_EXIT_POINT:
	if (bSemAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", index_handle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return (msmStatus);
#else
	META_PRINT_WARN_0("Not Implemented!");
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
#endif
}

 /*===========================================================================*/

SYSTEM_STATUS MSM_INDEXER_GetMCMHandleFromIndexHandle (MSM_INDEXER_HANDLE     index_handle,
	MCM_MEDIACONN_HANDLE  *pMCM_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetMCMHandleFromIndexHandle");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;

	META_PRINT_DEBUG_1("index handle %#x", index_handle);

	msmStatus		= MSM_INDEXER_STATUS_OK;
	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		*pMCM_handle	= MCM_MEDIACONN_HANDLE_INVALID;

		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			/* if this index handle is an index handle of a master context */
			if (IS_MASTER_CONTEXT(index_handle))
			{
				metaStatus = getMasterContextByIndexHandle(index_handle, &pMasterContext, &indexOffset, NULL /* relevant only for play index handle  */);

				if (metaStatus == META_FAIL_INVALID_VARIABLE)
				{
					META_PRINT_ERROR_1("getMasterContextByIndexHandle failed! stat = %s",
										MetaUtlStatusToString(metaStatus));
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
				else if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_1("getMasterContextByIndexHandle failed! stat = %s",
									  MetaUtlStatusToString(metaStatus));
					msmStatus = MSM_INDEXER_STATUS_ERROR;
				}
				else
				{
					*pMCM_handle = (MCM_MEDIACONN_HANDLE)(pMasterContext->masterConHandle);
				}
			}
			else
			{
				metaStatus = getPlayContextByIndexHandle(index_handle, &pPlayContext, &indexOffset);

				if (metaStatus == META_FAIL_INVALID_VARIABLE)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
				else if (metaStatus != META_SUCCESS)
				{
					msmStatus = MSM_INDEXER_STATUS_ERROR;
				}
				else
				{
					*pMCM_handle = (MCM_MEDIACONN_HANDLE)(pPlayContext->playConHandle);
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0("failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0("failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}
/*===========================================================================*/
#ifdef META_BUILD_FUSION
SYSTEM_STATUS MSM_INDEXER_IsLegacyRecording (MCM_MEDIACONN_HANDLE MCM_handle,
	bool *pIs_legacy)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_IsLegacyRecording");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	META_CONTEXT			playConHandle;
	XBOOL					bIsLegacy;


	META_PRINT_DEBUG_1("MCM_handle %#x",	MCM_handle);

	msmStatus = MSM_INDEXER_STATUS_OK;

	if (pIs_legacy == NULL)
	{
		msmStatus = MSM_INDEXER_STATUS_ERROR;
		META_PRINT_ERROR_0("pIs_legacy is NULL");
	}

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		metaStatus = MetaGetContext(MCM_handle, &playConHandle);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1(
				"MetaGetContext failed, stat = %s",
				MetaUtlStatusToString(metaStatus));
			msmStatus = MSM_INDEXER_STATUS_INVALID_MCM_HANDLE;
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMfsIsLegacyRecording(playConHandle,&bIsLegacy);
			if(metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
					"MetaMfsIsLegacyRecording failed, stat = %s",
					MetaUtlStatusToString(metaStatus));
				msmStatus = MSM_INDEXER_STATUS_ERROR;
			}
			else
			{

				/* The variable pIs_legacy isn’t null if we pass the condition above */
				/*lint -save -e613 */
				if(bIsLegacy == XTRUE)
				{
					*pIs_legacy = true;
				}
				else
				{
					*pIs_legacy = false;
				}
				/*lint +e613 */
			}
		}
	}

	META_PRINT_DEBUG_2(
		"MCM_handle %#x,bIsLegacy=%s",
		MCM_handle,
		(bIsLegacy == XTRUE)?"XTRUE":"XFALSE");
	return(msmStatus);
}
#endif

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_IsSameHandle (
	const MSM_INDEXER_ASSIGN_HANDLE			*pHandle1,
	const MSM_INDEXER_ASSIGN_HANDLE 		*pHandle2,
	bool									*pbIs_same)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_CACHE_IsSameHandle");

	SYSTEM_STATUS	msmStatus;
	msmStatus = MSM_INDEXER_STATUS_OK;

	META_GO_SET_ERROR_0(pHandle1 != NULL, msmStatus ,MSM_INDEXER_STATUS_ERROR,"pHandle1 == NULL");
	META_GO_SET_ERROR_0(pHandle2 != NULL, msmStatus ,MSM_INDEXER_STATUS_ERROR,"pHandle2 == NULL");
	META_GO_SET_ERROR_0(pbIs_same != NULL, msmStatus ,MSM_INDEXER_STATUS_ERROR,"pbIs_same == NULL");

	*pbIs_same = (!xint64_t_cmp(&pHandle1->position_by_packet, &pHandle2->position_by_packet));
META_EXIT_POINT:
	return msmStatus;
}
/*===========================================================================*/

void MSM_INDEXER_GetInvalid64 (xint64_t 		*pData64)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetInvalid64");

	META_GO_ERROR_0(pData64 != NULL, "pData64 == NULL");
	XI64_to_xint64_t(&Invalid64, pData64);

META_EXIT_POINT:
	return;
}
/*===========================================================================*/
bool MSM_INDEXER_IsInvalid64 (const xint64_t 		*pData64)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_IsInvalid64");

	bool		bEqual;
	xint64_t invalid64_t;

	bEqual = false;

	META_GO_ERROR_0(pData64 != NULL, "pData64 == NULL");
	XI64_to_xint64_t(&Invalid64, &invalid64_t);
	bEqual = (!xint64_t_cmp(pData64, &invalid64_t));

META_EXIT_POINT:
	return bEqual;
}
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetLastStartPosition(
					MCM_MEDIACONN_HANDLE				MCM_handle,
					MSM_INDEXER_ASSIGNMENT_POSITION		*pLastStartPosition)
{
	META_DEBUG_DEFINE_FUNC("MSM_INDEXER_GetLastStartPosition");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	META_CONTEXT			masterConHandle;
	META_PACKET_NUM			startPacket;
	META_TIME				startTime;

	META_PRINT_DEBUG_1("MCM_handle %#x",	MCM_handle);

	msmStatus = MSM_INDEXER_STATUS_OK;

	META_GO_SET_ERROR_0(pLastStartPosition != NULL, msmStatus ,MSM_INDEXER_STATUS_ERROR,"pLastStartPosition == NULL");
	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus ,MSM_INDEXER_STATUS_MSM_NOT_READY, "msm is not ready");

	metaStatus = MetaGetContext(MCM_handle, &masterConHandle);
	META_GO_SET_ERROR_1(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_MCM_HANDLE,
						"MetaGetContext failed, stat = %s",MetaUtlStatusToString(metaStatus));

	META_GO_SET_ERROR_1(META_IS_MASTER_HANDLE(masterConHandle), msmStatus, MSM_INDEXER_STATUS_ERROR,
						"MCM_handle [0x%x] is not a record contexts", MCM_handle);

	metaStatus = MetaIndexGetRecordInitialPosByMaster(	masterConHandle,
														&startPacket,
														&startTime);
	META_GO_SET_ERROR_3(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"MetaIndexGetRecordInitialPosByMaster failed for masterConHandle 0x%lx, status %s [%u]",
						masterConHandle,
						MetaUtlStatusToString(metaStatus),
						metaStatus);

	XI64_to_xint64_t(&startPacket, &pLastStartPosition->position_by_packet);
	XI64_to_xint64_t(&startTime, &pLastStartPosition->position_by_time);

META_EXIT_POINT:
	return msmStatus;
}

/******************************************************************************\
\LOCAL FUNCTIONS
\******************************************************************************/

/******************************************************************************
 *
 * memoryRequest -- request the memory that needed to be allocate for this module
 *				this function called during the stb init
 *
 * OUTPUTS
 *		returns 		META_SUCCESS if data successful,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS memoryRequest 		(void)
{
	META_DEBUG_DEFINE_FUNC("memoryRequest");
	META_STATUS		metaStatus;
	uint32_t		i;
	uint32_t		*pMaxAssignSizeForMsmIndexer;

	metaStatus = MetaParGetParameter( META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE_FOR_CACHING_AND_NOTIFYING,(void**)&pMaxAssignSizeForMsmIndexer);

	/* this memory is for onHoldData (cache data that received before first rasp event (recordRunning))
		maxAssignmentSize is allocated twice, assuming that up to 5 assignment allocate
		before start streaming */
	for (i=0U; i<5U; i++)
	{
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD, *pMaxAssignSizeForMsmIndexer);
		}
	}

	/* used at opMasterContextArrays */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD, sizeof(INDEX_MASTER_DATA)*(uint32_t)MaxNumOfVars);
	}

	/* used for callback,in order to return the data. this memory buffer used for all the
		playbacks and all the clients */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, *pMaxAssignSizeForMsmIndexer);
	}

	/* used at opPlayContextArrays */
	if (metaStatus == META_SUCCESS)
	{
		/* when OpenIndex (for reading) is called during recording */
		metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,sizeof(INDEX_PLAY_DATA)*(uint32_t)MaxNumOfVars);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,sizeof(INDEX_PLAY_DATA)*(uint32_t)MaxNumOfVars);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,sizeof(INDEX_PLAY_DATA)*(uint32_t)MaxNumOfVars);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,sizeof(INDEX_PLAY_DATA)*(uint32_t)MaxNumOfVars);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("MetaMemRequest failed");
	}

	return(metaStatus);
}

/******************************************************************************
*
* allocPlayContext -- allocate play context
*
* INPUTS
*		playConHandle	playConHandle.
*		MCMHandle		mcm handle
*
* IN-OUT
*		pPlayContext	play Context

* OUTPUTS
*		returns			META_SUCCESS if OK,
*						failure status if not
*
******************************************************************************/
static META_STATUS allocPlayContext (	META_CONTEXT				playConHandle,
										MCM_MEDIACONN_HANDLE		MCMHandle,
										INDEXER_PLAY_CONTEXT	   *pPlayContext)
{
	META_DEBUG_DEFINE_FUNC("allocPlayContext");

	META_STATUS					metaStatus;

	/* init the playConHandle before calling to the funciton since, the function used this value*/
	pPlayContext->playConHandle 		= playConHandle;

	metaStatus = opPlayContextArrays(pPlayContext, OP_ALLOC);

	if (metaStatus == META_SUCCESS)
	{
		pPlayContext->srcType				= SRC_TYPEMcmMediaconnHandle;
		pPlayContext->src.MCMHandle			= MCMHandle;
		initIndexHandleCount(playConHandle, &(pPlayContext->handleCount));
		pPlayContext->shouldCloseDescriptor	= XFALSE;

		META_PRINT_DEBUG_2(
			"handleCount[0x%x] sets for playCon=0x%lx",
			pPlayContext->handleCount,
			playConHandle);
	}
	else
	{
		/* rollback */
		pPlayContext->playConHandle			= META_NULL_HANDLE;
	}

	return metaStatus;
}

/******************************************************************************
*
* openOrCreateRecordIndex --
*		create an record index handle at msm_indexer, if the variable not exist at
*		meta_var, new variable will be created
*
* INPUTS
*
* OUTPUTS
*		returns
*
******************************************************************************/
static SYSTEM_STATUS openOrCreateRecordIndex (
						INDEXER_MASTER_CONTEXT	*pMasterContext,
						const uint8_t			*pIndex_name,
						MSM_INDEXER_INDEX_TYPE  indexType,
						MSM_INDEXER_HANDLE		*pIndex_handle)
{
	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	META_VARIABLE			varHandle;
	META_PACKET_NUM			lastPktBeforePadding;
	META_PACKET_NUM			lastPktAfterPadding;

	META_DEBUG_DEFINE_FUNC("openOrCreateRecordIndex");

	msmStatus  = MSM_INDEXER_STATUS_OK;
	*pIndex_handle = MSM_INDEXER_ILLEGAL_HANDLE;
	metaStatus = MetaDefineVariable(pMasterContext->masterConHandle,
									(META_NAME_LENGTH)(strlen((const char *)pIndex_name)),
									(const char *)pIndex_name,
									META_NULL_HANDLE,
									&varHandle);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3(
			"MetaDefineVariable for var=%s failed with status=%s [%u]",
			(const char *)pIndex_name,
			MetaUtlStatusToString(metaStatus),
			metaStatus);

		if (metaStatus == META_FAIL_TOOMANY_VARIABLES)
		{
			msmStatus = MSM_INDEXER_STATUS_TOO_MANY_INDEXES;
		}
		else
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/* the variables pMasterContext and varHandle were initialized */
		/*lint -save -e644 */
		if(pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].varHandle == META_NULL_HANDLE)
		/*lint +e644 */
		{
			/*
				The variable handle is +META_BASE_HANDLE to the offset in the array
			*/
			metaStatus = MetaVarGetAppendPacketOffset(
											pMasterContext->masterConHandle,
											&lastPktBeforePadding,
											&lastPktAfterPadding);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_WARN_2  (
					" failed for masterConHandle=0x%lx index name=%s",
					pMasterContext->masterConHandle,
					pIndex_name);
				msmStatus		= MSM_INDEXER_STATUS_ERROR;
			}
			else
			{
				pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].varHandle = varHandle;
				pMasterContext->handleCount++;
				pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].indexHandle =
					pMasterContext->handleCount;
				pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].closeListener = NULL;
				pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].cookie = 0U;
				pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].indexType	= indexType;
				/* We don't need the function's return value, so we ignore it */
				/*lint -save -e534 */
				XI64Set(&(pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].lastPktBeforePadding), &lastPktBeforePadding);
				XI64Set(&(pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].recordInitialPacket), &lastPktAfterPadding);
				/*lint +e534 */
				MetaUtlSetInvalidUI64(&pMasterContext->aIndexMasterData[varHandle-META_BASE_HANDLE].truncatePacket);
				/* from MDI version 169, returning valid index handle only in case of success */
				*pIndex_handle = pMasterContext->handleCount;
			}
		}
		else
		{
			META_PRINT_WARN_1(
				"failed: msm_index already exist, index name  %s. Index should be closed before open/create.",
				pIndex_name);
			metaStatus = META_FAILURE;
			msmStatus  = MSM_INDEXER_STATUS_INDEX_ALREADY_EXIST;
		}

		META_PRINT_DEBUG_2( "returned index handle %#x "
							"for varHandle = %d",
							*pIndex_handle,
							varHandle);
	}
	return msmStatus;
}

/******************************************************************************
*
* setNewAssignmentByPacket --
*		This calls MetaAssignValueByAbsolutePacket with the absolute packet (with
*		recordInitial added already)
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						META_FAIL_INVALID_VARIABLE
*						failure status if not
*
******************************************************************************/
static SYSTEM_STATUS setNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
	uint32_t				dataLength,
	const uint8_t	   *pData,
	xint64_t				positionByPacket,
	bool				    bCheckIndexType)
{
	META_DEBUG_DEFINE_FUNC("setNewAssignmentByPacket");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	int						indexOffset;
	META_PACKET_NUM			packetNumber;
	META_PACKET_NUM			absolutePacketNumber;
	META_STORE_POLICY		storePolicy;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/* We don't need the function's return value, so we ignore it */
	/*lint -save -e534 */
	xint64_t_to_XI64(&positionByPacket, &packetNumber);
	/*lint +e534 */

	META_PRINT_DEBUG_2(
		"index handle %#x, packet=%s",
		index_handle,
		MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	msmStatus = MSM_INDEXER_STATUS_OK;
	storePolicy = META_STORE_POLICY_DEFAULT;

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if (!IS_MASTER_CONTEXT(index_handle))
			{
				META_PRINT_WARN_1 ("master index handle is expected (%#x)", index_handle);
				msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
			}
			else
			{
				metaStatus = getMasterContextByIndexHandle(
					index_handle,
					&pMasterContext,
					&indexOffset,
					NULL /* relevant only for play index handle  */);

				if (metaStatus != META_SUCCESS)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
			}

			if (	(msmStatus == MSM_INDEXER_STATUS_OK)
				&&	(true == bCheckIndexType)
				)
			{
				if (pMasterContext->aIndexMasterData[indexOffset].indexType != MSM_INDEXER_INDEX_TYPE_GENERAL) /*lint !e644 variables indexOffset & pMasterContext have been initialized */
				{
					META_PRINT_WARN_1(
						"the indexer is not "
						"allowed to set index by packet, the index open in %s mode.",
						gaIndextypesStrings[pMasterContext->aIndexMasterData[indexOffset].indexType]);

					msmStatus = MSM_INDEXER_STATUS_INDEX_TYPE_NOT_ALLOWED;
				}
			}

			if (msmStatus == MSM_INDEXER_STATUS_OK)
			{
				if ((metaStatus = MetaVarGetAbsolutePktAndTime(
								&packetNumber,
								NULL,
								&(pMasterContext->aIndexMasterData[indexOffset].lastPktBeforePadding),
								NULL,
								&(pMasterContext->aIndexMasterData[indexOffset].recordInitialPacket),
								NULL,
								&absolutePacketNumber,
								NULL)) != META_SUCCESS)
				{
					META_PRINT_ERROR_0("Failed to get absolute packet number, cannot set assignment");
					msmStatus = MSM_INDEXER_STATUS_ERROR;
				}
			}
			if (msmStatus == MSM_INDEXER_STATUS_OK)
			{
				if (XI64GR(&absolutePacketNumber,
							&(pMasterContext->aIndexMasterData[indexOffset].truncatePacket)))/*lint !e645 variable absolutePacketNumber has been initialized */
				{
					META_PRINT_DEBUG_4  (
						"con=0x%lx indexHandle=0x%x: absolutePacketNumber=%s "
						"is greater than truncatePacket=%s, not setting new assignment ",
						pMasterContext->masterConHandle,
						pMasterContext->aIndexMasterData[indexOffset].indexHandle,
						MetaUtlXi64ToHex(absolutePacketNumber, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->aIndexMasterData[indexOffset].truncatePacket, hex64Buffer2)
						);

				}
				else
				{
					if ((metaStatus = MetaAssignValueByAbsolutePacket(
							pMasterContext->masterConHandle,
							pMasterContext->aIndexMasterData[indexOffset].varHandle,
							dataLength,
							pData,
							absolutePacketNumber,
							storePolicy)) != META_SUCCESS)
					{
						/*
						If the specified packet is not after the previously stored
						assignments for this index.

						TODO - add more specific error code
						*/
						if (metaStatus == META_FAIL_INVALID_PACKET_NUM)
						{
							msmStatus = MSM_INDEXER_STATUS_DATA_ALREADY_EXIST;
						}
						else if (metaStatus == META_FAIL_DISK_WRITE)
						{
							msmStatus = MSM_INDEXER_STATUS_DISK_WRITE_FAILURE;
						}
						else if (metaStatus == META_FAIL_DISK_OUT_OF_SPACE)
						{
							msmStatus = MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE;
						}
						else
						{
							msmStatus = MSM_INDEXER_STATUS_ERROR;
						}
					}
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0("failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0("failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}
	return(msmStatus);
}



/******************************************************************************
*
* setAssignmentByPacketNotAbsolute --
*		This calls MetaAssignValueByPacket with the packet number to which meta_var
*		will add the necessary recordInitial.  This is called by SetAtLastStartPosition as
*		there may be an index that is opened at OPEN and not closed each time there
* 		is prepare/free/prepare, so the recordInitial in MSM_Indexer may not be updated
*		properly.  Meta_var has this information properly stored.
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						META_FAIL_INVALID_VARIABLE
*						failure status if not
*
******************************************************************************/
static SYSTEM_STATUS setAssignmentByPacketNotAbsolute
	(MSM_INDEXER_HANDLE	index_handle,
	XI64				positionByPacket,
	uint32_t			dataLength,
	const uint8_t	   *pData)
{
	META_DEBUG_DEFINE_FUNC("setAssignmentByPacketNotAbsolute");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	int						indexOffset;
	META_STORE_POLICY		storePolicy;
	INDEX_MASTER_DATA	   *pIndexHandle;

	META_PRINT_DEBUG_1("index handle %#x",	index_handle);

	/*Support of CGMS */
	storePolicy = META_STORE_POLICY_ALLOW_SAME_PACKET;
	metaStatus = META_SUCCESS;

	msmStatus = MSM_INDEXER_STATUS_OK;

	if (MSM_IsReady() == XFALSE)
	{
		msmStatus = MSM_INDEXER_STATUS_MSM_NOT_READY;
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
		{
			if (!IS_MASTER_CONTEXT(index_handle))
			{
				META_PRINT_WARN_1 ("master index handle is expected (%#x)", index_handle);
				msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
			}
			else
			{
				metaStatus = getMasterContextByIndexHandle(
					index_handle,
					&pMasterContext,
					&indexOffset,
					NULL /* relevant only for play index handle  */);

				if (metaStatus != META_SUCCESS)
				{
					msmStatus = MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE;
				}
			}

			if (msmStatus == MSM_INDEXER_STATUS_OK)
			{
				pIndexHandle = &(pMasterContext->aIndexMasterData[indexOffset]);/*lint !e644 variable pMasterContext & indexOffset were been initialized */
				/*
					if there is no streaming we want to save the last assignment
					of the variable, to avoid storing few assignment of the same
					variable at beginning of the playback, and raising the
					first assignment (instead of last one that was store before
					the streaming) at packet 0.
				*/
				if (pMasterContext->bStreamingStarted == XFALSE)
				{
					META_PRINT_DEBUG_1(
						"index handle %#x, there "
						"is no streaming yet, save the assignment in cache",
						index_handle);

					/*
						allocate memory if it is the first assignment for this
						variable, otherwise override the existing data
					*/
					if (pIndexHandle->pOnHoldData == NULL)
					{
						metaStatus = META_MEM_ALLOC (MaxAssignSize, pMasterContext->masterConHandle, (void**)&(pIndexHandle->pOnHoldData));
					}

					if (metaStatus == META_SUCCESS)
					{
						pIndexHandle->onHoldDataLength	= dataLength;
						if (dataLength > MaxAssignSize)
						{
							META_PRINT_ERROR_5(
									"masterConHandle 0x%lx, var handle %#x index handle %#x "
									"dataLength = %d is GREATER than  MaxAssignSize = %lu; "
									"NOT DOING MEMCPY",
									pMasterContext->masterConHandle,
									pIndexHandle->varHandle,
									pIndexHandle->indexHandle,
									dataLength,
									MaxAssignSize);
							metaStatus = META_FAILURE;
						}
						else
						{
							memcpy(pIndexHandle->pOnHoldData, pData, (size_t)dataLength);
						}
					}
					else
					{
						META_PRINT_FATAL_2(
								"META_MEM_ALLOC failed for masterConHandle 0x%lx, var handle %#x",
								pMasterContext->masterConHandle,
								pIndexHandle->varHandle);
					}
				}
				else
				{
					if ((metaStatus = MetaAssignValueByPacket(
						pMasterContext->masterConHandle,
						pIndexHandle->varHandle,
						dataLength,
						pData,
						positionByPacket,
						storePolicy)) != META_SUCCESS)
					{
						/*
							If the specified packet is not after the previously stored
							assignments for this index.

							TODO - add more specific error code
						*/
						if (metaStatus == META_FAIL_INVALID_PACKET_NUM)
						{
							msmStatus = MSM_INDEXER_STATUS_DATA_ALREADY_EXIST;
						}
						else if (metaStatus == META_FAIL_DISK_WRITE)
						{
							msmStatus = MSM_INDEXER_STATUS_DISK_WRITE_FAILURE;
						}
						else if (metaStatus == META_FAIL_DISK_OUT_OF_SPACE)
						{
							msmStatus = MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE;
						}
						else
						{
							msmStatus = MSM_INDEXER_STATUS_ERROR;
						}
					}
				}
			}

			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0("failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
				msmStatus	= MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_0("failed to acquire semaphore");
			metaStatus		= META_FAIL_RTOS;
			msmStatus		= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}

/******************************************************************************
*
* getAssignmentFromPacket --
*
*  **** NOTE: the semaphore is acquired in this function
*
* INPUTS
*
*	bSkipAssignInEffect	true if we want to retrive the assignment before/after the assignments in the requested paket
*							but not the assignment in affect in the requested packet
*
* OUTPUTS
*		returns			META_SUCCESS if successful
*
******************************************************************************/
SYSTEM_STATUS getAssignmentsByPacket (
	MSM_INDEXER_HANDLE			indexHandle,
	xint64_t					positionByPacket,
	uint16_t					requestedAssignmentsCount,
	bool						bSkipAssignInEffect,
	bool						bDirectionForward,
	bool						bRetriveAssignmentsTime,
	MSM_INDEXER_ASSIGNMENT	   *pAssignmentArray,
	uint16_t				   *pReturnedAssignmentsCount)
{
	META_DEBUG_DEFINE_FUNC("getAssignmentsByPacket");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;
	META_ASSIGNMENT			nextIterationAssignHandle;
	META_PACKET_NUM			assignPacket;
	XBOOL					bMoreAssignmentAvailable;
	XBOOL					bSemaAcquired;
	int						osStatus;
	META_PACKET_NUM 		positionByPacketXI64;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus						= MSM_INDEXER_STATUS_OK;
	nextIterationAssignHandle		= META_NULL_HANDLE;
	bMoreAssignmentAvailable		= XTRUE;
	*pReturnedAssignmentsCount		= 0U;
	bSemaAcquired					= XFALSE;

	META_GO_SET_ERROR_0(MSM_IsReady()==XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady()==XTRUE");

	xint64_t_to_XI64(&positionByPacket, &assignPacket);/*lint !e534 ignoring the function return value */

 	META_PRINT_DEBUG_5( "index handle %#x pkt %s, skipAssignInEffect=%s, directionForward=%s, retriveAssignmentsTime=%s",
						indexHandle,
						MetaUtlXi64ToHex(assignPacket, hex64Buffer),
						bSkipAssignInEffect?"true":"false",
						bDirectionForward?"true":"false",
						bRetriveAssignmentsTime?"true":"false");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", indexHandle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	indexHandle,
												&pPlayContext,
												&indexOffset);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"failed on getPlayContextByIndexHandle for index handle %u", indexHandle);

	/* Get first assignment	*/
	metaStatus = MetaVariableGetAssignByPacket(
						pPlayContext->playConHandle,
						pPlayContext->aIndexPlayData[indexOffset].varHandle,
						assignPacket,
						&nextIterationAssignHandle);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't get assignment for index handle %#x!", indexHandle);
		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		META_GO_IMMEDIATE();
	}

	/*
		if there is no assignment in effect in the requested packet
		get the first assignment of the variable and start take assignments
		up to the requestedAssignmentsCount
		Do it only if the looking directin is forward, since if it backward, there is no relevant assignment
	*/
	if (	(META_NULL_HANDLE == nextIterationAssignHandle)
		&&	(bDirectionForward == true))
	{
		bSkipAssignInEffect = false;
		metaStatus = MetaVariableFirstAssign(
								pPlayContext->playConHandle,
								pPlayContext->aIndexPlayData[indexOffset].varHandle,
								&nextIterationAssignHandle);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_FATAL_1( "can't get assignment for index handle %#x!", indexHandle);
			if (metaStatus == META_FAIL_DISK_READ)
			{
				msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
			}
			else
			{
				msmStatus = MSM_INDEXER_STATUS_ERROR;
			}
			META_GO_IMMEDIATE();
		}

	}

	while (   (*pReturnedAssignmentsCount < requestedAssignmentsCount)
		&& (bMoreAssignmentAvailable == XTRUE)
		&& (metaStatus == META_SUCCESS))
	{
		assignHandle = nextIterationAssignHandle;/*lint !e644 all variables have been initialized */

		/*
		If there are no assignments at all or the next assignmnet
		equals the previous assignment, stop searching.
		*/
		if (assignHandle == META_NULL_HANDLE)
		{
			bMoreAssignmentAvailable = XFALSE;
			break;
		}

		if (bSkipAssignInEffect == false)
		{
			metaStatus = getAssignmentData (
				pPlayContext->playConHandle,
				assignHandle,
				bRetriveAssignmentsTime,
				&msmStatus,
				&(pAssignmentArray[*pReturnedAssignmentsCount]));

			if (metaStatus != META_SUCCESS)
			{
				if (metaStatus == META_FAIL_DISK_READ)
				{
					msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
				}
				else
				{
					msmStatus = MSM_INDEXER_STATUS_ERROR;
				}

				META_PRINT_FATAL_1("failed to get assignment data for assignHandle = %lu", assignHandle);
			}
			else
			{
				xint64_t_to_XI64(&pAssignmentArray[*pReturnedAssignmentsCount].position_by_packet, &positionByPacketXI64);
				META_PRINT_DEBUG_4( "for index handle %#x returning pkt %s, assignHandle=%lu, pReturnedAssignmentsCount=%p",
									indexHandle,
									MetaUtlXi64ToHex(positionByPacketXI64, hex64Buffer),
									assignHandle,
									pReturnedAssignmentsCount+1u);

				(*pReturnedAssignmentsCount)++;
			}
		}
		else
		{
			bSkipAssignInEffect = false;
		}
		if (metaStatus == META_SUCCESS)
		{
			if (bDirectionForward)
			{
				metaStatus = MetaVariableNextAssign(
					pPlayContext->playConHandle,
					assignHandle,
					&nextIterationAssignHandle);
			}
			else
			{
				metaStatus = MetaVariablePreviousRealAssign(
					pPlayContext->playConHandle,
					assignHandle,
					&nextIterationAssignHandle);
			}

			if (metaStatus != META_SUCCESS)
			{
				if (metaStatus == META_FAIL_DISK_READ)
				{
					msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
				}
				else
				{
					msmStatus = MSM_INDEXER_STATUS_ERROR;
				}

				META_PRINT_FATAL_1("MetaVariableNextAssign/MetaVariablePreviousRealAssign failed for assignHandle = %lu", assignHandle);
			}
		}
	} /* while */

META_EXIT_POINT:
	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", indexHandle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	if(msmStatus != MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_ERROR_1( "returning %#x", msmStatus);
	}

	return(msmStatus);
}



/******************************************************************************
*
* getAssignmentFromPacket --
*
*  **** NOTE: the semaphore is acquired in this function
*
* INPUTS
*
*	bSkipAssignInEffect	true if we want to retrive the assignment before/after the assignments in the requested paket
*							but not the assignment in affect in the requested packet
*
* OUTPUTS
*		returns			META_SUCCESS if successful
*
******************************************************************************/
SYSTEM_STATUS getAssignmentByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			indexHandle,
	META_PACKET_NUM				assignPacket,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("getAssignmentByPacketIgnoreBoundary");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;
	XBOOL					bMoreAssignmentAvailable;
	META_PACKET_NUM			returnedPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus					= MSM_INDEXER_STATUS_OK;
	assignHandle				= META_NULL_HANDLE;
	bMoreAssignmentAvailable	= XTRUE;

	META_GO_SET_ERROR_0(MSM_IsReady()==XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady()==XTRUE");

 	META_PRINT_DEBUG_2( "index handle %#x pkt %s",
						indexHandle,
						MetaUtlXi64ToHex(assignPacket, hex64Buffer));

	metaStatus = getPlayContextByIndexHandle(	indexHandle,
												&pPlayContext,
												&indexOffset);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"failed on getPlayContextByIndexHandle for index handle %u", indexHandle);

	/* Get first assignment	*/
	metaStatus = MetaVariableGetAssignByPacketIgnoreBoundary(
						pPlayContext->playConHandle,
						pPlayContext->aIndexPlayData[indexOffset].varHandle,
						assignPacket,
						&assignHandle,
						&returnedPacket);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't get assignment for index handle %#x!", indexHandle);
		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		META_GO_IMMEDIATE();
	}

	META_GO_SET(assignHandle != META_NULL_HANDLE, msmStatus, MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT);
	XI64_to_xint64_t(&returnedPacket, &pAssignment->position_by_packet);

	/* Get the Assignment's data */
	metaStatus = getAssignmentData (pPlayContext->playConHandle,
									assignHandle,
									false,
									&msmStatus,
									pAssignment);

	if (metaStatus == META_FAIL_DISK_READ)
	{
		msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
	}
	else if (metaStatus == META_FAIL_BUFFER_TOO_SHORT)
	{
		msmStatus = MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
	}
	else if (metaStatus != META_SUCCESS)
	{
		msmStatus = MSM_INDEXER_STATUS_ERROR;
	}
	else
	{
		/* getAssignmentData had returned META_SUCCESS */
	}
	META_GO_ERROR_1(metaStatus==META_SUCCESS, "failed on getAssignmentData for assign handle %lu", assignHandle);

META_EXIT_POINT:
	if(msmStatus != MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_ERROR_1( "returning %#x", msmStatus);
	}

	return(msmStatus);
}
/******************************************************************************
*
*  --
*
*  **** NOTE: the semaphore is acquired in this function
*
* INPUTS
*
*	bSkipAssignInEffect	true if we want to retrive the assignment before/after the assignments in the requested paket
*							but not the assignment in affect in the requested packet
*
* OUTPUTS
*		returns			META_SUCCESS if successful
*
******************************************************************************/
SYSTEM_STATUS getAssignmentAndTimeByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			indexHandle,
	META_PACKET_NUM				assignPacket,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	META_DEBUG_DEFINE_FUNC("getAssignmentByPacketIgnoreBoundary");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;
	XBOOL					bMoreAssignmentAvailable;
	META_PACKET_NUM			returnedPacket;
	META_TIME				assignTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus					= MSM_INDEXER_STATUS_OK;
	assignHandle				= META_NULL_HANDLE;
	bMoreAssignmentAvailable	= XTRUE;

	META_GO_SET_ERROR_0(MSM_IsReady()==XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady()==XTRUE");

 	META_PRINT_DEBUG_2( "index handle %#x pkt %s",
						indexHandle,
						MetaUtlXi64ToHex(assignPacket, hex64Buffer));

	metaStatus = getPlayContextByIndexHandle(	indexHandle,
												&pPlayContext,
												&indexOffset);


    META_PRINT_ERROR_2(
               "[PECMFAILURE] [getAssignmentAndTimeByPacketIgnoreBoundary] [1] indexHandle[%lu], indexOffset[%d]",
                indexHandle,
                indexOffset);


	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"failed on getPlayContextByIndexHandle for index handle %u", indexHandle);

    META_PRINT_ERROR_2(
               "[PECMFAILURE] [getAssignmentAndTimeByPacketIgnoreBoundary] [2] variable handle[%lu], pPlayContext->playConHandle[%d]",
                pPlayContext->aIndexPlayData[indexOffset].varHandle,
                pPlayContext->playConHandle);

	/* Get first assignment	*/
	metaStatus = MetaVariableGetAssignByPacketIgnoreBoundary(
						pPlayContext->playConHandle,
						pPlayContext->aIndexPlayData[indexOffset].varHandle,
						assignPacket,
						&assignHandle,
						&returnedPacket);


    META_PRINT_ERROR_3(
               "[PECMFAILURE] [getAssignmentAndTimeByPacketIgnoreBoundary] [3] assignPacket[%lu], returnedPacket[%lu]",
                assignPacket,
                returnedPacket,
                metaStatus);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't get assignment for index handle %#x!", indexHandle);
		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		META_GO_IMMEDIATE();
	}

	META_GO_SET(assignHandle != META_NULL_HANDLE, msmStatus, MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT);
	XI64_to_xint64_t(&returnedPacket, &pAssignment->position_by_packet);

	/* Get the Assignment's data */
	metaStatus = getAssignmentData (pPlayContext->playConHandle,
									assignHandle,
									false,
									&msmStatus,
									pAssignment);

	if (metaStatus == META_FAIL_DISK_READ)
	{
		msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
	}
	else if (metaStatus == META_FAIL_BUFFER_TOO_SHORT)
	{
		msmStatus = MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
	}
	else if (metaStatus != META_SUCCESS)
	{
		msmStatus = MSM_INDEXER_STATUS_ERROR;
	}
	else
	{
		/* getAssignmentData had returned META_SUCCESS */
	}
	META_GO_ERROR_1(metaStatus==META_SUCCESS, "failed on getAssignmentData for assign handle %lu", assignHandle);

	metaStatus = MetaIndexGetTime(
		pPlayContext->playConHandle,
		assignPacket,
		&assignTime);

	if (   (metaStatus != META_SUCCESS)
		&& (metaStatus != META_WARN_AFTER_END)
		&& (metaStatus != META_WARN_BEFORE_BEGIN))
	{
		META_PRINT_FATAL_1(
			"Could not get "
			"Assignment's time for assignment handle %lu.",
			assignHandle);
		msmStatus = MSM_INDEXER_STATUS_ERROR;
	}
	else
	{
		/* Setting to META_SUCCESS since if the value of metaSuccess
		will be checked we want the check to pass */
		metaStatus = META_SUCCESS;

		XI64_to_xint64_t(&assignTime, &pAssignment->position_by_time);
	}

META_EXIT_POINT:
	if(msmStatus != MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_ERROR_1( "returning %#x", msmStatus);
	}

	return(msmStatus);
}

/******************************************************************************
*
* getAssignmentByPacket --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if successful
*
******************************************************************************/
static SYSTEM_STATUS getAssignmentByPacket (
	const META_CONTEXT			playConHandle,
	META_VARIABLE				varHandle,
	META_PACKET_NUM				assignPacket,
	MSM_INDEXER_ASSIGNMENT		*pAssignment)
{
	META_DEBUG_DEFINE_FUNC("getAssignmentByPacket");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			msmStatus;
	META_ASSIGNMENT			assignHandle;

	msmStatus = MSM_INDEXER_STATUS_OK;

	/* Get the assignment that is in effect in the given packet */
	metaStatus = MetaVariableGetAssignByPacket(
					playConHandle,
					varHandle,
					assignPacket,
					&assignHandle);
	if (metaStatus == META_FAIL_DISK_READ)
	{
		msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
	}
	else if (metaStatus != META_SUCCESS)
	{
		msmStatus = MSM_INDEXER_STATUS_ERROR;
	}
	else
	{
		/* MetaVariableGetAssignByPacket had returned META_SUCCESS */
	}
	META_GO_ERROR_1(metaStatus==META_SUCCESS,"can't get assignment for var handle %u!", varHandle);

	META_GO_SET(assignHandle != META_NULL_HANDLE, msmStatus, MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT);

	/* Get the Assignment's data */
	metaStatus = getAssignmentData (playConHandle,
									assignHandle,
									true,
									&msmStatus,
									pAssignment);
	if (metaStatus == META_FAIL_DISK_READ)
	{
		msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
	}
	else if (metaStatus == META_FAIL_BUFFER_TOO_SHORT)
	{
		msmStatus = MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
	}
	else if (metaStatus != META_SUCCESS)
	{
		msmStatus = MSM_INDEXER_STATUS_ERROR;
	}
	else
	{
		/* getAssignmentData had returned META_SUCCESS */
	}
	META_GO_ERROR_1(metaStatus==META_SUCCESS, "failed on getAssignmentData for assign handle %lu", assignHandle);
META_EXIT_POINT:
	return (msmStatus);
}


/******************************************************************************
*
* handleRecordCloseIndex --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						META_FAIL_INVALID_VARIABLE
*						failure status if not
*
******************************************************************************/
static META_STATUS handleRecordCloseIndex(MSM_INDEXER_HANDLE	indexHandle)
{
	META_DEBUG_DEFINE_FUNC("handleRecordCloseIndex");

	META_STATUS				metaStatus;
	INDEXER_MASTER_CONTEXT *pMasterContext;
	int						indexOffset;

	if (!IS_MASTER_CONTEXT(indexHandle))
	{
		META_PRINT_WARN_1 ("master index handle is expected (%#x)", indexHandle);
		metaStatus = META_FAILURE;
	}
	else
	{
		metaStatus = getMasterContextByIndexHandle(indexHandle, &pMasterContext, &indexOffset, NULL /* relevant only for play index handle  */);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = handleRecordCloseIndexByCon(pMasterContext, indexOffset);/*lint !e644 variables indexOffset & pMasterContext were been initialized */
	}
	else
	{
		META_PRINT_ERROR_1("getMasterContextByIndexHandle failed! stat = %s",
							MetaUtlStatusToString(metaStatus));
	}

	return(metaStatus);
}

/******************************************************************************
*
* handleRecordCloseIndex --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						META_FAIL_INVALID_VARIABLE
*						failure status if not
*
******************************************************************************/

static META_STATUS handleRecordCloseIndexByCon(
	INDEXER_MASTER_CONTEXT *pMasterContext,
	int						indexOffset)
{
	META_DEBUG_DEFINE_FUNC("handleRecordCloseIndexByCon");

	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	XBOOL					indexStillActive;
	uint32_t				i;
	META_CONTEXT			masterConHandle;

	metaStatus = META_SUCCESS;
	indexStillActive = XFALSE;

	resetRecordCloseIndex (pMasterContext, indexOffset);

	if (pMasterContext->aIndexMasterData[indexOffset].pOnHoldData != NULL)
	{
		/*
		  NOTE: if a client open index save assignment (at current position)
			and close the index, the assignment will be DISCARDED!!!
		*/
		META_PRINT_WARN_2 (
			"pOnHold != NULL, free it. master_con 0x%lx, &pOnHoldData = 0x%p",
			pMasterContext->masterConHandle,
			&(pMasterContext->aIndexMasterData[indexOffset].pOnHoldData));

		metaStatus = META_MEM_FREE(pMasterContext->masterConHandle, (void **)(&pMasterContext->aIndexMasterData[indexOffset].pOnHoldData));
	}

	masterConHandle	= pMasterContext->masterConHandle;

	/*
	Currently, meta_var cannot delete variables from its descriptor so we
	do not call meta_var in close.
	*/

	/*
	If MSMIndexerCloseRecord was already called check if all the indices
	are free and if yes, deallocate the descriptor
	*/
	if (pMasterContext->shouldCloseDescriptor == XTRUE)
	{
		for(i = 0U; (i < MaxNumOfVars) && (indexStillActive == XFALSE); i++)
		{
			if (   (pMasterContext->aIndexMasterData[i].indexHandle != MSM_INDEXER_ILLEGAL_HANDLE)
				|| (pMasterContext->aIndexMasterData[i].varHandle	!= META_NULL_HANDLE))
			{
				indexStillActive = XTRUE;
			}
		}
		/*
		If there are no allocated indices, clear resources.
		*/
		if(indexStillActive == XFALSE)
		{
			tempMetaStatus = opMasterContextArrays(
				pMasterContext,
				OP_DEALLOC);
			pMasterContext->masterConHandle = META_NULL_HANDLE;
			META_PRINT_DEBUG_1(
				"deallocating context 0x%lx",
				masterConHandle);

			if (tempMetaStatus != META_SUCCESS)
			{
				metaStatus	= tempMetaStatus;
			}
		}
	}

	/*
	Now Detach this index from the Recording
	*/
	/*
	TBD: Is it correct to assume that if we got here it is only for
	ACTION_TYPE_RECORD and not any other action type???
	*/
	tempMetaStatus = MetaRecordDetach(
		masterConHandle,
		META_ACTION_TYPE_RECORD);
	if (tempMetaStatus != META_SUCCESS)
	{
		metaStatus	= tempMetaStatus;
	}

	return(metaStatus);
}

/******************************************************************************
*
* resetRecordCloseIndex --
*
*
* INPUTS
*
* OUTPUTS
*		returns			void
*
******************************************************************************/

static void resetRecordCloseIndex(
	const INDEXER_MASTER_CONTEXT *pMasterContext,
	int						indexOffset)
{
	pMasterContext->aIndexMasterData[indexOffset].indexHandle	= MSM_INDEXER_ILLEGAL_HANDLE;
	pMasterContext->aIndexMasterData[indexOffset].varHandle		= META_NULL_HANDLE;
	pMasterContext->aIndexMasterData[indexOffset].closeListener	= NULL;
	pMasterContext->aIndexMasterData[indexOffset].cookie		= 0U;
	pMasterContext->aIndexMasterData[indexOffset].indexType		= MSM_INDEXER_INDEX_TYPE_INVALID;
	pMasterContext->aIndexMasterData[indexOffset].onHoldDataLength	= 0U;
}

/******************************************************************************
*
* handlePlayCloseIndex --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						META_FAIL_INVALID_VARIABLE
*						failure status if not
*
******************************************************************************/

static META_STATUS handlePlayCloseIndex(MSM_INDEXER_HANDLE	indexHandle)
{
	META_DEBUG_DEFINE_FUNC("handlePlayCloseIndex");

	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	XBOOL					indexStillActive;
	uint32_t				i;
	META_CONTEXT			playConHandle;

	indexStillActive = XFALSE;

	metaStatus = getPlayContextByIndexHandle(indexHandle, &pPlayContext, &indexOffset);

	if (metaStatus == META_SUCCESS)
	{
		pPlayContext->aIndexPlayData[indexOffset].indexHandle		= MSM_INDEXER_ILLEGAL_HANDLE;
		pPlayContext->aIndexPlayData[indexOffset].varHandle			= META_NULL_HANDLE;
		pPlayContext->aIndexPlayData[indexOffset].assignInEffectListener	= NULL;
		pPlayContext->aIndexPlayData[indexOffset].assignInEffectCookie		= 0U;
		pPlayContext->aIndexPlayData[indexOffset].newAssignStoredListener	= NULL;
		pPlayContext->aIndexPlayData[indexOffset].newAssignStoredCookie		= 0U;
#ifdef META_AD_SMART
		pPlayContext->aIndexPlayData[indexOffset].cacheWindowListener	= NULL;
		pPlayContext->aIndexPlayData[indexOffset].cacheWindowCookie	= 0U;
#endif
		playConHandle = pPlayContext->playConHandle;

		/*
		Currently, meta_var cannot delete variables from its descriptor so we
		do not call meta_var in close.
		*/

		/*
		If MSMIndexerCloseRecord was already called check if all the indices
		are free and if yes, deallocate the descriptor
		*/
		if (pPlayContext->shouldCloseDescriptor == XTRUE)
		{
			for(i = 0U; (i < MaxNumOfVars) && (indexStillActive == XFALSE); i++)
			{
				if (   (pPlayContext->aIndexPlayData[i].indexHandle != MSM_INDEXER_ILLEGAL_HANDLE)
					|| (pPlayContext->aIndexPlayData[i].varHandle	!= META_NULL_HANDLE))
				{
					indexStillActive	= XTRUE;
				}
			}
			/*
			If there are no allocated indices, clear resources.
			*/
			if(indexStillActive == XFALSE)
			{
				if ((tempMetaStatus = opPlayContextArrays(pPlayContext, OP_DEALLOC)) != META_SUCCESS)
				{
					metaStatus = tempMetaStatus;
				}
				pPlayContext->playConHandle	= META_NULL_HANDLE;
				META_PRINT_DEBUG_1( "deallocating context 0x%lx",
					playConHandle);
			}
		}

		/*
		Now Detach this index from the Playback
		*/
		if ((tempMetaStatus = MetaPlayDetach(playConHandle)) != META_SUCCESS)
		{
			metaStatus	= tempMetaStatus;
		}
	}


	return(metaStatus);
}

/******************************************************************************
*
* initIndexHandleCount --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static void initIndexHandleCount(META_CONTEXT		  contextHandle,
	MSM_INDEXER_HANDLE  *pIndexHandle)
{
	/* This is the structure of the index handle,
	--------------------------------------
	| 1 - 8 | 9 - 16 | 17 - 24 | 25 - 32 |
	--------------------------------------

	Bits 1 - 16 are the two low bytes of the context handle.
	Bit 17 is 1 if it is a context handle of playback and 0 if it a context
	handle of recording.
	Bits 18 - 32 are the number of the index handle for this recording or
	playback
	*/

	/*
	Set the two low bytes of the cotext handle to be the 2 high bytes of the
	index handle
	*/
	*pIndexHandle = (MSM_INDEXER_HANDLE)(contextHandle & 0x0000ffffU);
	*pIndexHandle = (*pIndexHandle) << 16;

	/*
	Copy the most significant bit of the cotext handle to the most
	significant bit of the third byte (from the left) of the index handle
	*/
	if (contextHandle & META_PLAY_BASE_HANDLE)
	{
		*pIndexHandle = (*pIndexHandle) | MASTER_PLAY_BIT;
	}

	return;
}

#ifdef META_AD_SMART
/******************************************************************************
*
* getAssignDataByAssignHandle -- getting the assignment data for a given assignment
*						handle. If bReadFromDisk is set to false, will get
*						the data only if it doesn't require reading from disk.
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if data is returned,
*						failure status if not
*
******************************************************************************/
static META_STATUS getAssignDataByAssignHandle(
						const INDEXER_PLAY_CONTEXT *const pPlayContext,
						META_ASSIGNMENT			 		assignHandle,
						XBOOL							bReadFromDiskAllowed,
						SYSTEM_STATUS					*pMsmStatus,
						META_PACKET_NUM		 			*pPositionByPacket,
						uint32_t						*pDataLength,
						uint8_t 						*pData)
{
	META_DEBUG_DEFINE_FUNC("getAssignDataByAssignHandle");

	META_STATUS				metaStatus;

	metaStatus = MetaVarGetBufferAssign(pPlayContext->playConHandle,
										assignHandle,
										*pDataLength,
										bReadFromDiskAllowed,
										pData,
										(META_VALUE_LENGTH*)pDataLength,
										pPositionByPacket);

	switch (metaStatus)
	{
		case META_SUCCESS:
			break;
		case META_FAIL_DATA_NOT_IN_BUFFER:
			*pMsmStatus = MSM_INDEXER_STATUS_DATA_NOT_CACHED;
			break;
		case META_FAIL_BUFFER_TOO_SHORT:
			/* 	If the given buffer is not big enough, return an error
	 			and set the needed buffer size. */
			*pMsmStatus	= MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
			break;
		case META_FAIL_DISK_READ:
			*pMsmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
			META_PRINT_ERROR_1( "Could not get Assignment's Value for assignment handle %u!.",
								assignHandle);
			break;
		default:
			*pMsmStatus = MSM_INDEXER_STATUS_ERROR;
			META_PRINT_ERROR_1( "Could not get Assignment's Value for assignment handle %u!.",
								assignHandle);
			break;
	}

	return metaStatus;
}
#endif

/******************************************************************************
*
* getAssignmentData -- getting the assignment data for a given assignment
*						handle
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/
static META_STATUS getAssignmentData(
					const META_CONTEXT		playConHandle,
					META_ASSIGNMENT			assignHandle,
					bool					bGetAssignmentTime,
					SYSTEM_STATUS			*pMsmStatus,
					MSM_INDEXER_ASSIGNMENT	*pAssignment)
{
	META_DEBUG_DEFINE_FUNC("getAssignmentData");

	META_STATUS 			metaStatus;
	META_VALUE_LENGTH		actualDataLength;
	XULONG					givenDataLength;
	META_PACKET_NUM 		assignPacket;
	META_TIME				assignTime;

	givenDataLength 			= pAssignment->data_length;
	pAssignment->data_length	= 0U;

	if ((metaStatus = MetaGetAssignValueLength(
		playConHandle,
		assignHandle,
		&actualDataLength)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "[p.con=0x%lx] can't get assignment length for assignment handle %lu",
							playConHandle,
							assignHandle);
		*pMsmStatus = MSM_INDEXER_STATUS_ERROR;
	}

	/*
	If the given buffer is big enough get the value else, return an error
	and set the needed buffer size.
	*/
	if (metaStatus == META_SUCCESS)
	{
		if (actualDataLength <= givenDataLength)
		{
			if ((metaStatus = MetaGetAssignValue(
				playConHandle,
				assignHandle,
				givenDataLength,
				pAssignment->pData,
				&actualDataLength)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2( "[p.con=0x%lx] Could not get Assignment's Value for assignment handle %lu",
									playConHandle,
									assignHandle);
				*pMsmStatus = MSM_INDEXER_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_WARN_4( "[p.con=0x%lx, assignment handle %lu] buffer too samll (%u<%lu)",
								playConHandle,
								assignHandle,
								pAssignment->data_length,
								actualDataLength);

			metaStatus	= META_FAILURE;
			*pMsmStatus = MSM_INDEXER_STATUS_BUFFER_TOO_SMALL;
			/* 	Setting the data_length to be the size of the real dataLength,	so the caller will now the required length */
			pAssignment->data_length = (uint32_t)actualDataLength;
		}
	}

	/* Get Assignment's packet. */
	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaGetAssignPacket(
			playConHandle,
			assignHandle,
			&assignPacket)) != META_SUCCESS)
		{
			META_PRINT_FATAL_2( "[p.con=0x%lx] Could not get Assignment's packet for assignment handle %lu",
								playConHandle,
								assignHandle);
			*pMsmStatus = MSM_INDEXER_STATUS_ERROR;
		}
	}

	/* Get Assignment's time. */
	if (metaStatus == META_SUCCESS)
	{
		pAssignment->data_length = (uint32_t)actualDataLength;
		XI64_to_xint64_t(&assignPacket, &pAssignment->position_by_packet);
		*pMsmStatus = MSM_INDEXER_STATUS_OK;

		if (bGetAssignmentTime == true)
		{
			metaStatus = MetaIndexGetTime(
				playConHandle,
				assignPacket,
				&assignTime);
			if (   (metaStatus != META_SUCCESS)
				&& (metaStatus != META_WARN_AFTER_END)
				&& (metaStatus != META_WARN_BEFORE_BEGIN))
			{
				META_PRINT_FATAL_1(
					"Could not get "
					"Assignment's time for assignment handle %lu.",
					assignHandle);
				*pMsmStatus = MSM_INDEXER_STATUS_ERROR;
			}
			else
			{
				/*
				Setting to META_SUCCESS since if the value of metaSuccess
				will be checked we want the check to pass.
				*/
				metaStatus = META_SUCCESS;

				XI64_to_xint64_t(&assignTime, &pAssignment->position_by_time);
			}
		}
		else
		{
			/* there is no need to calculate the time (performance consideration)*/
			XI64_to_xint64_t(&Invalid64, &pAssignment->position_by_time);
			META_PRINT_DEBUG_2( "[p.con=0x%lx] time wasn’t requested, returning invalid assignHandle=%lu",
								playConHandle,
								assignHandle);
		}
	}

	return(metaStatus);
}

/******************************************************************************
*
* getVarNameAndGroupFromOldFormat --
*   get an old index name format - (i.e group/indexName)
*   and parse it.
*
* INPUTS
*		playConHandle	playConHandle.
*		pOldIndexName	the string that contains the name and the path
* OUTPUTS
*		aNewIndexName	index name.
*		pParentGroup	handle to the parent group
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
	******************************************************************************/
static META_STATUS getVarNameAndGroupFromOldFormat(
									META_CONTEXT		 playConHandle,
									uint8_t				*pOldIndexName,
									uint8_t				 aNewIndexName[],
									META_GROUP          *pParentGroup)
{
	META_DEBUG_DEFINE_FUNC("getVarNameAndGroupFromOldFormat");

	META_STATUS metaStatus;
	META_GROUP  groupHandle;
	char	   *currPos;
	char	   *nextPos;
	char		substring[MSM_INDEXER_MAX_PATH_SIZE];
	unsigned int strlength;

	META_PRINT_DEBUG_2(
		"playConHandle 0x%lx,pOldIndexName=%s",
		playConHandle,pOldIndexName);

	/* Init out parameters */
	*pParentGroup = META_NULL_HANDLE;
	strcpy((char*)aNewIndexName,"\0");

	/* Init internal variables */
	metaStatus  = META_SUCCESS;
	groupHandle = META_NULL_HANDLE;

	currPos = (char*)pOldIndexName;
	nextPos = strstr( (char*)pOldIndexName,"/");

	/* Check if string is in legacy format */
	if(nextPos != NULL)
	{
		/* Slash found, string is in legacy format */
		while (	 (nextPos != NULL)
			&& (metaStatus == META_SUCCESS) )
		{
				/*lint -e946 */
				strlength = nextPos-currPos;
				/*lint +e946 pointers subtracted point to the same array  */
				if (strlength < MSM_INDEXER_MAX_PATH_SIZE)
				{
					strncpy(substring,currPos ,strlength);
				}
				else
				{
					META_PRINT_ERROR_0("overflow in substring");
					metaStatus=META_FAIL_INVALID_STRING;
				}
				substring[strlength]='\0';
				metaStatus =  MetaGetGroupHandle(playConHandle,
					(META_NAME_LENGTH)strlen((char*)substring),
					substring,
					groupHandle,
					&groupHandle);

				currPos = nextPos + 1;
				nextPos = strstr(currPos,"/");
		}

		/* If exit from the while loop without an error, copy index name and set the group handle */
		if ( (nextPos == NULL)
			&& (metaStatus == META_SUCCESS) )
		{
			strcpy((char*)aNewIndexName,currPos);
			*pParentGroup = groupHandle;
			META_PRINT_DEBUG_2(
				"pParentGroup %#x,pNewIndex_name= %s",
				*pParentGroup,aNewIndexName);
		}
		else
		{
			/* Error occured */
			META_PRINT_ERROR_6(
				"error occurred during index parsing, metaStatus = %#x, pOldIndexName = %s, currPos = %s, nextPos = %s, substring = %s, groupHandle = %#x",
				metaStatus, pOldIndexName, currPos, nextPos, substring, groupHandle);
		}
	}
	else
	{
		/* No slash found, the string isn't in legacy format */
		metaStatus = META_FAIL_INVALID_STRING;

		/* Print is not in error level as some of the components use trial&error, i.e. first call with Darwin format,
		    and after get an error call with the legacy format, so this is expected to happen */
		META_PRINT_DEBUG_1(
			"Error, assigment not in legacy format %s"
			,pOldIndexName);
	}

	return metaStatus;
}

/******************************************************************************
*
* registerAssignmentListenerByType --
*
*
* INPUTS
*
* OUTPUTS
*		returns			MSM_INDEXER_STATUS_OK if processing started,
*						failure status if not
*
******************************************************************************/
static SYSTEM_STATUS registerAssignmentListenerByType(
													MSM_INDEXER_HANDLE					indexHandle,
													MSM_INDEXER_ASSIGNMENT_LISTENER		assignListener,
													MSM_INDEXER_USER_COOKIE				cookie,
													ASSIGNMET_NOTIFICATION_TYPE			notificationType)
{
	META_DEBUG_DEFINE_FUNC("registerAssignmentListenerByType");

	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int 					indexOffset;
	XBOOL					bSemaAcquired;
	int 					osStatus;

	META_PRINT_DEBUG_1( "index handle %#x", indexHandle);

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady() == XTRUE");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", indexHandle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	indexHandle,
												&pPlayContext,
												&indexOffset);

	META_GO_SET(metaStatus == META_SUCCESS , msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE);

	switch (notificationType)
	{
		case ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT:
			pPlayContext->aIndexPlayData[indexOffset].assignInEffectListener	= assignListener;
			pPlayContext->aIndexPlayData[indexOffset].assignInEffectCookie		= cookie;
			metaStatus = MetaRegVariableAssignInEffectNotify(	pPlayContext->playConHandle,
														pPlayContext->aIndexPlayData[indexOffset].varHandle,
														fnVarAssignInEffectNotify);
			break;
		case ASSIGNMET_NOTIFICATION_TYPE_STORED:
			pPlayContext->aIndexPlayData[indexOffset].newAssignStoredListener	= assignListener;
			pPlayContext->aIndexPlayData[indexOffset].newAssignStoredCookie		= cookie;
			metaStatus = MetaRegNewVariableStoredNotify(	pPlayContext->playConHandle,
															pPlayContext->aIndexPlayData[indexOffset].varHandle,
															fnVarNewAssignStoredNotify);
			break;
		default:
			META_PRINT_ERROR_2 ("unknown notificationType [%d], index handle 0x%x",notificationType, indexHandle);
			metaStatus = META_FAILURE;
			break;
	}

	META_GO_SET(metaStatus == META_SUCCESS , msmStatus, MSM_INDEXER_STATUS_ERROR);

META_EXIT_POINT:
	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", indexHandle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}


/******************************************************************************
*
* unRegisterAssignmentListenerByType --
*
*
* INPUTS
*
* OUTPUTS
*		returns			MSM_INDEXER_STATUS_OK if processing started,
*						failure status if not
*
******************************************************************************/
static SYSTEM_STATUS unRegisterAssignmentListenerByType(
													MSM_INDEXER_HANDLE					indexHandle,
													ASSIGNMET_NOTIFICATION_TYPE			notificationType)
{
	META_DEBUG_DEFINE_FUNC("unRegisterAssignmentListenerByType");

	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int 					indexOffset;
	XBOOL					bSemaAcquired;
	int 					osStatus;

	META_PRINT_DEBUG_1( "index handle %#x", indexHandle);

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady() == XTRUE");

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", indexHandle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	indexHandle,
												&pPlayContext,
												&indexOffset);

	META_GO_SET(metaStatus == META_SUCCESS , msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE);

	switch (notificationType)
	{
		case ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT:
			pPlayContext->aIndexPlayData[indexOffset].assignInEffectListener	= NULL;
			pPlayContext->aIndexPlayData[indexOffset].assignInEffectCookie		= 0U;
			metaStatus = MetaUnRegVariableAssignInEffectNotify(	pPlayContext->playConHandle,
																pPlayContext->aIndexPlayData[indexOffset].varHandle);
			break;
		case ASSIGNMET_NOTIFICATION_TYPE_STORED:
			pPlayContext->aIndexPlayData[indexOffset].newAssignStoredListener	= NULL;
			pPlayContext->aIndexPlayData[indexOffset].newAssignStoredCookie		= 0U;
			metaStatus = MetaUnRegNewVariableStoredNotify(	pPlayContext->playConHandle,
															pPlayContext->aIndexPlayData[indexOffset].varHandle);
			break;
		default:
			META_PRINT_ERROR_2 ("unknown notificationType [%d], index handle 0x%x",notificationType, indexHandle);
			metaStatus = META_FAILURE;
			break;
	}

	META_GO_SET(metaStatus == META_SUCCESS , msmStatus, MSM_INDEXER_STATUS_ERROR);

META_EXIT_POINT:
	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", indexHandle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	return(msmStatus);
}

/******************************************************************************
*
* fnVarAssignInEffectNotify --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static void fnVarAssignInEffectNotify	(	META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle,
											META_ASSIGNMENT				assignHandle)
{
	MetaSchedAssignNotify(playConHandle, variableHandle, assignHandle, fnVarAssignInEffectNotifyCallback);/*lint -!e534 We don't need the function's return value, so we ignore it*/
	return;
}

/******************************************************************************
*
* fnVarNewAssignStoredNotify --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static void fnVarNewAssignStoredNotify	(	META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle,
											META_ASSIGNMENT				assignHandle)
{
	MetaSchedAssignNotify(playConHandle, variableHandle, assignHandle, fnVarNewAssignStoredCallback);/*lint -!e534 We don't need the function's return value, so we ignore it*/
	return;
}

#ifdef META_AD_SMART
/******************************************************************************
*
* fnVarBufferNotify --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/
static void fnVarBufferNotify	(META_CONTEXT playConHandle, META_VARIABLE variableHandle)
{
	MetaSchedBufferNotify(playConHandle, variableHandle, fnBufWindowNotifyCallback);/*lint -!e534 We don't need the function's return value, so we ignore it*/
	return;
}
#endif

/******************************************************************************
*
* fnVarAssignInEffectNotifyCallback --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static void fnVarAssignInEffectNotifyCallback(	META_CONTEXT				playConHandle,
												META_VARIABLE				variableHandle,
												META_ASSIGNMENT				assignHandle)
{
	handleAssignNotifyCallback(playConHandle, variableHandle, assignHandle, ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT);
	return;
}

/******************************************************************************
*
* fnVarNewAssignStoredCallback --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static void fnVarNewAssignStoredCallback(	META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle,
											META_ASSIGNMENT				assignHandle)
{
	handleAssignNotifyCallback(playConHandle, variableHandle, assignHandle, ASSIGNMET_NOTIFICATION_TYPE_STORED);
	return;
}

/******************************************************************************
*
* handleAssignNotifyCallback --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static void handleAssignNotifyCallback(	META_CONTEXT				playConHandle,
										META_VARIABLE				variableHandle,
										META_ASSIGNMENT				assignHandle,
										ASSIGNMET_NOTIFICATION_TYPE	notificationType)
{
	META_DEBUG_DEFINE_FUNC("handleAssignNotifyCallback");

	META_STATUS					metaStatus;
	META_STATUS					tmpStatus;
	INDEXER_PLAY_CONTEXT	   *pPlayContext;
	int							indexOffset;
	META_PACKET_NUM				assignPacket;
	META_TIME					assignTime;
	uint8_t					   *pData;
	MSM_INDEXER_ASSIGNMENT		assignment;
	META_VALUE_LENGTH			maxDataLen;
	META_VALUE_LENGTH			actualDataLength;
	XBOOL						isBufferAllocated;
	uint32_t					*pMaxAssignSizeForMsmIndexer;
	XBOOL						bSemaAcquired;

	META_PRINT_DEBUG_3( "playConHandle 0x%lx, variableHandle %u, notificationType %d",
		playConHandle,
		variableHandle,
		notificationType);

	indexOffset			= INVALID_OFFSET;
	isBufferAllocated	= XFALSE;

	bSemaAcquired = XFALSE;
	if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	{
		bSemaAcquired = XTRUE;
		/*
		Get a Play Context Descriptor.
		*/
		metaStatus = getPlayContextByMetaContext(playConHandle, &pPlayContext);

		/*
		Find the variable and notify.
		*/
		if (metaStatus == META_SUCCESS)
		{
			/*
			The variable handle is +META_BASE_HANDLE to the offset in the array
			*/
			if (pPlayContext->aIndexPlayData[variableHandle-META_BASE_HANDLE].varHandle == variableHandle)
			{
				indexOffset = (variableHandle) - (META_BASE_HANDLE);
			}
			else
			{
				META_PRINT_FATAL_2( "p.Con 0x%lx, var Handle %u not found",
					playConHandle,
					variableHandle);
			}
		}

		/*	If we have found the variable, and there is a callback */
		if (	(indexOffset != INVALID_OFFSET)
			&&	(	(	(notificationType==ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT)
					&&	(pPlayContext->aIndexPlayData[indexOffset].assignInEffectListener))
				||	(	(notificationType==ASSIGNMET_NOTIFICATION_TYPE_STORED)
					&&	(pPlayContext->aIndexPlayData[indexOffset].newAssignStoredListener))))
		{
			metaStatus = MetaGetAssignValueLength(pPlayContext->playConHandle,
				assignHandle,
				&actualDataLength);
			/*
			If the static allocated buffer is enough, use it, otherwise allocate
			a temporary buffer.
			*/
			if (metaStatus == META_SUCCESS)
			{
				if (actualDataLength <= DATA_SIZE)
				{
					pData		= dataBuffer;
					maxDataLen	= DATA_SIZE;
				}
				else
				{
					metaStatus = MetaParGetParameter( META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE_FOR_CACHING_AND_NOTIFYING,(void**)&pMaxAssignSizeForMsmIndexer);
					if (metaStatus != META_SUCCESS)
					{
						META_PRINT_ERROR_0 ("MetaParGetParameter failed");
					}
					if (actualDataLength > *pMaxAssignSizeForMsmIndexer)
					{

						META_PRINT_ERROR_5 ("actualDataLength > maxAssignSizeForMsmIndexer [%lu>%d], playConHandle=0x%lx, variableHandle=%d, assignHandle=%lu",
							actualDataLength,
							*pMaxAssignSizeForMsmIndexer,
							playConHandle,
							variableHandle,
							assignHandle);
						metaStatus = META_FAILURE;
					}
					else
					{
						/* this memory allocated as shared memory since, it done on meta_sup (set position) task
							so only one allocation can be done parallel */
						metaStatus = META_MEM_ALLOC(*pMaxAssignSizeForMsmIndexer, META_NULL_HANDLE, (void **)(&pData));
						if (metaStatus == META_SUCCESS)
						{
							maxDataLen			= *pMaxAssignSizeForMsmIndexer;
							isBufferAllocated	= XTRUE;
						}
					}
				}
			}

			/*
			Get the Value, Packet Number and Time of the Assignment.
			*/
			if (metaStatus == META_SUCCESS)
			{
				/* the variables maxDataLen and pData were initialized */
				/*lint -save -e644 */
				metaStatus = MetaGetAssignValue(pPlayContext->playConHandle,
					assignHandle,
					maxDataLen,
					pData,
					&actualDataLength);
				/*lint +e644 */
			}

			if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaGetAssignPacket(pPlayContext->playConHandle, assignHandle, &assignPacket);
			}

			if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaGetAssignTime(pPlayContext->playConHandle, assignHandle, &assignTime);
			}

			if (metaStatus == META_SUCCESS)
			{
				/* the variables assignPacket and assignTime were initialized */
				/* We don't need the function's return value, so we ignore it */
				/*lint -save -e645 -e534 */
				XI64_to_xint64_t(&assignPacket, &assignment.position_by_packet);
				XI64_to_xint64_t(&assignTime, &assignment.position_by_time);
				/*lint +e645 +e644 */
				assignment.data_length	= (uint32_t)actualDataLength;
				assignment.pData		= pData;
			}

			/* releasing the semaphore before calling the client's callback function */
			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
			}
			bSemaAcquired = XFALSE;

			if (metaStatus == META_SUCCESS)
			{
				switch (notificationType)
				{
					case ASSIGNMET_NOTIFICATION_TYPE_IN_EFFECT:

						(*pPlayContext->aIndexPlayData[indexOffset].assignInEffectListener) (
							pPlayContext->aIndexPlayData[indexOffset].indexHandle,
							assignment,
							pPlayContext->aIndexPlayData[indexOffset].assignInEffectCookie);
						break;
					case ASSIGNMET_NOTIFICATION_TYPE_STORED:
						(*pPlayContext->aIndexPlayData[indexOffset].newAssignStoredListener) (
							pPlayContext->aIndexPlayData[indexOffset].indexHandle,
							assignment,
							pPlayContext->aIndexPlayData[indexOffset].newAssignStoredCookie);
						break;
					default:
						META_PRINT_ERROR_3 ("unknown notificationType [%d], playConHandle 0x%lx, variableHandle %u",
							notificationType,
							playConHandle,
							variableHandle);
						metaStatus = META_FAILURE;
						break;
				}
			}
			if (isBufferAllocated == XTRUE)
			{
				tmpStatus = META_MEM_FREE(META_NULL_HANDLE, (void **)(&pData));
				if ((tmpStatus != META_SUCCESS) && (metaStatus == META_SUCCESS))
				{
					metaStatus = tmpStatus;
				}
			}
		}
		if (bSemaAcquired == XTRUE)
		{
			if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus	= META_FAIL_RTOS;
			}
		}
	}
	else
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus		= META_FAIL_RTOS;
	}

	return;
}

#ifdef META_AD_SMART
/******************************************************************************
*
* fnBufWindowNotifyCallback --
*
*
* INPUTS
*
* OUTPUTS
*		returns			void
*
******************************************************************************/

static void fnBufWindowNotifyCallback(	META_CONTEXT			playConHandle,
										META_VARIABLE			variableHandle)
{
	META_DEBUG_DEFINE_FUNC("fnBufWindowNotifyCallback");

	META_STATUS						metaStatus;
	INDEXER_PLAY_CONTEXT	  	   *pPlayContext;
	MSM_INDEXER_CACHE_WINDOW_LISTENER	fnBufWindowListener;
	MSM_INDEXER_USER_COOKIE			cookie;
	int								indexOffset;
	MSM_INDEXER_HANDLE 				indexHandle;
	int								osStatus;
	XBOOL							bSemAcquired;

	META_PRINT_DEBUG_1("Starting for playConHandle %#x", playConHandle);

	bSemAcquired = XFALSE;
	indexHandle = MSM_INDEXER_ILLEGAL_HANDLE;
	fnBufWindowListener = NULL;
	cookie = 0U;

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, metaStatus, META_FAIL_RTOS,
						"failed to acquire semaphore for playConHandle = %#x", playConHandle);
	bSemAcquired = XTRUE;

	/* Get a Play Context Descriptor */
	metaStatus = getPlayContextByMetaContext(playConHandle, &pPlayContext);
	META_GO(metaStatus == META_SUCCESS);

	indexOffset = getIndexOffsetByVarHandleAndPlayCon(variableHandle, pPlayContext);
	META_GO_SET(indexOffset != INVALID_OFFSET, metaStatus, META_FAILURE);
	META_GO_SET(pPlayContext->aIndexPlayData[indexOffset].cacheWindowListener != NULL, metaStatus, META_FAIL_NO_CALLBACK_REG);

	/* If there is a listener registered, copy details to local variables to free semaphore */
	fnBufWindowListener = pPlayContext->aIndexPlayData[indexOffset].cacheWindowListener;
	indexHandle = pPlayContext->aIndexPlayData[indexOffset].indexHandle;
	cookie = pPlayContext->aIndexPlayData[indexOffset].cacheWindowCookie;

META_EXIT_POINT:
	/* releasing the semaphore before calling the client's callback function */
	if (bSemAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for playConHandle = %#x", playConHandle);
			metaStatus	= META_FAIL_RTOS;
		}
	}

	/* callback the client */
	if (metaStatus == META_SUCCESS)
	{
		(*fnBufWindowListener)(indexHandle ,cookie);
	}
	return;
}
#endif
/******************************************************************************
*
* opMasterContextArrays --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static META_STATUS opMasterContextArrays	(INDEXER_MASTER_CONTEXT	   *pMasterContext,
	OP_CONTEXT_ARRAY			op)
{
	META_DEBUG_DEFINE_FUNC("opMasterContextArrays");

	META_STATUS		metaStatus;
	XULONG			indexDataArrayLen;
	uint32_t		i;

	if (pMasterContext == NULL)
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_0( "pMasterContext is NULL");
	}
	else
	{
		switch (op)
		{
		case OP_ALLOC:
			indexDataArrayLen = MaxNumOfVars * sizeof(*pMasterContext->aIndexMasterData);
			if ((metaStatus = META_MEM_ALLOC(indexDataArrayLen, pMasterContext->masterConHandle, (void **)(&pMasterContext->aIndexMasterData))) == META_SUCCESS)
			{
				for(i = 0U; i < MaxNumOfVars; i++)
				{
					pMasterContext->aIndexMasterData[i].indexHandle		=
						MSM_INDEXER_ILLEGAL_HANDLE;
					pMasterContext->aIndexMasterData[i].varHandle		=
						META_NULL_HANDLE;
					pMasterContext->aIndexMasterData[i].closeListener	= NULL;
					pMasterContext->aIndexMasterData[i].cookie			= 0U;
					pMasterContext->aIndexMasterData[i].indexType		=
						MSM_INDEXER_INDEX_TYPE_INVALID;
					pMasterContext->aIndexMasterData[i].pOnHoldData		= NULL;
					pMasterContext->aIndexMasterData[i].onHoldDataLength = 0U;
					XI64SetLong(&pMasterContext->aIndexMasterData[i].lastPktBeforePadding, 0, 0U);
					XI64SetLong(&pMasterContext->aIndexMasterData[i].recordInitialPacket, 0, 0U);
					MetaUtlSetInvalidUI64(&pMasterContext->aIndexMasterData[i].truncatePacket);
				}
			}
			else
			{
				pMasterContext->aIndexMasterData = NULL;
			}
			break;
		case OP_DEALLOC:
			metaStatus = META_MEM_FREE(pMasterContext->masterConHandle, (void **)(&pMasterContext->aIndexMasterData));
			break;
		default:
			metaStatus = META_FAILURE;
			META_PRINT_ERROR_1( "got unknown op: %#x", op);
			break;
		}
	}

	return(metaStatus);
}

/******************************************************************************
*
* opPlayContextArrays --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static META_STATUS opPlayContextArrays	(INDEXER_PLAY_CONTEXT	   *pPlayContext,
	OP_CONTEXT_ARRAY			op)
{
	META_DEBUG_DEFINE_FUNC("opPlayContextArrays");

	META_STATUS		metaStatus;
	XULONG 			indexDataArrayLen;
	uint32_t		i;

	if (pPlayContext == NULL)
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_0( "pPlayContext is NULL");
	}
	else
	{
		switch (op)
		{
		case OP_ALLOC:
			indexDataArrayLen = MaxNumOfVars * sizeof(*pPlayContext->aIndexPlayData);
			if ((metaStatus = META_MEM_ALLOC(indexDataArrayLen, pPlayContext->playConHandle, (void **)(&pPlayContext->aIndexPlayData))) == META_SUCCESS)
			{
				for(i = 0U; i < MaxNumOfVars; i++)
				{
					pPlayContext->aIndexPlayData[i].indexHandle			= MSM_INDEXER_ILLEGAL_HANDLE;
					pPlayContext->aIndexPlayData[i].varHandle			= META_NULL_HANDLE;
					pPlayContext->aIndexPlayData[i].assignInEffectListener	= NULL;
					pPlayContext->aIndexPlayData[i].assignInEffectCookie	= 0U;
					pPlayContext->aIndexPlayData[i].newAssignStoredListener	= NULL;
					pPlayContext->aIndexPlayData[i].newAssignStoredCookie	= 0U;
#ifdef META_AD_SMART
					pPlayContext->aIndexPlayData[i].cacheWindowListener		= NULL;
					pPlayContext->aIndexPlayData[i].cacheWindowCookie		= 0U;
#endif
				}
			}
			break;
		case OP_DEALLOC:
			metaStatus = META_MEM_FREE(pPlayContext->playConHandle, (void **)(&pPlayContext->aIndexPlayData));
			break;
		default:
			metaStatus = META_FAILURE;
			META_PRINT_ERROR_1( "got unknown op: %#x", op);
			break;
		}
	}

	return(metaStatus);
}

/******************************************************************************
*
* getMasterContextByMetaContext --
*
*
* INPUTS
*		none
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static META_STATUS getMasterContextByMetaContext	(META_CONTEXT			  masterConHandle,
	INDEXER_MASTER_CONTEXT **ppMasterContext)
{
	META_STATUS			metaStatus;
	META_CONTEXT_OFF	contextOff;

	/*
	Get the Master Context's Offset, returning failure if the Handle is not in the
	array.
	*/
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) == META_SUCCESS)
	{
		*ppMasterContext = &IndexerMasterContext[contextOff];
	}

	return(metaStatus);
}

/******************************************************************************
*
* getPlayContextByMetaContext --
*
*
* INPUTS
*		playConHandle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*		ppPlayContext
*
******************************************************************************/

static META_STATUS getPlayContextByMetaContext	(META_CONTEXT			  playConHandle,
	INDEXER_PLAY_CONTEXT   **ppPlayContext)
{
	META_STATUS			metaStatus;
	META_CONTEXT_OFF	contextOff;

	/*
	Get the Master Context's Offset, returning failure if the Handle is not in the
	array.
	*/
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) == META_SUCCESS)
	{
		*ppPlayContext = &IndexerPlayContext[contextOff];
	}

	return(metaStatus);
}

/******************************************************************************
*
* getMasterContextByIndexHandle --
*
*
* INPUTS
*		none
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static META_STATUS getMasterContextByIndexHandle	(MSM_INDEXER_HANDLE		  indexHandle,
	INDEXER_MASTER_CONTEXT **ppMasterContext,
	int					 *pIndexOffset,
	XBOOL				 *pbRecordIndexOpened)
{
	META_DEBUG_DEFINE_FUNC("getMasterContextByIndexHandle");

	META_STATUS					metaStatus;
	INDEXER_MASTER_CONTEXT		*pMasterContext;
	INDEXER_PLAY_CONTEXT		*pPlayContext;
	META_CONTEXT			    partialConHandle;
	int							playIndexOffset;
	int							recordIndexOffset;
	uint32_t					i;
	PLAY_CONTEXT_INFO	    	playConInfo;
	char						aIndexName[50];
	int							indexLen;
	SYSTEM_STATUS				msmStatus;
	MSM_INDEXER_HANDLE			recIndexHandle;

	msmStatus		= MSM_INDEXER_STATUS_OK;
	metaStatus		= META_FAIL_INVALID_VARIABLE;
	*pIndexOffset	= INVALID_OFFSET;

	if (pbRecordIndexOpened != NULL)
	{
		*pbRecordIndexOpened = XFALSE;
	}

	/* partialConHandle holds the 2 low bytes of the context handle */
	partialConHandle = (META_CONTEXT)(((META_CONTEXT)indexHandle & 0xffff0000U) >> 16);

	/* if this index handle is an index handle of a master context */
	if (IS_MASTER_CONTEXT(indexHandle))
	{
		for (i = 0U; (i<(*PMaxContexts)) && (metaStatus != META_SUCCESS); i++)
		{
			pMasterContext = &(IndexerMasterContext[i]);

			/*
			We have to validate  that pMasterContext->masterConHandle, is not NULL,
			since "pMasterContext->masterConHandle & 0xffffU" take only the lease significant beets
			and can give us a result of NULL handle.
			*/
			if (	(pMasterContext->masterConHandle != META_NULL_HANDLE)
				&&	((pMasterContext->masterConHandle & 0xffffU) == partialConHandle)
				)
			{
				if ((recordIndexOffset = getIndexOffsetByIndexHandleAndMasterCon(indexHandle, pMasterContext)) != INVALID_OFFSET)
				{
					*ppMasterContext	= pMasterContext;
					*pIndexOffset		= recordIndexOffset;
					metaStatus			= META_SUCCESS;
				}
				else
				{
					META_PRINT_WARN_3 ( "failed to find indexOffset %#x, for master index 0x%lx, "
										"master conHandle 0x%lx",
										indexHandle,
										playConInfo.masterConHandle,
										playConInfo.playConHandle);
				}
			}
		}
	}
	else /* It is play context */
	{
		/* retrive the master indexe Handle */
		metaStatus = getPlayContextByIndexHandle(indexHandle,
												&pPlayContext,
												&playIndexOffset);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaUtlGetPlayContextInfo(pPlayContext->playConHandle, &playConInfo);
		}

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_WARN_3 ("failed to find playConInfo, for index %#x, metastatus = %s [%#x]",
								indexHandle,
								MetaUtlStatusToString(metaStatus),
								metaStatus);
		}
		else
		{
			for (i = 0U; i<(*PMaxContexts); i++)
			{
				pMasterContext = &(IndexerMasterContext[i]);
				if (pMasterContext->masterConHandle == playConInfo.masterConHandle)/*lint !e644 variable playConInfo has been initialized */
				{
					recordIndexOffset = getIndexOffsetByVarHandleAndMasterCon(
											pPlayContext->aIndexPlayData[playIndexOffset].varHandle,
											pMasterContext);

					if (recordIndexOffset != INVALID_OFFSET)
					{
						*ppMasterContext	= pMasterContext;
						*pIndexOffset		= recordIndexOffset;
						metaStatus			= META_SUCCESS;
					}
					else
					{
						META_PRINT_DEBUG_4 (
							"There is no master index handle for p.indexHandle %#x. "
							"[m.conHandle=0x%lx,p.conHandle=0x%lx, play varHandle %u] creating...",
							indexHandle,
							playConInfo.masterConHandle,
							playConInfo.playConHandle,
							pPlayContext->aIndexPlayData[playIndexOffset].varHandle);

						metaStatus =  MetaGetVariableName (
										pPlayContext->playConHandle,
										pPlayContext->aIndexPlayData[playIndexOffset].varHandle,
										(sizeof(aIndexName)-1U),
										aIndexName,
										(META_NAME_LENGTH*)&indexLen);
						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_WARN_5(	"MetaGetVariableName failed. varHandle %u. "
								"[p.conHandle=0x%lx, play indexHandle %u] status=%s [%u]",
								pPlayContext->aIndexPlayData[playIndexOffset].varHandle,
								playConInfo.playConHandle,
								indexHandle,
								MetaUtlStatusToString(metaStatus),
								metaStatus);
						}
						else
						{
							aIndexName[indexLen] = '\0';
							msmStatus = openOrCreateRecordIndex (
											pMasterContext,
											(uint8_t*)aIndexName,
											MSM_INDEXER_INDEX_TYPE_GENERAL,
											&recIndexHandle);

							if (msmStatus != MSM_INDEXER_STATUS_OK)
							{
								metaStatus = META_FAILURE;

								META_PRINT_WARN_5(
									"openOrCreateRecordIndex [index name = %s] failed. varHandle %u. "
									"[p.conHandle=0x%lx, play indexHandle %u] sysStatus=%#x",
									aIndexName,
									pPlayContext->aIndexPlayData[playIndexOffset].varHandle,
									playConInfo.playConHandle,
									recIndexHandle,
									msmStatus);
							}
							else
							{

								if (pbRecordIndexOpened != NULL)
								{
									*pbRecordIndexOpened = XTRUE;
								}

								recordIndexOffset = getIndexOffsetByVarHandleAndMasterCon(
														pPlayContext->aIndexPlayData[playIndexOffset].varHandle,
														pMasterContext);

								if (recordIndexOffset != INVALID_OFFSET)
								{
									*ppMasterContext	= pMasterContext;
									*pIndexOffset		= recordIndexOffset;
									metaStatus			= META_SUCCESS;
								}
								else
								{
									META_PRINT_WARN_3 (	"failed to find indexOffset, for master index %#x, "
												"master conHandle 0x%lx, play conHandle 0x%lx",
												indexHandle,
												playConInfo.masterConHandle,
												playConInfo.playConHandle);

									metaStatus			= META_FAIL_INVALID_VARIABLE;
								}
							}
						}
					}
					/* break the loop since there is only one master context withe the right conHandle */
					break;
				}
			}
		}
	}

	if (*pIndexOffset == INVALID_OFFSET)
	{
		META_PRINT_WARN_1( "failed to find index %#x",
			indexHandle);
	}

	return(metaStatus);
}

/******************************************************************************
*
* getPlayContextByIndexHandle --
*
*
* INPUTS
*		none
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static META_STATUS getPlayContextByIndexHandle	(MSM_INDEXER_HANDLE		  indexHandle,
	INDEXER_PLAY_CONTEXT   **ppPlayContext,
	int					 *pIndexOffset)
{
	META_DEBUG_DEFINE_FUNC("getPlayContextByIndexHandle");

	META_STATUS					metaStatus;
	INDEXER_PLAY_CONTEXT	   *pPlayContext;
	META_CONTEXT			    partialConHandle;
	int							indexOffset;
	uint32_t					i;

	metaStatus	= META_FAIL_INVALID_VARIABLE;
	indexOffset	= INVALID_OFFSET;

	/* partialConHandle holds the 2 low bytes of the context handle */
	partialConHandle = (META_CONTEXT)(((META_CONTEXT)indexHandle & 0xffff0000U) >> 16);

	/* if this index handle is an index handle of a play context */
	if (IS_PLAY_CONTEXT(indexHandle))
	{
		for (i = 0U; (i<(*PMaxContexts)) && (metaStatus != META_SUCCESS); i++)
		{
			pPlayContext = &(IndexerPlayContext[i]);

			/*
			We have to validate  that pPlayContext->playConHandle, is not NULL,
			since "pPlayContext->playConHandle & 0xffffU" take only the lease significant beets
			and can give us a result of NULL handle.
			*/
			if (	(pPlayContext->playConHandle != META_NULL_HANDLE)
				&&	((pPlayContext->playConHandle & 0xffffU) == partialConHandle)
				)
			{
				if ((indexOffset = getIndexOffsetByIndexHandleAndPlayCon(indexHandle, pPlayContext)) != INVALID_OFFSET)
				{
					*ppPlayContext		= pPlayContext;
					metaStatus			= META_SUCCESS;
				}
			}
		}
	}

	if (indexOffset == INVALID_OFFSET)
	{
		META_PRINT_ERROR_1("failed to find index %#x", indexHandle);
	}

	if (pIndexOffset != NULL)
	{
		*pIndexOffset = indexOffset;
	}

	return(metaStatus);
}


/******************************************************************************
*
* getIndexOffsetByVarHandleAndMasterCon -- returns the offset of the given var
*										 in the given master context
*
*
* INPUTS
*		varHandle
*
* OUTPUTS
*		returns			offset in index array if index handle found,
*						INVALID_OFFSET if not
*
******************************************************************************/

static int getIndexOffsetByVarHandleAndMasterCon
	(META_VARIABLE						varHandle,
	const INDEXER_MASTER_CONTEXT *const	pMasterContext)
{
	int		i;
	int		indexOffset;

	i			= 0;
	indexOffset	= INVALID_OFFSET;

	while(   ( i < (int)(MaxNumOfVars) )
		&& (indexOffset == INVALID_OFFSET))
	{
		if (pMasterContext->aIndexMasterData[i].varHandle == varHandle)
		{
			indexOffset	= i;
		}
		i++;
	}

	return(indexOffset);
}

/******************************************************************************
*
* getIndexOffsetByIndexHandleAndMasterCon -- returns the offset of the given index
*										 in the given master context
*
*
* INPUTS
*		indexHandle
*
* OUTPUTS
*		returns			offset in index array if index handle found,
*						INVALID_OFFSET if not
*
******************************************************************************/

static int getIndexOffsetByIndexHandleAndMasterCon
	(MSM_INDEXER_HANDLE						indexHandle,
	const INDEXER_MASTER_CONTEXT *const	pMasterContext)
{
	int		i;
	int		indexOffset;

	i			= 0;
	indexOffset	= INVALID_OFFSET;

	while(   ( i < (int)(MaxNumOfVars) )
		&& (indexOffset == INVALID_OFFSET))
	{
		if (pMasterContext->aIndexMasterData[i].indexHandle == indexHandle)
		{
			indexOffset	= i;
		}
		i++;
	}

	return(indexOffset);
}

/******************************************************************************
*
* getIndexOffsetByIndexHandleAndPlayCon -- returns the offset of the given index
*									   in the given play context
*
*
* INPUTS
*		indexHandle
*
* OUTPUTS
*		returns			offset in index array if index handle found,
*						INVALID_OFFSET if not
*
******************************************************************************/

static int getIndexOffsetByIndexHandleAndPlayCon
	(MSM_INDEXER_HANDLE					indexHandle,
	const INDEXER_PLAY_CONTEXT *const	pPlayContext)
{
	int		i;
	int		indexOffset;

	i			= 0;
	indexOffset	= INVALID_OFFSET;

	while(   ( i < (int)(MaxNumOfVars) )
		&& (indexOffset == INVALID_OFFSET))
	{
		if (pPlayContext->aIndexPlayData[i].indexHandle == indexHandle)
		{
			indexOffset	= i;
		}
		i++;
	}

	return(indexOffset);
}

#ifdef META_AD_SMART
/******************************************************************************
*
* getIndexOffsetByVarHandleAndPlayCon -- returns the offset of the given index
*									   in the given play context
*
*
* INPUTS
*		indexHandle
*
* OUTPUTS
*		returns			offset in index array if index handle found,
*						INVALID_OFFSET if not
*
******************************************************************************/

static int getIndexOffsetByVarHandleAndPlayCon
	(META_VARIABLE						varHandle,
	const INDEXER_PLAY_CONTEXT *const	pPlayContext)
{
	int		i;
	int		indexOffset;

	i			= 0;
	indexOffset	= INVALID_OFFSET;

	while(   ( i < (int)(MaxNumOfVars) )
		&& (indexOffset == INVALID_OFFSET))
	{
		if (pPlayContext->aIndexPlayData[i].varHandle == varHandle)
		{
			indexOffset	= i;
		}
		i++;
	}

	return(indexOffset);
}
#endif

/******************************************************************************
*
* recordRunningNotify -	Recording is running
*
* Storing all the onHold assignment
*
* INPUTS
*		masterConHandle		master context handle
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static META_STATUS recordRunningNotify	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("recordRunningNotify");

	INDEXER_MASTER_CONTEXT	   *pMasterContext;
	META_STATUS					metaStatus;
	MASTER_CONTEXT_INFO 		masterConInfo;

	META_PRINT_DEBUG_1("masterConHandle 0x%lx", masterConHandle);

	metaStatus = META_SUCCESS;

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,XTRUE,&masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_WARN_3  ("MetaUtlGetMasterContextInfo failed (status= %d %s), context 0x%lx",
							metaStatus,
							MetaUtlStatusToString(metaStatus),
							masterConHandle);
		return(metaStatus);
	}

	if	(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
	    if (NDS_OS_RequestSemaphore(semaphore) == NDS_OS_STATUS_OK)
	    {
		    metaStatus = getMasterContextByMetaContext(masterConHandle, &pMasterContext);

		    if (metaStatus == META_SUCCESS)
		    {
				if(pMasterContext->masterConHandle == META_NULL_HANDLE)
				{
					META_PRINT_ERROR_1( "masterConHandle 0x%lx pMasterContext->masterConHandle == NULL. "
						"It seems as a race condition of close while receiving the first packet",
						masterConHandle);
				}
				else
			    {
			        metaStatus = storeOnHoldAssignments	(pMasterContext);
			        pMasterContext->bStreamingStarted = XTRUE;
		        }
			}

		    if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		    {
			    META_PRINT_FATAL_0(
				    "failed to release semaphore");
			    metaStatus	= META_FAIL_RTOS;
		    }
	    }
	    else
	    {
		    META_PRINT_FATAL_0(
			    "failed to acquire semaphore");
		    metaStatus		= META_FAIL_RTOS;
	    }
	}

	return metaStatus;
}

/******************************************************************************
*
* storeOnHoldAssignments -	storing the OnHold Assignments
*
* Storing all the onHold assignment, should be called when the streaming is
* started and when doing free without streaming
*
* NOTE: this function assume that the context semaphore was already acquired
*
* INPUTS
*		pMasterContext			master context descriptor
*
* OUTPUTS
*		returns			META_SUCCESS if processing started,
*						failure status if not
*
******************************************************************************/

static META_STATUS storeOnHoldAssignments(
					const INDEXER_MASTER_CONTEXT	   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("storeOnHoldAssignments");

	META_STATUS					metaStatus;
	META_STATUS					tmpStatus;
	META_VARIABLE				i;
	INDEX_MASTER_DATA		   *pIndexHandle;

	META_PRINT_DEBUG_1("masterConHandle 0x%lx", pMasterContext->masterConHandle);

	tmpStatus = META_SUCCESS;
	metaStatus = META_SUCCESS;

	for (i=0U; i<MaxNumOfVars; i++)
	{
		pIndexHandle = &(pMasterContext->aIndexMasterData[i]);

		if (pIndexHandle->pOnHoldData != NULL)
		{
			META_PRINT_DEBUG_1(
				"index handle %#x, saving the onHold "
				"assignment at packet 0",
				pIndexHandle->varHandle);

			metaStatus = MetaAssignValueByPacket(
				pMasterContext->masterConHandle,
				pIndexHandle->varHandle,
				pIndexHandle->onHoldDataLength,
				pIndexHandle->pOnHoldData,
				Zero64,
				META_STORE_POLICY_ALLOW_SAME_PACKET);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_4(
					"masterConHandle 0x%lx, index handle "
					"%#x, var handle %x failed to save the onHold assignment, return "
					"status %#x",
					pMasterContext->masterConHandle,
					pIndexHandle->indexHandle,
					pIndexHandle->varHandle,
					metaStatus);

				tmpStatus = metaStatus;
			}

			metaStatus = META_MEM_FREE(pMasterContext->masterConHandle, (void **)(&pIndexHandle->pOnHoldData));

			pIndexHandle->pOnHoldData		= NULL;
			pIndexHandle->onHoldDataLength	= 0U;

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_WARN_4(
					"masterConHandle 0x%lx index handle %#x,"
					"META_MEM_FREE failed, returened status %s [%#x] ,"
					"assignment at packet 0",
					pMasterContext->masterConHandle,
					pIndexHandle->varHandle,
					MetaUtlStateToString(metaStatus),
					metaStatus);

				tmpStatus = metaStatus;
			}
		}
	}

	if	(	(metaStatus == META_SUCCESS)
		&&	(tmpStatus != META_SUCCESS)
		)
	{
		metaStatus = tmpStatus;
	}

	return metaStatus;
}

#ifdef META_AD_SMART
/******************************************************************************
*
* isInPlayBoundaries -	check if requestedPacket is in the current paly boundaries
*
* NOTE: this function assume that the context semaphore was already acquired
*
* INPUTS
*		playConHandle			play context handle
*		requestedPacket			packet to check
*
* OUTPUTS
*		returns			META_SUCCESS if in boundary
*						META_FAIL_OUT_OF_FILE_RANGE if out of boundary
*						other in case of error
*
******************************************************************************/
static META_STATUS isInPlayBoundaries(	META_CONTEXT			playConHandle,
										META_PACKET_NUM 		requestedPacket)
{
	META_DEBUG_DEFINE_FUNC("isInPlayBoundaries");

	META_STATUS 			metaStatus;
	META_PACKET_NUM			startPacket;
	META_PACKET_NUM			endPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus = MetaMfsGetPlaybackBoundaries(	playConHandle,
												XTRUE,
												NULL,
												NULL,
												&startPacket,
												NULL,
												&endPacket,
												NULL);

	META_GO_ERROR_1(metaStatus == META_SUCCESS,
					"MetaMfsGetPlaybackBoundaries, failed for p.con 0x%lx", playConHandle);

	if (	XI64GR(&startPacket, &requestedPacket)
		||	XI64GR(&requestedPacket, &endPacket))
	{
		metaStatus = META_FAIL_OUT_OF_FILE_RANGE;
		META_PRINT_DEBUG_2( "boundries don't include the given handle, playConHandle 0x%lx, packet=%s",
							playConHandle, MetaUtlXi64ToHex(requestedPacket, hex64Buffer));
	}

META_EXIT_POINT:
	return metaStatus;
}
#endif

#ifdef META_AD_SMART
/******************************************************************************
*
* getSegmentBoundary -return the relevant segment boundary, and its status
*
* NOTE: this function assume that the context semaphore was already acquired
*
* INPUTS
*		playConHandle			play context handle
*		pbStartSegmentSuspected	true 	if start ofcurrent segment is the issue
*								false if end of current segment is the issue
*								NULL if, the boundary is check by specific packet number
*		pRequestedPacket			the boundary is check by specific packet number
*								NULL if, the boundary is check by start/end (previous parameter)
*
* OUTPUTS
*		pBoundaryPacket  the relvant bondary packet number
*		returns			META_SUCCESS 	requested packet is in boundaries
*						MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT the return packet is BOS
*						MSM_INDEXER_STATUS_BEGINNING_OF_FILE the return packet is BOF
*						MSM_INDEXER_STATUS_END_OF_SEGMENT the return packet is EOS
*						MSM_INDEXER_STATUS_END_OF_FILE the return packet is EOF
*						MSM_INDEXER_STATUS_ERROR in case of error
*
******************************************************************************/
static SYSTEM_STATUS getSegmentBoundary(META_CONTEXT			playConHandle,
										const bool				*pbStartSegmentSuspected,
										const META_PACKET_NUM 	*pRequestedPacket,
										META_PACKET_NUM 		*pBoundaryPacket)
{
	META_DEBUG_DEFINE_FUNC("getSegmentBoundary");

	META_STATUS 			metaStatus;
	SYSTEM_STATUS 			msmStatus;
	META_PACKET_NUM 		requestedPacket;
	META_PACKET_NUM 		startPacket;
	META_PACKET_NUM 		endPacket;
	XBOOL					bBOF;
	XBOOL					bEof;

	msmStatus = MSM_INDEXER_STATUS_OK;
	bBOF = XFALSE;
	bEof = XFALSE;

	META_GO_SET_ERROR_1((pRequestedPacket != NULL) || (pbStartSegmentSuspected != NULL),
						msmStatus,  MSM_INDEXER_STATUS_ERROR,
						"pRequestedPacket or pbStartSegmentSuspected must be not NULL [p.con 0x%lx]", playConHandle);

	metaStatus = MetaMfsGetPlaybackBoundaries(	playConHandle,
												XTRUE,
												NULL,
												NULL,
												&startPacket,
												NULL,
												&endPacket,
												NULL);
	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS, msmStatus,  MSM_INDEXER_STATUS_ERROR,
					"MetaMfsGetPlaybackBoundaries, failed for p.con 0x%lx", playConHandle);

	if (pRequestedPacket != NULL)
	{
		/* if looking for packet it means that the retuned assignment is store before boundary, but never after boundary*/
		if (XI64GR(&startPacket, pRequestedPacket))
		{
			requestedPacket = startPacket;
			/* the status may be changed later to BOF */
			msmStatus = MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT;
		}
		else
		{
			/* the requested packet is in boundaries */
			META_GO_IMMEDIATE();
		}
	}
	else if (*pbStartSegmentSuspected == XTRUE)
	{
		requestedPacket = startPacket;
		/* the status may be changed later to BOF */
		msmStatus = MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT;
	}
	else
	{
		requestedPacket = endPacket;
		/* the status may be changed later to EOF */
		msmStatus = MSM_INDEXER_STATUS_END_OF_SEGMENT;
	}

	metaStatus = MetaMfsGetPlaySpan( playConHandle,
									requestedPacket,
									NULL,
									NULL,
									NULL,
									NULL,
									NULL,
									&bBOF,
									&bEof);
	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS, msmStatus,  MSM_INDEXER_STATUS_ERROR,
						"MetaMfsGetPlaySpan, failed for p.con 0x%lx", playConHandle);

	if ((msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT) && (bBOF == XTRUE))
	{
		msmStatus = MSM_INDEXER_STATUS_BEGINNING_OF_FILE;
	}
	else if ((msmStatus == MSM_INDEXER_STATUS_END_OF_SEGMENT) && (bEof == XTRUE))
	{
		msmStatus = MSM_INDEXER_STATUS_END_OF_FILE;
	}
	else
	{
		/*dont need to change the status of msm */
	}
META_EXIT_POINT:
	if (pBoundaryPacket != NULL)
	{
		if ((msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_FILE) || (msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT))
		{
			*pBoundaryPacket = startPacket;
		}
		else if ((msmStatus == MSM_INDEXER_STATUS_END_OF_FILE) || (msmStatus == MSM_INDEXER_STATUS_END_OF_SEGMENT))
		{
			*pBoundaryPacket = endPacket;
		}
		else if (pRequestedPacket != NULL)
		{
			*pBoundaryPacket = *pRequestedPacket;
		}
		else
		{
			META_PRINT_ERROR_2("It seems like a bug msmStatus=0x%lx [playConHandle=0x%lx]",msmStatus,playConHandle);
		}
	}

	META_PRINT_DEBUG_2("return status is: %s [0x%lx]",
						msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_FILE?"MSM_INDEXER_STATUS_BEGINNING_OF_FILE":
						msmStatus == MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT?"MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT":
						msmStatus == MSM_INDEXER_STATUS_END_OF_FILE?"MSM_INDEXER_STATUS_END_OF_FILE":
						msmStatus == MSM_INDEXER_STATUS_END_OF_SEGMENT?"MSM_INDEXER_STATUS_END_OF_SEGMENT":
						msmStatus == MSM_INDEXER_STATUS_OK?"MSM_INDEXER_STATUS_OK":
						msmStatus == MSM_INDEXER_STATUS_ERROR?"MSM_INDEXER_STATUS_ERROR":
						"unknown",
						msmStatus);

	return msmStatus;
}
#endif

/******************************************************************************
*
* fnTruncateNotify -- get notification of truncate packet
*
*
* INPUTS
*		masterConHandle
*		truncatePacket
*
* OUTPUTS
*		returns			offset in index array if index handle found,
*						INVALID_OFFSET if not
*
******************************************************************************/

void fnTruncateNotify	(META_CONTEXT			masterConHandle,
					 	 META_PACKET_NUM		truncatePacket)
{
	META_DEBUG_DEFINE_FUNC("fnTruncateNotify");

	META_STATUS				metaStatus;
	INDEXER_MASTER_CONTEXT 	*pMasterContext;
	int						i;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_2("con=0x%lx truncatePacket=%s",
		masterConHandle,
		MetaUtlXi64ToHex(truncatePacket, hex64Buffer));

	/*
		Get an available Master Context Descriptor, returning error if none.
	*/
	metaStatus = getMasterContextByMetaContext(masterConHandle, &pMasterContext);

	if	(metaStatus == META_SUCCESS)
	{
		if (pMasterContext->masterConHandle == META_NULL_HANDLE)
		{
			META_PRINT_WARN_1  (
				"masterConHandle 0x%lx "
				"pMasterContext->masterConHandle == NULL. This is legitimate only "
				"during PFR, or GC of non active recording",
				masterConHandle);
		}
		else
		{
			/*
				Any index that has an invalid truncatePacket will be updated to use this
				truncatePacket.  If the truncatePacket is not invalid, that means that it is
				an index for a "late" variable and it already has the truncatePavket of
				the previous session set (and it should remain).
			*/
			for(i = 0 ; i < (int)(MaxNumOfVars); ++i)
			{
				if (META_NULL_HANDLE != pMasterContext->aIndexMasterData[i].varHandle)
				{
					if(MetaUtlTestInvalidUI64(&(pMasterContext->aIndexMasterData[i].truncatePacket))==XTRUE)
					{
						pMasterContext->aIndexMasterData[i].truncatePacket = truncatePacket;
					}
				}
			}
		}
	}
	else
	{
		META_PRINT_DEBUG_2("con 0x%lx call to "
			"getMasterContextByMetaContext failed, status=%d",
			masterConHandle,
			metaStatus);
	}
}


#ifdef META_AD_SMART
/******************************************************************************
*
* getNextAssignmentDataAfterPacket -
*
*
* INPUTS
*
* OUTPUTS
*
******************************************************************************/
static SYSTEM_STATUS getNextAssignmentDataAfterPacket(
											MSM_INDEXER_HANDLE			index_handle,
											META_PACKET_NUM				currentAssignPacket,
											META_PACKET_NUM				*pNextAssignPacket,
											META_VALUE_LENGTH			*pValueLength,
											void						*pValueBuffer)
{
	META_DEBUG_DEFINE_FUNC("getNextAssignmentsAfterPacket");

	SYSTEM_STATUS			msmStatus;
	META_STATUS				metaStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;
	META_ASSIGNMENT			nextAssignHandle;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	nextAssignHandle = META_NULL_HANDLE;

	metaStatus = getPlayContextByIndexHandle(
		index_handle,
		&pPlayContext,
		&indexOffset);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!",
						index_handle);

	/* Get the assignment at the given packet */
	metaStatus = MetaVariableGetAssignByPacket(
		pPlayContext->playConHandle,
		pPlayContext->aIndexPlayData[indexOffset].varHandle,
		currentAssignPacket,
		&assignHandle);

	META_GO_SET_ERROR_2(metaStatus==META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"can't get assignment for index handle %#x, packet %s",
						index_handle,
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer));

	META_GO_SET_WARN_2(assignHandle != META_NULL_HANDLE,
						msmStatus, MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST,
						"can't get assignment at the requested packet for index handle %#x, packet %s",
						index_handle,
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer));

	metaStatus = MetaVariableNextAssign(
		pPlayContext->playConHandle,
		assignHandle,
		&nextAssignHandle);

	META_GO_SET_ERROR_2(metaStatus==META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"[playConHandle=0x%lu] MetaVariableNextAssign failed for assignHandle = %d",
						pPlayContext->playConHandle,
						assignHandle);

	if (nextAssignHandle == META_NULL_HANDLE)
	{
		META_PRINT_DEBUG_2("[playConHandle=0x%lu] can't get next assignment for assignHandle %u",
							pPlayContext->playConHandle,
							assignHandle);
		msmStatus = MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT;
		META_GO_IMMEDIATE();
	}

	/* Get the Assignment's data */
	metaStatus = getAssignDataByAssignHandle(pPlayContext,
											nextAssignHandle,
											XTRUE, /* read from disk */
											&msmStatus,
											pNextAssignPacket,
											(uint32_t*)pValueLength,
											(uint8_t*)pValueBuffer);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"metaStatus=%s [%u]",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

META_EXIT_POINT:
	if (msmStatus != MSM_INDEXER_STATUS_OK)
	{
		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		else
		{
			/* msmStatus is META_SUCCESS */
		}
	}

	return msmStatus;
}
#endif

#ifdef META_AD_SMART
/******************************************************************************
*
* getPrevAssignmentDataBeforePacket -
*
*
* INPUTS
*
* OUTPUTS
*
******************************************************************************/
static SYSTEM_STATUS getPrevAssignmentDataBeforePacket (
											MSM_INDEXER_HANDLE			index_handle,
											META_PACKET_NUM				currentAssignPacket,
											META_PACKET_NUM				*pPrevAssignPacket,
											META_VALUE_LENGTH			*pValueLength,
											void						*pValueBuffer)
{
	META_DEBUG_DEFINE_FUNC("getPrevAssignmentDataBeforePacket ");

	SYSTEM_STATUS			msmStatus;
	META_STATUS				metaStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;
	META_ASSIGNMENT			prevAssignHandle;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	prevAssignHandle = META_NULL_HANDLE;

	metaStatus = getPlayContextByIndexHandle(
		index_handle,
		&pPlayContext,
		&indexOffset);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!",
						index_handle);

	/* Get the assignment at the given packet */
	metaStatus = MetaVariableGetAssignByPacket(
		pPlayContext->playConHandle,
		pPlayContext->aIndexPlayData[indexOffset].varHandle,
		currentAssignPacket,
		&assignHandle);

	META_GO_SET_ERROR_2(metaStatus==META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"can't get assignment for index handle %#x, packet %s",
						index_handle,
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer));

	META_GO_SET_WARN_2(assignHandle != META_NULL_HANDLE,
						msmStatus, MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST,
						"can't get assignment at the requested packet for index handle %#x, packet %s",
						index_handle,
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer));

	metaStatus = MetaVariablePreviousRealAssign(
							pPlayContext->playConHandle,
							assignHandle,
							&prevAssignHandle);

	META_GO_SET_ERROR_2(metaStatus==META_SUCCESS,
					    msmStatus, MSM_INDEXER_STATUS_ERROR,
					    "[playConHandle=0x%lu] MetaVariablePreviousRealAssign failed for assignHandle = %d",
					    pPlayContext->playConHandle,
					    assignHandle);

	if (prevAssignHandle == META_NULL_HANDLE)
	{
		msmStatus = MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT;
		META_PRINT_DEBUG_2(	"[playConHandle=0x%lu]  can't get previous assignment for assignHandle %u",
						pPlayContext->playConHandle,
						assignHandle);
		META_GO_IMMEDIATE();
	}

	/* Get the Assignment's data */
	metaStatus = getAssignDataByAssignHandle(pPlayContext,
											prevAssignHandle,
											XTRUE, /* read from disk */
											&msmStatus,
											pPrevAssignPacket,
											(uint32_t*)pValueLength,
											(uint8_t*)pValueBuffer);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"metaStatus=%s [%u]",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

META_EXIT_POINT:
	if (msmStatus != MSM_INDEXER_STATUS_OK)
	{
		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		else
		{
			/* msmStatus is META_SUCCESS */
		}
	}
	return msmStatus;
}
#endif

#ifdef META_AD_SMART
/******************************************************************************
*
* getAssignmentDataAtPacket -
*
*
* INPUTS
*
* OUTPUTS
*
******************************************************************************/
static SYSTEM_STATUS getAssignmentDataAtPacket (
											MSM_INDEXER_HANDLE			index_handle,
											META_PACKET_NUM				currentAssignPacket,
											META_PACKET_NUM				*pReturnedAssignPacket,
											META_VALUE_LENGTH			*pValueLength,
											void						*pValueBuffer)
{
	META_DEBUG_DEFINE_FUNC("getAssignmentDataAtPacket");

	SYSTEM_STATUS			msmStatus;
	META_STATUS				metaStatus;
	INDEXER_PLAY_CONTEXT   *pPlayContext;
	int						indexOffset;
	META_ASSIGNMENT			assignHandle;
	META_ASSIGNMENT			nextAssignHandle;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	msmStatus = MSM_INDEXER_STATUS_OK;
	nextAssignHandle = META_NULL_HANDLE;

	metaStatus = getPlayContextByIndexHandle(
		index_handle,
		&pPlayContext,
		&indexOffset);

	META_GO_SET_ERROR_1(metaStatus == META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!",
						index_handle);

	/* Get the assignment in effect at the given packet */
	metaStatus = MetaVariableGetAssignByPacket(
		pPlayContext->playConHandle,
		pPlayContext->aIndexPlayData[indexOffset].varHandle,
		currentAssignPacket,
		&assignHandle);

	META_GO_SET_ERROR_2(metaStatus==META_SUCCESS,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"can't get assignment for index handle %#x, packet %s",
						index_handle,
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer));

	META_GO_SET_ERROR_2(assignHandle != META_NULL_HANDLE,
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"can't get assignment at the requested packet for index handle %#x, packet %s",
						index_handle,
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer));

	/* Get the Assignment's data */
	metaStatus = getAssignDataByAssignHandle(pPlayContext,
											assignHandle,
											XTRUE, /* read from disk */
											&msmStatus,
											pReturnedAssignPacket,
											(uint32_t*)pValueLength,
											(uint8_t*)pValueBuffer);

	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"metaStatus=%s [%u]",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

META_EXIT_POINT:
	if (msmStatus != MSM_INDEXER_STATUS_OK)
	{
		if (metaStatus == META_FAIL_DISK_READ)
		{
			msmStatus = MSM_INDEXER_STATUS_DISK_READ_FAILURE;
		}
		else if (metaStatus != META_SUCCESS)
		{
			msmStatus = MSM_INDEXER_STATUS_ERROR;
		}
		else
		{
			/* msmStatus is META_SUCCESS */
		}
	}

	return msmStatus;
}
#endif

/******************************************************************************
*
* getBoundariesByHandle - get boundary of a given handle
*
*  **** NOTE: the semaphore is acquired in this function
*
* INPUTS
*		indexHandle		index handle
*		pAssignHandle	assign handle
*		bBeforeHandle	indicate if gc hole is before or after the handle
*
* OUTPUTS
*		pEndBoundary		the end of the segment of the previous segment (i.e. start of hole)
*		pStartBoundary	the start of the segment of the following segment (i.e. end of hole)
*						pEndBoundary < pStartBoundary, since
*		returns			MSM_INDEXER_STATUS_OK if success
*						other status if not
*
******************************************************************************/
static SYSTEM_STATUS getBoundariesByHandle(	const MSM_INDEXER_HANDLE		indexHandle,
											const MSM_INDEXER_ASSIGN_HANDLE	*pAssignHandle,
											const bool						bBeforeHandle,
											MSM_INDEXER_BOUNDARY			*pEndBoundary,
											MSM_INDEXER_BOUNDARY			*pStartBoundary)
{
	META_DEBUG_DEFINE_FUNC("getBoundariesByHandle");

#ifdef META_AD_SMART
	META_STATUS 			metaStatus;
	SYSTEM_STATUS			msmStatus;
	INDEXER_PLAY_CONTEXT	*pPlayContext;
	XBOOL					bIsGc;
	META_PACKET_NUM 		requestedPacket;
	META_PACKET_NUM 		packetInGc;
	META_PACKET_NUM 		startPkt;
	META_TIME				startTime;
	META_PACKET_NUM 		endPkt;
	META_TIME				endTime;
	XBOOL					bIsStartBOF;
	XBOOL					bIsEndEOF;
	int 					osStatus;
	XBOOL					bSemaAcquired;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	xint64_t_to_XI64(&pAssignHandle->position_by_packet, &requestedPacket);

	msmStatus = MSM_INDEXER_STATUS_OK;
	bSemaAcquired = XFALSE;

	META_GO_SET_ERROR_0(MSM_IsReady() == XTRUE, msmStatus, MSM_INDEXER_STATUS_MSM_NOT_READY, "MSM_IsReady() != XTRUE");
	META_GO_SET_ERROR_2(pAssignHandle->bIs_dummy_handle == true, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"pAssignHandle is not dummy. index handle %#x, packet=%s",
						indexHandle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer));
	osStatus = NDS_OS_RequestSemaphore(semaphore);
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed to acquire semaphore for index handle %#x", indexHandle);
	bSemaAcquired = XTRUE;

	metaStatus = getPlayContextByIndexHandle(	indexHandle,
												&pPlayContext,
												NULL);
	META_GO_SET_ERROR_1(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE,
						"can't get play context for index handle %#x!", indexHandle);

	META_GO_SET_ERROR_1((!XI64Equal0(&requestedPacket)) , msmStatus, MSM_INDEXER_STATUS_ERROR,
						"requested packet is 0 for index handle %#x!", indexHandle);

	if (bBeforeHandle == true)
	{
		/*	Assuming that the in packet is the first packet of a segment (which is not the first segment)
			Asking MFS to get the GC hole boundaries */
		XI64Sub(&packetInGc, &requestedPacket, &One64);
	}
	else
	{
		/*	Assuming that the in packet is the last packet of a segment (which is not the last segment)
			Asking MFS to get the GC hole boundaries */
		XI64Add(&packetInGc, &requestedPacket, &One64);
	}

	metaStatus = MetaMfsGetPlaySpan(pPlayContext->playConHandle,
									packetInGc,
									&bIsGc,
									&startPkt,
									&startTime,
									&endPkt,
									&endTime,
									&bIsStartBOF,
									&bIsEndEOF);

	META_GO_SET_ERROR_2(metaStatus==META_SUCCESS, msmStatus, MSM_INDEXER_STATUS_ERROR,
						"failed at MetaMfsGetPlaySpan for index handle %#x, packet=%s",
						indexHandle, MetaUtlXi64ToHex(requestedPacket, hex64Buffer));

	META_GO_SET_ERROR_5((bIsGc==XTRUE) && (bIsStartBOF == XFALSE) && (bIsEndEOF == XFALSE),
						msmStatus, MSM_INDEXER_STATUS_ERROR,
						"unexpected values returened from MetaMfsGetPlaySpan for index handle %#x, packet=%s"
						"bIsGC=%s, bIsStartBOF=%s, bIsEndEOF=%s",
						indexHandle,
						MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
						bIsGc==XTRUE?"true":"false",
						bIsStartBOF==XTRUE?"true":"false",
						bIsEndEOF==XTRUE?"true":"false");

	if (bBeforeHandle == true)
	{
		META_GO_SET_ERROR_3(XI64Equal(&endPkt, &requestedPacket), msmStatus, MSM_INDEXER_STATUS_ERROR,
							"endPkt [%s] != requestedPacket [%s]. index handle %#x",
							MetaUtlXi64ToHex(endPkt, hex64Buffer1),
							MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
							indexHandle);
	}
	else
	{
		META_GO_SET_ERROR_3(XI64Equal(&startPkt, &requestedPacket), msmStatus, MSM_INDEXER_STATUS_ERROR,
							"startPkt [%s] != requestedPacket [%s]. index handle %#x",
							MetaUtlXi64ToHex(startPkt, hex64Buffer1),
							MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
							indexHandle);
	}

	/* Switching start and end, since MFS referring the GC hole and MDI referring the segment (end of previous segment and next of current) */
	XI64_to_xint64_t(&startPkt, &(pEndBoundary->position_by_packet));
	XI64_to_xint64_t(&startTime, &(pEndBoundary->position_by_time));
	XI64_to_xint64_t(&startPkt, &(pEndBoundary->assign_handle.position_by_packet));
	pEndBoundary->assign_handle.bIs_dummy_handle = true;

	XI64_to_xint64_t(&endPkt, &(pStartBoundary->position_by_packet));
	XI64_to_xint64_t(&endTime, &(pStartBoundary->position_by_time));
	XI64_to_xint64_t(&endPkt, &(pStartBoundary->assign_handle.position_by_packet));
	pStartBoundary->assign_handle.bIs_dummy_handle = true;

META_EXIT_POINT:
	if (bSemaAcquired == XTRUE)
	{
		if (NDS_OS_ReleaseSemaphore(semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for index handle %#x", indexHandle);
			msmStatus	= MSM_INDEXER_STATUS_ERROR;
		}
	}

	if (msmStatus == MSM_INDEXER_STATUS_OK)
	{
		META_PRINT_DEBUG_4( "returnig for index handle %#x, packet=%s. end pkt=%s, start pkt=%s",
							indexHandle,
							MetaUtlXi64ToHex(requestedPacket, hex64Buffer),
							MetaUtlXi64ToHex(endPkt, hex64Buffer1),
							MetaUtlXi64ToHex(startPkt, hex64Buffer2));
	}

	return (msmStatus);
#else
	META_PRINT_WARN_0("Not Implemented!");
	return MSM_INDEXER_STATUS_NOT_IMPLEMENTED;
#endif
}

