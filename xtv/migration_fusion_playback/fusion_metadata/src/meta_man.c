/******************************************************************************
 *
 * meta_man.c -- Meta Manager main source file
 *
 * This is the central source file for the XTV Meta Manager, containing
 * general high-level functions.  Most of the Meta Manager functionality is in
 * subsidiary source files.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 27-07-04 9:24 $
 *					 $Revision: 25 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */


#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_man.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_buf.h"
#include "meta_fil.h"
#include "meta_man.h"
#include "meta_sup.h"
#include "meta_mit.h"
#include "meta_mem.h"
#include "meta_params.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_MAN_FILE_ID, "META_MAN");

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

/******************** TYPE DEFINITIONS ****************************************/
typedef struct _MAN_MASTER_CONTEXT
{
	META_CONTEXT			masterConHandle;
	int						backupDescCounter;	/*used for PFR support in case of late assignment*/
} MAN_MASTER_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS initContextRecord	(META_FILE_DIR					directoryHandle,
										 META_ACTION_TYPE				actionType,
										 META_MEMORY_CONNECTION_TYPE	masterMemConnType,
										 META_CONTEXT					*pMasterConHandle);

static META_STATUS getContextAppendPlay	(XCONNECTION		   *pConnectionHandle,
										 META_FILE_DIR			directoryHandle,
										 META_CONTEXT_MODES		contextMode,
										 META_ACTION_TYPE		actionType,
										 META_PLAYBACK_TYPE		playType,
										 META_CONTEXT		   *pMasterConHandle,
										 META_CONTEXT		   *pPlayConHandle);

static META_STATUS getMasterContextModes	(META_CONTEXT			masterConHandle,
											 META_CONTEXT_MODES	    *pContextModes);

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 MAN_MASTER_CONTEXT		  **ppMasterContext);

#ifndef META_NON_DEBUG
static XI64 getDescOffset (META_FILE_FORMAT fileFormat,
								  XI64 *varOffset);
#endif
/******************** MODULE-LEVEL DATA ***************************************/

static MAN_MASTER_CONTEXT		*ManContextMasterDesc;
static XULONG					*PMaxContexts;

/*
  Define the offsets of the data written to the Descriptors File, and the width
  of its Record Buffer.
 */
static META_FILE_OFF			RecVarDescOffset;
static META_FILE_OFF			RecIndexDescOffset;
static META_FILE_OFF            RecMitDescOffset;
static META_FILE_OFF			RecVarFlushOffset;
static META_BUFFER_OFF			DescBufferWidth;

#define	BLOCK_FLUSH_TICK_PERIOD_NUM	2	/*defines the number of flush periods that
									  desc backup and var GC are blocked in order to support PFR*/

/******************** GLOBAL FUNCTIONS ****************************************/
META_STATUS MetaManInit	(const STB_RECORD_PARAMS	*pStbRecordParams,
							 const STB_PLAY_PARAMS 	*pStbPlayParams)

{
	META_DEBUG_DEFINE_FUNC("MetaManInit");

	META_STATUS			status;
	unsigned int		varDescLength;
	unsigned int		varFlushMax;
	unsigned int		indexDescLength;
	unsigned int   		mitDescLength;
	META_BUFFER_OFF		recordBufferSize;
	META_BUFFER_OFF		playBufferSize;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(MAN_MASTER_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(MAN_MASTER_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(MAN_MASTER_CONTEXT), (*PMaxContexts * sizeof(MAN_MASTER_CONTEXT)));
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	/*
	Now initialize other modules in the Meta Manager.
	*/
	status = MetaUtlInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaUtlInit returned status %d", status);

#ifndef META_BUILD_HN_CLIENT
	status = MetaFilesInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaFilesInit returned status %d", status);

#ifdef META_BUILD_MULTIPLE
	status = MetaMitInit(&mitDescLength);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMitInit returned status %d", status);

#else
        /*
           in case of old format files there are no MIT files
           and the MIT data is not stored in the descriptor file
        */
	mitDescLength = 0U;
#endif

	/*
	Initialize the Variables and Index modules, saving information about data
	they write to the Descriptors File.
	- The Index Descriptor follows the Variables Descriptor.
	- The Variables Flush data follows the Index Descriptor.
	- The Descriptors Buffer should be large enough to hold all of this.
	*/
	status = MetaVarInit(
		(META_GROUP) pStbRecordParams->maxGroups,
		(META_VARIABLE) pStbRecordParams->maxVars,
		pStbRecordParams->nameBlockLen,
		&varDescLength,
		&varFlushMax);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaVarInit returned status %d", status);

	status = MetaIndexInit(&indexDescLength);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaIndexInit returned status %d", status);

#endif


	XI64SetLong(&RecMitDescOffset, 0, 0);
	XI64SetLong(&RecVarDescOffset, 0, (XULONG)mitDescLength);
	XI64SetLong(&RecIndexDescOffset, 0, (XULONG)mitDescLength + (XULONG)varDescLength);
	XI64SetLong(&RecVarFlushOffset, 0, ((XULONG)mitDescLength + (XULONG)varDescLength + (XULONG)indexDescLength));
	DescBufferWidth = (		(META_BUFFER_OFF)mitDescLength
		+	(META_BUFFER_OFF)varDescLength
		+	(META_BUFFER_OFF)indexDescLength
		+	(META_BUFFER_OFF)varFlushMax);

	/* request the needed memory per connection type - memory for xmd file*/
	/* MASTER */
	MetaBufCalcRecBufSize(DescBufferWidth, XTRUE, &recordBufferSize);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD,recordBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC,recordBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT,recordBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	/* PLAY */
	MetaBufCalcPlayBufSize(0U, &playBufferSize, NULL);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,playBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC,playBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,playBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,playBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,playBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,playBufferSize);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	/* the init of meta_buf must be after the init of meta_mit, and after MetaMemUpdateMaxRecordDescriptorSize
		since, meta_buf need the data that is updated due to those calls (for MaxRecordDescriptorSize) */
	status = MetaBuffersInit(MetaManFlushRecordSemAleradyAcquired);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaBuffersInit returned status %d", status);

META_EXIT_POINT:
	return(status);
}
/*===========================================================================*/
META_STATUS MetaManShutdown(void)
{
	return MetaUtlShutdown();
}

/*===========================================================================*/
META_STATUS MetaManSecondInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaManSecondInit");

	META_STATUS					status;
	MAN_MASTER_CONTEXT			*pContext;
	unsigned int				i;

	/*	  Allocate and initialize the DetectContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(MAN_MASTER_CONTEXT)), META_NULL_HANDLE, (void **) &ManContextMasterDesc);
	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for (i=0U; i < *PMaxContexts; i++)
	{
		pContext = &ManContextMasterDesc[i];
		pContext->masterConHandle = META_NULL_HANDLE;
	}

	status = MetaUtlSecondInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaUtlSecondInit returned status=%s", MetaUtlStatusToString(status));

	status = MetaFilesSecondInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaFilesSecondInit returned status=%s", MetaUtlStatusToString(status));

	status = MetaMitSecondInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMitSecondInit returned status=%s", MetaUtlStatusToString(status));

	status = MetaVarSecondInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaVarSecondInit returned status=%s", MetaUtlStatusToString(status));

	status = MetaIndexSecondInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaIndexSecondInit returned status=%s", MetaUtlStatusToString(status));

	status = MetaBuffersSecondInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaBuffersSecondInit returned status=%s", MetaUtlStatusToString(status));

META_EXIT_POINT:
	return (status);
}


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
/*
	If mblock tests are running, we change the buffer sizes to be relative to
	the mblock size
*/
META_STATUS MetaManStartRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS		*pStbRecordParams,
								 META_ACTION_TYPE				actionType,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaManStartRecord");

	META_STATUS						status;
	META_STATUS						tempStatus;
	META_CONTEXT					masterConHandle;
	META_FILE_OFF					baseOffset;
	XBOOL							acquiredSem;
	MASTER_CONTEXT_INFO     		masterConInfo;
	MAN_MASTER_CONTEXT				*pMasterContext;
	META_MEMORY_CONNECTION_TYPE		masterMemConnectionType;

	acquiredSem		= XFALSE;
	masterConHandle = META_NULL_HANDLE;
	tempStatus 		= META_SUCCESS;
	status			= META_SUCCESS;

	switch (actionType)
	{
		case META_ACTION_TYPE_RECORD:
			masterMemConnectionType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD;
			break;
		case META_ACTION_TYPE_PDL:
			masterMemConnectionType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT;
			break;
		case META_ACTION_TYPE_GC:
			masterMemConnectionType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC;
			break;
		case META_ACTION_TYPE_BDL:
		case META_ACTION_TYPE_LIVE_TO_HTTP:
			masterMemConnectionType = META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED;
			break;
		default:
			masterMemConnectionType = META_MEMORY_CONNECTION_TYPE_INVALID;
			status = META_FAILURE;

			META_PRINT_ERROR_2 ("There is no memoryConnectionType for this actionType [%d], dir=%s",
				actionType,
				(char*)directoryHandle);
	}

	/*
	Initialize the Context for Record, returning to the caller on error.
	*/
	if (status == META_SUCCESS)
	{
		status = initContextRecord(directoryHandle, actionType, masterMemConnectionType, &masterConHandle);
	}


	/*
	Create a new Descriptors Record Buffer.
	*/
	if	(	(status == META_SUCCESS)
		&&	(META_ARE_FILES_USED_IN_REC(actionType)))
	{
	    /*
	    Acquire the semaphore, returning failure on error.
	    */
	    status = MetaUtlAcquireContextSem(masterConHandle);

	    if (status == META_SUCCESS)
	    {
		    acquiredSem = XTRUE;
		    XI64SetLong(&baseOffset, 0, 0);
		    status = MetaCreateRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, baseOffset, XTRUE);
		}

		if (status == META_SUCCESS)
		{
			status = getMasterContext(masterConHandle, &pMasterContext);
		}


		/*
		Start recording the Mit, Variables and Index information, specifying their
		offsets within the Descriptors File.
		*/
		if (status == META_SUCCESS)
		{
			pMasterContext->masterConHandle = masterConHandle;
			pMasterContext->backupDescCounter = 0;
			status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
		}
		if ((status == META_SUCCESS) && (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE))
		{
			/* open the mit module only for new file format */
			status = MetaMitOpenRecord(masterConHandle,
				RecMitDescOffset,
				pStbRecordParams->indexMblocksInBuffer,
				pStbRecordParams->assignMblocksInBuffer);
		}

		/*
		Release semaphore after MetaMitOpenRecord
		*/
		if (acquiredSem == XTRUE)
		{
			tempStatus = MetaUtlReleaseContextSem(masterConHandle);
			if (status == META_SUCCESS)
			{
				status = tempStatus;
			}
		}

		if (status == META_SUCCESS)
		{
			status = MetaVarOpenRecord(masterConHandle,
				RecVarDescOffset,
				RecVarFlushOffset,
				(META_GROUP_LEVEL) pStbRecordParams->groupLevels,
				(META_GROUP) pStbRecordParams->maxGroups,
				(META_VARIABLE) pStbRecordParams->maxVars,
				pStbRecordParams->nameBlockLen,
				(META_ASSIGNMENT) pStbRecordParams->assignBufWid,
				(META_ASSIGNMENT) pStbRecordParams->assignWinWid,
				pStbRecordParams->valueWinWid,
				pStbRecordParams->versionId);
		}

		if (status == META_SUCCESS)
		{
			status = MetaIndexOpenRecord(masterConHandle,
				RecIndexDescOffset,
				pStbRecordParams->indexWinWid);
		}
	}

	if (status == META_SUCCESS)
	{
		*pMasterConHandle = masterConHandle;
	}
	else if (	(masterConHandle != META_NULL_HANDLE)
			&&	(acquiredSem == XTRUE))
	{
		MetaManStopRecord(masterConHandle, XTRUE);
	}

	return (status);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaManAppendRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS		*pStbRecordParams,
								 META_PACKET_NUM				initialPacketNum,
								 META_ACTION_TYPE				actionType,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaManAppendRecord");

	META_STATUS				status;
	META_STATUS				tempStatus;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_OFF			descFileEnd;
	META_FILE_OFF			indexDescOffset;
	META_FILE_OFF			varDescOffset;
	META_BUFFER_OFF			dataLen;
	XI64					zero64;
	XLONG					tmpHigh;
	XBOOL					acquiredSem;
	MASTER_CONTEXT_INFO     masterConInfo;
	MAN_MASTER_CONTEXT		*pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	acquiredSem = XFALSE;
	tempStatus = META_SUCCESS;

	varDescOffset = RecMitDescOffset;

	/*
	Set up the Context for Append, returning to the caller on error.
	*/
	status = getContextAppendPlay(NULL,
		directoryHandle,
		META_RECORD_MODE,
		actionType,
		META_PLAYBACK_STANDALONE,
		&masterConHandle,
		&playConHandle);

		/*
		Acquire the semaphore, returning failure on error.
	*/
	if (status == META_SUCCESS)
	{
		status = MetaUtlAcquireContextSem(masterConHandle);
	}

	/*
	Open a Record Buffer and a (minimal) Play Buffer for the Descriptors File.
	*/
	if (status == META_SUCCESS)
	{
		acquiredSem = XTRUE;
		status = MetaOpenRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, XTRUE, NULL, NULL);
	}

	if(META_SUCCESS == status)
	{
		status = getMasterContext(masterConHandle, &pMasterContext);
	}

	if (status == META_SUCCESS)
	{
		pMasterContext->masterConHandle = masterConHandle;
		pMasterContext->backupDescCounter = 0;
		status = MetaOpenPlayBuffer(playConHandle, META_DESC_FILE, 0, NULL, &descFileEnd);
	}

	if (status == META_SUCCESS)
	{
		XI64GetLong(&descFileEnd, &tmpHigh, &dataLen);
		if (tmpHigh != 0)
		{
			META_PRINT_ERROR_2(
				"MetaManAppendRecord(directoryHandle=%s): Invalid end DESC file offset %s!",
				(char *) directoryHandle,
				MetaUtlXi64ToHex(descFileEnd, hex64Buffer));
			status = META_FAIL_INTERNAL;
		}
	}

	if (status == META_SUCCESS)
	{
		XI64SetLong(&zero64, 0, 0);

        /* Make sure descriptor is in memory and set its start offset to beginning of file to avoid error */
		status = MetaReadFileIntoMemory(masterConHandle, META_DESC_FILE, zero64, dataLen);
	}


	/*
	Resume recording the Variables and Index information, specifying their
	offsets within the Descriptors (and possibly Index) File.
	*/
	if (status == META_SUCCESS)
	{
		status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	}
	if ((status == META_SUCCESS) && (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE))
	{
		/* open the mit module only for new file format */
		status = MetaMitOpenAppend(masterConHandle,
			RecMitDescOffset,
			descFileEnd,
			pStbRecordParams->indexMblocksInBuffer,
			pStbRecordParams->assignMblocksInBuffer,
			&varDescOffset);
	}

	/*
	Release the semaphore, returning failed status (if any).
	*/
	if (acquiredSem == XTRUE)
	{
		tempStatus = MetaUtlReleaseContextSem(masterConHandle);
		/*	update status only if it was ok so far.
			otherwise, keep the "original" error	*/
		if (status == META_SUCCESS)
		{
			status = tempStatus;
		}
	}

	if (status == META_SUCCESS)
	{
		status = MetaVarOpenAppend(masterConHandle,
			varDescOffset,
			descFileEnd,
			(META_ASSIGNMENT) pStbRecordParams->assignBufWid,
			(META_ASSIGNMENT) pStbRecordParams->assignWinWid,
			pStbRecordParams->valueWinWid,
			initialPacketNum,
			&indexDescOffset);
		if (status == META_SUCCESS)
		{
			status = MetaIndexOpenAppend(masterConHandle,
				indexDescOffset,
				descFileEnd,
				pStbRecordParams->indexWinWid,
				initialPacketNum);
		}
		/*
		Acquire the semaphore, returning failure on error.
		*/
		acquiredSem = XFALSE;
		tempStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (tempStatus == META_SUCCESS)
		{
			acquiredSem = XTRUE;
		}

		if (status == META_SUCCESS)
		{
			status = tempStatus;
		}


		/*
		Close the Descriptors Buffer, since we don't use it during append.
		*/
        tempStatus = MetaClosePlayBuffer(playConHandle, META_DESC_FILE);

		if (status == META_SUCCESS)
		{
			status = tempStatus;
		}

		/*
		Release the semaphore, returning failed status (if any).
		*/
		if (acquiredSem == XTRUE)
		{
			tempStatus = MetaUtlReleaseContextSem(masterConHandle);
			if (status == META_SUCCESS)
			{
				status = tempStatus;
			}
		}
	}

	if (status == META_SUCCESS)
	{
		*pMasterConHandle = masterConHandle;
	}
	else if (masterConHandle != META_NULL_HANDLE)
	{
		MetaManStopRecord(masterConHandle, XTRUE);
	}

	return(status);
}
#endif

/*===========================================================================*/
META_STATUS MetaManTruncateByPacket	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		lastPacket,
									 META_TIME				lastTime)
{
	META_DEBUG_DEFINE_FUNC("MetaManTruncateByPacket");

	META_STATUS			metaStatus;
	META_STATUS			tempMetaStatus;
	XBOOL				bIndexGcIsNeeded;
	XBOOL				bVarGcIsNeeded;
	XI64				invalidPacket;
	MASTER_CONTEXT_INFO masterConInfo;

#ifndef META_NON_DEBUG
	XLONG				high64;
	XULONG				low64;
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	MetaUtlSetInvalidUI64(&invalidPacket);
	bIndexGcIsNeeded = XFALSE;
	bVarGcIsNeeded	 = XFALSE;

	metaStatus = META_SUCCESS;
#ifndef META_NON_DEBUG
	XI64GetLong(&lastPacket, &high64, &low64);
#endif
	META_PRINT_WARN_3(
		"Milestone : Enter m.con=0x%lx, truncate packet=%08lx_%08lx",
		masterConHandle,
		high64,
		low64);

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_0(
			"MetaManTruncateByPacket: failed call to MetaUtlGetMasterContextInfo");
	}
	if (   (metaStatus == META_SUCCESS)
		&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
	   )
	{
		/* Before truncating index file, do GC if needed */
		metaStatus = MetaIndTruncatePreGcHandling(masterConHandle,
								   lastPacket,
								   &bIndexGcIsNeeded);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_3(
					"MetaManTruncateByPacket: failed call to MetaIndTruncatePreGcHandling "
						"con=0x%lx, truncatePoint=%s, status=%d",
						masterConHandle,
						MetaUtlXi64ToHex(lastPacket, hex64Buffer),
						metaStatus);
		}

		META_PRINT_WARN_2(
			"Milestone : call to MetaIndTruncatePreGcHandling m.con=0x%lx, bIndexGcIsNeeded=%d",
			masterConHandle,
			bIndexGcIsNeeded);


		if (	(metaStatus == META_SUCCESS)
			 && (bIndexGcIsNeeded == XTRUE)
		   )
		{
			/*
			We don't need to alloc and free resources for meta_ind module,
			since the play buffer was already opened.
			*/
			metaStatus = MetaIndexGc(masterConHandle, lastPacket, invalidPacket);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_4(
							"MetaManTruncateByPacket: failed call to MetaIndexGc "
							"con=0x%lx on range (%s,%s), returned status=%d",
							masterConHandle,
							MetaUtlXi64ToHex(lastPacket, hex64Buffer),
							MetaUtlXi64ToHex(invalidPacket, hex64Buffer2),
							metaStatus);
			}
		}
	}

	/* Truncate Index file */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaIndexTruncateByPacket(masterConHandle, lastPacket, lastTime);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_3(
					"MetaManTruncateByPacket: failed call to MetaIndexTruncateByPacket "
					"con=0x%lx, lastPacket=%s, status=%d",
					masterConHandle,
					MetaUtlXi64ToHex(lastPacket, hex64Buffer),
					metaStatus);
		}
	}

	/*
		If GC was done, it removed the last mblock(s), so the last
		mblock that is left will not be open properly (its end values will
		not be invalid)
		if it is in an active recording context, so open it here.
	*/
	if (	(metaStatus == META_SUCCESS)
		 && (bIndexGcIsNeeded == XTRUE)
		 &&	(masterConInfo.activeOperations & META_ACTIVE_OPERATION_TYPE_RECORDING)
	   )
	{
		metaStatus = MetaIndexSetMblockPropertiesForAppend (masterConHandle);
	}

	if (   (metaStatus == META_SUCCESS)
		&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		)
	{
		/* Before truncating assignments/values files, do GC if needed */
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaVarTruncatePreGcHandling(masterConHandle,
									   lastPacket,
									   &bVarGcIsNeeded);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_3(
						"MetaManTruncateByPacket: failed call to MetaVarTruncatePreGcHandling "
				"con=0x%lx, truncatePoint=%s, status=%d",
				masterConHandle,
				MetaUtlXi64ToHex(lastPacket, hex64Buffer),
				metaStatus);
			}
			META_PRINT_WARN_2(
				"Milestone : call to MetaVarTruncatePreGcHandling m.con=0x%lx, bVarGcIsNeeded=%d",
				masterConHandle,
				bVarGcIsNeeded);
		}

		if (	(metaStatus == META_SUCCESS)
			&& (bVarGcIsNeeded == XTRUE)
			)
		{
			metaStatus = MetaVarAllocateGcResources(masterConHandle);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2(
							"MetaManTruncateByPacket: failed call to MetaVarAllocateGcResources "
							"con=0x%lx, returned status=%d",
							masterConHandle,
							metaStatus);
			}
			else
			{
				metaStatus = MetaVarGc(masterConHandle, lastPacket, invalidPacket);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_4(
								"MetaManTruncateByPacket: failed call to MetaVarGc "
								"con=0x%lx on range (%s,%s), returned status=%d",
								masterConHandle,
								MetaUtlXi64ToHex(lastPacket, hex64Buffer),
								MetaUtlXi64ToHex(invalidPacket, hex64Buffer2),
								metaStatus);
				}
				/* Free the resources even if the GC failed !!*/
				tempMetaStatus = MetaVarFreeGcResources(masterConHandle);
				if (tempMetaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_2(
								"MetaManTruncateByPacket: failed call to MetaVarFreeGcResources "
								"con=0x%lx, returned status=%d",
								masterConHandle,
								metaStatus);
				}
				/* Keep track in metaStatus of the first error that occurred */
				if (metaStatus == META_SUCCESS)
				{
					metaStatus = tempMetaStatus;
				}
			}
		}
	}
	/* Truncate assignments/values files */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaVarTruncateByPacket(masterConHandle, lastPacket);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_3(
					"MetaManTruncateByPacket: failed call to MetaIndexTruncateByPacket "
					"con=0x%lx, lastPacket=%s, status=%d",
					masterConHandle,
					MetaUtlXi64ToHex(lastPacket, hex64Buffer),
					metaStatus);
		}

	}

	/*
		If GC was done, it removed the last mblock(s), so the last
		mblock that is left will not be open properly (its end values will
		not be invalid)
		if it is in an active recording context, so open it here.
	*/
	if (	(metaStatus == META_SUCCESS)
		 && (bVarGcIsNeeded == XTRUE)
		 &&	(masterConInfo.activeOperations & META_ACTIVE_OPERATION_TYPE_RECORDING)
	   )
	{
		metaStatus = MetaVarSetMblockPropertiesForAppend (masterConHandle);
	}

	META_PRINT_WARN_1(
		"Milestone : Exit m.con=0x%lx",
		masterConHandle);
	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaManGc	(META_CONTEXT			masterConHandle,
							 META_PACKET_NUM		startGcPacket,
							 META_PACKET_NUM		endGcPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaManGc");

	META_STATUS			metaStatus;
	META_STATUS			tempMetaStatus;
	MAN_MASTER_CONTEXT	*pMastercontext;

#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_WARN_3(
		"Milestone : con=0x%lx, GC startPkt=%s, endPkt=%s",
		masterConHandle,
		MetaUtlXi64ToHex(startGcPacket, hex64Buffer),
		MetaUtlXi64ToHex(endGcPacket, hex64Buffer2));

	metaStatus = MetaIndexGc(masterConHandle, startGcPacket, endGcPacket);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_4(
					"MetaManGc: failed call to MetaIndexGc "
					"con=0x%lx on range (%s,%s), returned status=%d",
					masterConHandle,
					MetaUtlXi64ToHex(startGcPacket, hex64Buffer),
					MetaUtlXi64ToHex(endGcPacket, hex64Buffer2),
					metaStatus);
	}


	/* Even if failed gc on Index file, still do it on assignments/values */

	if ((tempMetaStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2(
			"MetaManGc: MetaUtlAcquireContextSem failed con=0x%lx, returned status=%d",
			masterConHandle,
			tempMetaStatus);
	}
	else
	{
		tempMetaStatus = getMasterContext(masterConHandle, &pMastercontext);
		if (META_SUCCESS == tempMetaStatus)
		{
			if (pMastercontext->backupDescCounter > 0)
			{
				META_PRINT_DEBUG_2(
					"MetaManGc: con=0x%lx, backupDescCounter=%d GC is blocked in VAR",
					masterConHandle,
					pMastercontext->backupDescCounter);

				tempMetaStatus = MetaUtlReleaseContextSem(masterConHandle);
			}
			else
			{

				tempMetaStatus = MetaUtlReleaseContextSem(masterConHandle);
				if (META_SUCCESS == tempMetaStatus)
				{

					tempMetaStatus = MetaVarGc(masterConHandle, startGcPacket, endGcPacket);
					if (tempMetaStatus != META_SUCCESS)
					{
						META_PRINT_ERROR_4(
									"MetaManGc: failed call to MetaVarGc "
									"con=0x%lx on range (%s,%s), returned status=%d",
									masterConHandle,
									MetaUtlXi64ToHex(startGcPacket, hex64Buffer),
									MetaUtlXi64ToHex(endGcPacket, hex64Buffer2),
									tempMetaStatus);
					}
				}
			}
		}
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = tempMetaStatus;
	}

	return(metaStatus);
}


/*===========================================================================*/
/*
	If mblock tests are running, we change the buffer sizes to be relative to
	the mblock size
*/
META_STATUS MetaManStartPlay	(XCONNECTION			   *pConnectionHandle,
								 META_FILE_DIR				src_url,
								 const char				   *dest_url,
								 const STB_PLAY_PARAMS	   *pStbPlayParams,
								 const META_ACTION_TYPE	   actionType,
								 META_CONTEXT			   *pPlayConHandle)
{
	META_STATUS				status;
	META_STATUS				tmpStatus;
	STB_PLAY_PARAMS			minStbPlayParams = {0, 0, 0};
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_OFF			descFileEnd;
	META_FILE_OFF			indexDescOffset;
	META_FILE_OFF			varDescOffset;
	META_PLAYBACK_TYPE		playType;
	MASTER_CONTEXT_INFO     masterConInfo;

#ifdef HR20
	XBOOL				validSrcPath;
	META_URL			srcPath;

	META_DEBUG_DEFINE_FUNC("MetaManStartPlay");

	playType = META_PLAYBACK_INVALID;

	if (MetaUtlGetPath((const char *)src_url, (char *)&srcPath) == META_SUCCESS)
	{
		validSrcPath = XTRUE;
	}
	else
	{
		validSrcPath = XFALSE;
	}

	if ((validSrcPath == XTRUE) && (MetaUtlGetAddrAct(dest_url, NULL, NULL) == META_SUCCESS))
	{
		if (playType != META_PLAYBACK_INVALID)
		{
			META_PRINT_FATAL_1( "MetaManStartPlay: play is server type but alreayd labeled as type=%d",
				playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_SERVER;
	}

	if (MetaUtlGetAddrAct((char *)src_url, NULL, NULL) == META_SUCCESS)
	{
		if (playType != META_PLAYBACK_INVALID)
		{
			META_PRINT_FATAL_1( "MetaManStartPlay: play is client type but alreayd labeled as type=%d",
				playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_CLIENT;
	}

	if ((validSrcPath == XTRUE) && (MetaUtlGetDisplay(dest_url) == META_SUCCESS))
	{
		if (playType != META_PLAYBACK_INVALID)
		{
			META_PRINT_FATAL_1( "MetaManStartPlay: play is standalone type but already labeled as type=%d",
				playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_STANDALONE;
	}

	META_PRINT_DEBUG_1( "MetaManStartPlay: playType=%d", playType);

	if (playType == META_PLAYBACK_INVALID)
	{
		META_PRINT_FATAL_2( "MetaManStartPlay: no play type detected src_url=%s dest_url=%s",
			(char *) src_url,
			dest_url);
		return(META_FAIL_NO_PLAY_TYPE);
	}

	/*
	Set up the Context for Play, returning to the caller on error.
	*/
	if ((status = getContextAppendPlay(pConnectionHandle,
		(META_FILE_DIR) &srcPath,
		META_PLAY_MODE,
		actionType,
		playType,
		&masterConHandle,
		&playConHandle)) != META_SUCCESS)
	{
		return(status);
	}
#else
	playType = META_PLAYBACK_STANDALONE;
	/*
	Set up the Context for Play, returning to the caller on error.
	*/
	if ((status = getContextAppendPlay(pConnectionHandle,
		src_url,
		META_PLAY_MODE,
		actionType,
		playType,
		&masterConHandle,
		&playConHandle)) != META_SUCCESS)
	{
		return(status);
	}

#endif
	if ((playType == META_PLAYBACK_STANDALONE) ||
		(playType == META_PLAYBACK_SERVER))
	{
	/*
	if play session is client type, do not open files or init var/ind
		*/

		/*
		Acquire the semaphore, returning failure on error.
		*/
		if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
		{
			return(status);
		}

		/*
		If no Play parameters passed in, use default minimal parameters.

		  IT IS THE RESPONSIBILITY OF THE CALLER TO MAKE SURE THAT MINIMAL BUFFERS
		  ARE ENOUGH!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		*/
		if (pStbPlayParams == NULL)
		{
			pStbPlayParams = &minStbPlayParams;
		}

		/*
		Open a (minimal) Descriptors Play Buffer.
		*/
		if ((status = MetaOpenPlayBuffer(playConHandle, META_DESC_FILE, 0, NULL, &descFileEnd)) != META_SUCCESS)
		{
			MetaUtlReleaseContextSem(masterConHandle);
			MetaManStopPlay(playConHandle);
			return(status);
		}

		/*
		Start playing the Variables and Index information, specifying their
		offsets within the Descriptors (and possibly Index) File.
		*/
		if (status == META_SUCCESS)
		{
			status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
		}
		if (   (status == META_SUCCESS)
			&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		   )
		{
			/* open the mit module only for new file format */
			status = MetaMitOpenPlay(
				playConHandle,
				RecMitDescOffset,
				descFileEnd,
				pStbPlayParams->indexMblocksInBuffer,
				pStbPlayParams->assignMblocksInBuffer,
				&varDescOffset);
		}
		else
		{
			/*
			  in case of old format files there are no MIT files
			  and the MIT data is not stored in the descriptor file
			*/
			XI64SetLong(&varDescOffset, 0, 0);

		}

		/*
		Release the semaphore, returning failed status (if any).
		*/
		if ((tmpStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
		{
			return(tmpStatus);
		}

		if (status != META_SUCCESS)
		{
			MetaManStopPlay(playConHandle);
			return(status);
		}

		if ((status = MetaVarOpenPlay(
			playConHandle,
			varDescOffset,
			descFileEnd,
			(META_ASSIGNMENT) pStbPlayParams->assignWinWid,
			pStbPlayParams->valueWinWid,
			&indexDescOffset)) != META_SUCCESS)
		{
			MetaManStopPlay(playConHandle);
			return(status);
		}
		if ((status = MetaIndexOpenPlay(playConHandle,
			indexDescOffset,
			descFileEnd,
			pStbPlayParams->indexWinWid)) != META_SUCCESS)
		{
			MetaManStopPlay(playConHandle);
			return(status);
		}

    } /* if ((playType == META_PLAYBACK_STANDALONE) || (playType == META_PLAYBACK_SERVER)) */

	*pPlayConHandle = playConHandle;

	return(status);
}


#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaManDivideRecord	(META_CONTEXT			srcMasterConHandle,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDstMasterConHandle)
{
	META_STATUS				status;
	META_CONTEXT			dstMasterConHandle;
	META_FILE_OFF			baseOffset;

	/*
	Initialize the Context for Record, returning to the caller on error.
	*/
	if ((status = initContextRecord(destDirectory, META_ACTION_TYPE_RECORD, &dstMasterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Acquire the semaphore, returning failure on error.
	*/
	if ((status = MetaUtlAcquireContextSem(dstMasterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Create a new Descriptors Record Buffer.
	*/
	XI64SetLong(&baseOffset, 0, 0);
	if ((status = MetaCreateRecordBuffer(dstMasterConHandle, META_DESC_FILE, DescBufferWidth, baseOffset, XTRUE)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(dstMasterConHandle);
		MetaManStopRecord(dstMasterConHandle, XTRUE);
		return(status);
	}

	/*
	Release the semaphore, returning failed status (if any).
	*/
	if ((status = MetaUtlReleaseContextSem(dstMasterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Divide the Variables and then the Index information.
	*/
	if ((status = MetaVarDivideRecord(srcMasterConHandle,
		dstMasterConHandle,
		sourcePacket,
		RecVarDescOffset)) != META_SUCCESS)
	{
		MetaManStopRecord(dstMasterConHandle, XTRUE);
		return(status);
	}
	if ((status = MetaIndexDivideRecord(srcMasterConHandle,
		dstMasterConHandle,
		RecIndexDescOffset,
		sourcePacket)) != META_SUCCESS)
	{
		MetaManStopRecord(dstMasterConHandle, XTRUE);
		return(status);
	}

	*pDstMasterConHandle = dstMasterConHandle;
	return(META_SUCCESS);
}
#endif
#endif

#if (!defined META_BUILD_HN_CLIENT)&&(defined HR20)
/*===========================================================================*/
META_STATUS MetaManStartConversion	(META_FILE_DIR					directoryHandle,
									 const STB_RECORD_PARAMS	   *pStbRecordParams,
									 META_CONTEXT				   *pMasterConHandle)
{
	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_OFF			descFileEnd;
	META_FILE_OFF			indexDescOffset;
	META_PACKET_NUM			initialPacketNum;

	/*
	Set up the Context for Recording, returning to the caller on error.
	*/
	if ((status = getContextAppendPlay(NULL,
								directoryHandle,
								META_RECORD_MODE,
								META_ACTION_TYPE_RECORD,
								META_PLAYBACK_STANDALONE,
								&masterConHandle,
								&playConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Acquire the semaphore, returning failure on error.
	*/
	if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Open a Record Buffer and a (minimal) Play Buffer for the Descriptors File.
	*/
	if ((status = MetaOpenRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, XTRUE, NULL, NULL)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopConversion(masterConHandle, status);
		return(status);
	}

	if ((status = MetaOpenPlayBuffer(playConHandle, META_DESC_FILE, 0, NULL, &descFileEnd)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopConversion(masterConHandle, status);
		return(status);
	}

	/*
	Release the semaphore, returning failed status (if any).
	*/
	if ((status = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Prepare for Conversion of the Variables information, specifying the offset
	within the Descriptors File.
	*/
	if ((status = MetaVarOpenConversion(masterConHandle,
		RecVarDescOffset,
		descFileEnd,
		(META_ASSIGNMENT) pStbRecordParams->assignBufWid,
		(META_ASSIGNMENT) pStbRecordParams->assignWinWid,
		pStbRecordParams->valueWinWid,
		&indexDescOffset)) != META_SUCCESS)
	{
		MetaUtlAcquireContextSem(masterConHandle);
		MetaClosePlayBuffer(playConHandle, META_DESC_FILE);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopConversion(masterConHandle, status);
		return(status);
	}
	/*
	Make the Index File available for supplying information, without adding
	any Entries.
	*/
	MetaUtlSetInvalidUI64(&initialPacketNum);
	if ((status = MetaIndexOpenAppend(masterConHandle,
		indexDescOffset,
		descFileEnd,
		0,
		initialPacketNum)) != META_SUCCESS)
	{
		MetaUtlAcquireContextSem(masterConHandle);
		MetaClosePlayBuffer(playConHandle, META_DESC_FILE);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopConversion(masterConHandle, status);
		return(status);
	}

	/*
	Acquire the semaphore, returning failure on error.
	*/
	if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Close the Descriptors Buffer, since we don't use it during append.
	*/
	if ((status = MetaClosePlayBuffer(playConHandle, META_DESC_FILE)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopConversion(masterConHandle, status);
		return(status);
	}

	*pMasterConHandle = masterConHandle;

	/*
	Release the semaphore, returning failed status (if any).
	*/
	status = MetaUtlReleaseContextSem(masterConHandle);

	/* SHAI 2006 04 20: MOVED the Stats() outside the sempahore as internally
	all the indvidual internal stats acquire the master semaphore for the context
	*/
#if 1
	/*
	For debug purposes, print all of the Context information.
	*/
	MetaManRecordContextStat(masterConHandle, 1);
#endif

	return(status);
}
#endif


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaManFlushRecord	(META_CONTEXT		masterConHandle,
								 XBOOL				bTickFlush)
{
	META_DEBUG_DEFINE_FUNC("MetaManFlushRecord");

	META_STATUS				status;
	META_STATUS				tempStatus;
	MASTER_CONTEXT_INFO     masterConInfo;
	MAN_MASTER_CONTEXT		*pMasterContext;


	META_PRINT_DEBUG_1( "Calling MetaManFlushRecord for context handle %lu",
		masterConHandle);

		/*
		Acquire the semaphore, returning failure on error.
	*/
	if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Get Master Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		return(status);
	}

	if (XTRUE == bTickFlush)
	{
		if((status = getMasterContext(masterConHandle, &pMasterContext) != META_SUCCESS))
		{
			MetaUtlReleaseContextSem(masterConHandle);
			return(status);
		}
		if (pMasterContext->backupDescCounter >0)
		{
			pMasterContext->backupDescCounter--;
		}
	}
	/* Only flush if recording not in process of starting or closing */
	if (	(XFALSE ==	bTickFlush)
		||	(masterConInfo.recordState == META_RECORD_STATE_RUNNING)
		)
	{
		/*
			Flush the Recording's Data.  Keep going if an error occurs.
		*/
		status = MetaManFlushRecordSemAleradyAcquired(masterConHandle, META_NUM_CONTEXT_FILES);
	}

	/*
	Release the semaphore, returning failed status (if any).
	*/
	if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "MetaManFlushRecord returning status = %d for context handle %lu",
			status, masterConHandle);
	}


	return(status);
}
#endif


/*===========================================================================*/
META_STATUS MetaManFlushRecordSemAleradyAcquired	(META_CONTEXT			masterConHandle,
													 unsigned int			contextFile)
{
	META_DEBUG_DEFINE_FUNC("MetaManFlushRecordSemAleradyAcquired");

	META_STATUS				status;
	MASTER_CONTEXT_INFO     masterConInfo;
	MAN_MASTER_CONTEXT		*pMastercontext;

	META_PRINT_DEBUG_2(
		"MetaManFlushRecordSemAleradyAcquired(con=0x%lx, buf=%u) ...",
		masterConHandle,
		contextFile);   /*** ***/

	if ((status = MetaIndexFlushRecord(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_DEBUG_2( "MetaManFlushRecordSemAleradyAcquired(con=0x%lx): failed call to MetaIndexFlushRecord, status =%d",
			masterConHandle,
			status);
		return(status);
	}
	if ((status = MetaVarFlushRecord(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_DEBUG_2( "MetaManFlushRecordSemAleradyAcquired(con=0x%lx): failed call to MetaVarFlushRecord, status =%d",
			masterConHandle,
			status);
		return(status);
	}

	/* for new format files, flush also the mit */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0(
			"MetaManFlushRecordSemAleradyAcquired: Failed to get master context.");
		return(status);
	}

	if (	(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		&&	(META_SUCCESS == status))
	{
		if ((status = MetaMitFlushRecord(masterConHandle, XTRUE)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_2(
				"MetaManFlushRecordSemAleradyAcquired(con=0x%lx):"
				" failed call to MetaMitFlushRecord, status =%d",
				masterConHandle,
				status);
			return(status);
		}
	}


	status = getMasterContext(masterConHandle, &pMastercontext);
	if (META_SUCCESS != status)
	{
		META_PRINT_ERROR_2( "MetaManFlushRecordSemAleradyAcquired(con=0x%lx):"
			" failed call to getMasterContext, status =%d",
			masterConHandle,
			status);
		return(status);
	}

	if (pMastercontext->backupDescCounter <= 0)
	{
		/* backup descriptors file, ignore any error other than file system error */
		if ((status = MetaBufBackupFile(
			masterConHandle,
			META_DESC_FILE,
			META_DESC2_FILE,
			META_DESC3_FILE)) == META_FAIL_FILE_SYSTEM)
		{
			return (status);
		}
	}
	else
	{
		META_PRINT_DEBUG_2(
			"MetaManFlushRecordSemAleradyAcquired(con=0x%lx): "
			"not backing up descriptor file backupDescCounter=%d",
			masterConHandle,
			pMastercontext->backupDescCounter);
	}

	if ((status = MetaFlushRecordBuffer(masterConHandle, META_DESC_FILE, NULL)) != META_SUCCESS)
	{
		META_PRINT_DEBUG_2( "MetaManFlushRecordSemAleradyAcquired(con=0x%lx):"
			" failed call to MetaFlushRecordBuffer, status =%d",
			masterConHandle,
			status);
		return(status);
	}




	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS	MetaManRecoverFiles(META_FILE_DIR	directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaManRecoverFiles");

	META_STATUS		status;
	META_STATUS		tmpStatus;
	META_FILE_OFF	backupFileLength;

	/* check if DESC2 file exists */
	status = MetaBufGetFileLengthByDir(directoryHandle,
									   META_DESC2_FILE,
									   &backupFileLength);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_0(
			"MetaManRecoverFiles: backup file exists");
		if (!XI64Equal0(&backupFileLength))
		{
			/* rename the backup file to be the descriptor file */
			status = MetaBufRecoverFileByDir(directoryHandle,
												META_DESC2_FILE,
												META_DESC_FILE);
			if (status != META_SUCCESS)
			{

				META_PRINT_ERROR_1(
					"MetaManRecoverFiles: MetaRecoverFileInDir returned error = %d",
					status);
			}
		}
	}

	tmpStatus = MetaMitRecoverFiles(directoryHandle);

	if (META_SUCCESS == status)
	{
		status = tmpStatus;
	}

	return (status);
}

/*===========================================================================*/
META_STATUS	MetaManCopyBackupFiles(META_CONTEXT		masterConHandle,
								   XI64				backupFileLength)
{

	META_DEBUG_DEFINE_FUNC("MetaManCopyBackupFiles");

	META_STATUS					metaStatus;
	META_STATUS					semStatus;
	MASTER_CONTEXT_INFO			masterConInfo;
	unsigned int				srcContextFile;
	unsigned int				dstContextFile;
	XBOOL						bSemAcquired;
	XBOOL						bDec2FileOpen;
	XULONG						srcFileLength;
	XLONG						tmpHigh;


	META_PRINT_DEBUG_1("MetaManCopyBackupFiles: con=0x%lx", masterConHandle);

	bSemAcquired = XFALSE;
	/*	Acquire the Master Context semaphore	*/
	metaStatus = MetaUtlAcquireContextSem(masterConHandle);

	if (metaStatus == META_SUCCESS)
	{
		bSemAcquired = XTRUE;
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	}

	srcContextFile = META_BUFFER_FILE_NUM(META_DESC2_FILE, 1);
	dstContextFile = META_BUFFER_FILE_NUM(META_DESC_FILE, 1);

	if (metaStatus == META_SUCCESS)
	{
		bDec2FileOpen = XFALSE;

		/*	Need to open the XME file since XME file is not
			opened as part of MetaManStartRecord
			this is done for the copying of xme to xmd	*/
		metaStatus = MetaOpenFileRead(masterConInfo.playConHandle,
									  META_DESC2_FILE,
									  srcContextFile,
									  XFALSE);
	}

	if (metaStatus == META_SUCCESS)
	{
		bDec2FileOpen = XTRUE;
		XI64GetLong(&backupFileLength, &tmpHigh, &srcFileLength);

		/*	Copy xme to xmd		*/
		metaStatus = MetaBufCopyFile(masterConHandle,
									 META_DESC2_FILE,
									 META_DESC_FILE,
									 srcContextFile,
									 dstContextFile,
									 XFALSE,
									 srcFileLength);
	}

	if (bDec2FileOpen == XTRUE)
	{
		metaStatus = MetaCloseReadFile(masterConInfo.playConHandle,
									   META_DESC2_FILE,
									   srcContextFile,
									   XFALSE);
	}

	if (bSemAcquired == XTRUE)
	{
		/*	Release the semaphore, returning failed status (if any).	*/
		semStatus = MetaUtlReleaseContextSem(masterConHandle);
		if (semStatus != META_SUCCESS)
		{
			metaStatus = semStatus;
		}
	}

	return (metaStatus);
}

#if (!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaManCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber)
{
	META_STATUS					status;
	int							cutFiles;

	/*
	Cut the Index, noting whether files were cut.  Return failure on error.
	*/
	switch (status = MetaIndexCutRecordStart(masterConHandle, packetNumber))
	{
	case META_SUCCESS:
		cutFiles = 1;
		break;
	case META_STATUS_FILES_NOT_CUT:
		cutFiles = 0;
		break;
	default:
		return(status);
	}

#if 1
	/*
	For debug purposes, print all of the Context information if we cut files.
	*/
	if (cutFiles)
	{
		MetaManRecordContextStat(masterConHandle, 1);
	}
#endif

	/*
	Cut the Variables data, and the files as required.
	*/
	if ((status = MetaVarCutRecordStart(masterConHandle, packetNumber, cutFiles)) != META_SUCCESS)
	{
		return(status);
	}

#if 1
	/*
	For debug purposes, print all of the Context information if we cut files.
	*/
	if (cutFiles)
	{
		MetaVarRecordContextStat(masterConHandle, 1);
	}
#endif

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaManStopRecord	(META_CONTEXT			masterConHandle,
								 XBOOL					bDeleteBackupFile)
{
	META_DEBUG_DEFINE_FUNC("MetaManStopRecord");

	META_STATUS				status;
	META_STATUS				tempStatus;
	MASTER_CONTEXT_INFO     masterConInfo;
	/*
	Get Master Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if (!(masterConInfo.contextModes & META_RECORD_MODE))
	{
		META_PRINT_FATAL_1( "MetaManStopRecord: Not recording Context %lu!",
							masterConHandle);
		status = META_FAIL_INVALID_CONTEXT;
	}

	/* if broadcast download - no configuration is needed here */
	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		/*
		Stop Recording this Context.  Keep going if an error occurs, since there's
		nothing we can do about it.
		*/
		if ((tempStatus = MetaIndexCloseRecord(masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3( "MetaIndexCloseRecord con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}
		if ((tempStatus = MetaVarCloseRecord(masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3( "MetaVarCloseRecord con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}

		/*
		Acquire the Master Context semaphore
		*/
		if ((tempStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_FATAL_3( "MetaUtlAcquireContextSem con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}
		if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		{
			if ((tempStatus = MetaMitCloseRecord(masterConHandle)) != META_SUCCESS)
			{
				META_PRINT_ERROR_3( "MetaMitCloseRecord con=0x%lx failed, status=%s=#%x",
									masterConHandle,
									MetaUtlStatusToString(tempStatus),
									tempStatus);
				status = tempStatus;
			}
		}
		if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, META_DESC_FILE)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3( "MetaCloseRecordBuffer con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}

		/*
		Releasing the Master Context semaphore.
		*/
		if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_FATAL_3( "MetaUtlReleaseContextSem con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}
		/* delete the backup file, the recording is complete and safe.
		If there's an error - return it to caller */

		if (bDeleteBackupFile == XTRUE)
		{
			tempStatus = MetaBufDeleteFile(masterConHandle, META_DESC2_FILE);
			if (tempStatus == META_FAIL_FILE_SYSTEM)
			{
				META_PRINT_ERROR_3( "MetaBufDeleteFile con=0x%lx failed, status=%s=#%x",
					masterConHandle,
					MetaUtlStatusToString(tempStatus),
					tempStatus);
				status = tempStatus;
			}
		}

		/*
		Ensuring that the files of the Play Context of the Master Context are closed
		*/
		if ((tempStatus = MetaFilesPlayClose(masterConInfo.playConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3( "MetaFilesPlayClose con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}

		/*
		Ensuring that the files of the Master Context are closed
		*/
		if ((tempStatus = MetaFilesRecordClose(masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3( "MetaFilesRecordClose con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}
	}

	/*
	Acquire the Master Context semaphore
	*/
	if ((tempStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaUtlAcquireContextSem con=0x%lx failed, status=%s=#%x",
							masterConHandle,
							MetaUtlStatusToString(tempStatus),
							tempStatus);
		status = tempStatus;
	}

	/*
	Unsetting the modes of the master context so that it is not used for
	recording. In addtion removing the Play Context of the master context
	(minimal play buffer)
	*/
	if ((tempStatus = MetaUtlRecordPlayDetach(masterConHandle, META_RECORD_MODE|META_PLAY_MODE)) != META_SUCCESS)
	{
		META_PRINT_ERROR_3( "MetaUtlRecordPlayDetach con=0x%lx failed, status=%s=#%x",
							masterConHandle,
							MetaUtlStatusToString(tempStatus),
							tempStatus);
		status = tempStatus;
	}

	/*
	Deallocating the Play Context of the Master Context.
	*/
	if ((tempStatus = MetaUtlDeallocPlayContextHandle(masterConInfo.playConHandle)) != META_SUCCESS)
	{
		META_PRINT_ERROR_3( "MetaUtlDeallocPlayContextHandle con=0x%lx failed, status=%s=#%x",
							masterConHandle,
							MetaUtlStatusToString(tempStatus),
							tempStatus);
		status = tempStatus;
	}

	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		/*
		Deallocating the master context in meta_fil if it is not needed
		*/
		if ((tempStatus = MetaFilesMasterClose(masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3( "MetaFilesMasterClose con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}
	}

	/*
	Releasing the Master Context semaphore.
	*/
	if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaUtlReleaseContextSem con=0x%lx failed, status=%s=#%x",
							masterConHandle,
							MetaUtlStatusToString(tempStatus),
							tempStatus);
		status = tempStatus;
	}

	if ((tempStatus = MetaReportRecordStopped(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
					   "MetaManStopRecord: failed to report Record Stopped. Context %lu!",
					   masterConHandle);

		status = tempStatus;
	}

	/*
	If no one else is using this Context deallocate the Context.
	If the playbackCounter is 1 then it must be the Play Context of the
	Master Context since the mode is recording.
	*/
	if (masterConInfo.playbackCounter == 1)
	{
		if ((tempStatus = MetaUtlDeallocMasterContextHandle(masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3( "MetaUtlDeallocMasterContextHandle con=0x%lx failed, status=%s=#%x",
								masterConHandle,
								MetaUtlStatusToString(tempStatus),
								tempStatus);
			status = tempStatus;
		}
	}

	return(status);
}
#endif

/*===========================================================================*/
META_STATUS MetaManStopPlay	(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaManStopPlay");

	META_STATUS				status;
	META_STATUS				tempStatus;
	META_CONTEXT			masterConHandle;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO     masterConInfo;

	/*
	Get the Play Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetPlayContextInfo(playConHandle,	&playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	masterConHandle = playConInfo.masterConHandle;

	/*
	Get Master Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	During record the mode is both META_RECORD_MODE and META_PLAY_MODE so
	the playbackCounter should be greater than 1 if there is also a playback.
	*/
	if (  (masterConInfo.contextModes & META_RECORD_MODE)
		&& masterConInfo.playbackCounter == 1)
	{
		META_PRINT_FATAL_1( "MetaManStopPlay: Not playing Context %lu!",
			playConHandle);
		status = META_FAIL_INVALID_CONTEXT;
	}

	if ((playConInfo.playType == META_PLAYBACK_SERVER) ||
		(playConInfo.playType == META_PLAYBACK_STANDALONE))
	{
	/*
	Stop Playing this Context.  Keep going if an error occurs, since there's
	nothing we can do about it.
		*/
		if ((tempStatus = MetaIndexClosePlay(playConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		if ((tempStatus = MetaVarClosePlay(playConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}

		/*
		Acquire the Master Context semaphore
		*/
		if ((tempStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		{
			if ((tempStatus = MetaMitClosePlay(playConHandle)) != META_SUCCESS)
			{
				status = tempStatus;
			}
		}
		if ((tempStatus = MetaClosePlayBuffer(playConHandle, META_DESC_FILE)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		/*
		Releasing the Master Context semaphore.
		*/
		if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}

		if ((tempStatus = MetaFilesPlayClose(playConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
	}

	/*
	Acquire the Master Context semaphore
	*/
	if ((tempStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Detaching this playback from the master context.
	*/
	if ((tempStatus = MetaUtlRecordPlayDetach(masterConHandle, META_PLAY_MODE)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	if ((tempStatus = MetaReportPlayStopped(playConHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"MetaManStopPlay: failed to report Play Stopped. Context %lu!",
			masterConHandle);

		status = tempStatus;
	}

	if ((tempStatus = MetaUtlDeallocPlayContextHandle(playConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	if ((playConInfo.playType == META_PLAYBACK_SERVER) ||
		(playConInfo.playType == META_PLAYBACK_STANDALONE))
	{
	/*
	Deallocating the master context in meta_fil if it is not needed
		*/
		if ((tempStatus = MetaFilesMasterClose(masterConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
	}

	/*
	Releasing the Master Context semaphore.
	*/
	if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	If no one else is using this Context, deallocate the Master Context.
	If the mode is only play and the playbackCounter is 1 then it must be
	the current Play Context.
	*/
	if (   masterConInfo.contextModes == META_PLAY_MODE
		&& masterConInfo.playbackCounter == 1)
	{
		if ((tempStatus = MetaUtlDeallocMasterContextHandle(masterConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
	}

	return(status);
}


#if (!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaManStopConversion	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus)
{
	META_DEBUG_DEFINE_FUNC("MetaManStopConversion");

	META_STATUS				status;
	META_STATUS				tempStatus;
	MASTER_CONTEXT_INFO     masterConInfo;

	/*
	Get Master Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if (!(masterConInfo.contextModes & META_RECORD_MODE))
	{
		META_PRINT_FATAL_1( "MetaManStopConversion: Not recording Context %u!",
			masterConHandle);
		status = META_FAIL_INVALID_CONTEXT;
	}

#if 1
	/*
	For debug purposes, print all of the Context information.
	*/
	MetaManRecordContextStat(masterConHandle, 1);
#endif

	/*
	Stop Converting this Context.  Keep going if an error occurs, since there's
	nothing we can do about it.
	*/
	if ((tempStatus = MetaIndexCloseRecord(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaVarCloseConversion(masterConHandle, conversionStatus)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	/*
	Acquire the Master Context semaphore
	*/
	if ((tempStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, META_DESC_FILE)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	/*
	Releasing the Master Context semaphore.
	*/
	if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Ensuring that the files of the Play Context of the Master Context are closed
	*/
	if ((tempStatus = MetaFilesPlayClose(masterConInfo.playConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Ensuring that the files of the Master Context are closed
	*/
	if ((tempStatus = MetaFilesRecordClose(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Acquire the Master Context semaphore
	*/
	if ((tempStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Unsetting the modes of the master context so that it is not used for
	recording. In addtion removing the Play Context of the master context
	(minimal play buffer)
	*/
	if ((tempStatus = MetaUtlRecordPlayDetach(masterConHandle, META_RECORD_MODE|META_PLAY_MODE)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Deallocating the Play Context of the Master Context.
	*/
	if ((tempStatus = MetaUtlDeallocPlayContextHandle(masterConInfo.playConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Deallocating the master context in meta_fil if it is not needed
	*/
	if ((tempStatus = MetaFilesMasterClose(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	Releasing the Master Context semaphore.
	*/
	if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	If no one else is using this Context deallocate the Context.
	If the playbackCounter is 1 then it must be the Play Context of the
	Master Context since the mode is recording.
	*/
	if (masterConInfo.playbackCounter == 1)
	{
		if ((tempStatus = MetaUtlDeallocMasterContextHandle(masterConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
	}

	return(status);
}
#endif

/*===========================================================================*/
META_STATUS MetaManDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaManDeleteFiles");

	META_STATUS    bufStatus;
	META_STATUS    varStatus;
	META_STATUS    indexStatus;
	META_STATUS    mitStatus;
	META_STATUS	   status;

	status = META_SUCCESS;

	bufStatus = MetaBufDeleteBufferByDir(directoryHandle,
		META_DESC_FILE);
	if(bufStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
			"Error in MetaManDeleteFiles(dir=%s): "
			"MetaBufDeleteBufferByDir(META_DESC_FILE) returned "
			"status=%d",
			(char*)directoryHandle,
			bufStatus);

		status = bufStatus;
	}

	varStatus = MetaVarDeleteFiles(directoryHandle);
	if(varStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
			"Error in MetaManDeleteFiles(dir=%s): "
			"MetaVarDeleteFiles returned status=%d",
			(char*)directoryHandle,
			varStatus);

		status = varStatus;
	}

	indexStatus = MetaIndexDeleteFiles(directoryHandle);
	if(indexStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
			"Error in MetaManDeleteFiles(dir=%s): "
			"MetaIndexDeleteFile returned status=%d",
			(char*)directoryHandle,
			indexStatus);

		status = indexStatus;
	}

	/*
		we assume that it is a new record (with mit).
		otherwise warning message will be printed in MetaBufDeleteBufferByDir.
	*/
	mitStatus = MetaMitDeleteFiles(directoryHandle);
	if(mitStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
			"Error in MetaManDeleteFiles(dir=%s): "
			"MetaMitDeleteFile returned status=%d",
			(char*)directoryHandle,
			mitStatus);

		status = mitStatus;
	}

	return(status);
}
/*===========================================================================*/
META_STATUS MetaManAllocateGcResources(META_CONTEXT    masterConHandle)
{
	META_STATUS	metaStatus;


	metaStatus = MetaVarAllocateGcResources(masterConHandle);

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaManFreeGcResources(META_CONTEXT    masterConHandle)
{
	META_STATUS	metaStatus;

	metaStatus = MetaVarFreeGcResources(masterConHandle);

	return(metaStatus);
}




/*===========================================================================*/
META_STATUS MetaManRefreshMblock	(META_CONTEXT		masterConHandle,
									 META_ASSIGNMENT	assignWinWid,
									 XULONG				valueWinWid,
									 XULONG			  	indexWinWid)
{
	META_DEBUG_DEFINE_FUNC("MetaManRefreshMblock");

    META_STATUS         status;
	META_STATUS         tmpStatus;
	MAN_MASTER_CONTEXT	*pMasterDesc;

    status = META_SUCCESS;
    tmpStatus = META_SUCCESS;


	/*
		set the backupDescCounter to 2 in order to support PFR during late assignment
		it is set to 2 in order to delay the descriptor file backup up to 2 flush period
		in order to be able to recover from PFR in late assignment
	*/
	if ((tmpStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2(
			"MetaManGc: MetaUtlAcquireContextSem failed con=0x%lx, returned status=%d",
			masterConHandle,
			tmpStatus);
	}

	status = getMasterContext(masterConHandle, &pMasterDesc);
	if (META_SUCCESS == status)
	{
		pMasterDesc->backupDescCounter = BLOCK_FLUSH_TICK_PERIOD_NUM;
	}
	if (META_SUCCESS == tmpStatus)
	{
		tmpStatus = MetaUtlReleaseContextSem(masterConHandle);
	}

	/* In case we cannot refresh one of the modules (var or ind), continue to
       refresh the other module, since the modules are not in sync anyway. */
    status = MetaVarRefreshMblock(masterConHandle, assignWinWid, valueWinWid);

	if (status != META_SUCCESS)
    {
		META_PRINT_ERROR_1( "MetaManMblockRefresh failed to refresh meta var, status=%d",
	     	status);
    }

    tmpStatus = MetaIndexRefreshMblock(masterConHandle, indexWinWid);
    if (tmpStatus != META_SUCCESS)
    {
		META_PRINT_ERROR_1( "MetaManMblockRefresh failed to refresh meta ind, status=%d",
			     tmpStatus);
		/* return the last error status */
		status = tmpStatus;
    }

    return status;
}

/*===========================================================================*/
META_STATUS MetaManUpdateLastEntryToLastMblock(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaManUpdateLastEntryToLastMblock");

	META_STATUS         tmpStatus;
	META_STATUS         status;

	tmpStatus = MetaIndexUpdateLastEntryToLastMblock(masterConHandle);

	status = MetaVarUpdateLastEntryToLastMblock(masterConHandle);

	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_1( "MetaManUpdateLastEntryToLastMblock: "
			"MetaVarUpdateLastEntryToLastMblock failed, masterConHandle: 0x%lx",
			masterConHandle);
	}

	if (tmpStatus != META_SUCCESS)
	{
		META_PRINT_WARN_1( "MetaManUpdateLastEntryToLastMblock: "
			"MetaIndexUpdateLastEntryToLastMblock failed, masterConHandle: 0x%lx",
			masterConHandle);

		status = tmpStatus;
	}



	return status;
}

/*===========================================================================*/
META_STATUS MetaManSetMblockPropertiesForAppend	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaManSetMblockPropertiesForAppend");

	META_STATUS         tmpStatus;
	META_STATUS         status;

	META_PRINT_DEBUG_1(
				"MetaManSetMblockPropertiesForAppend con=0x%lx",
				masterConHandle);

	tmpStatus = MetaIndexSetMblockPropertiesForAppend(masterConHandle);

	status = MetaVarSetMblockPropertiesForAppend(masterConHandle);

	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_1( "MetaManSetMblockPropertiesForAppend: "
			"MetaVarSetMblockPropertiesForAppend failed, masterConHandle: 0x%lx",
			masterConHandle);
	}

	if (tmpStatus != META_SUCCESS)
	{
		META_PRINT_WARN_1( "MetaManSetMblockPropertiesForAppend: "
			"MetaIndexSetMblockPropertiesForAppend failed, masterConHandle: 0x%lx",
			masterConHandle);

		status = tmpStatus;
	}


	return status;
}

/******************** LOCAL FUNCTIONS *****************************************/
/******************************************************************************
*
* getMasterContext -- get pointer to a Master Context
*
* This function returns a pointer to a Master Context Descriptor, after checking that
* the Context Handle is valid.
*
* INPUTS
*		masterConHandle		Master Context number
*
* OUTPUTS
*		returns				META_SUCCESS if successful,
*							failure status if an error occurred
*		ppMasterContext				-> Context Descriptor if successful
*
******************************************************************************/
static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 MAN_MASTER_CONTEXT		  **ppMasterContext)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;

	/*
	Get the Context's Offset, returning failure if the Handle is not in the
	array.
	*/
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		*ppMasterContext = NULL;
		return(metaStatus);
	}

	*ppMasterContext = &ManContextMasterDesc[contextOff];
	return(META_SUCCESS);
}

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
*
* initContextRecord -- init a new Context for Recording
*
* This function initializes a new Context for Recording.
*
*** This function acquires and releases the Master context semaphore
*
* INPUTS
*		directoryHandle			handle passed to file open function
*
*		actionType				action type for this recording
*
*		memoryConnectionType	connection type for meta_mem
*
* OUTPUTS
*		returns				META_SUCCESS if successful,
*							failure status if an error occurred
*		pMasterConHandle			Context Handle, if META_SUCCESS
*		ContextModes			META_RECORD_MODE for Context, if META_SUCCESS
*
******************************************************************************/
static META_STATUS initContextRecord	(META_FILE_DIR					directoryHandle,
										 META_ACTION_TYPE				actionType,
										 META_MEMORY_CONNECTION_TYPE	masterMemConnType,
										 META_CONTEXT					*pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("initContextRecord");

	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_FORMAT		metaFileFormat;
	META_MEMORY_CONNECTION_TYPE	playMemConnType;

	/*
	First initialize the Context Handle to be returned.
	*/
	*pMasterConHandle = META_NULL_HANDLE;

	/*
	Make sure that the files aren't already being written to or read from.
	*/

	if (META_ARE_FILES_USED_IN_REC(actionType))
	{
		status = MetaFilesGetMasterContext(directoryHandle, NULL);
		if (status == META_SUCCESS)
		{
			META_PRINT_FATAL_0( "meta_man initContextRecord: Directory already in use!");
			return(META_FAIL_FILE_ALREADY_OPEN);
		}
	}

	/*
	Get a Context Handle and Context Status.
	*/
	if ((status = MetaUtlAllocMasterContextHandle(masterMemConnType, &masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Acquire the semaphore, returning failure on error.
	*/
	if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		MetaUtlDeallocMasterContextHandle(masterConHandle);
		return(status);
	}

	switch (masterMemConnType)
	{
		case META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD:
			playMemConnType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD;
			break;
		case META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC:
			playMemConnType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC;
			break;
		case META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT:
			playMemConnType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT;
			break;
		case META_MEMORY_CONNECTION_TYPE_MASTER_OF_GENERAL:
			playMemConnType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL;
			break;
		case META_MEMORY_CONNECTION_TYPE_MASTER_OF_PLAYBACK:
			playMemConnType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK;
			break;
		case META_MEMORY_CONNECTION_TYPE_MASTER_OF_CLEAR_PLAYBACK:
			playMemConnType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK;
			break;
		case META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED:
			playMemConnType = META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED;
			break;
		default:
			META_PRINT_ERROR_3 ("%s [%d] is not expected for master context. dir handle = %s",
				MetaMemConnectionTypeToString(masterMemConnType),
				masterMemConnType,
				(char*)directoryHandle);
			return META_FAILURE;
	}

	/*
	A Play Context is always allocated for minimal play buffer during record.
	*/
	if ((status = MetaUtlAllocPlayContextHandle(masterConHandle,
		META_PLAYBACK_STANDALONE,
		actionType,
		playMemConnType,
		&playConHandle)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaUtlDeallocMasterContextHandle(masterConHandle);
		return(status);
	}

	/*
	Set the directory for the Recording, and indicate that it's now being
	recorded.
	*/
	if (META_ARE_FILES_USED_IN_REC(actionType))
	{
		if ((status = MetaFilesCreateNew(masterConHandle, directoryHandle)) != META_SUCCESS)
		{
			MetaUtlDeallocPlayContextHandle(playConHandle);
			MetaUtlReleaseContextSem(masterConHandle);
			MetaUtlDeallocMasterContextHandle(masterConHandle);
			return(status);
		}

		if ((status = MetaFilesPlayOpenOld(playConHandle)) != META_SUCCESS)
		{
			MetaUtlDeallocPlayContextHandle(playConHandle);
			MetaUtlReleaseContextSem(masterConHandle);
			MetaUtlDeallocMasterContextHandle(masterConHandle);
			return(status);
		}
	}

	/*
	Setting the modes of the master context to META_RECORD_MODE.
	No need to acquire the Master Context semaphore since no playback is
	already running or will be started during the start of the record
	*/
#ifdef META_BUILD_MULTIPLE
	metaFileFormat = META_FILE_FORMAT_MULTIPLE;
#else
	metaFileFormat = META_FILE_FORMAT_OLD;
#endif

	if ((status = MetaUtlRecordPlayAttach(
		masterConHandle,
		META_RECORD_MODE|META_PLAY_MODE,
		playConHandle,
		actionType,
		metaFileFormat)) != META_SUCCESS)
	{
		MetaUtlDeallocPlayContextHandle(playConHandle);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaUtlDeallocMasterContextHandle(masterConHandle);
		return(status);
	}

	if ((status = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		MetaUtlDeallocPlayContextHandle(playConHandle);
		MetaUtlDeallocMasterContextHandle(masterConHandle);
	}
	else
	{
		/*	Return the Context to the caller.	*/
		*pMasterConHandle = masterConHandle;
	}

	return(status);
}
#endif

/******************************************************************************
*
* getContextAppendPlay -- get a Context for Append or Play
*
* This function sets up a new or existing Context for Append or Playback.
*
*** This function acquires and releases the Master context semaphore
*
* INPUTS
*		pConnectionHandle		NULL if it is NOT a real playback
*		directoryHandle			handle passed to file open function
*		contextMode				META_RECORD_MODE or META_PLAY_MODE
*		actionType				actionType for this context
*		playType				if META_PLAY_MODE, what is the type of the playback
*
* OUTPUTS
*		returns				META_SUCCESS if successful,
*							failure status if an error occurred
*		pMasterConHandle	Master Context Handle, if META_SUCCESS
*		pPlayConHandle		Play Context Handle, if META_SUCCESS
*
******************************************************************************/
static META_STATUS getContextAppendPlay	(XCONNECTION		   *pConnectionHandle,
										 META_FILE_DIR			directoryHandle,
										 META_CONTEXT_MODES		requestedContextMode,
										 META_ACTION_TYPE		actionType,
										 META_PLAYBACK_TYPE		playType,
										 META_CONTEXT		   *pMasterConHandle,
										 META_CONTEXT		   *pPlayConHandle)
{
	META_DEBUG_DEFINE_FUNC("getContextAppendPlay");

	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_CONTEXT_MODES	    currentContextModes;
	META_FILE_FORMAT		metaFileFormat;
	XBOOL					bIsMultipleFileFormat;
	MASTER_CONTEXT_INFO     masterConInfo;
	META_MEMORY_CONNECTION_TYPE masterMemConnType;
	META_MEMORY_CONNECTION_TYPE playMemConnectionType;

	/*
	First initialize the Context Handle to be returned.
	*/
	*pMasterConHandle	= META_NULL_HANDLE;
	*pPlayConHandle		= META_NULL_HANDLE;

	META_PRINT_DEBUG_2( "meta_man getContextAppendPlay: directoryHandle=%s playType=%d",
		(char *) directoryHandle,
		playType);

	/*
	A Play Context is always allocated either for playback or for minimal
	play buffer for append.
	*/

	switch (actionType)
	{
		case META_ACTION_TYPE_RECORD:
			masterMemConnType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD;
			playMemConnectionType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD;
			break;
		case META_ACTION_TYPE_PDL:
			masterMemConnType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT;
			playMemConnectionType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT;
			break;
		case META_ACTION_TYPE_GC:
			masterMemConnType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC;
			playMemConnectionType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC;
			break;
		case META_ACTION_TYPE_BDL:
		case META_ACTION_TYPE_LIVE_TO_HTTP:
			masterMemConnType = META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED;
			playMemConnectionType = META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED;
			break;
		case META_ACTION_TYPE_GENERAL:
			masterMemConnType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_GENERAL;
			playMemConnectionType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL;
			break;
		case META_ACTION_TYPE_PLAYBACK:
				masterMemConnType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_PLAYBACK;
				playMemConnectionType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK;
			break;
		case META_ACTION_TYPE_CLEAR_PLAYBACK:
				masterMemConnType = META_MEMORY_CONNECTION_TYPE_MASTER_OF_CLEAR_PLAYBACK;
				playMemConnectionType = META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK;
			break;
		default:
			masterMemConnType = META_MEMORY_CONNECTION_TYPE_INVALID;
			playMemConnectionType = META_MEMORY_CONNECTION_TYPE_INVALID;
			status = META_FAILURE;

			META_PRINT_ERROR_2 ("There is no memoryConnectionType for this actionType [%d], dir=%s",
				actionType,
				(char*)directoryHandle);

			return status;
	}

	/*
		If the files are not being written to or read start a new Master Context.
	*/
	if ((status = MetaFilesGetMasterContext(directoryHandle, &masterConHandle)) != META_SUCCESS)
	{
		if ((status = MetaUtlAllocMasterContextHandle(masterMemConnType, &masterConHandle)) != META_SUCCESS)
		{
			return(status);
		}

		/*
		Acquire the semaphore, returning failure on error.
		*/
		if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
		{
			MetaUtlDeallocMasterContextHandle(masterConHandle);
			return(status);
		}

		if ((status = getMasterContextModes(masterConHandle, &currentContextModes)) != META_SUCCESS)
		{
			MetaUtlReleaseContextSem(masterConHandle);
			MetaUtlDeallocMasterContextHandle(masterConHandle);
			return(status);
		}

		if ((playType == META_PLAYBACK_SERVER) ||
			(playType == META_PLAYBACK_STANDALONE))
		{
			if ((status = MetaFilesMasterOpenOld(masterConHandle, directoryHandle)) != META_SUCCESS)
			{
				MetaUtlReleaseContextSem(masterConHandle);
				MetaUtlDeallocMasterContextHandle(masterConHandle);
				return(status);
			}
		}

		status = MetaFilIsMultipleFileFormat(masterConHandle,&bIsMultipleFileFormat);
		if( status != META_SUCCESS)
		{
			MetaUtlReleaseContextSem(masterConHandle);
			MetaUtlDeallocMasterContextHandle(masterConHandle);
			return(status);
		}

		if(bIsMultipleFileFormat == XTRUE)
		{
			metaFileFormat = META_FILE_FORMAT_MULTIPLE;
		}
		else
		{
			metaFileFormat = META_FILE_FORMAT_OLD;
		}
	}
	else
	{
		META_PRINT_DEBUG_3( "meta_man getContextAppendPlay: join existing masterCon:=%lu directoryHandle=%s playType=%d",
			masterConHandle,
			(char *) directoryHandle,
			playType);
			/*
			Acquire the semaphore, returning failure on error.
		 */

		if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
		{
			return(status);
		}

		if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
		{
			MetaUtlReleaseContextSem(masterConHandle);
			META_PRINT_FATAL_0( "flushRecord: Failed to get master context.");
			return(status);
		}

		currentContextModes  = masterConInfo.contextModes;
		metaFileFormat = masterConInfo.fileFormat;

	}

	/*
	Return failure if it's already active in record mode and META_RECORD_MODE
	was requested.
	*/
	if (   requestedContextMode == META_RECORD_MODE
		&& currentContextModes & META_RECORD_MODE)
	{
 		META_PRINT_FATAL_2( "Context 0x%lx already active for recording! requestedContextMode = %u",
			masterConHandle,
			requestedContextMode);
		MetaUtlReleaseContextSem(masterConHandle);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	if ((status = MetaUtlAllocPlayContextHandle(masterConHandle,
		playType,
		actionType,
		playMemConnectionType,
		&playConHandle)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		return(status);
	}


	if ((playType == META_PLAYBACK_SERVER) ||
		(playType == META_PLAYBACK_STANDALONE))
	{
		if ((status = MetaFilesPlayOpenOld(playConHandle)) != META_SUCCESS)
		{
			MetaUtlReleaseContextSem(masterConHandle);
			return(status);
		}
	}

	/*
	Indicate that it's now active in that requested mode. Even if
	META_RECORD_MODE was specified because of the minimal play buffer the
	mode is META_PLAY_MODE as well.
	Only in case of META_RECORD_MODE, playConHandle is the context of the
	minimal play buffer, otherwise there is no meaning to the parameter.
	*/

	if((status = MetaUtlRecordPlayAttach(
		masterConHandle,
		requestedContextMode |META_PLAY_MODE,
		playConHandle,
		actionType,
		metaFileFormat)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		return(status);
	}

	*pMasterConHandle	= masterConHandle;
	*pPlayConHandle		= playConHandle;

	status = MetaUtlReleaseContextSem(masterConHandle);
	return(status);
}



/******************************************************************************
*
* getMasterContextModes -- get pointer to a Master Context Modes
*
* This function returns a pointer to a Master Context Modes, after checking that
* the Master Context Handle is valid.
*
*** This function assumes that it is called with the Master context semaphore
*** already acquired.
*
* INPUTS
*		masterConHandle		Context number
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*						failure status if an error occurred
*		ppContextModes		-> Context Modes if successful
*
******************************************************************************/
static META_STATUS getMasterContextModes	(META_CONTEXT			masterConHandle,
											 META_CONTEXT_MODES	    *pContextModes)
{
	META_STATUS				status;
	MASTER_CONTEXT_INFO		masterConInfo;

	/*
	Get the Master Context Info, returning failure if the Handle is not in the
	array.
	*/
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	*pContextModes = masterConInfo.contextModes;
	return(META_SUCCESS);
}
#ifndef META_NON_DEBUG
/******************************************************************************
*
* getDescOffset -- get the offset in the descriptor file
*
* This function will calculate the offset of the different sections (ind, var)
* in the descriptor file.
*
* In case of legcy files there is no mit section in the descriptor file this function
* recalculate the offset by subtracting the mit section length from the given offset
* ( returnVar = varOffset - RecVarDescOffset)
*
* In case of recordings with Multiple Format the funcation will return the
* value without change.
*
* INPUTS
*		META_FILE_FORMAT	 fileFormat,
*		XI64				*varOffset
*
* OUTPUTS
*		XI64			returnVar,
*
******************************************************************************/
static XI64 getDescOffset (META_FILE_FORMAT fileFormat,
								  XI64 *varOffset)
{

	XI64 returnVar;

	returnVar =*varOffset;

	if(fileFormat != META_FILE_FORMAT_MULTIPLE)
	{
		XI64Sub(&returnVar,varOffset,&RecVarDescOffset);
	}
	return returnVar;
}
#endif

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaManRecordContextStat	(META_CONTEXT			masterConHandle,
										 int					fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaManRecordContextStat");

	META_STATUS					finalStatus;
	META_STATUS					tempStatus;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);

	META_PRINT_DEBUG_1( "%s", helloString);

	finalStatus = META_SUCCESS;

	META_PRINT_DEBUG_2( "MetaManRecordContextStat: Var/Index Desc offsets %s / %s",
		MetaUtlXi64ToHex(RecVarDescOffset, hex64Buffer),
		MetaUtlXi64ToHex(RecIndexDescOffset, hex64Buffer2));
	META_PRINT_DEBUG_2( "                    Var Flush offset %s, Desc Buffer 0x%04lx",
		MetaUtlXi64ToHex(RecVarFlushOffset, hex64Buffer),
		DescBufferWidth);

	if ((tempStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		META_PRINT_DEBUG_0( "MetaUtlGetMasterContextInfo failed");
		finalStatus = tempStatus;
	}

	/* if broadcast download - no print is needed here */
	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		if ((tempStatus = MetaIndexRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaIndexRecordContextStat(%lu,%d) returned status %d.",
				masterConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaVarRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaVarRecordContextStat(%lu,%d) returned status %d.",
				masterConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaBufRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaBufRecordContextStat(%lu,%d) returned status %d.",
				masterConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}

		if (   (tempStatus == META_SUCCESS)
			&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		   )
		{
			if ((tempStatus = MetaMitRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
			{
				META_PRINT_DEBUG_3( "MetaBufRecordContextStat(%lu,%d) returned status %d.",
					masterConHandle,
					fullStat,
					tempStatus);
				finalStatus = tempStatus;
			}
		}

		MetaUtlStat(fullStat);

		if ((tempStatus = MetaFilRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaFilRecordContextStat(%lu,%d) returned status %d.",
				masterConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}
	}

	return(finalStatus);
}
#endif
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaManPlayContextStat	(META_CONTEXT			playConHandle,
									 int					fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaManPlayContextStat");

	META_STATUS					finalStatus;
	META_STATUS					tempStatus;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_PLAYBACK_TYPE			playType;
	MASTER_CONTEXT_INFO			masterConInfo;
	PLAY_CONTEXT_INFO			playConInfo;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);


	META_PRINT_DEBUG_1( "%s", helloString);

	finalStatus = META_SUCCESS;

	if ((tempStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "MetaManContextStat(%lu,%d) MetaUtlGetPlayContextInfo returned status %d.",
			playConHandle,
			fullStat,
			tempStatus);
		playType = META_PLAYBACK_INVALID;
		finalStatus = tempStatus;
	}

	if(finalStatus == META_SUCCESS)
	{
		if ((tempStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_0( "MetaUtlGetMasterContextInfo failed");
			finalStatus = tempStatus;
		}
	}

	if (0){ /* to silence the wornings */
		getDescOffset(0,0);
	}
	META_PRINT_DEBUG_2( "MetaManPlayContextStat: Var/Index Desc offsets %s / %s",
		MetaUtlXi64ToHex(getDescOffset(masterConInfo.fileFormat,&RecVarDescOffset), hex64Buffer),
		MetaUtlXi64ToHex(getDescOffset(masterConInfo.fileFormat,&RecIndexDescOffset), hex64Buffer2));
	META_PRINT_DEBUG_2( "                    Var Flush offset %s, Desc Buffer 0x%04lx",
		MetaUtlXi64ToHex(getDescOffset(masterConInfo.fileFormat,&RecVarFlushOffset),hex64Buffer),
		DescBufferWidth);


	if ((tempStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "MetaManContextStat(%lu,%d) MetaUtlGetPlaybackType returned status %d.",
			playConHandle,
			fullStat,
			tempStatus);
		playType = META_PLAYBACK_INVALID;
		finalStatus = tempStatus;
	}


	if (   (finalStatus == META_SUCCESS)
		&& (   (playType == META_PLAYBACK_SERVER)
		    || (playType == META_PLAYBACK_STANDALONE)
		   )
	   )
	{
		if(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		{
			if ((tempStatus = MetaMitPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
			{
				META_PRINT_DEBUG_3( "MetaMitPlayContextStat(%lu,%d) returned status %d.",
					playConHandle,
					fullStat,
					tempStatus);
				finalStatus = tempStatus;
			}
		}
		if ((tempStatus = MetaIndexPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaIndexPlayContextStat(%lu,%d) returned status %d.",
				playConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaVarPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaVarPlayContextStat(%lu,%d) returned status %d.",
				playConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaBufPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaBufPlayContextStat(%lu,%d) returned status %d.",
				playConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaFilPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_3( "MetaFilPlayContextStat(%lu,%d) returned status %d.",
				playConHandle,
				fullStat,
				tempStatus);
			finalStatus = tempStatus;
		}
	}

	MetaUtlStat(fullStat);

	return(finalStatus);
}
#endif


