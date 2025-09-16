/******************************************************************************
 *
 * meta_buf.c -- Meta  Manager Buffer Services source file
 *
 * This file contains functions that manipulate Meta Manager buffers.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 22-06-04 12:45 $
 *					 $Revision: 53 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_buf.c"
static const char *helloString		= FILE_NAME;
#endif


#include <string.h>
#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mem.h"
#include "meta_fil.h"
#include "meta_buf.h"
#include "meta_mit.h"
#include "meta_params.h"
#include "xdebug.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_BUF_FILE_ID, "META_BUF");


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

/*
  Define a type for the resources that can be allocated during record. Type is a bit mask.
 */
enum
{
	REC_RESOURCES_STATUS_UNDEFINED			= 0,
	REC_RESOURCES_STATUS_FILE_OPENED		= 0x1,
	REC_RESOURCES_STATUS_BUFFER_ALLOCATED	= 0x2
};
typedef unsigned int REC_RESOURCES_STATUS;

/*
  All the resources of the recording were allocated
 */
#define REC_RESOURCES_STATUS_OK  (REC_RESOURCES_STATUS_FILE_OPENED | REC_RESOURCES_STATUS_BUFFER_ALLOCATED)

/*
  Define a type for the resources that can be allocated during playback. Type is a bit mask.
 */
enum
{
	PLAY_RESOURCES_STATUS_UNDEFINED			= 0,
	PLAY_RESOURCES_STATUS_FILE_OPENED		= 0x1,
	PLAY_RESOURCES_STATUS_BUFFER_ALLOCATED	= 0x2
};

typedef unsigned int PLAY_RESOURCES_STATUS;

/*
  All the resources of the playback were allocated
 */
#define PLAY_RESOURCES_STATUS_OK  (PLAY_RESOURCES_STATUS_FILE_OPENED | PLAY_RESOURCES_STATUS_BUFFER_ALLOCATED)

typedef struct _BUFFER_DESC
{
	char				   *pBuffer;
	META_BUFFER_OFF			totalWidth;			/* total bytes in buffer */
	META_FILE_OFF			startOffset;		/* file offset of window start */
	META_FILE_OFF			endOffset;			/* file offset of window end */
} BUFFER_DESC;

/*
 NOTE: the fields currentFile and previousFile are of type unsigned int and not META_CONTEXT_FILE.
 The reason is that the enum _META_CONTEXT_FILE, defined in meta_utl.h is limited to the buffers
 and not always suitable to the files.
 So variables and fields that describes files and not buffers - are of type unsigned int.
 */
typedef struct _FILE_MASTER_DESC
{
	META_CONTEXT			masterConHandle;
	META_CONTEXT_FILE		contextBuffer;
	BUFFER_DESC				recordBuffer;
	unsigned int			currentFile;		/* number of most recent file */
	unsigned int			previousFile;		/* file before currentFile, if any */
	unsigned int			auxFile;			/* auxiliary file, if any */
	META_FILE_OFF			baseOffset;			/* base offset of previous file */
	META_FILE_OFF			currentBase;		/* base offset of currentFile */
	META_FILE_OFF			auxBase;			/* base offset of auxiliary file */
	META_FILE_OFF			auxEnd;				/* end offset of auxiliary file */
	META_FILE_OFF			nextWriteStart;		/* first unwritten data */
	REC_RESOURCES_STATUS	recResources;		/* the allocated resources for the recording */
} FILE_MASTER_DESC;

typedef struct _FILE_PLAY_DESC
{
	META_CONTEXT			playConHandle;
	META_CONTEXT_FILE		contextBuffer;
	BUFFER_DESC				playbackBuffer;
	unsigned int			currentFile;		/* number of current file */
	unsigned int			previousFile;		/* file before currentFile, if any */
	unsigned int			auxFile;			/* auxiliary file, if any */
	META_FILE_OFF			baseOffset;			/* base offset of previous file */
	META_FILE_OFF			currentBase;		/* base offset of currentFile */
	META_FILE_OFF			auxBase;			/* base offset of auxiliary file */
	META_BUFFER_OFF			playSegmentWidth;	/* bytes in Playback segment */
#ifdef META_AD_SMART
	META_FN_BUF_WINDOW_CHANGED	fnBufWindowChanged;	/* callback to notify of buffer window change */
#endif
	PLAY_RESOURCES_STATUS	playResources;		/* the allocated resources for the playback */
} FILE_PLAY_DESC;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS createOpenNewFile (META_CONTEXT				masterConHandle,
									  MASTER_CONTEXT_INFO		masterConInfo,
									  META_CONTEXT_FILE			contextBuffer,
									  META_FILE_OFF				baseOffset,
									  FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS openOldFiles	(META_CONTEXT				masterConHandle,
								 META_CONTEXT	     		playConHandle,
								 META_CONTEXT_FILE			contextBuffer,
								 META_CONTEXT_MODES			openMode,
								 FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS openAppendOldFilesNewFormat (
								 META_CONTEXT				masterConHandle,
								 META_CONTEXT_FILE			contextBuffer,
								 FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS openPlayOldFilesNewFormat (
								 META_CONTEXT	     		playConHandle,
								 META_CONTEXT				masterConHandle,
								 META_CONTEXT_FILE			contextBuffer,
								 FILE_PLAY_DESC			   *pFilePlayDesc,
								 FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS truncateWriteFiles	(FILE_MASTER_DESC		   *pFileMasterDesc,
										 META_FILE_OFF				truncateOffset);

static META_STATUS createNewCurrentFile	(META_CONTEXT				masterConHandle,
										 META_CONTEXT_FILE			contextBuffer,
										 FILE_MASTER_DESC		   *pFileMasterDesc);

#ifdef META_BUILD_LEGACY
static META_STATUS divideRecordFile	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 unsigned int			contextFile,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			oldSourceBase,
									 META_FILE_OFF			divideOffset,
									 META_FILE_OFF		   *pNewSourceBase);
#endif
static META_STATUS writeFileHeader	(META_CONTEXT		masterConHandle,
									 META_CONTEXT_FILE	contextBuffer,
									 unsigned int		contextFile,
									 META_FILE_OFF		baseOffset);

static META_STATUS readFileHeader	(META_CONTEXT				playConHandle,
									 META_CONTEXT_FILE			contextBuffer,
									 unsigned int				contextFile,
									 META_FILE_OFF			   *pBaseOffset);

static META_STATUS copyRecordPlayBuffer	(META_FILE_OFF		windowEnd,
										 META_FILE_OFF		actualReadEnd,
										 FILE_MASTER_DESC  *pFileMasterDesc,
										 FILE_PLAY_DESC    *pFilePlayDesc);

static META_STATUS updatePlayFiles(FILE_PLAY_DESC	   *pFilePlayDesc,
								   META_FILE_OFF		windowStart,
								   META_FILE_OFF		windowEnd);

static META_STATUS updatePlayFilesAsNeeded(
							FILE_PLAY_DESC	   *pFilePlayDesc,
							unsigned int		newCurrentFileNum,
							META_FILE_OFF		newCurrentFileStartOffset,
							META_FILE_OFF		newCurrentFileEndOffset,
							unsigned int		newPrevFileNum,
							META_FILE_OFF		newPrevFileStartOffset);

static META_STATUS readFilePlay	(FILE_PLAY_DESC			   *pFilePlayDesc,
								 FILE_MASTER_DESC		   *pFileMasterDesc,
								 META_FILE_OFF				startOff,
								 META_FILE_OFF				requestedEndOff,
								 META_FILE_OFF			   *pActualEndOff);

static META_STATUS freeRecordSpace	(FILE_MASTER_DESC		   *pFileMasterDesc,
									 META_BUFFER_OFF			dataLength,
                                     META_BUFFER_OFF           *pFreedLength,
                                     XBOOL                     *pIsFlushed);

static META_STATUS flushRecordBuffer (FILE_MASTER_DESC	   *pFileMasterDesc,
									  XBOOL				   *pBufferFlushed);

static META_STATUS writeBufferFile	(META_CONTEXT				masterConHandle,
									 META_CONTEXT_FILE			contextBuffer,
									 unsigned int				contextFile,
									 XBOOL						bIsAux,
									 const void				   *pData,
									 META_BUFFER_OFF			dataLength,
									 META_FILE_OFF				fileStart,
									 META_FILE_OFF				fileOffset,
									 META_FILE_OFF				maxOffset,
									 META_BUFFER_OFF		   *pLengthWritten);

static META_STATUS writeDataToAuxFile (FILE_MASTER_DESC	   *pFileMasterDesc,
									   const char		   *pData,
									   META_BUFFER_OFF		dataLength,
									   META_FILE_OFF		fileOffset,
									   META_BUFFER_OFF	   *pLengthWritten);

static META_STATUS readContextFile	(
								     META_CONTEXT				playConHandle,
									 FILE_PLAY_DESC			   *pFilePlayDesc,
									 FILE_MASTER_DESC		   *pFileMasterDesc,
									 void					   *pData,
									 META_FILE_OFF				fileOffset,
									 META_FILE_RW_LENGTH		requestedLength,
									 META_FILE_RW_LENGTH	   *pActualLength);

static META_STATUS readNewContextFile	(
								 FILE_PLAY_DESC			   *pFilePlayDesc,
								 FILE_MASTER_DESC		   *pFileMasterDesc,
								 char					   *pData,
								 META_FILE_OFF				fileOffset,
								 META_FILE_RW_LENGTH		requestedLength,
								 META_FILE_RW_LENGTH	   *pActualLength);

static META_STATUS readDataFromAuxFile	(
								FILE_PLAY_DESC			   *pFilePlayDesc,
								FILE_MASTER_DESC		   *pFileMasterDesc,
								char					   *pData,
								META_FILE_OFF				fileOffset,
								META_FILE_RW_LENGTH			requestedLength,
								META_FILE_RW_LENGTH		   *pActualLength);

static META_STATUS readAuxFile	(
								FILE_PLAY_DESC			   *pFilePlayDesc,
								FILE_MASTER_DESC		   *pFileMasterDesc,
								void					   *pData,
								META_FILE_OFF				fileOffset,
								META_FILE_RW_LENGTH			requestedLength,
								META_FILE_RW_LENGTH		   *pActualLength);

static META_STATUS updatePlayBuffer	(META_CONTEXT_FILE			contextBuffer,
									FILE_PLAY_DESC			   *pFilePlayDesc,
									 FILE_MASTER_DESC		   *pFileMasterDesc,
									 const void				   *pData,
									 META_BUFFER_OFF			dataLength,
									 META_FILE_OFF				fileOffset);

static META_STATUS playBufferOffsetLen	(FILE_PLAY_DESC			   *pFilePlayDesc,
										 META_FILE_OFF				fileOffset,
										 META_BUFFER_OFF		   *pBufferOffset,
										 META_BUFFER_OFF		   *pLengthToEnd);

static META_STATUS roundUpSegment	(META_FILE_OFF				currentBase,
									 META_FILE_OFF				baseOffset,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset);

static META_STATUS roundDownSegment	(META_FILE_OFF				currentBase,
									 META_FILE_OFF				baseOffset,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset);

static META_STATUS backupFile   (META_CONTEXT          masterConHandle,
								 META_CONTEXT_FILE     srcContextBuffer,
								 META_CONTEXT_FILE     dstContextBuffer,
								 XBOOL				   *pbDstExist);

static META_STATUS copySrcFileToDstFile	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_FILE		srcContextBuffer,
										 META_CONTEXT_FILE		dstContextBuffer,
										 unsigned int			srcContextFile,
										 unsigned int			dstContextFile,
										 META_BUFFER_OFF		bufferWidth,
										 XULONG					srcFileLength);

static META_STATUS getFileStartOffset  (META_CONTEXT        masterConHandle,
										META_CONTEXT        playConHandle,
										META_CONTEXT_FILE	contextBuffer,
										META_FILE_OFF	   *pFileStartOffset);

static META_STATUS getNewFileData (META_CONTEXT        masterConHandle,
								   META_CONTEXT        playConHandle,
								   META_CONTEXT_FILE   contextBuffer,
								   META_FILE_OFF	   offset,
								   unsigned int	      *pFileNum,
								   META_FILE_OFF	  *pFileStartOffset,
								   META_FILE_OFF	  *pFileEndOffset);

static META_STATUS getNewNonGcedFileData (META_CONTEXT        masterConHandle,
								   META_CONTEXT        playConHandle,
								   META_CONTEXT_FILE   contextBuffer,
								   META_FILE_OFF	   offset,
								   META_MBLOCK_NUM    *pFileNum,
								   META_FILE_OFF	  *pFileStartOffset,
								   META_FILE_OFF	  *pFileEndOffset);

static META_STATUS getFileMasterDesc	(META_CONTEXT				masterConHandle,
										 META_CONTEXT_FILE			contextBuffer,
										 FILE_MASTER_DESC		  **ppFileMasterDesc);

static META_STATUS getFilePlayDesc	(META_CONTEXT				playConHandle,
									 META_CONTEXT_FILE			contextBuffer,
									 FILE_PLAY_DESC			  **ppFilePlayDesc);

static META_STATUS updatePlayBuffersBeforeTruncate	(
									META_CONTEXT		masterConHandle,
									FILE_MASTER_DESC   *pFileMasterDesc,
									META_CONTEXT_FILE	contextBuffer,
									META_FILE_OFF		truncateOffset);

static META_STATUS setHeaderOfLastFile(META_CONTEXT			masterConHandle,
									   META_CONTEXT_FILE	contextBuffer,
									   unsigned int			contextFile,
									   META_FILE_OFF		startOffset);

static META_STATUS getMblockEndOffset(META_CONTEXT		playConHandle,
									   META_CONTEXT_FILE	contextBuffer,
										unsigned int		currentFile,
										META_FILE_OFF		*mblockEndOffset);

static META_STATUS isNextMblockGced(META_CONTEXT		playConHandle,
									   META_CONTEXT_FILE	contextBuffer,
										unsigned int		 currentFile,
										META_FILE_OFF		fileOffset,
										XBOOL		*bIsNextMblockGced);

static META_STATUS contextRecordBufferStat	(META_CONTEXT				masterConHandle,
											 META_CONTEXT_FILE			contextBuffer);

static META_STATUS contextPlayBufferStat	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextBuffer);

/******************** MODULE-LEVEL DATA ***************************************/



static META_FN_BUFFER_FULL		fnBufferFullNotify = NULL;

/*  Save the length of a Record & Play Segment, on which writes to a file will be
	aligned, and the read from the disk will be efficient.
	Note - the write buffers must be alignd to segment size otherwise the disk will need
	to read the segment from the disk, updat it and write it (instead of just writing it).
	The read segment doesn't have to be same as disk segment, it just will make us to read
	one/two more segments */
static META_BUFFER_OFF 			*pRecordSegmentSize = NULL;
static META_BUFFER_OFF			*pPlaySegmentSize = NULL;

/*
  This variable is set to the length of the Header placed at the beginning of
  every Context File, except for the first.
 */
static META_FILE_OFF			fileHeaderLength;

static FILE_MASTER_DESC *FileMasterDescs;
static FILE_PLAY_DESC	*FilePlayDescs;
static XULONG			*PMaxContexts;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaBuffersInit	(META_FN_BUFFER_FULL		fnBufferFull)
{
	META_DEBUG_DEFINE_FUNC("MetaBuffersInit");

	XULONG 					maxDescriptorBufferSize;
	META_STATUS				metaStatus;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	if (fnBufferFull)
	{
		fnBufferFullNotify = fnBufferFull;
	}

	/*
	  The File Header will contain the base offset of the Context File.
	 */
	XI64SetLong(&fileHeaderLength, 0, sizeof(META_FILE_OFF));

	/* the record & play segemet should have been update here, but MetaBufCalcRecBufSize & MetaBufCalcPlayBufSize are called befor init
		so we update the pRecordSegmentSize &  pPlaySegmentSize at the "calc" functions,
		The valuse are reupdate here in order to faile the init in case of error during geting parameters */
	metaStatus = MetaParGetParameter (META_PARAMS_TYPE_RECORD_SEGMENT_SIZE, (void**)&pRecordSegmentSize);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	metaStatus = MetaParGetParameter (META_PARAMS_TYPE_PLAY_SEGMENT_SIZE, (void**)&pPlaySegmentSize);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	MetaMemGetMaxRecordDescriptorSize ((XULONG*)&maxDescriptorBufferSize);
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, maxDescriptorBufferSize);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

 	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for FileMasterDescs and FilePlayDescs.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * META_NUM_CONTEXT_BUFFERS * sizeof(FILE_MASTER_DESC)));
	META_PRINT_DEBUG_2(	"sizeof(FILE_MASTER_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(FILE_MASTER_DESC), (*PMaxContexts * sizeof(FILE_MASTER_DESC)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * META_NUM_CONTEXT_BUFFERS * sizeof(FILE_PLAY_DESC)));
	META_PRINT_DEBUG_2(	"sizeof(FILE_PLAY_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(FILE_PLAY_DESC), (*PMaxContexts * sizeof(FILE_PLAY_DESC)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS  MetaBuffersSecondInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaBuffersPostInit");

	int						i;
	META_STATUS				metaStatus;

	/*	  Allocate and initialize the MBlockAlarmInfo.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * META_NUM_CONTEXT_BUFFERS * sizeof(FILE_MASTER_DESC)), META_NULL_HANDLE, (void **) &FileMasterDescs);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	META_MEM_ALLOC((*PMaxContexts * META_NUM_CONTEXT_BUFFERS * sizeof(FILE_PLAY_DESC)), META_NULL_HANDLE, (void **) &FilePlayDescs);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for (i = 0; i < ((*PMaxContexts) * META_NUM_CONTEXT_BUFFERS); i++)
	{
		FileMasterDescs[i].masterConHandle	= META_NULL_HANDLE;
		FileMasterDescs[i].recResources 	= REC_RESOURCES_STATUS_UNDEFINED;
		FilePlayDescs[i].playConHandle		= META_NULL_HANDLE;
		FilePlayDescs[i].playResources		= PLAY_RESOURCES_STATUS_UNDEFINED;
#ifdef META_AD_SMART
		FilePlayDescs[i].fnBufWindowChanged = NULL;
#endif
	}

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
void MetaGetPlaySegmentLength  (META_BUFFER_OFF			bufferWidth,
							 	XULONG					*pSegmentLength)
{
	META_DEBUG_DEFINE_FUNC("MetaGetPlaySegmentLength");

	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	if (pPlaySegmentSize == NULL)
	{
	    /* updating the play segment here since this functions is called before the init of the module.
		    Not returningthe stauts in order to keep the code simple (reduce status checking) */
		metaStatus = MetaParGetParameter (META_PARAMS_TYPE_PLAY_SEGMENT_SIZE, (void**)&pPlaySegmentSize);
	}

	if (metaStatus != META_SUCCESS)
	{
		*pSegmentLength = 0U;
		META_PRINT_FATAL_2 ( "MetaParGetParameter failed, bufferWidth=%lu, pSegmentLength=%lu", bufferWidth, *pSegmentLength);
	}
	else
	{
		*pSegmentLength = *pPlaySegmentSize;

		while (*pSegmentLength <= (bufferWidth / 4))
		{
			*pSegmentLength *= 2;
		}
	}
}

/*===========================================================================*/
void MetaBufCalcRecBufSize(META_BUFFER_OFF demand, XBOOL bMaxPossibleLen, META_BUFFER_OFF *pBufferSize)
{
	META_DEBUG_DEFINE_FUNC("MetaBufCalcRecBufSize");

	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	/* relevant only for the xmd buffer */
	if (bMaxPossibleLen == XTRUE)
	{
		*pBufferSize = demand;
	}
	else
	{
		if (pRecordSegmentSize == NULL)
		{
		    /* updating the record segment here since this functions is called before the init of the module.
			    Not returning the stauts in order to keep the code simple (reduce status checking) */
			metaStatus = MetaParGetParameter (META_PARAMS_TYPE_RECORD_SEGMENT_SIZE, (void**)&pRecordSegmentSize);
		}

		if (metaStatus != META_SUCCESS)
		{
			*pBufferSize = 0U;
			META_PRINT_FATAL_2( "MetaParGetParameter failed, demand=%lu, bufferSize=%lu", demand, *pBufferSize);
		}
		else
		{
			if (demand <= 1)
			{
				*pBufferSize = *pRecordSegmentSize;
			}
			else
			{
				/*	doing round up to the segment size, verify that "demand" will be included in pBufferSize(=totalWidth),
					without dependency on the read location (alignment issue).
					e.g. sector = 512, ;bufferWidth=600, the totalWidth will be set to 3*512=1536
					it is requiered to enable reading from 1500 to 2100, and keeping the buffer segment alignment,
					The buffer will be 1024-2560. */
				*pBufferSize = ((demand - 2) / (*pRecordSegmentSize) + 2) * (*pRecordSegmentSize);
			}
		}
	}

	META_PRINT_DEBUG_2( "demand=%lu, bufferSize=%lu", demand, *pBufferSize);

	return;
}

/*===========================================================================*/
void MetaBufCalcPlayBufSize(META_BUFFER_OFF demand, META_BUFFER_OFF *pAllocationSize, META_BUFFER_OFF *pSegmentSize)
{
	META_DEBUG_DEFINE_FUNC("MetaBufCalcPlayBufSize");

	META_BUFFER_OFF	segmentSize;
	META_BUFFER_OFF	allocationSize;

	/*
	  Get the Play Buffer segment length and extend the buffer to be an integral
	  number of segments, large enough that it always can contain a block of the
	  requested size, no matter how it is aligned.	Allow for a minimal Play
	  Buffer.
	 */
	MetaGetPlaySegmentLength(demand, (XULONG*)&segmentSize);

	if (demand < 2)
	{
		demand = 2;
	}

	/*	doing round up to the segment size, verify that demand(=buffer size) will be included in pAllocationSize (=totalWidth),
		without dependency on the read location (alignment issue).
		e.g. sector = 512, ;bufferWidth=600, the totalWidth will be set to 3*512=1536
		it is requiered to enable reading from 1500 to 2100, and keeping the buffer segment alignment,
		The buffer will be 1024-2560. */
	allocationSize = ((demand - 2) / segmentSize + 2) * segmentSize;

	/* TODO: segmentSize is added to pallocationSize from unknown reason, but when we tried to remove it the box was crashed.
		the test (without the segmentSize) done on XTV6 environment at DEC 2010 */
	allocationSize += segmentSize;

	if (pAllocationSize != NULL)
	{
		*pAllocationSize = allocationSize;
	}
	if (pSegmentSize != NULL)
	{
		*pSegmentSize = segmentSize;
	}
	META_PRINT_DEBUG_3( "demand=%lu, allocationSize=%lu, segmentSize=%lu", demand, allocationSize, segmentSize);
}

/*===========================================================================*/
META_STATUS MetaCreateRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_BUFFER_OFF		bufferWidth,
									 META_FILE_OFF			baseOffset,
									 XBOOL 					bMaxPossibleLen)
{
	META_DEBUG_DEFINE_FUNC("MetaCreateRecordBuffer");

	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	BUFFER_DESC				   *pBufferDesc;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_5( "MetaCreateRecordBuffer(con=0x%lx, buf=%u, wid=0x%08lx, base=%s, bMaxPossibleLen=%s)",
				  masterConHandle,
				  contextBuffer,
				  bufferWidth,
				  MetaUtlXi64ToHex(baseOffset, hex64Buffer),
				  bMaxPossibleLen==XTRUE?"true":"false");

	/*
	  Get a pointer to the File Master Descriptor.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get a pointer to the File Play Descriptor.
	 */
	if ((status = getFilePlayDesc(masterConInfo.playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Neither the Master nor the Play descriptors should already be initialized.
	 */
	pBufferDesc = &pFileMasterDesc->recordBuffer;
	if (pFileMasterDesc->masterConHandle != META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "MetaCreateRecordBuffer(m.con=0x%lx, buf=%u): Record Buffer already allocated!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	if (pFilePlayDesc->playConHandle != META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "MetaCreateRecordBuffer(p.con=0x%lx, buf=%u): Play Buffer already allocated!",
					  masterConInfo.playConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	if (masterConInfo.playbackCounter > 1)
	{
		META_PRINT_FATAL_2( "MetaCreateRecordBuffer(m.con=0x%lx, buf=%u): there is an active playback!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	/*
	  Create the buffer's initial file.
	 */
	if ((status = createOpenNewFile(masterConHandle,
									masterConInfo,
									contextBuffer,
									baseOffset,
									pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	pFileMasterDesc->masterConHandle	= masterConHandle;
	pFileMasterDesc->recResources		= REC_RESOURCES_STATUS_FILE_OPENED;

	/*
	  Extend bufferWidth to be an integral number of Record Segments, large
	  enough that it always can contain a block of the requested size, no matter
	  how it is aligned.  Then allocate the Record Buffer.
	 */
	MetaBufCalcRecBufSize (bufferWidth, bMaxPossibleLen, &(pBufferDesc->totalWidth));

	if ((status = META_MEM_ALLOC((XULONG)pBufferDesc->totalWidth, masterConHandle, (void **)(&pBufferDesc->pBuffer)))	!= META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_DEBUG_5( "MetaCreateRecordBuffer(con=0x%lx, buf=%u, requestedWid=0x%08lx, acutalWid=0x%08lx, base=%s)",
				  masterConHandle,
				  contextBuffer,
				  bufferWidth,
				  pBufferDesc->totalWidth,
				  MetaUtlXi64ToHex(baseOffset, hex64Buffer));


	pFileMasterDesc->recResources |= REC_RESOURCES_STATUS_BUFFER_ALLOCATED;

	/*
	  Initialize the Buffer Descriptor fields.
	 */
	pBufferDesc->startOffset	= baseOffset;
	pBufferDesc->endOffset		= pBufferDesc->startOffset;

	pFileMasterDesc->auxFile	= META_INVALID_MBLOCK_NUM;

	/*
	  Print the buffer status, and return success.
	 */
	contextRecordBufferStat(masterConHandle, contextBuffer);
	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaOpenRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_BUFFER_OFF		bufferWidth,
									 XBOOL 					bMaxPossibleLen,
									 META_FILE_OFF		   *pBaseOffset,
									 META_FILE_OFF		   *pEndOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaOpenRecordBuffer");

	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_DEBUG_4( "MetaOpenRecordBuffer(con=0x%lx, buf=%u, wid=0x%08lx, bMaxPossibleLen=%s)",
				  masterConHandle,
				  contextBuffer,
				  bufferWidth,
				  bMaxPossibleLen==XTRUE?"true":"false");

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get a pointer to the File Descriptor.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  The Record Buffer should not already be allocated.
	  Note that the master descriptor may be already initialized regardless whether
	  the Record Buffer is initialized or not since the master descriptor is
	  initialized during playback as well.
	 */
	pBufferDesc = &pFileMasterDesc->recordBuffer;
	if (pFileMasterDesc->recResources & REC_RESOURCES_STATUS_OK)
	{
		META_PRINT_FATAL_2( "MetaOpenRecordBuffer(con=0x%lx, buf=%u): Rec Buffer already allocated or file exist!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	/*
	  Open the files for writing.
	 */
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			    && (IS_BUFFER_OLD_FORMAT(contextBuffer))
		   )
	   )
	{
		if ((status = openOldFiles(masterConHandle,
								   masterConInfo.playConHandle,
								   contextBuffer,
								   META_RECORD_MODE,
								   pFileMasterDesc)) != META_SUCCESS)
		{
			if (status == META_FAIL_FS_HARDWARE_ERROR)
			{
				status = META_FAIL_DISK_WRITE;
			}
			return(status);
		}
	}
	else
	{
		status = openAppendOldFilesNewFormat(masterConHandle,
											 contextBuffer,
											 pFileMasterDesc);

		if (status != META_SUCCESS)
		{
			if (status == META_FAIL_FS_HARDWARE_ERROR)
			{
				status = META_FAIL_DISK_WRITE;
			}
			return(status);
		}
	}

	if (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
	{
		pFileMasterDesc->masterConHandle = masterConHandle;
	}
	pFileMasterDesc->recResources = REC_RESOURCES_STATUS_FILE_OPENED;

	/*
	  Extend bufferWidth to be an integral number of Record Segments, large
	  enough that it always can contain a block of the requested size, no matter
	  how it is aligned.  Then allocate the Record Buffer.
	 */
	MetaBufCalcRecBufSize (bufferWidth, bMaxPossibleLen, &(pBufferDesc->totalWidth));

	if ((status = META_MEM_ALLOC((XULONG)pBufferDesc->totalWidth, masterConHandle, (void **)(&pBufferDesc->pBuffer)))	!= META_SUCCESS)
	{
		return(status);
	}

	pFileMasterDesc->recResources |= REC_RESOURCES_STATUS_BUFFER_ALLOCATED;

	/*
	  Initialize the Buffer Descriptor fields.
	 */
	pBufferDesc->startOffset	= pFileMasterDesc->nextWriteStart;
	pBufferDesc->endOffset		= pBufferDesc->startOffset;

	pFileMasterDesc->auxFile	= META_INVALID_MBLOCK_NUM;

	/*
	  Return the base and end offsets, print the buffer status, return success.
	 */
	if (pBaseOffset)
	{
		*pBaseOffset	= pFileMasterDesc->baseOffset;
	}
	if (pEndOffset)
	{
		*pEndOffset		= pFileMasterDesc->nextWriteStart;
	}
	contextRecordBufferStat(masterConHandle, contextBuffer);
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaReadFileIntoMemory	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF		    startOffset,
									 META_BUFFER_OFF		dataLength)

{
	META_DEBUG_DEFINE_FUNC("MetaReadFileIntoMemory");

	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	MASTER_CONTEXT_INFO			masterConInfo;
	unsigned int				tempContextFile;
	META_FILE_OFF				srcFileLength;
	XLONG						tmpHigh;
	XULONG						fileLength;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status = META_SUCCESS;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if (status == META_SUCCESS)
	{
	   status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	}

	/*
	  Get a pointer to the File Master Descriptor.
	 */
	if (status == META_SUCCESS)
	{
		status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc);
	}

	if (META_SUCCESS == status)
	{
		pBufferDesc = &pFileMasterDesc->recordBuffer;
		tempContextFile		= META_BUFFER_FILE_NUM(contextBuffer,1);
		status = MetaGetFileLength(masterConHandle,
									contextBuffer,
									tempContextFile,
									&srcFileLength);
	}
	if (status == META_SUCCESS)
	{
		XI64GetLong(&srcFileLength, &tmpHigh, &fileLength);

		/* don't try to write to the backup if the src is an empty file */
		if (XI64Equal0(&srcFileLength))
		{
			META_PRINT_DEBUG_1(
				"MetaReadFileIntoMemory: Src file is empty (File Length=%s)"
				" creating empty xme file ",
				MetaUtlXi64ToHex(srcFileLength, hex64Buffer));
		}
		if (	(XI64Equal0(&(pFileMasterDesc->recordBuffer.endOffset)))
			||	(tmpHigh != 0)
			)
		{
			status = META_FAILURE;
			META_PRINT_ERROR_2(
				"MetaReadFileIntoMemory: Bad file ! (File Length=%s, Buffer end offset=%s)",
				MetaUtlXi64ToHex(srcFileLength, hex64Buffer),
				MetaUtlXi64ToHex(pFileMasterDesc->recordBuffer.endOffset, hex64Buffer2));
		}
	}
	if (	(status == META_SUCCESS)
		&&	(pBufferDesc->totalWidth >= fileLength)
		)
	{
		/* Note: Really reading from the record buffer, not the play buffer */
		status = MetaReadPlayBuffer(masterConInfo.playConHandle,
									contextBuffer,
									pBufferDesc->pBuffer,
									dataLength,
									startOffset);
	}

	if (     (status == META_SUCCESS)
        &&   (pBufferDesc->totalWidth >= fileLength)
       )
	{
		pBufferDesc->startOffset = startOffset;
		XI64SetLong(&(pBufferDesc->endOffset), 0, dataLength);
	}

	return(status);

}


/*===========================================================================*/
 META_STATUS MetaOpenPlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 META_BUFFER_OFF		bufferWidth,
								 META_FILE_OFF		   *pBaseOffset,
								 META_FILE_OFF		   *pEndOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaOpenPlayBuffer");

	META_STATUS					status;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	PLAY_CONTEXT_INFO			playConInfo;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_FILE_OFF				baseOffset;
	META_BUFFER_OFF 			allocationSize;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_3( "MetaOpenPlayBuffer(con=0x%lx, buf=%u, wid=0x%08lx)",
				  playConHandle,
				  contextBuffer,
				  bufferWidth);

	/*
	  Get a pointer to the File Descriptor.
	 */
	if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
	{
		return(status);
	}
	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
											  XFALSE,
											  &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get File Master Descriptor, returning failure status on error.
	 */
	if ((status = getFileMasterDesc(playConInfo.masterConHandle,
									contextBuffer,
									&pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  The Play Buffer should not already be allocated.
	  Note that if the play descriptor is initialized then the play buffer must be
 	  allocated as well.
	 */
	pBufferDesc = &pFilePlayDesc->playbackBuffer;
	if (pFilePlayDesc->playConHandle != META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "MetaOpenPlayBuffer(P.con=0x%lx, buf=%u): Play Buffer already allocated!",
					  playConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	/*
	  Open the files for reading.
	 */
	pFilePlayDesc->contextBuffer = contextBuffer;
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			    && (IS_BUFFER_OLD_FORMAT(contextBuffer))
		   )
	   )
	{
		if ((status = openOldFiles(playConInfo.masterConHandle,
								   playConHandle,
								   contextBuffer,
								   META_PLAY_MODE,
								   pFileMasterDesc)) != META_SUCCESS)
		{
			if (status == META_FAIL_FS_HARDWARE_ERROR)
			{
				status = META_FAIL_DISK_READ;
			}
			return(status);
		}

		baseOffset = pFileMasterDesc->baseOffset;
	}
	else
	{
		status = openPlayOldFilesNewFormat(playConHandle,
										   playConInfo.masterConHandle,
										   contextBuffer,
										   pFilePlayDesc,
										   pFileMasterDesc);

		if (status != META_SUCCESS)
		{
			if (status == META_FAIL_FS_HARDWARE_ERROR)
			{
				status = META_FAIL_DISK_WRITE;
			}
			return(status);
		}

		baseOffset = pFilePlayDesc->baseOffset;
	}

	if (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
	{
		pFileMasterDesc->masterConHandle = playConInfo.masterConHandle;
	}
	pFilePlayDesc->playConHandle = playConHandle;
	pFilePlayDesc->playResources = PLAY_RESOURCES_STATUS_FILE_OPENED;

	MetaBufCalcPlayBufSize(bufferWidth, &allocationSize, &pFilePlayDesc->playSegmentWidth);

	/* TODO: the allocation size is bigger the the totalWidth by segmentSize from unknown reason,
		but when we tried to remove it the box crashed.
		the test (without the segmentSize) done on XTV6 environment at DEC 2010 */
	pBufferDesc->totalWidth = allocationSize - pFilePlayDesc->playSegmentWidth;

	/*
	  Allocate the Playback Buffer.  Make it a full segment larger than required
	  for the data, to allow for alignment of the segments.
	 */
	status = META_MEM_ALLOC((XULONG)allocationSize, playConHandle, (void **)(&pBufferDesc->pBuffer));
	if (status != META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_DEBUG_7  (
		"MetaOpenPlayBuffer(con=0x%lx, buf=%u, requestedWid=0x%08lx,"
		" totalWidth==0x%08lx, playSegmentWidth=0x%08lx, actualWid=0x%08lx), baseOffset=%s",
		playConHandle,
		contextBuffer,
		bufferWidth,
		pBufferDesc->totalWidth,
		pFilePlayDesc->playSegmentWidth,
	    ((XULONG)pBufferDesc->totalWidth + pFilePlayDesc->playSegmentWidth),
	    MetaUtlXi64ToHex(baseOffset, hex64Buffer));

	pFilePlayDesc->playResources |= PLAY_RESOURCES_STATUS_BUFFER_ALLOCATED;

	/*
	  Initialize the Buffer Descriptor fields.
	 */
	pBufferDesc->startOffset	= baseOffset;
	pBufferDesc->endOffset		= baseOffset;

	pFilePlayDesc->auxFile				= META_INVALID_MBLOCK_NUM;
#ifdef META_AD_SMART
	pFilePlayDesc->fnBufWindowChanged	= NULL;
#endif

	/*
	  Return the base and end offsets, print the buffer status, return success.
	 */
	if (pBaseOffset)
	{
		*pBaseOffset	= baseOffset;
	}
	if (pEndOffset)
	{
		*pEndOffset		= pFileMasterDesc->nextWriteStart;
	}
	contextPlayBufferStat(playConHandle, contextBuffer);
	return(META_SUCCESS);
}


/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaBufRegisterWindowListener	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextBuffer,
											 META_FN_BUF_WINDOW_CHANGED	bufWindowListener)
{
	META_DEBUG_DEFINE_FUNC("MetaBufRegisterWindowListener");

	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;

	META_PRINT_DEBUG_2("Starting for con=0x%lx, buf=%u)", playConHandle, contextBuffer);

	/*
	  Get File Play Descriptor
	 */
	status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);

	META_GO(status == META_SUCCESS);

	/* If there's no Playback buffer, no point registering */
	META_GO_SET_WARN_0(pFilePlayDesc->playConHandle != META_NULL_HANDLE, status, META_FAIL_BUFFER_NOT_ALLOC, "No buffer allocated.");

	/*
	  The resources should have been allocated.
	  Otherwise, there's no Playback buffer, and thus no point registering
	 */
	META_GO_SET_ERROR_2 (pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK, status, META_FAIL_BUFFER_NOT_ALLOC,
							"MetaBufRegisterWindowListener(con=0x%lx, buf=%u): No buffer allocated!",
							playConHandle,
							contextBuffer);
	/* Check if a listener is already registered */
	META_GO_SET(pFilePlayDesc->fnBufWindowChanged == NULL, status, META_FAIL_TOOMANY_NOTIFY_REG);

	/* Register listener */
	pFilePlayDesc->fnBufWindowChanged = bufWindowListener;

	META_PRINT_DEBUG_0("registration complete");

META_EXIT_POINT:
	return (status);
}
#endif

/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaBufUnRegisterWindowListener	(META_CONTEXT				playConHandle,
														 META_CONTEXT_FILE			contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaBufUnRegisterWindowListener");

	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;

	META_PRINT_TRACE_2("Entering MetaBufUnRegisterWindowListener(con=0x%lx,buf=%u)", playConHandle, contextBuffer);

	/* Get File Play Descriptor */
	status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);

	META_GO_ERROR_2(status == META_SUCCESS, "(con=0x%lx, buf=%u) getFilePlayDesc failed", playConHandle, contextBuffer);

	/* If there's no Playback buffer, this function shouldn't have been called */
	META_GO_SET_WARN_2(pFilePlayDesc->playConHandle != META_NULL_HANDLE,
						status,
						META_FAIL_BUFFER_NOT_ALLOC,
						"(con=0x%lx, buf=%u) No buffer allocated", playConHandle, contextBuffer);

	/*
	  The resources should have been allocated.
	  Otherwise, there's no Playback buffer and this function shouldn't have been called
	 */
	META_GO_SET_ERROR_2(pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK,
						status,
						META_FAIL_BUFFER_NOT_ALLOC,
 						"(con=0x%lx, buf=%u): No buffer allocated", playConHandle, contextBuffer);

	/* Check if no listener is already registered and then the function should not have been called */
	META_GO_SET_ERROR_2(pFilePlayDesc->fnBufWindowChanged != NULL,
						status,
						META_FAILURE,
						"(con=0x%lx, buf=%u) pFilePlayDesc->fnBufWindowChanged == NULL", playConHandle, contextBuffer);
	/*
	  unegister the listener.
	 */
	pFilePlayDesc->fnBufWindowChanged = NULL;

META_EXIT_POINT:
	return (status);
}
#endif

/*===========================================================================*/
META_STATUS MetaTruncateRecordBuffer	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_FILE		contextBuffer,
										 META_FILE_OFF			truncateOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaTruncateRecordBuffer");

	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_3( "MetaTruncateRecordBuffer(con=0x%lx, buf=%u, trunc=%s)",
				  masterConHandle,
				  contextBuffer,
				  MetaUtlXi64ToHex(truncateOffset, hex64Buffer));

	/*
	  Get pointers to the File Descriptor and Record Buffer Descriptor, returning
	  failure status on error.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}
	pBufferDesc = &pFileMasterDesc->recordBuffer;
	if (   (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		|| (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_FATAL_3( "MetaTruncateRecordBuffer(con=0x%lx, buf=%u, trunc=%s): No buffer allocated!",
					  masterConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(truncateOffset, hex64Buffer));
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	if ((status = updatePlayBuffersBeforeTruncate(
											masterConHandle,
											pFileMasterDesc,
											contextBuffer,
											truncateOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Now truncate the files as required.
	 */
	if ((status = truncateWriteFiles(pFileMasterDesc,
									 truncateOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Make sure that the Record Buffer doesn't start or end past the truncate
	  point.
	 */
	if (!XI64GE(&truncateOffset, &pBufferDesc->startOffset))
	{
		pBufferDesc->startOffset = truncateOffset;
	}
	if (!XI64GE(&truncateOffset, &pBufferDesc->endOffset))
	{
		pBufferDesc->endOffset = truncateOffset;
	}

	/*
	  Print the buffer status and return success.
	 */
	contextRecordBufferStat(masterConHandle, contextBuffer);
	return(META_SUCCESS);
}

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaDivideRecordBuffer	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			divideOffset,
									 META_FILE_OFF		   *pSourceBase)
{
	META_DEBUG_DEFINE_FUNC("MetaDivideRecordBuffer");

	META_STATUS					status;
	FILE_MASTER_DESC		   *pSrcMstrFileDesc;
	FILE_MASTER_DESC		   *pDstMstrFileDesc;
	BUFFER_DESC				   *pBufferDesc;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	META_FILE_MODES				fileActiveModes;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_4( "MetaDivideRecordBuffer(con=0x%lx->%u, buf=%u, offset=%s)",
				  srcMstrConHandle,
				  dstMstrConHandle,
				  contextBuffer,
				  MetaUtlXi64ToHex(divideOffset, hex64Buffer));

	/*
	  Get pointers to the File Descriptors for both Contexts.
	 */
	if ((status = getFileMasterDesc(srcMstrConHandle, contextBuffer, &pSrcMstrFileDesc)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = getFileMasterDesc(dstMstrConHandle, contextBuffer, &pDstMstrFileDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  The Source Record Buffer should already be allocated, the Destination's master
 	  descriptor should not be already initialized.
	 */
	if (   (pSrcMstrFileDesc->masterConHandle == META_NULL_HANDLE)
		|| (pSrcMstrFileDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_FATAL_2( "MetaDivideRecordBuffer(con=0x%lx, buf=%u): Source Rec Buffer not allocated or file exist!",
					  srcMstrConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}
	if (pDstMstrFileDesc->masterConHandle != META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "MetaDivideRecordBuffer(con=0x%lx, buf=%u): Destination Record Buffer already allocated!",
					  dstMstrConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	/*
	  If the Divide Point is before the Record Buffer base, or beyond its end,
	  that's an error!
	 */
	if (!XI64GE(&divideOffset, &pSrcMstrFileDesc->baseOffset))
	{
		META_PRINT_FATAL_4( "MetaDivideRecordBuffer(con=0x%lx, buf=%u): Offset %s before base %s!",
					  srcMstrConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(divideOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrFileDesc->baseOffset, hex64Buffer2));
		return(META_FAIL_OUT_OF_FILE_RANGE);
	}
	if (!XI64GE(&pSrcMstrFileDesc->recordBuffer.endOffset, &divideOffset))
	{
		META_PRINT_FATAL_4( "MetaDivideRecordBuffer(con=0x%lx, buf=%u): Offset %s beyond buffer end %s!",
					  srcMstrConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(divideOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrFileDesc->recordBuffer.endOffset, hex64Buffer2));
		return(META_FAIL_OUT_OF_FILE_RANGE);
	}

	/*
	  Before dividing the Record Buffer, flush it to its file.  Then begin
	  initializing the Destination File Descriptor.
	 */
	if ((status = flushRecordBuffer(pSrcMstrFileDesc, NULL)) != META_SUCCESS)
	{
		return(status);
	}

	pDstMstrFileDesc->baseOffset		= pSrcMstrFileDesc->baseOffset;
	pDstMstrFileDesc->nextWriteStart	= divideOffset;

	/*
	  In order to know whether there is a previous file at the source, we get the previous file's active modes.
	 */
	if ((status = MetaGetFileMasterActiveModes(srcMstrConHandle,
											   pSrcMstrFileDesc->previousFile,
											   &fileActiveModes)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If the Divide Point is within the buffer's Previous File,
		1)	split that Previous File, making the Destination's the Current;
		2)	create a new Current File for the Destination Context;
		3)	leave the Source's Current File alone, except for writing its header
			if necessary.
	 */
	if (!XI64GE(&divideOffset, &pSrcMstrFileDesc->currentBase) &&
		fileActiveModes != META_FILE_MODE_NULL)
	{
		if ((status = divideRecordFile(srcMstrConHandle,
									   dstMstrConHandle,
									   pSrcMstrFileDesc->previousFile,
									   contextBuffer,
									   pDstMstrFileDesc->baseOffset,
									   divideOffset,
									   &pSrcMstrFileDesc->baseOffset)) != META_SUCCESS)
		{
			return(status);
		}
		pDstMstrFileDesc->currentFile	= pSrcMstrFileDesc->previousFile;
		pDstMstrFileDesc->previousFile	= pSrcMstrFileDesc->currentFile;
		pDstMstrFileDesc->currentBase	= pDstMstrFileDesc->baseOffset;
		/*
		  Update the file header in the Source Context Previous File.  And if it
		  used to be 0, also write the Current File Header.
		 */
		if (!XI64Equal0(&pSrcMstrFileDesc->baseOffset))
		{
			if ((status = writeFileHeader(srcMstrConHandle, pSrcMstrFileDesc->previousFile, pSrcMstrFileDesc->baseOffset)) != META_SUCCESS)
			{
				return(status);
			}
			if (XI64Equal0(&pDstMstrFileDesc->baseOffset))
			{
				if ((status = writeFileHeader(srcMstrConHandle, pSrcMstrFileDesc->currentFile, pSrcMstrFileDesc->currentBase)) != META_SUCCESS)
				{
					return(status);
				}
			}
		}
		/*
		  Create a new Destination Current File.
		 */
		if ((status = createNewCurrentFile(dstMstrConHandle, contextBuffer, pDstMstrFileDesc)) != META_SUCCESS)
		{
			return(status);
		}
	}

	/*
	  If the Divide Point is within the buffer's Current File,
		1)	split that Current File;
		2)	if there's a Previous File, move it to the Destination Context;
			otherwise, create a new Current File for it;
		3)	create a new Current File for the Source Context.
	 */
	else
	{
		pDstMstrFileDesc->previousFile	= pSrcMstrFileDesc->previousFile;
		pDstMstrFileDesc->currentFile	= pSrcMstrFileDesc->currentFile;
		pDstMstrFileDesc->currentBase	= pSrcMstrFileDesc->currentBase;
		if ((status = divideRecordFile(srcMstrConHandle,
									   dstMstrConHandle,
									   pSrcMstrFileDesc->currentFile,
									   contextBuffer,
									   pSrcMstrFileDesc->currentBase,
									   divideOffset,
									   &pSrcMstrFileDesc->currentBase)) != META_SUCCESS)
		{
			return(status);
		}
		/*
		  Update the file header in the Source Context Current File.
		 */
		if (!XI64Equal0(&pSrcMstrFileDesc->currentBase))
		{
			if ((status = writeFileHeader(srcMstrConHandle, pSrcMstrFileDesc->currentFile, pSrcMstrFileDesc->currentBase)) != META_SUCCESS)
			{
				return(status);
			}
		}
		/*
		  Move the Previous File to the Destination, making sure that it's open
		  only for write, or create a new Current for the Destination.
		 */
		if (fileActiveModes != META_FILE_MODE_NULL)
		{
			contextOff = 0;
			status = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
			while(status == META_SUCCESS)
			{
				/*
				  Get pointers to the File Play Descriptor
				 */
				if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
				{
					return(status);
				}
				else
				{
					if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
						&& pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_FILE_OPENED)
					{
						if ((status = MetaCloseReadFile(playConHandle,
														pSrcMstrFileDesc->previousFile)) != META_SUCCESS)
						{
							return(status);
						}
					}
				}
				contextOff++;
				status = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
			}

			if ((status = MetaMoveFile(srcMstrConHandle, dstMstrConHandle, pSrcMstrFileDesc->previousFile)) != META_SUCCESS)
			{
				return(status);
			}
		}
		else
		{
			if ((status = createNewCurrentFile(dstMstrConHandle, contextBuffer, pDstMstrFileDesc)) != META_SUCCESS)
			{
				return(status);
			}
		}
		/*
		  Create a new Source Current File.
		 */
		if ((status = createNewCurrentFile(srcMstrConHandle, contextBuffer, pSrcMstrFileDesc)) != META_SUCCESS)
		{
			return(status);
		}
	}

	pDstMstrFileDesc->masterConHandle	= dstMstrConHandle;
	pDstMstrFileDesc->recResources		= REC_RESOURCES_STATUS_FILE_OPENED;

	/*
	   Allocate the Record Buffer and Initialize its Descriptor fields.
	 */
	pBufferDesc				= &pDstMstrFileDesc->recordBuffer;
	pBufferDesc->totalWidth = pSrcMstrFileDesc->recordBuffer.totalWidth;

	if ((status = META_MEM_ALLOC((XULONG)pBufferDesc->totalWidth, srcMstrConHandle, (void **)(&pBufferDesc->pBuffer)))	!= META_SUCCESS)
	{
		return(status);
	}
	pDstMstrFileDesc->recResources |= REC_RESOURCES_STATUS_BUFFER_ALLOCATED;

	pBufferDesc->startOffset	= divideOffset;
	pBufferDesc->endOffset		= divideOffset;

	pDstMstrFileDesc->auxFile			= META_INVALID_MBLOCK_NUM;

	/*
	  If the Source Context has existing Play Buffers, make sure that they
	  don't start or end past the new start of the files.
	 */
	contextOff = 0;
	status = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
	while(status == META_SUCCESS)
	{
		/*
		  Get pointers to the File Play Descriptor
		 */
		if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
		{
			META_MEM_FREE(srcMstrConHandle, (void **)(&pBufferDesc->pBuffer));
			return(status);
		}
		else
		{
			if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
				&& pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK)
			{
				pBufferDesc = &pFilePlayDesc->playbackBuffer;
				if (!XI64GE(&pBufferDesc->startOffset, &pSrcMstrFileDesc->baseOffset))
				{
					pBufferDesc->startOffset = pSrcMstrFileDesc->baseOffset;
				}
				if (!XI64GE(&pBufferDesc->endOffset, &pSrcMstrFileDesc->baseOffset))
				{
					pBufferDesc->endOffset = pSrcMstrFileDesc->baseOffset;
				}
			}
		}
		contextOff++;
		status = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
	}

	/*
	  Print both Contexts' buffers' status, and return the updated Source base.
	 */
	contextRecordBufferStat(srcMstrConHandle, contextBuffer);
	contextRecordBufferStat(dstMstrConHandle, contextBuffer);
	if (pSourceBase)
	{
		*pSourceBase = pSrcMstrFileDesc->baseOffset;
	}
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaWriteRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 const void			   *pData,
									 META_BUFFER_OFF		dataLength,
									 META_FILE_OFF			fileOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaWriteRecordBuffer");

	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	const char				   *pWrite;
	META_BUFFER_OFF				bufferOff;
	META_BUFFER_OFF				lengthToEnd;
	META_FILE_OFF				newWindowStart;
	XI64						temp64;
	XLONG						tmpHigh;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	MASTER_CONTEXT_INFO			masterConInfo;
    XBOOL                       flushNeeded;
	META_FILE_OFF				fileStart;
	META_FILE_OFF				realFileOffsetForPlay;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer3);
#endif
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	/* Get pointers to the File Descriptor and Buffer Descriptor, returning
	  failure status on error. */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): "
			"getFileMasterDesc failed!",
			masterConHandle,
			contextBuffer);

		META_ASSERT;

		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): "
			"MetaUtlGetMasterContextInfo failed!",
			masterConHandle,
			contextBuffer);

		META_ASSERT;
		return(status);
	}

	pBufferDesc = &pFileMasterDesc->recordBuffer;
	if (   (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		|| (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_FATAL_2( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): No buffer allocated!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	META_PRINT_TRACE_6( "MetaWrRecBuf(con=0x%lx,buf=%u): 0x%04x bytes at %s, buffer %s:%s.",
				  masterConHandle,
				  contextBuffer,
				  dataLength,
				  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
				  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer3));

	/*
	  The data mustn't be longer than the buffer.
	 */
	if (dataLength > pBufferDesc->totalWidth)
	{
		META_PRINT_FATAL_4( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): Data too long (0x%08lx bytes) for buffer (0x%08lx bytes)!",
					  masterConHandle,
					  contextBuffer,
					  dataLength,
					  pBufferDesc->totalWidth);
		return(META_FAIL_DATA_TOO_LONG);
	}

	/*
	  The master descriptor data is used for sanity checking in the
	  following cases:
	  1) For old file format recordings
	  2) For new file format recordings for files that are in old format.
	*/
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			&& (IS_BUFFER_OLD_FORMAT(contextBuffer))
		   )
	   )
	{
		if (!XI64GE(&fileOffset, &(pFileMasterDesc->baseOffset)))
		{
			META_PRINT_FATAL_4(
				"MetaWriteRecordBuffer(con=0x%lx, buf=%u): Offset %s before base %s!",
				masterConHandle,
				contextBuffer,
				MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
			return(META_FAIL_OUT_OF_FILE_RANGE);
		}
	}
	else
	{
		status = getFileStartOffset  (masterConHandle,
									  META_NULL_HANDLE,
									  contextBuffer,
									  &fileStart);

		if (status != META_SUCCESS)
		{
			META_PRINT_FATAL_3(
				"MetaWriteRecordBuffer(con=0x%lx, buf=%u): failure getting file start %s!",
				masterConHandle,
				contextBuffer,
				MetaUtlXi64ToHex(fileStart, hex64Buffer));
			return(status);
		}

		if (!XI64GE(&fileOffset, &fileStart))
		{
			META_PRINT_FATAL_4(
				"MetaWriteRecordBuffer(con=0x%lx, buf=%u): Offset %s before file start %s!",
				masterConHandle,
				contextBuffer,
				MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				MetaUtlXi64ToHex(fileStart, hex64Buffer2));
			return(META_FAIL_OUT_OF_FILE_RANGE);
		}
	}

	/*
	  Update the Play Buffers, if this data overlaps it.
	 */
	contextOff = 0;
	status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
	while(status == META_SUCCESS)
	{
		/*
		  Get pointers to the File Play Descriptor
		 */
		if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
		{
			return(status);
		}
		else
		{
			realFileOffsetForPlay = fileOffset;
			if (MetaUtlTestInvalidUI64(&fileOffset))
			{
				realFileOffsetForPlay = pBufferDesc->endOffset;
			}
			if ((status = updatePlayBuffer(contextBuffer,
										   pFilePlayDesc,
										   pFileMasterDesc,
										   pData,
										   dataLength,
										   realFileOffsetForPlay)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): "
					"updatePlayBuffer failed!",
					masterConHandle,
					contextBuffer);

				META_ASSERT;

				return(status);
			}
		}
		contextOff++;
		status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
	}

	pWrite = pData;

	/*
	  Only releant for files in new format.
	  If part of the data is before the Previous file, write that
	  part straight to the File. Use an auxiliary file for this.
	 */
	if (!XI64GE(&fileOffset, &pFileMasterDesc->baseOffset))
	{
		status = writeDataToAuxFile(pFileMasterDesc,
									pWrite,
									dataLength,
									fileOffset,
									&lengthToEnd);

		if (status != META_SUCCESS)
		{
			return(status);
		}
		/*
		  If we've written all of the data to the file, we're done.
		  Otherwise, update the pointers.
		 */
		if (lengthToEnd >= dataLength)
		{
			return(META_SUCCESS);
		}
		dataLength	-= lengthToEnd;
		pWrite		+= lengthToEnd;
		fileOffset	 = pFileMasterDesc->baseOffset;
	}

	/*
	  If part of the data is in the Previous file, write that
	  part straight to the Previous File.
	 */
	if (   (!XI64GE(&fileOffset, &pFileMasterDesc->currentBase))
		&& (XI64GE(&fileOffset, &pFileMasterDesc->baseOffset))
	   )
	{
		if ((status = writeBufferFile(masterConHandle,
									  contextBuffer,
									  pFileMasterDesc->previousFile,
									  XFALSE,
									  pWrite,
									  dataLength,
									  pFileMasterDesc->baseOffset,
									  fileOffset,
									  pFileMasterDesc->currentBase,
									  &lengthToEnd)) != META_SUCCESS)
		{
			return(status);
		}
		/*
		  If we've written all of the data to the file, we're done.
		  Otherwise, update the pointers.
		 */
		if (lengthToEnd >= dataLength)
		{
			return(META_SUCCESS);
		}
		dataLength	-= lengthToEnd;
		pWrite		+= lengthToEnd;
		fileOffset	 = pFileMasterDesc->currentBase;
	}

	/*
	  If part of the data is before the start of the Record Buffer, see if we
	  can reload that part from the Current File.
	 */
	if (!XI64GE(&fileOffset, &pBufferDesc->startOffset))
	{
		if ((status = roundDownSegment(pFileMasterDesc->currentBase,
									   pFileMasterDesc->baseOffset,
									   fileOffset,
									   *pRecordSegmentSize,
									   &newWindowStart)) != META_SUCCESS)
		{
			return(status);
		}
		XI64Sub(&temp64, &pBufferDesc->endOffset, &newWindowStart);
		XI64GetLong(&temp64, &tmpHigh, &lengthToEnd);
		if (tmpHigh != 0)
		{
			META_PRINT_FATAL_4( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): Buffer end = %s, newWindowStart = %s!",
						  masterConHandle,
						  contextBuffer,
						  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer),
						  MetaUtlXi64ToHex(newWindowStart, hex64Buffer));
			return(META_FAIL_INTERNAL);
		}
		/*
		  If we can reload the required section and still have room for the
		  existing contents of the Record Buffer, do it!
		 */
		META_PRINT_TRACE_4(
					 "MetaWriteRecordBuffer(con=0x%lx, buf=%u): lengthToEnd=%u, pBufferDesc->totalWidth=%u",
					 masterConHandle,
					 contextBuffer,
					 lengthToEnd,
					 pBufferDesc->totalWidth);
		if (lengthToEnd <= pBufferDesc->totalWidth)
		{
			XI64Sub(&temp64, &pBufferDesc->startOffset, &newWindowStart);
			XI64GetLong(&temp64, &tmpHigh, &bufferOff);
			if (tmpHigh != 0)
			{
				META_PRINT_FATAL_4( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): Buffer start = %s, newWindowStart = %s!",
							  masterConHandle,
							  contextBuffer,
							  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer),
							  MetaUtlXi64ToHex(newWindowStart, hex64Buffer));
				return(META_FAIL_INTERNAL);
			}
			/*
			  If there's data in the Record Buffer, move it to make room for the
			  reload.  Then reload!
			 */
			if (lengthToEnd > bufferOff)
			{
				memmove((pBufferDesc->pBuffer + bufferOff), pBufferDesc->pBuffer, (unsigned int)(lengthToEnd - bufferOff));
			}
			if ((status = MetaReadPlayBuffer(masterConInfo.playConHandle,
											 contextBuffer,
											 pBufferDesc->pBuffer,
											 bufferOff,
											 newWindowStart)) != META_SUCCESS)
			{
				return(status);
			}
			pBufferDesc->startOffset = newWindowStart;
		}
	}

	/*
	  If part of the data is before the start of the Record Buffer, write that
	  part straight to the Current File.
	 */
	if (!XI64GE(&fileOffset, &pBufferDesc->startOffset))
	{
		if ((status = writeBufferFile(masterConHandle,
									  contextBuffer,
									  pFileMasterDesc->currentFile,
									  XFALSE,
									  pWrite,
									  dataLength,
									  pFileMasterDesc->currentBase,
									  fileOffset,
									  pBufferDesc->startOffset,
									  &lengthToEnd)) != META_SUCCESS)
		{
			return(status);
		}
		/*
		  If we've written all of the data to the file, we're done.
		  Otherwise, update the pointers.
		 */
		if (lengthToEnd >= dataLength)
		{
			return(META_SUCCESS);
		}
		dataLength	-= lengthToEnd;
		pWrite		+= lengthToEnd;
		fileOffset	 = pBufferDesc->startOffset;
	}

	/*
	  If the file offset is beyond the current end of the buffer, write at the
	  end.
	 */
	if (!XI64GE(&pBufferDesc->endOffset, &fileOffset))
	{
		fileOffset = pBufferDesc->endOffset;
	}

	/*
	  If we're overwriting data already written to the file, adjust that pointer.
	 */
	if (!XI64GE(&fileOffset, &pFileMasterDesc->nextWriteStart))
	{
		pFileMasterDesc->nextWriteStart = fileOffset;
	}

	META_PRINT_TRACE_3(
				 "MetaWriteRecordBuffer(con=0x%lx, buf=%u): Going to write at offset %s",
				 masterConHandle,
				 contextBuffer,
				 MetaUtlXi64ToHex(fileOffset, hex64Buffer));

	/*
	  Initialize pointers for writing into the buffer.
	 */
	XI64Sub(&temp64, &fileOffset, &pBufferDesc->startOffset);
	XI64GetLong(&temp64, &tmpHigh, &bufferOff);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_3( "MetaWriteRecordBuffer(con=0x%lx, buf=%u): Invalid buffer offset: %s!",
					  masterConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(temp64, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}
	lengthToEnd = pBufferDesc->totalWidth - bufferOff;

	/*
	  If this write will take us past the end of the buffer, write up to the end
	  and then free up space for the remainder.
	 */
    flushNeeded = XFALSE;

	if (lengthToEnd < dataLength)
	{
		META_PRINT_TRACE_5( "MetaWrRecBuf(con=0x%lx,buf=%u): needed 0x%04x free 0x%04x bytes, offset 0x%08x.",
					  masterConHandle,
					  contextBuffer,
                      dataLength,
					  lengthToEnd,
					  bufferOff);
		memcpy((pBufferDesc->pBuffer + bufferOff), pWrite, (unsigned int)lengthToEnd);
		dataLength		-= lengthToEnd;
		pWrite			+= lengthToEnd;
		XI64SetLong(&temp64, 0, lengthToEnd);
		XI64Add(&fileOffset, &fileOffset, &temp64);
		pBufferDesc->endOffset = fileOffset;
		if ((status = freeRecordSpace(pFileMasterDesc,
									  dataLength,
									  &bufferOff,
									  &flushNeeded)) != META_SUCCESS)
		{
			return(status);
		}
		bufferOff = pBufferDesc->totalWidth - bufferOff;
	}

	/*
	  Write whatever remains into the buffer, update the end pointer, and return
	  to the caller.
	 */
	memcpy((pBufferDesc->pBuffer + bufferOff), pWrite, (unsigned int)dataLength);
	XI64SetLong(&temp64, 0, dataLength);
	XI64Add(&fileOffset, &fileOffset,&temp64);
	if (!XI64GE(&pBufferDesc->endOffset, &fileOffset))
	{
		pBufferDesc->endOffset = fileOffset;
	}

    /* If we wrote to the buffer AFTER flushing it, flush it again to prevent having
       a partial assignment / value on file */
    if ( flushNeeded == XTRUE )
    {
        /* we will flush again ONLY the file which has partial information */
		if ((status = flushRecordBuffer(pFileMasterDesc, NULL)) != META_SUCCESS)
		{
			return(status);
		}
    }

	return(META_SUCCESS);
}


/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaCopyRecordBuffer	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_CONTEXT_FILE		sourceBuffer,
									 META_CONTEXT_FILE		destBuffer,
									 META_BUFFER_OFF		dataLength,
									 META_FILE_OFF			sourceOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaCopyRecordBuffer");

	META_STATUS				status;
	FILE_MASTER_DESC	   *pFileDstMstrDesc;
	BUFFER_DESC			   *pBufferDstDesc;
	META_BUFFER_OFF			bufferOff;
	META_BUFFER_OFF			lengthToEnd;
	XI64					temp64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO		srcMstrConInfo;
    XBOOL                   flushNeeded;

	/*
	  Get pointers to the File Descriptor and Buffer Descriptor, returning
	  failure status on error.
	 */
	if ((status = getFileMasterDesc(dstMstrConHandle, destBuffer, &pFileDstMstrDesc)) != META_SUCCESS)
	{
		return(status);
	}
	pBufferDstDesc = &pFileDstMstrDesc->recordBuffer;
	if (   (pFileDstMstrDesc->masterConHandle == META_NULL_HANDLE)
		|| (pFileDstMstrDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_FATAL_2( "MetaCopyRecordBuffer(con=0x%lx, buf=%u): No buffer allocated!",
					  dstMstrConHandle,
					  destBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	/*
	  Get the source Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(srcMstrConHandle, XFALSE, &srcMstrConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_TRACE_7( "MetaCopyRecordBuffer(con=0x%lx->%u,buf=%u->%u): 0x%04x bytes, buffer %s:%s.",
				  srcMstrConHandle,
				  dstMstrConHandle,
				  sourceBuffer,
				  destBuffer,
				  dataLength,
				  MetaUtlXi64ToHex(pBufferDstDesc->startOffset, hex64Buffer),
				  MetaUtlXi64ToHex(pBufferDstDesc->endOffset, hex64Buffer2));

	/*
	  The data mustn't be longer than the buffer.
	 */
	if (dataLength > pBufferDstDesc->totalWidth)
	{
		META_PRINT_FATAL_4( "MetaCopyRecordBuffer(con=0x%lx, buf=%u): Data too long (0x%08x bytes) for buffer (0x%08x bytes)!",
					  dstMstrConHandle,
					  destBuffer,
					  dataLength,
					  pBufferDstDesc->totalWidth);
		return(META_FAIL_DATA_TOO_LONG);
	}

	/*
	  Initialize pointers for writing into the buffer.
	 */
	XI64Sub(&temp64, &pBufferDstDesc->endOffset, &pBufferDstDesc->startOffset);
	XI64GetLong(&temp64, &tmpHigh, &bufferOff);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_3( "MetaCopyRecordBuffer(con=0x%lx, buf=%u): Invalid buffer offset: %s!",
					  dstMstrConHandle,
					  destBuffer,
					  MetaUtlXi64ToHex(temp64, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}
	lengthToEnd = pBufferDstDesc->totalWidth - bufferOff;

	/*
	  If this write will take us past the end of the buffer, write up to the end
	  and then free up space for the remainder.
	 */
    flushNeeded = XFALSE;

	if (lengthToEnd < dataLength)
	{
		META_PRINT_TRACE_4( "MetaCopyRecordBuffer(con=0x%lx,buf=%u): 0x%04x bytes, offset 0x%08x.",
					  dstMstrConHandle,
					  destBuffer,
					  lengthToEnd,
					  bufferOff);
		if ((status = MetaReadPlayBuffer(srcMstrConInfo.playConHandle,
										 sourceBuffer,
										 (pBufferDstDesc->pBuffer + bufferOff),
										 lengthToEnd,
										 sourceOffset)) != META_SUCCESS)
		{
			return(status);
		}
		dataLength		-= lengthToEnd;
		bufferOff		 = 0;
		XI64SetLong(&temp64, 0, lengthToEnd);
		XI64Add(&sourceOffset, &sourceOffset, &temp64);
		XI64Add(&pBufferDstDesc->endOffset, &pBufferDstDesc->endOffset, &temp64);
        if ((status = freeRecordSpace(pFileDstMstrDesc,
									  dataLength,
									  &bufferOff,
									  &flushNeeded)) != META_SUCCESS)
		{
			return(status);
		}
		bufferOff = pBufferDstDesc->totalWidth - bufferOff;
	}

	/*
	  Write whatever remains into the buffer, update the end pointer, and return
	  to the caller.
	 */
	if ((status = MetaReadPlayBuffer(srcMstrConInfo.playConHandle,
									 sourceBuffer,
									 (pBufferDstDesc->pBuffer + bufferOff),
									 dataLength,
									 sourceOffset)) != META_SUCCESS)
	{
		return(status);
	}
	XI64SetLong(&temp64, 0, dataLength);
	XI64Add(&pBufferDstDesc->endOffset, &pBufferDstDesc->endOffset,&temp64);

    /* If we wrote to the buffer AFTER flushing it, flush it again to prevent having
       a partial assignment / value on file */
    if ( flushNeeded == XTRUE )
    {
        /* we will flush again ONLY the file which has partial information */
        if ((status = flushRecordBuffer(pFileDstMstrDesc, NULL)) != META_SUCCESS)
		{
			return(status);
		}
    }

	return(META_SUCCESS);
}

#endif

/*===========================================================================*/
META_STATUS MetaBufCheckIfDataIsBuffered	(META_CONTEXT			playConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			dataStart,
									 META_FILE_OFF			dataEnd)
{
	META_DEBUG_DEFINE_FUNC("MetaBufCheckIfDataIsBuffered");

	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	BUFFER_DESC			   *pPlayBufferDesc;
	BUFFER_DESC			   *pRecordBufferDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO 	masterConInfo;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	META_FILE_OFF			playEndOffset;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_HEX64				hex64Buffer5;
	META_HEX64				hex64Buffer6;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	UNUSED_ARGUMENT(hex64Buffer5);
	UNUSED_ARGUMENT(hex64Buffer6);
#endif

	META_PRINT_TRACE_4("Entering MetaBufCheckIfDataIsBuffered(con=0x%lx,buf=%u): request %s:%s;",
			  playConHandle, contextBuffer, MetaUtlXi64ToHex(dataStart, hex64Buffer), MetaUtlXi64ToHex(dataEnd, hex64Buffer2));

	status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);
	META_GO_ERROR_2(status == META_SUCCESS,
					"getFilePlayDesc failed. (con=0x%lx,buf=%u)",
					playConHandle,
					contextBuffer);

 	/* If there's no Playback buffer, the data can't be in it */
	META_GO_SET_WARN_2(	pFilePlayDesc->playConHandle != META_NULL_HANDLE,
						status, META_FAIL_BUFFER_NOT_ALLOC,
						"(con=0x%lx,buf=%u) No buffer allocated",
						playConHandle,
						contextBuffer);

	/* The resources should have been allocated. Otherwise, there's no Playback buffer, and thus the data can't be in it */
	 META_GO_SET_ERROR_2(	pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK,
							status, META_FAIL_BUFFER_NOT_ALLOC,
							"MetaBufCheckIfDataIsBuffered(con=0x%lx, buf=%u): No buffer allocated!",
							playConHandle, contextBuffer);

	pPlayBufferDesc = &pFilePlayDesc->playbackBuffer;

	/* check if data entirety at play buffer */
	if (	(XI64GE(&dataStart, &pPlayBufferDesc->startOffset))
		&&	(!XI64GR(&dataEnd, &pPlayBufferDesc->endOffset)))
	{
		META_PRINT_TRACE_6("(con=0x%lx,buf=%u) data in play buffer. Request position = %s:%s, buffer = %s:%s",
							playConHandle,
							contextBuffer,
							MetaUtlXi64ToHex(dataStart, hex64Buffer),
							MetaUtlXi64ToHex(dataEnd, hex64Buffer2),
							MetaUtlXi64ToHex(pPlayBufferDesc->startOffset, hex64Buffer3),
							MetaUtlXi64ToHex(pPlayBufferDesc->endOffset, hex64Buffer4) );
	}
	else /* need to check the record buffer */
	{
		/*	Get the Play Context Info, returning failure on error. */
		status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
		META_GO_ERROR_2(status == META_SUCCESS,
						"MetaUtlGetPlayContextInfo failed. (con=0x%lx,buf=%u)",
						playConHandle,
						contextBuffer);

		/* Get the Play Context Info, returning failure on error */
		status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo);
		META_GO_ERROR_2(status == META_SUCCESS,
						"MetaUtlGetMasterContextInfo failed. (con=0x%lx,buf=%u)",
						playConHandle,
						contextBuffer);

		status = getFileMasterDesc( playConInfo.masterConHandle,
									contextBuffer,
									&pFileMasterDesc);
		META_GO_ERROR_2(status == META_SUCCESS,
						"getFileMasterDesc failed. (con=0x%lx,buf=%u)",
						playConHandle,
						contextBuffer);

		/* masterConHandle must be initialized. */
		META_GO_SET_ERROR_2(pFileMasterDesc->masterConHandle != META_NULL_HANDLE,
						status, META_FAIL_BUFFER_NOT_ALLOC,
						"(con=0x%lx, buf=%u): No master buffer allocated",
						playConHandle,
						contextBuffer);

		/* there is no record buffer, exit (not an error, playback of closed recording) */
		if (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK)
		{
			status = META_FAIL_DATA_NOT_IN_BUFFER;

			META_PRINT_TRACE_6("(con=0x%lx, buf=%u) data NOT in play buffer (there is no record buffer). Request position = %s:%s, buffer = %s:%s",
								playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(dataStart, hex64Buffer),
								MetaUtlXi64ToHex(dataEnd, hex64Buffer2),
								MetaUtlXi64ToHex(pPlayBufferDesc->startOffset, hex64Buffer3),
								MetaUtlXi64ToHex(pPlayBufferDesc->endOffset, hex64Buffer4));
			META_GO_IMMEDIATE();
		}
		pRecordBufferDesc = &pFileMasterDesc->recordBuffer;

		/* adding 1 to the buffer end for case the record buffer start just after the play buffer */
		XI64Add(&playEndOffset, &pPlayBufferDesc->endOffset, &One64);

		/* check if play and record buffer are overlapping, and data exists at them,
		 if the data exists entirly at play buffer, the first section of this function should have catch it */
		if (	(XI64GE(&playEndOffset, &pRecordBufferDesc->startOffset))	/* buffers are overlaping*/
			&&	(	(XI64GE(&dataStart, &pPlayBufferDesc->startOffset))
				||	(XI64GE(&dataStart, &pRecordBufferDesc->startOffset)))
			&&	(	(XI64GE(&pPlayBufferDesc->endOffset, &dataEnd))
				||	(XI64GE(&pRecordBufferDesc->endOffset, &dataEnd))))
		{
			META_PRINT_TRACE_8("(con=0x%lx, buf=%u) data in play & record buffers. Request position = %s:%s, play buffer= %s:%s, record buffer %s:%s",
								playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(dataStart, hex64Buffer),
								MetaUtlXi64ToHex(dataEnd, hex64Buffer2),
								MetaUtlXi64ToHex(pPlayBufferDesc->startOffset, hex64Buffer3),
								MetaUtlXi64ToHex(pPlayBufferDesc->endOffset, hex64Buffer4),
								MetaUtlXi64ToHex(pRecordBufferDesc->startOffset, hex64Buffer5),
								MetaUtlXi64ToHex(pRecordBufferDesc->endOffset, hex64Buffer6));
		}
		else
		{
			status = META_FAIL_DATA_NOT_IN_BUFFER;
			META_PRINT_TRACE_8("(con=0x%lx, buf=%u) data NOT in play & record buffers. Request position = %s:%s, play buffer= %s:%s, record buffer %s:%s",
								playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(dataStart, hex64Buffer),
								MetaUtlXi64ToHex(dataEnd, hex64Buffer2),
								MetaUtlXi64ToHex(pPlayBufferDesc->startOffset, hex64Buffer3),
								MetaUtlXi64ToHex(pPlayBufferDesc->endOffset, hex64Buffer4),
								MetaUtlXi64ToHex(pRecordBufferDesc->startOffset, hex64Buffer5),
								MetaUtlXi64ToHex(pRecordBufferDesc->endOffset, hex64Buffer6));
		}

	}
META_EXIT_POINT:
	return (status);
}

/*===========================================================================*/
META_STATUS MetaWindowPlayBuffer	(META_CONTEXT			playConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			windowStart,
									 META_FILE_OFF			windowEnd)
{
	META_DEBUG_DEFINE_FUNC("MetaWindowPlayBuffer");

	META_STATUS				returnStatus;
	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;
	META_FILE_OFF			readEnd;
	META_FILE_OFF			actualReadEnd;
	XI64					temp64;
    XI64					buffTotalWid64;
	PLAY_CONTEXT_INFO		playConInfo;
	META_FILE_OFF			margin64;
	META_FILE_OFF			bufferOffset;
	XI64					length64;
	XBOOL					forceMove;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_OFF			origWindowStart;
	META_FILE_OFF			origWindowEnd;
	META_FILE_OFF			currentBase;
	META_FILE_OFF			baseOffset;
	META_FILE_OFF			mblockEndOffset;
	META_MBLOCK_NUM			lastMblockNum;
	XBOOL					bNextMblockIsGced;
	XBOOL					bTryToCopyFromRecordBuffer;
	XBOOL 					bRealPlayback;
	XBOOL					bPlayBufferExists;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	returnStatus		= META_SUCCESS;
	bPlayBufferExists	= XFALSE;
	pBufferDesc			= NULL;

	META_PRINT_TRACE_4( "Entering MetaWindowPlayBuffer(con=0x%lx,buf=%u): request %s:%s;",
				  playConHandle, contextBuffer, MetaUtlXi64ToHex(windowStart, hex64Buffer), MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

	/* Get File Play Descriptor, returning failure status on error */
	status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);
	META_GO_SET_ERROR_4(status == META_SUCCESS,
						returnStatus, status,
						"getFilePlayDesc failed. (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
						MetaUtlXi64ToHex(windowStart, hex64Buffer),
						MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

	/*  Get the Play Context Info, returning failure on error. */
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_SET_ERROR_4(status == META_SUCCESS,
						returnStatus, status,
						"MetaUtlGetPlayContextInfo failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
						MetaUtlXi64ToHex(windowStart, hex64Buffer),
						MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

	/* Get the Play Context Info, returning failure on error */
	MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo);
	META_GO_SET_ERROR_4(status == META_SUCCESS,
						returnStatus, status,
						"MetaUtlGetMasterContextInfo failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
						MetaUtlXi64ToHex(windowStart, hex64Buffer),
						MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

	status = getFileMasterDesc(	playConInfo.masterConHandle,
								contextBuffer,
								&pFileMasterDesc);

	META_GO_SET_ERROR_4(status == META_SUCCESS,
						returnStatus, status,
						"getFileMasterDesc failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
						MetaUtlXi64ToHex(windowStart, hex64Buffer),
						MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

	bRealPlayback = MetaUtlIsRealPlayback (	playConHandle,
											&playConInfo,
											&masterConInfo);

	pBufferDesc = &pFilePlayDesc->playbackBuffer;

	/*
	  If there's no Playback buffer, we'll have to do any reads from the file
	  and/or the Record window.  Just return success.
	 */
	META_GO(pFilePlayDesc->playConHandle != META_NULL_HANDLE);

	/* If the playConHandle is not NULL, the resources should have been allocated */
	META_GO_SET_ERROR_4(pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK,
						returnStatus, META_FAIL_BUFFER_NOT_ALLOC,
						"No buffer allocated (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
						MetaUtlXi64ToHex(windowStart, hex64Buffer),
						MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

	bPlayBufferExists = XTRUE;

	XI64Set(&origWindowStart, &pBufferDesc->startOffset);
	XI64Set(&origWindowEnd, &pBufferDesc->endOffset);

	META_PRINT_TRACE_7( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): request %s:%s; initial %s:%s. playSegmentWidth=%d",
				  playConHandle,
				  contextBuffer,
				  MetaUtlXi64ToHex(windowStart, hex64Buffer),
				  MetaUtlXi64ToHex(windowEnd, hex64Buffer2),
				  MetaUtlXi64ToHex(origWindowStart, hex64Buffer3),
				  MetaUtlXi64ToHex(origWindowEnd, hex64Buffer4),
				  pFilePlayDesc->playSegmentWidth);

	/* For recording with new file format, files are opened and closed as needed */
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		&& (!IS_BUFFER_OLD_FORMAT(contextBuffer))
	  )
	{
		/*
			CQ417581: The setting of currentBase and baseOffset
			was moved to AFTER updatePlayFiles as the call to
			updatePlayFiles may open and close files and thus
			change pFilePlayDesc
		*/
		status = updatePlayFiles(pFilePlayDesc,
								 windowStart,
								 windowEnd);
		META_GO_SET_ERROR_4(status == META_SUCCESS,
							returnStatus, status,
							"updatePlayFiles failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
							MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

		currentBase = pFilePlayDesc->currentBase;
		baseOffset  = pFilePlayDesc->baseOffset;
		META_PRINT_TRACE_4( "after updatePlayFiles: MetaWindowPlayBuffer(con=0x%lx,buf=%u): currentBase=%s baseOffset=%s;",
					  playConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(currentBase, hex64Buffer),
					  MetaUtlXi64ToHex(baseOffset, hex64Buffer2));
	}
	else
	{
		currentBase = pFileMasterDesc->currentBase;
		baseOffset  = pFileMasterDesc->baseOffset;
		META_PRINT_TRACE_4( "no updatePlayFiles: MetaWindowPlayBuffer(con=0x%lx,buf=%u): currentBase=%s baseOffset=%s;",
					  playConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(currentBase, hex64Buffer),
					  MetaUtlXi64ToHex(baseOffset, hex64Buffer2));
	}

	/* Setting the margin from the start/end of the buffer that will trigger an update
	  to the buffer. The number 1000 was chosen empirically.	*/
	if (pFilePlayDesc->playSegmentWidth/2 > 1000)
	{
		XI64SetLong(&margin64, 0, 1000);
	}
	else
	{
		XI64SetLong(&margin64, 0, pFilePlayDesc->playSegmentWidth/4);
	}

	/* Setting the start offset in the buffer that will be used to know whether
	    an update should be done. */
	if (bRealPlayback == XFALSE)
	{
		/*  in case of minimal palyback, we don't want to use the force move mechanism,
			So the buffer start needed to be updated only if the stat of the buffer
			is bigger than the start to the window, without considering the margin */
		XI64Set(&bufferOffset, &pBufferDesc->startOffset);
	}
	else
	{
		/* in real playback we want to move the buffer start even if it smaller (a little)
			than the window start (and not only if it bigger) */
		XI64Sub(&length64, &pBufferDesc->endOffset, &pBufferDesc->startOffset);
		if (XI64GE(&length64, &margin64))
		{
			XI64Add(&bufferOffset, &pBufferDesc->startOffset, &margin64);
		}
		else
		{
			XI64Set(&bufferOffset, &pBufferDesc->endOffset);
		}
	}
	XI64SetLong(&buffTotalWid64, 0, pBufferDesc->totalWidth);

	/* Updating the window if windowStart is before the start of the buffer when
	  	taking into consideration the margin, in case there is more to read. */
	if (   XI64GR(&bufferOffset, &windowStart)
		&& XI64GR(&pBufferDesc->startOffset, &baseOffset))
	{
		/*
		  The requested window starts before the existing one.  Shift back to
		  the beginning of the segment containing the start of the window, but
		  not before the start of the file.
		 */
		META_GO_SET_ERROR_4(XI64GE(&windowStart, &baseOffset),
							returnStatus, META_FAIL_OUT_OF_FILE_RANGE,
							"MetaWindowPlayBuffer(con=0x%lx, buf=%u): Requested start %s before base %s!",
						  	playConHandle, contextBuffer, MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  	MetaUtlXi64ToHex(baseOffset, hex64Buffer2));

		/*
		  The requested window starts before the existing one (when also taking
		  into consideration the margin). Try to read through the segment
		  containing the requested end. Making sure that the window is moved.
		  If the resulting range is too wide for the buffer and it was not caused
		  becuase the window was forced to move, this is an error (see below).
		 */
		forceMove = XFALSE;
		/*
		  By decreasing windowStart to be smaller than startOffset, we force the window
		  to move.
		 */
		if (XI64GE(&windowStart, &pBufferDesc->startOffset))
		{
			XI64Sub(&windowStart, &pBufferDesc->startOffset, &One64);
			forceMove = XTRUE;

			META_PRINT_TRACE_6(
						   "MetaWindowPlayBuffer(con=0x%lx,buf=%u):,"
						   " winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s,",
						   playConHandle, contextBuffer, MetaUtlXi64ToHex(windowStart, hex64Buffer),
						   MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2), MetaUtlXi64ToHex(windowEnd, hex64Buffer3),
						   MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));

		}

		status = roundDownSegment(	currentBase,
									baseOffset,
									windowStart,
									pFilePlayDesc->playSegmentWidth,
									&windowStart);

		META_GO_SET_ERROR_4(status == META_SUCCESS,
							returnStatus, status,
							"roundDownSegment failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
							MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(windowEnd, hex64Buffer2));
		META_PRINT_TRACE_6(	"MetaWindowPlayBuffer(con=0x%lx,buf=%u):"
							" winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s",
							playConHandle, contextBuffer, MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
							MetaUtlXi64ToHex(windowEnd, hex64Buffer3), MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));

		META_PRINT_TRACE_4( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): winStart %s start %s.",
							playConHandle, contextBuffer, MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2));

		/* If the resulting range is too wide for the buffer, this is an error. */
		XI64Sub(&temp64, &windowEnd, &windowStart);
        if (XI64GR(&temp64, &buffTotalWid64))
		{
			/* If the width is too wide because we have decreased windowStart, then there is no error and
			  all the data is in the buffer. */
			META_GO(forceMove == XFALSE);

			META_PRINT_FATAL_5( "MetaWindowPlayBuffer(con=0x%lx, buf=%u): Desired %s:%s greater than buffer width 0x%08lx!",
											  playConHandle,
											  contextBuffer,
											  MetaUtlXi64ToHex(windowStart, hex64Buffer),
											  MetaUtlXi64ToHex(windowEnd, hex64Buffer2),
											  pBufferDesc->totalWidth);
			returnStatus = META_FAIL_DATA_NOT_IN_BUFFER;
			META_GO_IMMEDIATE();
		}

		XI64Sub(&temp64, &pBufferDesc->startOffset, &windowStart);
		if (XI64GR(&buffTotalWid64, &temp64))
		{
			/*
			  The requested window can overlap the existing one, so read up to
			  the start of what we have already.  Adjust the end if we will
			  overwrite it.
			 */
			readEnd = pBufferDesc->startOffset;
			XI64Add(&temp64, &windowStart, &buffTotalWid64);
			if (XI64GR(&pBufferDesc->endOffset, &temp64))
			{
				pBufferDesc->endOffset = temp64;

				META_PRINT_TRACE_6(	"MetaWindowPlayBuffer(con=0x%lx,buf=%u): winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s",
							   		playConHandle,
									contextBuffer,
									MetaUtlXi64ToHex(windowStart, hex64Buffer),
									MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
									MetaUtlXi64ToHex(windowEnd, hex64Buffer3),
									MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));
			}
		}
		else
		{
			/*
			  The requested window is entirely before the existing one, so read
			  through the segment containing the requested end.
			 */
			status = roundUpSegment(currentBase,
									baseOffset,
									windowEnd,
									pFilePlayDesc->playSegmentWidth,
									&readEnd);

			META_GO_SET_ERROR_4(status == META_SUCCESS,
								returnStatus, status,
								"roundUpSegment failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
								MetaUtlXi64ToHex(windowStart, hex64Buffer),
								MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

			pBufferDesc->endOffset = readEnd;

			META_PRINT_TRACE_6( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s",
								playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(windowStart, hex64Buffer),
								MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
								MetaUtlXi64ToHex(windowEnd, hex64Buffer3),
								MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));
		}


		/* Read the data, copying from the record buffer if we don't get it all */
		status = readFilePlay(	pFilePlayDesc,
								pFileMasterDesc,
								windowStart,
								readEnd,
								&actualReadEnd);
		META_GO_SET_ERROR_4(status == META_SUCCESS,
							returnStatus, status,
							"readFilePlay failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
							MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

		if (XI64GR(&readEnd, &actualReadEnd))
		{
			META_PRINT_TRACE_3( "MetaWindowPlayBuffer: Attempted read %s:%s; actual to %s.",
								MetaUtlXi64ToHex(windowStart, hex64Buffer),
								MetaUtlXi64ToHex(readEnd, hex64Buffer2),
								MetaUtlXi64ToHex(actualReadEnd, hex64Buffer3));

			status = copyRecordPlayBuffer(readEnd, actualReadEnd, pFileMasterDesc, pFilePlayDesc);

			META_GO_SET_ERROR_6(status == META_SUCCESS,
								returnStatus, status,
								"MetaWindowPlayBuffer(con=0x%lx, buf=%u): Requested read %s:%s "
								"read only to %s; copyRecordPlayBuffer returned %u!",
								playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(windowStart, hex64Buffer),
								MetaUtlXi64ToHex(readEnd, hex64Buffer2),
								MetaUtlXi64ToHex(actualReadEnd, hex64Buffer3),
								status);
		}
		pBufferDesc->startOffset = windowStart;
	}

	/*
      Setting the end offset in the buffer that will be used to know whether
	  an update should be done.
     */
	if (bRealPlayback == XFALSE)
	{
		/*
			in case of minimal palyback, we don't want to use the force move mechanism,
			So the buffer end needed to be updated only if the end to the buffer
			is smalled than the end of the window, without considering the margin
		*/
		XI64Set(&bufferOffset, &pBufferDesc->endOffset);
	}
	else
	{
		/*
			in real playback we want to move the buffer end even if it bigger (a little)
			than the window end (and not only if it smaller)
		*/
		XI64Sub(&length64, &pBufferDesc->endOffset, &pBufferDesc->startOffset);
		if (XI64GE(&length64, &margin64))
		{
			XI64Sub(&bufferOffset, &pBufferDesc->endOffset, &margin64);
		}
		else
		{
			XI64Set(&bufferOffset, &pBufferDesc->startOffset);
		}
	}

	/*
	  Updating the window if windowEnd is beyond the end of the buffer when
	  taking into consideration the margin, in case there is more to read.
     */
	if (   XI64GR(&windowEnd, &bufferOffset)
		&& XI64GR(&pFileMasterDesc->nextWriteStart, &pBufferDesc->endOffset))
	{
		/*
		  The requested window ends after the existing one (when also taking
		  into consideration the margin). Try to read through the segment
		  containing the requested end.	Making sure that the window is moved.
		  If the resulting range is too wide for the buffer and it was not caused
		  becuase the window was forced to move, this is an error (see below).
		 */
		forceMove = XFALSE;
		/*
		  By enlarging windowEnd to be bigger than endOffset, we force the window
		  to move.
		 */
		if (XI64GE(&pBufferDesc->endOffset, &windowEnd))
		{
			/*
				CQ417581: we only want to move the buffer if we don't cross
				mblock boundaries.
			*/
			if (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				&& (!IS_BUFFER_OLD_FORMAT(contextBuffer))
			  )
			{
				/*
					Get current mblock info.
					Only move buffer if end of currentMblock is greater than endOffset
				*/
				status = getMblockEndOffset(playConHandle,
									contextBuffer,
									pFilePlayDesc->currentFile,
									&mblockEndOffset);

				META_GO_SET_ERROR_4(status == META_SUCCESS,
									returnStatus, status,
									"getMblockEndOffset failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
									MetaUtlXi64ToHex(windowStart, hex64Buffer),
									MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

				/*
					verifying that forceMove won't need us to open new file,
					Or read after the end of the last file.
					If this is the last mblock, we may still be recording, so endOffset will
					be INVALID and thus will always be greater than endOffset.  But
					if we are still recording, we don't want to force move the buffer.
					TBD: hanlde last file that isn't recoding.
				*/
				status = MetaMitGetLastMblockNum(	playConHandle,
													contextBuffer,
													&lastMblockNum);

				META_GO_SET_ERROR_4(status == META_SUCCESS,
									returnStatus, status,
									"MetaMitGetLastMblockNum failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
									MetaUtlXi64ToHex(windowStart, hex64Buffer),
									MetaUtlXi64ToHex(windowEnd, hex64Buffer2));
				if (	(lastMblockNum != pFilePlayDesc->currentFile)
						&&	(XI64GR(&mblockEndOffset,&pBufferDesc->endOffset))
					)
				{
					META_PRINT_TRACE_0( "MetaWindowPlayBuffer: new format - forceMove==XTRUE");
					forceMove = XTRUE;
				}
			}
			else
			{
				/* The buffer is in the old format - so force it to move */
				forceMove = XTRUE;
				META_PRINT_TRACE_0( "MetaWindowPlayBuffer: old format - forceMove==XTRUE");
			}

			if (forceMove == XTRUE)
			{
				XI64Add(&windowEnd, &pBufferDesc->endOffset, &One64);
			}

			META_PRINT_TRACE_6( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s",
								playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(windowStart, hex64Buffer),
								MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
								MetaUtlXi64ToHex(windowEnd, hex64Buffer3),
								MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));
		}

		status = roundUpSegment(currentBase,
								baseOffset,
								windowEnd,
								pFilePlayDesc->playSegmentWidth,
								&readEnd);

		META_GO_SET_ERROR_4(status == META_SUCCESS,
							returnStatus, status,
							"roundUpSegment failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
							MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

		META_PRINT_TRACE_6( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s",
							playConHandle,
							contextBuffer,
							MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
							MetaUtlXi64ToHex(windowEnd, hex64Buffer3),
							MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));

		META_PRINT_TRACE_5( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): winEnd %s endOff %s readEnd %s.",
					  playConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(windowEnd, hex64Buffer),
					  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer2),
					  MetaUtlXi64ToHex(readEnd, hex64Buffer3));

        XI64Sub(&temp64, &readEnd, &windowStart);
		if (XI64GR(&temp64, &buffTotalWid64))
		{
			/*
			  If the width is too wide because we have increased windowEnd, then there is no error and
			  all the data is in the buffer.
			*/
			META_GO(forceMove == XFALSE);

			META_PRINT_FATAL_5( "MetaWindowPlayBuffer(con=0x%lx, buf=%u): Desired %s:%s greater than buffer width 0x%08lx!",
						  playConHandle,
						  contextBuffer,
						  MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  MetaUtlXi64ToHex(readEnd, hex64Buffer2),
						  pBufferDesc->totalWidth);

			returnStatus = META_FAIL_DATA_NOT_IN_BUFFER;
			META_GO_IMMEDIATE();
		}

		/* if ((readEnd - pBufferDesc->endOffset) < pBufferDesc->totalWidth) */
		/*
			CQ417581:
			If pBufferDesc->endOffset is greater than (or equal to) readEnd, then don't
			want to move buffer at all and just exit here
		*/
		META_GO(!XI64GE(&pBufferDesc->endOffset,&readEnd));

		XI64Sub(&temp64, &readEnd, &pBufferDesc->endOffset);
		if (XI64GR(&buffTotalWid64, &temp64))
		{
			/*
			  The requested window can overlap the existing one, so read from
			  the end of the existing one.  Adjust the start if we will
			  overwrite it.
			 */
			windowStart = pBufferDesc->endOffset;
			XI64Sub(&temp64, &readEnd, &pBufferDesc->startOffset);
			if (XI64GR(&temp64, &buffTotalWid64))
			{
				XI64Sub(&pBufferDesc->startOffset, &readEnd, &buffTotalWid64);

				META_PRINT_TRACE_6( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s",
									playConHandle,
									contextBuffer,
									MetaUtlXi64ToHex(windowStart, hex64Buffer),
									MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
									MetaUtlXi64ToHex(windowEnd, hex64Buffer3),
									MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));
			}
		}
		else
		{
			/*
			  The requested window is entirely after the existing one, so read
			  from the beginning of the segment containing the start.
			 */
			roundDownSegment(	currentBase,
								baseOffset,
								windowStart,
								pFilePlayDesc->playSegmentWidth,
								&windowStart);

			META_GO_SET_ERROR_4(status == META_SUCCESS,
								returnStatus, status,
								"roundDownSegment failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
								MetaUtlXi64ToHex(windowStart, hex64Buffer),
								MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

			pBufferDesc->startOffset	= windowStart;
			pBufferDesc->endOffset		= windowStart;

			META_PRINT_TRACE_6( "MetaWindowPlayBuffer(con=0x%lx,buf=%u): winStart=%s, bufStart=%s, winEnd=%s, bufEnd=%s",
								playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(windowStart, hex64Buffer),
								MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2),
								MetaUtlXi64ToHex(windowEnd, hex64Buffer3),
								MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));
		}

		/*
		  Read the data, trying to copy from the record buffer if we don't get
		  at least as much as requested.
		 */
		status = readFilePlay(	pFilePlayDesc,
								pFileMasterDesc,
								windowStart,
								readEnd,
								&actualReadEnd);

		META_GO_SET_ERROR_4(status == META_SUCCESS,
							returnStatus, status,
							"readFilePlay failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
							MetaUtlXi64ToHex(windowStart, hex64Buffer),
							MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

		if (XI64GR(&windowEnd, &actualReadEnd))
		{
			META_PRINT_TRACE_3( "MetaWindowPlayBuffer: Attempted read %s:%s; actual to %s.",
						  MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  MetaUtlXi64ToHex(readEnd, hex64Buffer2),
						  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer3));

			/*	CQ434266 : If there is a next mblock, and it is GCed, don't try to call copyRecordPlayBuffer. */
			bTryToCopyFromRecordBuffer = XTRUE;
			if (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				&& (!IS_BUFFER_OLD_FORMAT(contextBuffer))
			    )
			{
				status = isNextMblockGced(	playConHandle,
											contextBuffer,
											pFilePlayDesc->currentFile,
											actualReadEnd,
											&bNextMblockIsGced);

				META_GO_SET_ERROR_4(status == META_SUCCESS,
									returnStatus, status,
									"isNextMblockGced failed (con=0x%lx,buf=%u, request %s:%s)", playConHandle, contextBuffer,
									MetaUtlXi64ToHex(windowStart, hex64Buffer),
									MetaUtlXi64ToHex(windowEnd, hex64Buffer2));
				if (bNextMblockIsGced == XTRUE)
				{
					bTryToCopyFromRecordBuffer = XFALSE;
				}
			}

			if (bTryToCopyFromRecordBuffer == XTRUE)
			{
				META_PRINT_DEBUG_2(
								"MetaWindowPlayBuffer: calling copyRecordPlayBuffer (con=0x%lx, buf=%u)!!",
								playConHandle,
								contextBuffer);
				if (copyRecordPlayBuffer(windowEnd, actualReadEnd, pFileMasterDesc, pFilePlayDesc) == META_SUCCESS)
				{
				   actualReadEnd = windowEnd;
				}
				else
				{
					META_PRINT_WARN_4( "MetaWindowPlayBuffer(con=0x%lx, buf=%u): Requested read %s:%s",
								  playConHandle,
								  contextBuffer,
								  MetaUtlXi64ToHex(windowStart, hex64Buffer),
								  MetaUtlXi64ToHex(readEnd, hex64Buffer2));
					META_PRINT_WARN_3( "                     read only to %s; winEnd=%s; copyRecordPlayBuffer returned %s!",
								  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer),
								  MetaUtlXi64ToHex(windowEnd, hex64Buffer2),
								  MetaUtlStatusToString(status));
				}
			}
			else
			{
				META_PRINT_DEBUG_2(	"MetaWindowPlayBuffer(con=0x%lx, buf=%u): "
									"not calling copyRecordPlayBuffer since the next mblock is GCed!!",
									playConHandle,
									contextBuffer);
			}
		}
		pBufferDesc->endOffset = actualReadEnd;
	}

META_EXIT_POINT:
	META_PRINT_TRACE_4("MetaWindowPlayBuffer(con=0x%lx, buf=%u): return status = %u, bPlayBufferExists=%d",
						playConHandle,
						contextBuffer,
						returnStatus,
						bPlayBufferExists);

#ifdef META_AD_SMART
	/* If the buffer exists, and the window was successfully moved, check for notification registration */
	if ( (returnStatus == META_SUCCESS) && (bPlayBufferExists) )
	{
		if (	(!XI64Equal(&origWindowStart, &pBufferDesc->startOffset)) ||
				(!XI64Equal(&origWindowEnd, &pBufferDesc->endOffset)))
		{
			META_PRINT_TRACE_6("[con=0x%lx, buf=%u] Window successfully moved from %s:%s => %s:%s",
									playConHandle,
									contextBuffer,
									MetaUtlXi64ToHex(origWindowStart,hex64Buffer),
									MetaUtlXi64ToHex(origWindowEnd,hex64Buffer2),
									MetaUtlXi64ToHex(pBufferDesc->startOffset,hex64Buffer3),
									MetaUtlXi64ToHex(pBufferDesc->endOffset,hex64Buffer4) );

			/* If a callback for changing the window is registered, notify it */
			if (pFilePlayDesc->fnBufWindowChanged != NULL)
			{
				META_PRINT_TRACE_2(	"[con=0x%lx, buf=%u] Callback notification for change in buffer window initiated",
									playConHandle,
									contextBuffer);
				(pFilePlayDesc->fnBufWindowChanged)(playConHandle, contextBuffer);
			}
		}
		else
		{
			META_PRINT_TRACE_6("[con=0x%lx, buf=%u], Buffer exists. Window not moved start=%s, end=%s to start=%s, end=%s",
									playConHandle,
									contextBuffer,
									MetaUtlXi64ToHex(origWindowStart,hex64Buffer),
									MetaUtlXi64ToHex(origWindowEnd,hex64Buffer2),
									MetaUtlXi64ToHex(pBufferDesc->startOffset,hex64Buffer3),
									MetaUtlXi64ToHex(pBufferDesc->endOffset,hex64Buffer4) );
		}
	}
#endif
	return (returnStatus);
}

/*===========================================================================*/
META_STATUS MetaReadPlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 void				   *pData,
								 META_BUFFER_OFF		dataLength,
								 META_FILE_OFF			fileOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaReadPlayBuffer");

	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc; /* the play buffer or the record buffer */
	char				   *pRead;
	META_BUFFER_OFF			bufferOff;
	META_BUFFER_OFF			lengthInSegment;
	META_BUFFER_OFF         actualLength;
	XI64					temp64;
	XI64					dataLength64;
	XLONG					tmpHigh;
	PLAY_CONTEXT_INFO		playConInfo;
	int						isBufferAllocated;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_OFF			fileStart;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer3);
#endif
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/* Get pointers to the File Descriptor and Buffer Descriptor, returning failure status on error */
	if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
											  XFALSE,
											  &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get File Master Descriptor, returning failure status on error.
	 */
	if ((status = getFileMasterDesc(playConInfo.masterConHandle,
									contextBuffer,
									&pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  masterConHandle must be initialized.
	  If the playConHandle is not NULL, the resources should have been allocated
     */
	if (   (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		|| (   (pFilePlayDesc->playConHandle != META_NULL_HANDLE)
			&& (pFilePlayDesc->playResources != PLAY_RESOURCES_STATUS_OK))
	)
	{
		META_PRINT_FATAL_2( "MetaReadPlayBuffer(con=0x%lx, buf=%u): No buffer allocated!",
					  playConHandle,
					  contextBuffer);

		META_ASSERT;

		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	pBufferDesc = &pFilePlayDesc->playbackBuffer;
	pRead = pData;

	isBufferAllocated =    (pFilePlayDesc->playConHandle != META_NULL_HANDLE)
						&& (pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK);
	META_PRINT_TRACE_6( "MetaRdPlayBuf(con=0x%lx,buf=%u): 0x%08x bytes at %s; window %s:%s.",
				  playConHandle,
				  contextBuffer,
				  dataLength,
				  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				  (isBufferAllocated) ? MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2) : "closed",
				  (isBufferAllocated) ? MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer3) : "closed");

	/*
	  If the requested data is not entirely within the Playback window, we try
	  to get all of it from the file and/or the Record window.
	 */
	XI64SetLong(&dataLength64, 0, dataLength);
	XI64Add(&temp64, &fileOffset, &dataLength64);
	if ((pFilePlayDesc->playConHandle == META_NULL_HANDLE) ||
		(XI64GR(&pBufferDesc->startOffset, &fileOffset)) ||
		(XI64GR(&temp64, &pBufferDesc->endOffset)))
	{
		pBufferDesc = &pFileMasterDesc->recordBuffer;

		/*
		  If the data is not entirely within the Record window, we get as much
		  as we can from the file.
		 */
		if (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK ||
			(XI64GR(&pBufferDesc->startOffset, &fileOffset)) ||
			(XI64GR(&temp64, &pBufferDesc->endOffset)))
		{
			/*
			  The master descriptor data is used for sanity checking in the
			  following cases:
			  1) For old file format recordings
			  2) For new file format recordings for files that are in old format.
			*/
			if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
				|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
					&& (IS_BUFFER_OLD_FORMAT(contextBuffer))
				   )
			   )
			{
				if (!XI64GE(&fileOffset, &pFileMasterDesc->baseOffset))
				{
					META_PRINT_FATAL_4(
						"MetaReadPlayBuffer(con=0x%lx, buf=%u): Requested start %s before base %s!",
						playConHandle,
						contextBuffer,
						MetaUtlXi64ToHex(fileOffset, hex64Buffer),
						MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
					return(META_FAIL_OUT_OF_FILE_RANGE);
				}
				if ((status = readContextFile(pFilePlayDesc->playConHandle,
											  pFilePlayDesc,
											  pFileMasterDesc,
											  pRead,
											  fileOffset,
											  dataLength,
											  &actualLength)) != META_SUCCESS)
				{
					return(status);
				}
			}
			/*
			  Trying to read from auxiliary file.
			  For now, aux file(s) are opened, read and closed.
			  Only the last one will remain open.
			*/
			else
			{
				status = getFileStartOffset  (META_NULL_HANDLE,
											  pFilePlayDesc->playConHandle,
											  pFilePlayDesc->contextBuffer,
											  &fileStart);
				if (status != META_SUCCESS)
				{
					return(status);
				}

				if (!XI64GE(&fileOffset, &fileStart))
				{
					META_PRINT_FATAL_4(
						"MetaReadPlayBuffer(con=0x%lx, buf=%u): Requested"
						" start %s before file start %s!",
						pFilePlayDesc->playConHandle,
						pFilePlayDesc->contextBuffer,
						MetaUtlXi64ToHex(fileOffset, hex64Buffer),
						MetaUtlXi64ToHex(fileStart, hex64Buffer2));

					return(META_FAIL_OUT_OF_FILE_RANGE);
				}
				status = readNewContextFile(pFilePlayDesc,
											pFileMasterDesc,
											pRead,
											fileOffset,
											dataLength,
											&actualLength);
				if (status != META_SUCCESS)
				{
					return(status);
				}
			}
			dataLength	-= actualLength;
			pRead		+= actualLength;
			XI64SetLong(&temp64, 0, actualLength);
			XI64Add(&fileOffset, &fileOffset, &temp64);
			XI64SetLong(&dataLength64, 0, dataLength);
		}
		/*
		  If there's any data that we haven't gotten from the file, it must be
		  in the Record window.  If it isn't, that's an error.
		 */
		if (dataLength > 0)
		{
			XI64Add(&temp64, &fileOffset, &dataLength64);
			if (	(pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK)
				||	(XI64GR(&pBufferDesc->startOffset, &fileOffset))
				||	(XI64GR(&temp64, &pBufferDesc->endOffset))
			   )
			{
				META_PRINT_FATAL_4( "MetaReadPlayBuffer(con=0x%lx, buf=%u): Couldn't read only 0x%08lx bytes at offset %s!",
							  playConHandle,
							  contextBuffer,
							  dataLength,
							  MetaUtlXi64ToHex(fileOffset, hex64Buffer));
				META_ASSERT;

				return(META_FAIL_DATA_NOT_IN_BUFFER);
			}
			XI64Sub(&temp64, &fileOffset, &pBufferDesc->startOffset);
			XI64GetLong(&temp64, &tmpHigh, &bufferOff);
			if (tmpHigh != 0)
			{
				META_PRINT_FATAL_1( "MetaReadPlayBuffer: Unexpected non-zero high value in 64 bit result: %s",
					MetaUtlXi64ToHex(temp64, hex64Buffer));
				return(META_FAILURE);
			}
			META_PRINT_TRACE_4( "MetaRdPlayBuf: 0x%04x bytes, offset 0x%08x, from Record %s:%s.",
						  dataLength,
						  bufferOff,
						  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer),
						  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer2));
			memcpy(pRead, (pBufferDesc->pBuffer + bufferOff), (unsigned int)dataLength);
		}
		return(META_SUCCESS);
	}

	/*
	  Repeatedly read from a playback segment at a time until we've got all the
	  data.
	 */
	while (dataLength > 0)
	{
		/*
		  Find the offset in the buffer and length to end of segment.  But don't
		  read more than we have to.
		 */
		if ((status = playBufferOffsetLen(pFilePlayDesc,
										  fileOffset,
										  &bufferOff,
										  &lengthInSegment)) != META_SUCCESS)
		{
			return(status);
		}
		if (lengthInSegment > dataLength)
		{
			lengthInSegment = dataLength;
		}
		/*
		  Copy from this segment.
		 */
		memcpy(pRead, (pBufferDesc->pBuffer + bufferOff), (unsigned int)lengthInSegment);
		/*
		  We may have more to read, so update the pointers and count.
		 */
		XI64SetLong(&temp64, 0, lengthInSegment);
		XI64Add(&fileOffset, &fileOffset, &temp64);
		pRead		+= lengthInSegment;
		dataLength	-= lengthInSegment;
	}

	return(META_SUCCESS);
}

/*============================================================================*/
META_STATUS MetaSetEndPlayBuffer	(META_CONTEXT			playConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			endOffset)
{
	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	BUFFER_DESC			   *pBufferDesc;

	status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);

	if (   (status == META_SUCCESS)
		&& (pFilePlayDesc->playConHandle != META_NULL_HANDLE)
		&& (pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK)
	   )
	{
		pBufferDesc = &pFilePlayDesc->playbackBuffer;

		if (!XI64GE(&endOffset, &(pBufferDesc->startOffset)))
		{
			pBufferDesc->startOffset = endOffset;
		}
		if (!XI64GE(&endOffset, &(pBufferDesc->endOffset)))
		{
			pBufferDesc->endOffset = endOffset;
		}
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaFlushRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 XBOOL				    *pBufferFlushed)
{
	META_DEBUG_DEFINE_FUNC("MetaFlushRecordBuffer");

	META_STATUS				status;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;

#ifndef META_NON_DEBUG
		META_HEX64					hex64Buffer;
		UNUSED_ARGUMENT(hex64Buffer);
#endif

	/*
	  Get pointers to the File Descriptor and Buffer Descriptor, returning
	  failure status on error.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	pBufferDesc = &pFileMasterDesc->recordBuffer;
	if (   (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		|| ((pFileMasterDesc->recResources & REC_RESOURCES_STATUS_BUFFER_ALLOCATED) == 0)
	   )
	{
		META_PRINT_FATAL_2( "MetaFlushRecordBuffer(con=0x%lx, buf=%u): No buffer allocated!",
					  masterConHandle,
					  contextBuffer);
		META_ASSERT;

		return(META_FAIL_BUFFER_NOT_ALLOC);
	}
	else if((pFileMasterDesc->recResources & REC_RESOURCES_STATUS_FILE_OPENED) == 0)
	{
		/*
		  In case of GC before append, we will close the opened file
		  before its deletion, so in this case no flush is needed
		*/
		META_PRINT_WARN_2(
					   "MetaFlushRecordBuffer(con=0x%lx, buf=%u): No file opened!",
					   masterConHandle,
					   contextBuffer);
		return (status);
	}

	/* force flush for XMD file */
	if (contextBuffer == META_DESC_FILE)
	{
		/* verify that the startOffset for the buffer is 0 */
		if (XI64Equal0(&pBufferDesc->startOffset) != XTRUE)
		{
			/* if it's not zero - don't change the nextWriteStart, flush as always */
			META_PRINT_ERROR_3(
				"MetaFlushRecordBuffer(con=0x%lx, buf=%u):"
				" pBufferDesc->startOffset = %s!",
				masterConHandle,
				contextBuffer,
				MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer));
		}
		else
		{
			/* reset the next write start to 0 */
			XI64SetLong(&pFileMasterDesc->nextWriteStart, 0,0);
		}
	}

	/*
	  Write data to file, if there is any.
	 */
	status = flushRecordBuffer(pFileMasterDesc, pBufferFlushed);
	return(status);
}


/*===========================================================================*/
META_STATUS MetaCutBuffer	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE		contextBuffer,
							 META_FILE_OFF		   *pBaseOffset)
{
	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	META_FILE_MODES				fileActiveModes;
	MASTER_CONTEXT_INFO			masterConInfo;
	XBOOL						bOldFormat;

	bOldFormat = XFALSE;
	/*
	  Get a pointer to the File Descriptor, returning failure status on error.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If this is the second cut, write the Current File's base at its start,
	  where we wrote 0 last time.
	 */
	if (XI64Equal0(&pFileMasterDesc->baseOffset) &&
		!XI64Equal0(&pFileMasterDesc->currentBase))
	{
		if ((status = writeFileHeader(masterConHandle,
									  contextBuffer,
									  pFileMasterDesc->currentFile,
									  pFileMasterDesc->currentBase)) != META_SUCCESS)
		{
			return(status);
		}
	}

	/*
	  If there's a Previous File, close it.
	  In order to know whether there is a previous file, we get the previous file's active modes.
	 */
	if ((status = MetaGetFileMasterActiveModes(masterConHandle,
											   contextBuffer,
											   pFileMasterDesc->previousFile,
											   &fileActiveModes)) != META_SUCCESS)
	{
		return(status);
	}
	if(  (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		||(		(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			&&	(IS_BUFFER_OLD_FORMAT(contextBuffer))
		  )
      )
	{
		bOldFormat = XTRUE;
	}

	if (   (pFileMasterDesc->recResources & REC_RESOURCES_STATUS_FILE_OPENED)
		&& (fileActiveModes != META_FILE_MODE_NULL)
		&&(		(XTRUE == bOldFormat)
			|| (	(XFALSE == bOldFormat)
				&&	(META_INVALID_MBLOCK_NUM != pFileMasterDesc->previousFile)
				)
			)
	  )
	{
		if ((status = MetaCloseWriteFile(masterConHandle,
									     contextBuffer,
										 pFileMasterDesc->previousFile,
										 XFALSE)) != META_SUCCESS)
		{
			return(status);
		}

		if (XTRUE == bOldFormat)
		{
			/*
			  If there are Play Buffers, close the previous file for reading.
			 */
			contextOff = 0;
			status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
			while(status == META_SUCCESS)
			{
				/*
				  Get pointers to the File Play Descriptor
				 */
				if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
				{
					return(status);
				}
				else
				{
					if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
						&& pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_FILE_OPENED)
					{
						if ((status = MetaCloseReadFile(playConHandle,
														contextBuffer,
														pFileMasterDesc->previousFile,
														XFALSE)) != META_SUCCESS)
						{
							return(status);
						}
					}
				}
				contextOff++;
				status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
			}
		}
	}

	/*
	  Open a new Current File, overwriting any old Previous File.
	*/
	if ((status = createNewCurrentFile(masterConHandle, contextBuffer, pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Reinitialize the Record Buffer for the new file.
	 */
	pBufferDesc					= &pFileMasterDesc->recordBuffer;
	pBufferDesc->startOffset	= pFileMasterDesc->currentBase;
	pBufferDesc->endOffset		= pFileMasterDesc->currentBase;

	if (XTRUE == bOldFormat)
	{
		/*
		  If there's an existing play buffer, make sure that it doesn't start or end
		  past the new start of the files.
		 */
		contextOff = 0;
		status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
		while(status == META_SUCCESS)
		{
			/*
			  Get pointers to the File Play Descriptor
			 */
			if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
			{
				return(status);
			}
			else
			{
				if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
					&& pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK)
				{
					pBufferDesc = &pFilePlayDesc->playbackBuffer;
						if (!XI64GE(&pBufferDesc->startOffset, &pFileMasterDesc->baseOffset))
						{
							pBufferDesc->startOffset = pFileMasterDesc->baseOffset;
						}
						if (!XI64GE(&pBufferDesc->endOffset, &pFileMasterDesc->baseOffset))
						{
							pBufferDesc->endOffset = pFileMasterDesc->baseOffset;
						}
					}
				}
			contextOff++;
			status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
		}
	}

	if (pBaseOffset)
	{
		*pBaseOffset = pFileMasterDesc->baseOffset;
	}
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaCloseRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaCloseRecordBuffer");

	META_STATUS				status;
	META_STATUS				tempStatus;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_MODES			fileActiveModes;
	XBOOL					bNoPreviousFile;
	XBOOL					bIsOldFormat;

	bNoPreviousFile = XFALSE;
	bIsOldFormat	= XTRUE;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get pointers to the File Descriptor and Buffer Descriptor, returning
	  failure status on error.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}
	pBufferDesc = &pFileMasterDesc->recordBuffer;

	/*
	  If trying to close the buffer but it was not allocated return error.
	 */
	if (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "MetaCloseRecordBuffer(con=0x%lx, buf=%u): Not open for recording or playback!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	if (pFileMasterDesc->recResources == REC_RESOURCES_STATUS_OK)
	{
	    /* Flush unsaved data to the file, if any.  Continue, even if error. */
	    status = flushRecordBuffer(pFileMasterDesc, NULL);
	}

	/*
	  Close the Current File and Previous File (if there is one) for Write
	 */
	META_PRINT_DEBUG_2( "MetaCloseRecordBuffer(c=0x%lx,b=%u): Closing Write file(s).",
				  masterConHandle,
				  contextBuffer);
	if (pFileMasterDesc->recResources & REC_RESOURCES_STATUS_FILE_OPENED)
	{
		if ((tempStatus = MetaCloseWriteFile(masterConHandle,
											 contextBuffer,
											 pFileMasterDesc->currentFile,
											 XFALSE)) != META_SUCCESS)
		{
			status = tempStatus;
		}


		fileActiveModes = META_FILE_MODE_NULL;
		if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
			|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				&& (IS_BUFFER_OLD_FORMAT(contextBuffer))
			   )
		  )
		{
			/*
			  In old format, in order to know whether there is a previous file, we get
			  the previous file's active modes.
			*/
			if ((tempStatus = MetaGetFileMasterActiveModes(masterConHandle,
														   contextBuffer,
														   pFileMasterDesc->previousFile,
														   &fileActiveModes)) != META_SUCCESS)
			{
				status = tempStatus;
			}
		}
		else
		{
			bIsOldFormat = XFALSE;
			if (pFileMasterDesc->previousFile == META_INVALID_MBLOCK_NUM)
			{
				bNoPreviousFile = XTRUE;
			}
		}

		if(	  (	  (bIsOldFormat == XTRUE)
			   && (fileActiveModes != META_FILE_MODE_NULL)
			  )
		   || (	  (bIsOldFormat == XFALSE)
			   && (bNoPreviousFile == XFALSE)
			  )
		 )
		{
			if ((tempStatus = MetaCloseWriteFile(masterConHandle,
												 contextBuffer,
												 pFileMasterDesc->previousFile,
												 XFALSE)) != META_SUCCESS)
			{
				status = tempStatus;
			}
		}

		/*
		  Closing the aux file, there is an aux file only for files in new
		  format
		*/
		if (pFileMasterDesc->auxFile != META_INVALID_MBLOCK_NUM)
		{
			META_PRINT_DEBUG_3  (
				"MetaCloseRecordBuffer(c=0x%lx,b=%u): Closing Aux file %u.",
				masterConHandle,
				contextBuffer,
				pFileMasterDesc->auxFile);

			tempStatus = MetaCloseWriteFile(masterConHandle,
										    contextBuffer,
										    pFileMasterDesc->auxFile,
										    XTRUE);

			pFileMasterDesc->auxFile = META_INVALID_MBLOCK_NUM;
			if (tempStatus != META_SUCCESS)
			{
				status = tempStatus;
			}
		}

		/*
		  We remove the open file flag even if we failed
		 */
		pFileMasterDesc->recResources &= ~REC_RESOURCES_STATUS_FILE_OPENED;
	}
	else
	{
		META_PRINT_DEBUG_2( "MetaCloseRecordBuffer(c=0x%lx,b=%u): No file opened!",
					  masterConHandle,
				      contextBuffer);
	}

	/*
	  Release the buffer (if allocated).
	 */
	if (pFileMasterDesc->recResources & REC_RESOURCES_STATUS_BUFFER_ALLOCATED)
	{
		if ((tempStatus = META_MEM_FREE(masterConHandle, (void **)(&pBufferDesc->pBuffer))) != META_SUCCESS)
		{
			status = tempStatus;
		}
		/*
		  We remove the allocated buffer flag even if we failed
		 */
		pFileMasterDesc->recResources &= ~REC_RESOURCES_STATUS_BUFFER_ALLOCATED;
	}
	else
	{
		META_PRINT_DEBUG_2( "MetaCloseRecordBuffer(c=0x%lx,b=%u): No buffer allocated!",
					  masterConHandle,
				      contextBuffer);
	}

	/*
	  No need for the master context so indicate that the master descriptor is inactive
	 */
	if(   masterConInfo.contextModes & META_RECORD_MODE
	   && masterConInfo.playbackCounter == 1)
	{
		pFileMasterDesc->masterConHandle = META_NULL_HANDLE;
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaClosePlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaClosePlayBuffer");

	META_STATUS				status;
	META_STATUS				tempStatus;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_MODES			fileActiveModes;
	unsigned int			currentFile;
	unsigned int			previousFile;
	XBOOL					bNoPreviousFile;
	XBOOL					bIsOldFormat;

	bNoPreviousFile = XFALSE;
	bIsOldFormat	= XTRUE;

	/*
	  Get pointers to the File Descriptor and Buffer Descriptor, returning
	  failure status on error.
	 */
	if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
	{
		return(status);
	}
	pBufferDesc = &pFilePlayDesc->playbackBuffer;

	/*
	  If trying to close the buffer but it was not allocated return error.
	 */
	if (pFilePlayDesc->playConHandle == META_NULL_HANDLE)
	{
		META_PRINT_ERROR_2( "MetaClosePlayBuffer(con=0x%lx, buf=%u): Not open for playback!",
					  playConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get File Master Descriptor, returning failure status on error.
	 */
	if ((status = getFileMasterDesc(playConInfo.masterConHandle,
									contextBuffer,
									&pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  In old format the master descriptor data is used whereas in the new
	  format the play descriptor data is used.
     */
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				&& (IS_BUFFER_OLD_FORMAT(contextBuffer))
		   )
	  )
	{
		currentFile		= pFileMasterDesc->currentFile;
		previousFile	= pFileMasterDesc->previousFile;
	}
	else
	{
		bIsOldFormat	= XFALSE;
		currentFile		= pFilePlayDesc->currentFile;
		previousFile	= pFilePlayDesc->previousFile;
		if (previousFile == META_INVALID_MBLOCK_NUM)
		{
			bNoPreviousFile = XTRUE;
		}
	}

	META_PRINT_DEBUG_2( "MetaClosePlayBuffer(c=0x%lx,b=%u): Closing Read file(s).",
				  playConHandle,
				  contextBuffer);

	if (pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_FILE_OPENED)
	{
		if ((tempStatus = MetaCloseReadFile(playConHandle,
											contextBuffer,
											currentFile,
											XFALSE)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		/*
		  In old format, in order to know whether there is a previous file, we get
		  the previous file's active modes.
		 */
		fileActiveModes = META_FILE_MODE_NULL;
		if (bIsOldFormat == XTRUE)
		{
			if ((tempStatus = MetaGetFilePlayActiveModes(playConHandle,
														 contextBuffer,
														 pFileMasterDesc->previousFile,
														 &fileActiveModes)) != META_SUCCESS)
			{
				status = tempStatus;
			}
		}
		if(	  (	  (bIsOldFormat == XTRUE)
			   && (fileActiveModes != META_FILE_MODE_NULL)
			  )
		   || (	  (bIsOldFormat == XFALSE)
			   && (bNoPreviousFile == XFALSE)
			  )
		 )
		{
			if ((tempStatus = MetaCloseReadFile(playConHandle,
												contextBuffer,
												previousFile,
												XFALSE)) != META_SUCCESS)
			{
				status = tempStatus;
			}
		}

		/*
		  Closing the aux file, there is an aux file only for files in new
		  format
		*/
		if (pFilePlayDesc->auxFile != META_INVALID_MBLOCK_NUM)
		{
			META_PRINT_DEBUG_3  (
				"MetaClosePlayBuffer(c=0x%lx,b=%u): Closing Aux file %u.",
				playConHandle,
				contextBuffer,
				pFilePlayDesc->auxFile);

			tempStatus = MetaCloseReadFile(playConHandle,
										   contextBuffer,
										   pFilePlayDesc->auxFile,
										   XTRUE);

			pFilePlayDesc->auxFile = META_INVALID_MBLOCK_NUM;
			if (tempStatus != META_SUCCESS)
			{
				status = tempStatus;
			}
		}

		/*
		  We remove the open file flag even if we failed
		 */
		pFilePlayDesc->playResources &= ~PLAY_RESOURCES_STATUS_FILE_OPENED;
	}
	else
	{
		META_PRINT_FATAL_2( "MetaClosePlayBuffer(P.con=0x%lx, buf=%u): No file opened!",
					  playConHandle,
					  contextBuffer);
	}

	/*
	  Release the buffer (if any).  Continue, even if error.
	 */
	if (pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_BUFFER_ALLOCATED)
	{
		if ((tempStatus = META_MEM_FREE(playConHandle, (void **)(&pBufferDesc->pBuffer))) != META_SUCCESS)
		{
			status = tempStatus;
		}
		/*
		  We remove the allocated buffer flag even if we failed
		 */
		pFilePlayDesc->playResources &= ~PLAY_RESOURCES_STATUS_BUFFER_ALLOCATED;
	}
	else
	{
		META_PRINT_FATAL_2( "MetaClosePlayBuffer(P.con=0x%lx, buf=%u): No buffer allocated!",
					  playConHandle,
					  contextBuffer);
	}

	/*
	  Indicate that the playback descriptor is inactive
	 */
	pFilePlayDesc->playConHandle = META_NULL_HANDLE;

	/*
       No need for the master context so indicate that the master descriptor is
       inactive
       case 1:There is only one playback and no recording
       case 2:This is the play buffer of the PECM conversion and there is no
       active playback. This is done since there is no record buffer for
       this file and the master decriptor should be inactivated.
	 */
    if(    (    !(masterConInfo.contextModes & META_RECORD_MODE)
             && (masterConInfo.playbackCounter == 1))
       || (   (masterConInfo.contextModes & META_RECORD_MODE)
           && (masterConInfo.playbackCounter == 1)
           && (playConHandle == masterConInfo.playConHandle)
           && (pFileMasterDesc->recResources == REC_RESOURCES_STATUS_UNDEFINED))
     )
	{
		pFileMasterDesc->masterConHandle = META_NULL_HANDLE;
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaBufIsRecordBufferAllocated   (META_CONTEXT           masterConHandle,
                                              META_CONTEXT_FILE      contextBuffer,
                                              XBOOL                 *pBufferAllocated)
{
	META_STATUS				status;
	FILE_MASTER_DESC	   *pFileMasterDesc;

    (*pBufferAllocated) = XFALSE;

	/*
      Get File Master Descriptor, returning failure status on error.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
        return(status);
	}

	/*
      check the master context handle was allocated.
      If the buffer was not allocated the master context may not be initialized
	 */
	if (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
	{
        return(META_SUCCESS);
	}

    /*
      check if there is any kind of allocated resource
    */
    if (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_UNDEFINED)
	{
        (*pBufferAllocated) = XTRUE;
    }

    return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaBufDeleteBufferByDir(META_FILE_DIR   directoryHandle,
									 META_CONTEXT_FILE   contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaBufDeleteBufferByDir");

	META_STATUS		status;
	META_STATUS     primStatus;
	META_STATUS		secStatus;
	unsigned int    primaryFileNum;
	unsigned int	secondaryFileNum;
	XBOOL           bNoPrimFile;
	XBOOL           bNoSecondFile;

	status			= META_SUCCESS;
	bNoPrimFile		= XFALSE;
	bNoSecondFile	= XFALSE;

	META_PRINT_DEBUG_2(
				  "MetaBufDeleteBufferByDir(dir=%s, buf=%u)",
				  (char*)directoryHandle,
				  contextBuffer);

	/*
	  YR TBD : This code assumes that index file is in the new format.
	  		  We need to verify that in case index/var file is in old format,
	  		  the old delete scope will be active.
	*/
	if (IS_BUFFER_OLD_FORMAT(contextBuffer))
	{

		primaryFileNum = META_BUFFER_FILE_NUM(contextBuffer, 1);

		primStatus = MetaDeleteFileByDir(directoryHandle,
										 contextBuffer,
										 primaryFileNum);

		if (primStatus == META_FAIL_FILE_NOT_FOUND)
		{
			bNoPrimFile = XTRUE;
		}
		else if(primStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_3(
						  "Error in MetaBufDeleteBufferByDir(dir=%s, primary file=%d): "
						  "MetaDeleteFileByDir returned status=%d",
						  (char*)directoryHandle,
						  primaryFileNum,
						  primStatus);

			status = primStatus;
		}

		secondaryFileNum = META_BUFFER_FILE_NUM(contextBuffer, 0);

		secStatus = MetaDeleteFileByDir(directoryHandle,
										contextBuffer,
										secondaryFileNum);

		if (secStatus == META_FAIL_FILE_NOT_FOUND)
		{
			bNoSecondFile = XTRUE;
		}
		else if(secStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_3(
						  "Error in MetaBufDeleteBufferByDir(dir=%s, secondary "
						  "file=%d): MetaDeleteFileByDir returned status=%d",
						  (char*)directoryHandle,
						  secondaryFileNum,
						  secStatus);

			status = secStatus;
		}

		if(   (bNoPrimFile == XTRUE)
		   && (bNoSecondFile == XTRUE))
		{
			META_PRINT_WARN_2(
				"metaBufDeleteBuffer(dir=%s, contextBuffer=%d): no files",
				(char*)directoryHandle,
				contextBuffer);
		}
	}
	else /* This is new buffer format */
	{
		status = MetaDeleteNewFileByDir(directoryHandle, contextBuffer);
	}

	return(status);
}

/*============================================================================*/
META_STATUS MetaBufDeleteFile(META_CONTEXT		masterConHandle,
							     META_CONTEXT_FILE	contextBuffer)
{
	META_STATUS		status;

	/* Assumes old format - deletes the primary file of the given type */

	status = MetaDeleteFile(masterConHandle,
							contextBuffer,
							META_BUFFER_FILE_NUM(contextBuffer,1));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaBufDeleteGcFiles(META_CONTEXT		masterConHandle,
								 META_CONTEXT_FILE  contextBuffer,
								 META_MBLOCK_NUM	startGcMblock,
								 META_MBLOCK_NUM	endGcMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaBufDeleteGcFiles");

	unsigned int			i;
	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO		masterConInfo;
	FILE_MASTER_DESC	   *pFileMasterDesc;


	META_PRINT_DEBUG_4(
				  "MetaBufDeleteGcFiles masterConHandle=0x%lx, contextBuffer=%u GC files[%u:%u]",
				  masterConHandle,
				  contextBuffer,
				  startGcMblock,
				  endGcMblock);

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaBufDeleteGcFiles : MetaUtlGetMasterContextInfo returns"
			" metaStatus=%u, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);
	}

	/*
	  Get a pointer to the File Master Descriptor.
	*/

	metaStatus = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc);
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
			"MetaBufDeleteGcFiles : getFileMasterDesc returns"
			" metaStatus=%u, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);
	}

	/*
	  We need to validate that all files was closed before delete them.
	  The record buffers validation is done here, and the play buffers files closing
	  are managed by calling updatePlayFiles routine in
	  MetaBufUpdatePlayBeforeGc routine.
	*/
	if (META_SUCCESS == metaStatus)
	{
		/*
		current file can not be deleted if we are in recording and the
		recording is running. However in truncate we might want to delete
		the last=current file and it is OK since we are not in running state
		*/
		if(		(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
			&&	(masterConInfo.recordState == META_RECORD_STATE_RUNNING)
			)
		{
			/*
			  In case the connection is opened also for recording
			  and we are trying to delete the current recording mblock
			  raised a FATAL.
			*/
			if( 	(pFileMasterDesc->currentFile <= endGcMblock)
				&&	(pFileMasterDesc->currentFile >= startGcMblock)
			  )
			{
				META_PRINT_FATAL_3(
				"MetaBufDeleteGcFiles : masterConHandle=0x%lx"
				"trying to delete current recording mblock"
				"pFileMasterDesc->previousFile=%u,  pFileMasterDesc->currentFile=%u",
				masterConHandle,
				pFileMasterDesc->previousFile,
				pFileMasterDesc->currentFile);

				META_ASSERT;
			}

			/*
			  In case the connection is opened also for recording
			  and we are trying to delete the previous mblock
			  close it, since anyway we are not using it.
			  OHAD TBD - is our assumption is OK ?

			  The data from previous file wasn't exist sin the buffer
			  since we are flushing it when refreshing the mblock.
			*/
			if(		(pFileMasterDesc->previousFile != META_INVALID_MBLOCK_NUM)
				&&	(pFileMasterDesc->previousFile <= endGcMblock)
				&&	(pFileMasterDesc->previousFile >= startGcMblock)
			  )
			{
				metaStatus = MetaCloseWriteFile(masterConHandle,
												contextBuffer,
												pFileMasterDesc->previousFile,
												XFALSE);
				if(META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_5(
					"MetaBufDeleteGcFiles : masterConHandle=0x%lx, contextBuffer=%u"
					" MetaCloseWriteFile failed status=%u, "
					"pFileMasterDesc->previousFile=%u,  pFileMasterDesc->currentFile=%u",
					masterConHandle,
					contextBuffer,
					metaStatus,
					pFileMasterDesc->previousFile,
					pFileMasterDesc->currentFile);
				}

				pFileMasterDesc->previousFile = META_INVALID_MBLOCK_NUM;
				/*
					CQ417581: When previousFile is META_INVALID_MBLOCK_NUM,
					baseOffset must equal currentBase
				*/
				pFileMasterDesc->baseOffset = pFileMasterDesc->currentBase;

				META_PRINT_TRACE_3(
					"MetaBufDeleteGcFiles : masterConHandle=0x%lx, contextBuffer=%u"
					"set previousFile = META_INVALID_MBLOCK_NUM, current=%u",
					masterConHandle,
					contextBuffer,
					pFileMasterDesc->currentFile);
			}

			if( 	(pFileMasterDesc->auxFile != META_INVALID_MBLOCK_NUM)
				&&	(pFileMasterDesc->auxFile <= endGcMblock)
				&&	(pFileMasterDesc->auxFile >= startGcMblock)
			  )
			{
				metaStatus = MetaCloseWriteFile(masterConHandle,
												contextBuffer,
												pFileMasterDesc->auxFile,
												XTRUE);
				if(META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_1(
					"MetaBufDeleteGcFiles : masterConHandle=0x%lx"
					"trying to delete auxFile recording mblock",
					masterConHandle);
				}

				pFileMasterDesc->auxFile = META_INVALID_MBLOCK_NUM;
			}
		}
		else
		{
			/*
			  In case actionType is GC ONLY and the one of the
			  record buffers is INSIDE the delete range,
			  we must close it, in order to delete the mblock.
			  NOTE that this record buffer will not be in use from now
			  till closing the connection.
			*/
			if(		(pFileMasterDesc->currentFile != META_INVALID_MBLOCK_NUM)
				&&	(pFileMasterDesc->currentFile <= endGcMblock)
				&&	(pFileMasterDesc->currentFile >= startGcMblock)
			  )
			{
				metaStatus = MetaCloseWriteFile(masterConHandle,
												contextBuffer,
												pFileMasterDesc->currentFile,
												XFALSE);

				pFileMasterDesc->currentFile = META_INVALID_MBLOCK_NUM;
				META_PRINT_TRACE_3(
					"MetaBufDeleteGcFiles : masterConHandle=0x%lx, contextBuffer=%u"
					"set currentFile = META_INVALID_MBLOCK_NUM, PrevFile=%u",
					masterConHandle,
					contextBuffer,
					pFileMasterDesc->previousFile);
			}

			if( 	(pFileMasterDesc->previousFile	!= META_INVALID_MBLOCK_NUM)
				&&	(pFileMasterDesc->previousFile <= endGcMblock)
				&&	(pFileMasterDesc->previousFile >= startGcMblock)
			  )
			{
				metaStatus = MetaCloseWriteFile(masterConHandle,
												contextBuffer,
												pFileMasterDesc->previousFile,
												XFALSE);

				pFileMasterDesc->previousFile = META_INVALID_MBLOCK_NUM;

				META_PRINT_TRACE_3(
					"MetaBufDeleteGcFiles : masterConHandle=0x%lx, contextBuffer=%u"
					"set previousFile = META_INVALID_MBLOCK_NUM, current=%u",
					masterConHandle,
					contextBuffer,
					pFileMasterDesc->currentFile);
			}

			if( 	(pFileMasterDesc->auxFile != META_INVALID_MBLOCK_NUM)
				&&	(pFileMasterDesc->auxFile <= endGcMblock)
				&&	(pFileMasterDesc->auxFile >= startGcMblock)
			  )
			{
				metaStatus = MetaCloseWriteFile(masterConHandle,
												contextBuffer,
												pFileMasterDesc->auxFile,
												XTRUE);

				pFileMasterDesc->auxFile = META_INVALID_MBLOCK_NUM;
			}

			/*
			  In case all recording files was closed, remove open file bit
			*/
			if(		(pFileMasterDesc->currentFile == META_INVALID_MBLOCK_NUM)
				&&	(pFileMasterDesc->previousFile == META_INVALID_MBLOCK_NUM)
				&&	(pFileMasterDesc->auxFile == META_INVALID_MBLOCK_NUM)
			  )
			{
				pFileMasterDesc->recResources &= ~REC_RESOURCES_STATUS_FILE_OPENED;
			}
		}
	}


	for (i = startGcMblock; i <= endGcMblock; i++)
	{
		metaStatus = MetaDeleteFile(masterConHandle, contextBuffer,	i);
	}

	if(META_FAIL_FILE_NOT_FOUND == metaStatus)
	{
		metaStatus = META_SUCCESS;
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaBufUpdateMstrFilesAfterGcEndFile(META_CONTEXT		masterConHandle,
												 META_CONTEXT_FILE  contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaBufUpdateMstrFilesAfterGcEndFile");

	META_STATUS					metaStatus;
	FILE_MASTER_DESC			*pFileMasterDesc;
	META_FILE_MODES				fileActiveModes;

	metaStatus = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc);
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
			"MetaBufUpdateMstrFilesAfterGcEndFile : getFileMasterDesc returns"
			" metaStatus=%u, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);
	}
	else
	{
		/*
			If there's a Previous File, close it there is no current file since
			we GC at end of file.
			In order to know whether there is a previous file, we get the previous
			file's active modes.
		*/
		metaStatus = MetaGetFileMasterActiveModes(masterConHandle,
												   contextBuffer,
												   pFileMasterDesc->previousFile,
												   &fileActiveModes);

		if (	(META_SUCCESS == metaStatus)
			&&  (pFileMasterDesc->recResources & REC_RESOURCES_STATUS_FILE_OPENED)
			&&  (fileActiveModes != META_FILE_MODE_NULL)
			&&  (META_INVALID_MBLOCK_NUM != pFileMasterDesc->previousFile)
			)
		{
			metaStatus = MetaCloseWriteFile(masterConHandle,
				contextBuffer,
				pFileMasterDesc->previousFile,
				XFALSE);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_4(
					"MetaBufUpdateMstrFilesAfterGcEndFile : MetaCloseWriteFile returns"
					" metaStatus=%u, masterConHandle=0x%lx (conBuffer=%u, file=%u)",
					metaStatus,
					masterConHandle,
					contextBuffer,
					pFileMasterDesc->previousFile);
			}
		}
	}
	if (META_SUCCESS == metaStatus)
	{
		metaStatus = openAppendOldFilesNewFormat(masterConHandle,
												contextBuffer,
												pFileMasterDesc);
		if (META_SUCCESS == metaStatus)
		{
			pFileMasterDesc->recResources |= REC_RESOURCES_STATUS_FILE_OPENED;
			pFileMasterDesc->recordBuffer.startOffset = pFileMasterDesc->nextWriteStart;
			pFileMasterDesc->recordBuffer.endOffset	  = pFileMasterDesc->nextWriteStart;
		}
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}
	}

	return(metaStatus);
}
#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaBufBackupFile(META_CONTEXT			masterConHandle,
						      META_CONTEXT_FILE		srcContextBuffer,
						      META_CONTEXT_FILE		dstContextBuffer,
							  META_CONTEXT_FILE		tmpContextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaBufBackupFile");

	META_STATUS				metaStatus;
	unsigned int			srcContextFile;
	unsigned int			dstContextFile;
	unsigned int	        tempContextFile;
	XBOOL					bTmpFileCreated;

	META_PRINT_DEBUG_4(
		         "MetaBufBackupFile(con=%lu, src=%d, dest=%d, temp=%d)",
				 masterConHandle,
				 srcContextBuffer,
				 dstContextBuffer,
				 tmpContextBuffer);



	srcContextFile		= META_BUFFER_FILE_NUM(srcContextBuffer,1);
	dstContextFile		= META_BUFFER_FILE_NUM(dstContextBuffer,1);
	tempContextFile		= META_BUFFER_FILE_NUM(tmpContextBuffer,1);

	/* Copy source file to temporary destination file */
	metaStatus = backupFile (masterConHandle,
							srcContextBuffer,
							tmpContextBuffer,
							&bTmpFileCreated);


	if (	(metaStatus == META_SUCCESS)
		&&	(XTRUE == bTmpFileCreated)
		)
	{
		metaStatus = MetaBackupFile (masterConHandle,
									 tmpContextBuffer,
									 tempContextFile,
									 dstContextBuffer,
									 dstContextFile);
	}
	if(XFALSE == bTmpFileCreated)
	{
		/*
			delete the destination file in case we couldn't create the tmp file
		*/
		MetaDeleteFile(masterConHandle,dstContextBuffer, dstContextFile);
	}

    return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaBufRecoverFileByDir(META_FILE_DIR		directoryHandle,
									META_CONTEXT_FILE	srcContextBuffer,
									META_CONTEXT_FILE	dstContextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaBufRecoverFileByDir");

    META_STATUS         metaStatus;
	unsigned int		srcContextFile;
	unsigned int		dstContextFile;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_2(
		"MetaBufRecoverFileByDir: src=%d, dest=%d",
		srcContextBuffer,
		dstContextBuffer);

	if (metaStatus == META_SUCCESS)
	{
		/* Assumes old format - recovers the primary file of the given type */

		srcContextFile	= META_BUFFER_FILE_NUM(srcContextBuffer,1);
		dstContextFile	= META_BUFFER_FILE_NUM(dstContextBuffer,1);

		metaStatus = MetaRecoverFileByDir(directoryHandle,
										  srcContextBuffer,
										  srcContextFile,
										  dstContextBuffer,
										  dstContextFile);
	}

	return (metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaBufCopyFile(META_CONTEXT			masterConHandle,
							META_CONTEXT_FILE		srcContextBuffer,
							META_CONTEXT_FILE		dstContextBuffer,
							unsigned int			srcContextFile,
							unsigned int			dstContextFile,
							XBOOL					bSrcPrimary,
							XULONG					srcFileLength)
{
	META_DEBUG_DEFINE_FUNC("MetaBufCopyFile");

	META_STATUS         	metaStatus;
	META_CONTEXT_FILE		bPrimaryContextBuffer;
	FILE_MASTER_DESC		*pFileMasterDesc;
	BUFFER_DESC				*pBufferDesc;

	META_PRINT_DEBUG_2(
					"MetaBufCopyFile: src=%d, dest=%d",
					srcContextBuffer,
					dstContextBuffer);

	if (bSrcPrimary == XTRUE)
	{
		bPrimaryContextBuffer = srcContextBuffer;
	}
	else
	{
		bPrimaryContextBuffer = dstContextBuffer;
	}

	/*	Get a pointer to the File Descriptor	*/
	metaStatus = getFileMasterDesc(masterConHandle, bPrimaryContextBuffer, &pFileMasterDesc);

	if (metaStatus == META_SUCCESS)
	{
		pBufferDesc = &pFileMasterDesc->recordBuffer;
		/*	The Record Buffer should already be allocated - should not be NULL	*/
		if(pBufferDesc == NULL)
		{
			META_PRINT_DEBUG_2(	"MetaBufCopyFile: (con=0x%lx, buf=%u): The Record Buffer is NOT allocated yet!",
								masterConHandle,
								bPrimaryContextBuffer);
			metaStatus = META_FAILURE;
		}
		else
		{
			if (pBufferDesc->totalWidth == 0)
			{
				META_PRINT_DEBUG_2(	"MetaBufCopyFile: (con=0x%lx, buf=%u): The Record Buffer totalWidth is zero!",
					masterConHandle,
					bPrimaryContextBuffer);
				metaStatus = META_FAILURE;
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = copySrcFileToDstFile(masterConHandle,
										  srcContextBuffer,
										  dstContextBuffer,
										  srcContextFile,
										  dstContextFile,
										  pBufferDesc->totalWidth,
										  srcFileLength);
	}

	return (metaStatus);
}
#endif

/*===========================================================================*/
META_STATUS MetaBufUpdatePlayBeforeGc(META_CONTEXT			playConHandle,
									  META_CONTEXT			masterConHandle,
									  META_CONTEXT_FILE		contextBuffer,
									  META_MBLOCK_NUM		startGcMblock,
									  META_MBLOCK_NUM		endGcMblock,
									  META_FILE_OFF			startGcOffset,
									  META_FILE_OFF			endGcOffset,
									  META_GC_PLAY_POSITION	gcPlayPosition,
									  META_FILE_OFF			validOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaBufUpdatePlayBeforeGc");

	META_STATUS			metaStatus;
	META_STATUS			tmpStatus;
	FILE_PLAY_DESC		*pFilePlayDesc;
	FILE_MASTER_DESC	*pFileMasterDesc;
	XI64				newStartOffset;
	XI64				newEndOffset;
	XBOOL				bResetBuf;


#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_6(
		"MetaBufUpdatePlayBeforeGc(playConHandle=0x%lx, massetConHandle=0x%lx, "
		"buf=%u, gcPlayPosition=%d, startGcOffset=%s, endGcOffset=%s",
				  playConHandle,
				  masterConHandle,
				  contextBuffer,
				  gcPlayPosition,
				  MetaUtlXi64ToHex(startGcOffset, hex64Buffer),
				  MetaUtlXi64ToHex(endGcOffset, hex64Buffer2));

	bResetBuf = XFALSE;

	metaStatus = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getFileMasterDesc(	masterConHandle, contextBuffer, &pFileMasterDesc);
	}

	if (META_SUCCESS == metaStatus)
	{
		XI64Set(&newStartOffset, &(pFilePlayDesc->playbackBuffer.startOffset));
		XI64Set(&newEndOffset, &(pFilePlayDesc->playbackBuffer.endOffset));

		META_PRINT_DEBUG_4(
					  "MetaBufUpdatePlayBeforeGc(playConHandle=0x%lx, buf=%u,"
					  " curStartWin=%s, curEndWin=%s",
					  playConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(newStartOffset, hex64Buffer),
					  MetaUtlXi64ToHex(newEndOffset, hex64Buffer2));

		/*
		the current position is not defined so just make sure that the buffer
		does not contain the hole
		*/

		/*if the gc start is > playback start*/
		if (XI64GR(&startGcOffset, &newStartOffset))
		{
			/*if the    (gc start <= END buffer < end gc)  set it to gc start since the buffer is exclusive*/
			if(		(XI64GE(&newEndOffset, &startGcOffset))
				&&	(XI64GR(&endGcOffset, &newEndOffset)))
				/*since the end off the buffer is exclusive it is GE*/
			{
				/*end offset of buffer is exclusive so set the hole start as its end*/
				XI64Set(&newEndOffset, &startGcOffset);
				META_PRINT_DEBUG_1(
							  "Sets newEndOffset=%s",
							  MetaUtlXi64ToHex(newEndOffset, hex64Buffer));
			}
			else if (XI64GR(&newEndOffset, &endGcOffset))
			{
				/*the buffer includes all the hole so update according to the play position*/
				switch (gcPlayPosition)
				{
				case META_GC_PLAY_POSITION_UNDEF:
					bResetBuf = XTRUE;
					break;
				case META_GC_PLAY_POSITION_BEFORE_GC:
					XI64Set(&newEndOffset, &startGcOffset);
					META_PRINT_DEBUG_1(
								  "Sets newEndOffset=%s",
								  MetaUtlXi64ToHex(newEndOffset, hex64Buffer));
					break;
				case META_GC_PLAY_POSITION_AFTER_GC:
					XI64Set(&newStartOffset, &endGcOffset);
					/*add one since endGcOffset is inclusive*/
					XI64Add(&newStartOffset,
						&newStartOffset,
						&One64);
					META_PRINT_DEBUG_1(
								  "Sets newStartOffset=%s",
								  MetaUtlXi64ToHex(newStartOffset, hex64Buffer));
					break;
				default :
					META_PRINT_ERROR_3(
						"MetaBufUpdatePlayBeforeGc(con=0x%lx, buf=%u):"
						" gcPlayPosition=%u, not supported",
						playConHandle,
						contextBuffer,
						gcPlayPosition);
					break;
				}
			}
		}
		else if (XI64GR(&newEndOffset, &endGcOffset))
		{
			/*in case the start <= endGcOffset is in the hole and the end not, set start = end gc hole+1*/
			if (XI64GE(&endGcOffset, &newStartOffset))
			{
				XI64Set(&newStartOffset, &endGcOffset);
				XI64Add(&newStartOffset,
					&newStartOffset,
					&One64);
				/*
					if the newStartOffset+1 >= end of the file,
					set the buffer to valid offset.
					It could happend if the original offset was at the end of file.
				*/
				if (XI64GE(&newStartOffset,&(pFileMasterDesc->nextWriteStart)))
				{
					bResetBuf = XTRUE;
				}
				else
				{
					META_PRINT_DEBUG_1(
						"Sets newStartOffset=%s",
						MetaUtlXi64ToHex(newStartOffset, hex64Buffer));
				}
			}

		}
		else /*all the buffer is in the GC hole set the buffer start & end to valid offset*/
		{
			bResetBuf = XTRUE;
		}
	}

	/* sanity - verifying that the buffer is in the file */
	if	(	(bResetBuf == XFALSE)
		&&	(XI64GE(&newStartOffset,&(pFileMasterDesc->nextWriteStart))))
	{
		META_PRINT_ERROR_2("buffer start (%s) is after file end (%s)",
			MetaUtlXi64ToHex(newStartOffset, hex64Buffer),
			MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer2));

		bResetBuf = XTRUE;
	}

	if (bResetBuf == XTRUE)
	{
		XI64Set(&newStartOffset, &validOffset);
		META_PRINT_DEBUG_1(
			"Sets newStartOffset=%s",
			MetaUtlXi64ToHex(newStartOffset, hex64Buffer));
		XI64Set(&newEndOffset, &validOffset);
		META_PRINT_DEBUG_1(
			"Sets newEndOffset=%s",
			MetaUtlXi64ToHex(newEndOffset, hex64Buffer));
	}

	/*
	  updatePlayFiles received windowEnd exclusive (so it will be decremented by one).
	  We are incrementing windowEnd, in case it is equal to windowStart,
	  in order to prevent openning of deleted file
	*/
	if(XI64Equal(&newStartOffset,&newEndOffset))
	{
		XI64Add(&newEndOffset, &newEndOffset, &One64);
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = updatePlayFiles(pFilePlayDesc,
									 newStartOffset,
									 newEndOffset);
	}

	/*
	  In case the aux file intended to be deleted, close it.
	*/
	if(		(pFilePlayDesc->auxFile >= startGcMblock)
		&&	(pFilePlayDesc->auxFile <= endGcMblock)
	  )
	{
		tmpStatus = MetaCloseReadFile(
								pFilePlayDesc->playConHandle,
								pFilePlayDesc->contextBuffer,
								pFilePlayDesc->auxFile,
								XTRUE);

		if(META_SUCCESS == tmpStatus)
		{
			META_PRINT_DEBUG_0(
			  	"pFilePlayDesc->auxFile have been set to META_INVALID_MBLOCK_NUM");
			pFilePlayDesc->auxFile = META_INVALID_MBLOCK_NUM;
		}
		else
		{
			META_PRINT_ERROR_1(
						 "MetaCloseReadFile failed, tmpStatus[%s]",
						 MetaUtlStatusToString(tmpStatus));

			/*
			  Save the first error occurrence for returning
			*/
			if(META_SUCCESS == metaStatus)
			{
				metaStatus = tmpStatus;
			}
		}
	}

	return(metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaBufGetFileLengthByDir (META_FILE_DIR		directoryHandle,
									   META_CONTEXT_FILE	contextBuffer,
									   META_FILE_OFF	   *pFileLength)
{
	META_STATUS         metaStatus;
	unsigned int		contextFile;

	contextFile	= META_BUFFER_FILE_NUM(contextBuffer,1);

	metaStatus = MetaGetFileLengthByDir(directoryHandle,
									    contextBuffer,
										contextFile,
									    pFileLength);

	return (metaStatus);
}


#endif

/*===========================================================================*/
META_STATUS MetaBufUpdateCurrentBase (META_CONTEXT		masterConHandle,
								   META_CONTEXT_FILE	contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaBufUpdateCurrentBase");

	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	FILE_MASTER_DESC			*pFileMasterDesc;
	FILE_PLAY_DESC				*pFilePlayDesc;
	META_MIT_ASSIGN_MBLOCK		lastAssignMblock;
	META_MIT_INDEX_MBLOCK		lastIndexMblock;
	unsigned int				lastFile;
	META_FILE_OFF				lastBase;
	META_FILE_OFF				baseGap;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif



	metaStatus = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc);
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3(
			"MetaBufUpdateCurrentBase : getFileMasterDesc returns"
			" metaStatus=%u, masterConHandle=0x%lx, conBuffer=%d",
			metaStatus,
			masterConHandle,
			contextBuffer);
	}
	else
	{
		/*
		Get the file last two files
		*/
		if (IS_ASSIGN_MBLOCK(contextBuffer))
		{
			metaStatus = MetaMitGetLastAssignMblockByMaster(
													masterConHandle,
													META_MIT_ATTRIBUTE_UNDEFINED,
													META_MIT_ATTRIBUTE_WAS_GCED,
													&lastAssignMblock);

			if (	(metaStatus == META_SUCCESS)
				&&	(lastAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
				)
			{
				lastFile	= lastAssignMblock.mblockNum;
				lastBase	= MetaMitGetFirstOffsetInAssignMblock(
															contextBuffer,
															&lastAssignMblock);
			}
			else
			{
				META_PRINT_ERROR_4(
					"MetaBufUpdateCurrentBase : MetaMitGetLastAssignMblockByMaster"
					" returns metaStatus=%u, masterConHandle=0x%lx,"
					" lastAssignMblocknum=%u, conBuff=%d",
					metaStatus,
					masterConHandle,
					lastAssignMblock.mblockNum,
					contextBuffer);
				if (META_SUCCESS == metaStatus)
				{
					metaStatus = META_FAILURE;
				}

			}
		}
		else
		{
			metaStatus = MetaMitGetLastIndexMblockByMaster(
													masterConHandle,
													META_MIT_ATTRIBUTE_UNDEFINED,
													META_MIT_ATTRIBUTE_WAS_GCED,
													&lastIndexMblock);

			if (	(metaStatus == META_SUCCESS)
				&&	(lastIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
				)
			{
					lastFile			= lastIndexMblock.mblockNum;
					lastBase			= lastIndexMblock.firstIndexFileOff;
			}
			else
			{
				META_PRINT_ERROR_4(
					"MetaBufUpdateCurrentBase : MetaMitGetLastIndexMblockByMaster returns"
					" metaStatus=%u, masterConHandle=0x%lx, lastIndexMblockNum=%u conBuff=%d",
					metaStatus,
					masterConHandle,
					lastIndexMblock.mblockNum,
					contextBuffer);
				if (META_SUCCESS == metaStatus)
				{
					metaStatus = META_FAILURE;
				}


			}
		}
	}

	if(META_SUCCESS == metaStatus)
	{
		if (pFileMasterDesc->currentFile == lastFile)
		{
			/* it is assumed that the new offset is GE to the previous*/
			XI64Sub(&baseGap, &lastBase, &pFileMasterDesc->currentBase);
			if (XI64GE(&(pFileMasterDesc->recordBuffer.startOffset),
					   &(pFileMasterDesc->currentBase)))
			{
				/*update the start offset of the buffer*/
				XI64Add(&(pFileMasterDesc->recordBuffer.startOffset),
						&(pFileMasterDesc->recordBuffer.startOffset),
						&baseGap);

				META_PRINT_DEBUG_3(
					"MetaBufUpdateCurrentBase: m.Con=0x%lx update startOffset=%s"
					" for contextBuffer=%d",
					masterConHandle,
					MetaUtlXi64ToHex(pFileMasterDesc->recordBuffer.startOffset, hex64Buffer),
					contextBuffer);
			}
			if (XI64GE(&(pFileMasterDesc->recordBuffer.endOffset),
					   &(pFileMasterDesc->currentBase)))
			{
				/*update the start offset of the buffer*/
				XI64Add(&(pFileMasterDesc->recordBuffer.endOffset),
						&(pFileMasterDesc->recordBuffer.endOffset),
						&baseGap);

				META_PRINT_DEBUG_3(
					"MetaBufUpdateCurrentBase: m.Con=0x%lx update endOffset=%s"
					" for contextBuffer=%d",
					masterConHandle,
					MetaUtlXi64ToHex(pFileMasterDesc->recordBuffer.endOffset, hex64Buffer),
					contextBuffer);
			}


			META_PRINT_DEBUG_4(
				"MetaBufUpdateCurrentBase: m.Con=0x%lx update currentBase=%s"
				" origCurrBase=%s, for contextBuffer=%d",
				masterConHandle,
				MetaUtlXi64ToHex(lastBase, hex64Buffer),
				MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer2),
				contextBuffer);

			pFileMasterDesc->currentBase = lastBase;

			/*
				Update the start offset of the last file in the file itself (the header)
			*/
			metaStatus = setHeaderOfLastFile(masterConHandle,
											 contextBuffer,
											 lastFile,
											 lastBase);
			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_DEBUG_3(
					"MetaBufUpdateCurrentBase: m.Con=0x%lx setHeaderOfLastFile"
					" status=%d, for contextBuffer=%d",
					masterConHandle,
					metaStatus,
					contextBuffer);
			}


			/*
				Now go thru all the relevant playbacks and update the currentBase accordingly
			*/

			contextOff = 0;
			tempStatus = MetaUtlGetNextPlayContext(masterConHandle,
												   &contextOff,
												   &playConHandle);

			while(	 (metaStatus == META_SUCCESS)
				  && (tempStatus == META_SUCCESS)
				 )
			{
				if (playConHandle != META_NULL_HANDLE)
				{
					metaStatus = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);
					if (metaStatus == META_SUCCESS)
					{
						if (pFilePlayDesc->currentFile == lastFile)
						{
							META_PRINT_DEBUG_5(
								"MetaBufUpdateCurrentBase: m.Con=0x%lx p.Con=0x%lx update currentBase=%s"
								" origCurrBase=%s, for contextBuffer=%d",
								masterConHandle,
								playConHandle,
								MetaUtlXi64ToHex(lastBase, hex64Buffer),
								MetaUtlXi64ToHex(pFilePlayDesc->currentBase, hex64Buffer2),
								contextBuffer);

							pFilePlayDesc->currentBase = lastBase;
						}
					}
				}
				contextOff++;
				tempStatus = MetaUtlGetNextPlayContext(masterConHandle,
													   &contextOff,
													   &playConHandle);
			}
		}
		else
		{
			META_PRINT_ERROR_4(
							"MetaBufUpdateCurrentBase: m.Con=0x%lx, lastFile=%u !="
							" currentFile=%u, conBuffer=%d",
							masterConHandle,
							lastFile,
							pFileMasterDesc->currentFile,
							contextBuffer);
			metaStatus = META_FAILURE;

		}
	}
	return(metaStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * createOpenNewFile -- create a Context Buffer File
 *
 * This function creates a new Context Buffer File for recording.  The file is
 * opened for writing.
 *
 * The Primary File is created as the Current one.  The Secondary File, if it
 * existed before, is deleted.
 *
 * INPUTS
 *		masterConHandle			Master Context Handle
 *		masterConInfo			the master context info
 *		contextBuffer			type of Context Buffer
 *		baseOffset				offset of first data in buffer
 *		pFileMasterDesc			-> Context Buffer's Master File Descriptor
 *
 * OUTPUTS
 *		returns				META_SUCCESS if file created successfully,
 *							failure status if not
 *		pFileMasterDesc		the following fields are initialized
 *			currentFile
 *			previousFile
 *			baseOffset
 *			currentBase
 *			nextWriteStart
 *
 ******************************************************************************/
static META_STATUS createOpenNewFile (META_CONTEXT				masterConHandle,
									  MASTER_CONTEXT_INFO		masterConInfo,
									  META_CONTEXT_FILE			contextBuffer,
									  META_FILE_OFF				baseOffset,
									  FILE_MASTER_DESC		   *pFileMasterDesc)
{
	META_DEBUG_DEFINE_FUNC("createOpenNewFile");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK		assignMblock;
	META_MIT_INDEX_MBLOCK		indexMblock;

	metaStatus = META_SUCCESS;

	/*
	  The files should not be open.
	 */
	if (pFileMasterDesc->masterConHandle != META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "createOpenNewFile(con=0x%lx, buf=%u): Files already open!",
					  masterConHandle,
					  contextBuffer);
		metaStatus = META_FAIL_FILE_ALREADY_OPEN;
	}

	/*
	  The initial Current file will have the
		- Primary name if the base is 0; or
		- Secondary name if the base is not 0.
	  The previous file file have the other name.
	 */
	if (metaStatus == META_SUCCESS)
	{
		if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
			|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			    && (IS_BUFFER_OLD_FORMAT(contextBuffer))
			   )
		   )
		{
			if (XI64Equal0(&baseOffset))
			{
				pFileMasterDesc->currentFile	= META_BUFFER_FILE_NUM(contextBuffer,1);
				pFileMasterDesc->previousFile	= META_BUFFER_FILE_NUM(contextBuffer,0);
			}
			else
			{
				pFileMasterDesc->currentFile	= META_BUFFER_FILE_NUM(contextBuffer,0);
				pFileMasterDesc->previousFile	= META_BUFFER_FILE_NUM(contextBuffer,1);
			}
		}
		else
		{
			pFileMasterDesc->previousFile = META_INVALID_MBLOCK_NUM;

			if (IS_ASSIGN_MBLOCK(contextBuffer))
			{
				metaStatus = MetaMitGetLastAssignMblockByMaster(
										masterConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&assignMblock);

				if (metaStatus == META_SUCCESS)
				{
					pFileMasterDesc->currentFile = assignMblock.mblockNum;
				}
			}
			else
			{
				metaStatus = MetaMitGetLastIndexMblockByMaster(
										masterConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&indexMblock);

				if (metaStatus == META_SUCCESS)
				{
					pFileMasterDesc->currentFile = indexMblock.mblockNum;
				}
			}
		}
	}

	/*
	  Create the Current file and delete the Previous file, if it exists.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaCreateFileWrite(masterConHandle,
									     contextBuffer,
										 pFileMasterDesc->currentFile);
	}

	/*
	  If fileFormat is META_FILE_FORMAT_MULTIPLE then no
	  need to delete old files, since the names are not reused.
	*/
	if (   (metaStatus == META_SUCCESS)
		&& (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
	   )
	{
		metaStatus = MetaDeleteFile(masterConHandle,
									contextBuffer,
									pFileMasterDesc->previousFile);
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_FAIL_FILE_NOT_FOUND)
		)
	{
		/*
		  Write the Current File's base, if it isn't 0.
		 */
		metaStatus = META_SUCCESS;

		if (!XI64Equal0(&baseOffset))
		{
			metaStatus = writeFileHeader(masterConHandle,
										 contextBuffer,
										 pFileMasterDesc->currentFile,
										 baseOffset);
		}
	}

	/*
	  Initialize the remaining fields in the Descriptor.
	 */
	if (metaStatus == META_SUCCESS)
	{
		pFileMasterDesc->contextBuffer	= contextBuffer;
		pFileMasterDesc->baseOffset		= baseOffset;
		pFileMasterDesc->currentBase	= pFileMasterDesc->baseOffset;
		pFileMasterDesc->nextWriteStart	= pFileMasterDesc->baseOffset;
	}

	META_PRINT_TRACE_4(
		"createOpenNewFile(con=0x%lx, buf=%u): prev=%u, current=%u",
		masterConHandle,
		contextBuffer,
		pFileMasterDesc->previousFile,
		pFileMasterDesc->currentFile);

	return(metaStatus);
}


/******************************************************************************
 *
 * openOldFiles -- open existing Buffer Files
 *
 * This function opens existing files for a Record or Play Context Buffer, as
 * specified by a mode parameter.
 *
 * If the file(s) already are open for the other mode, they are simply reopened
 * in the mode specified.
 *
 * If the file(s) aren't open for the other mode, ...
 * 1) The Primary File and Secondary File (if it exists) are opened.
 * 2) Based on their lengths, the function determines which is the Current and
 *	  which is the Previous.
 * 3) The File Descriptor is initialized accordingly.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		masterConHandle			Master Context Handle
 *		playConHandle			Play Context Handle
 *		contextBuffer			type of Context Buffer
 *		openMode				META_RECORD_MODE or META_PLAY_MODE
 *		pFileMasterDesc 		-> Context Buffer's Master File Descriptor
 *
 * OUTPUTS
 *		returns				META_SUCCESS if file(s) opened successfully,
 *							failure status if not
 *		pFileMasterDesc		the following fields may be initialized or updated
 *			currentFile
 *			previousFile
 *			baseOffset
 *			currentBase
 *			nextWriteStart
 *
 ******************************************************************************/
static META_STATUS openOldFiles (META_CONTEXT			masterConHandle,
								 META_CONTEXT			playConHandle,
							     META_CONTEXT_FILE		contextBuffer,
								 META_CONTEXT_MODES		openMode,
							     FILE_MASTER_DESC	   *pFileMasterDesc)
{
	META_DEBUG_DEFINE_FUNC("openOldFiles");

	META_STATUS					metaStatus;
	unsigned int				primaryFileNum;
	unsigned int				secondaryFileNum;
	META_FILE_OFF				primaryEnd;
	META_FILE_OFF				secondaryEnd;
	META_FILE_OFF				primaryBase;
	META_FILE_OFF				secondaryBase;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/* Get the Master Context Info, returning failure on error */
	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If the files aren't open, look for files with the
	  Primary and Secondary names.  Set primaryEnd and secondaryEnd to the
	  lengths of those files (or Invalid if they don't exist).
	 */
	if (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
	{
		primaryFileNum = META_BUFFER_FILE_NUM(contextBuffer, 1);
		switch (metaStatus = MetaGetFileLength(masterConHandle, contextBuffer, primaryFileNum, &primaryEnd))
		{
		case META_SUCCESS:
			break;
		case META_FAIL_FILE_NOT_FOUND:
			META_PRINT_DEBUG_4( "openOldFiles(m.con=0x%lx, p.con=0x%lx, buf=%u, mod=%u): No primary file.",
						  masterConHandle,
						  playConHandle,
						  contextBuffer,
						  openMode);
			MetaUtlSetInvalidUI64(&primaryEnd);
			break;
		default:
			return(metaStatus);
		}
		secondaryFileNum = META_BUFFER_FILE_NUM(contextBuffer, 0);
		switch (metaStatus = MetaGetFileLength(masterConHandle, contextBuffer, secondaryFileNum, &secondaryEnd))
		{
		case META_SUCCESS:
			break;
		case META_FAIL_FILE_NOT_FOUND:
			META_PRINT_DEBUG_4( "openOldFiles(m.con=0x%lx, p.con=0x%lx, buf=%u, mod=%u): No secondary file.",
						  masterConHandle,
						  playConHandle,
						  contextBuffer,
						  openMode);
			MetaUtlSetInvalidUI64(&secondaryEnd);
			break;
		default:
			return(metaStatus);
		}
		if (MetaUtlTestInvalidUI64(&primaryEnd) && MetaUtlTestInvalidUI64(&secondaryEnd))
		{
			META_PRINT_FATAL_4( "openOldFiles(m.con=0x%lx, p.con=0x%lx, buf=%u, mod=%u): No file found!",
						  masterConHandle,
						  playConHandle,
						  contextBuffer,
						  openMode);
			return(META_FAIL_FILE_NOT_FOUND);
		}
	}

	/*
	  If the files already are open in the other mode, use Current and Previous
	  as Primary and Secondary, respectively.  Here too, set primaryEnd and
	  secondaryEnd to their lengths.
	 */
	else
	{
		META_PRINT_DEBUG_4( "openOldFiles(m.con=0x%lx, p.con=0x%lx, buf=%u, mod=%u): Already open in other mode.",
					  masterConHandle,
					  playConHandle,
					  contextBuffer,
					  openMode);
		primaryFileNum		= pFileMasterDesc->currentFile;
		secondaryFileNum	= pFileMasterDesc->previousFile;
		XI64Sub(&primaryEnd, &pFileMasterDesc->nextWriteStart, &pFileMasterDesc->currentBase);
		XI64Sub(&secondaryEnd, &pFileMasterDesc->currentBase, &pFileMasterDesc->baseOffset);
		if (XI64Equal0(&secondaryEnd))
		{
			MetaUtlSetInvalidUI64(&secondaryEnd);
		}
	}

	/*
	  Open the Primary File, if it exists.
	 */
	if (!MetaUtlTestInvalidUI64(&primaryEnd))
	{
		if (openMode == META_RECORD_MODE)
		{
			if ((metaStatus = MetaOpenFileWrite(masterConHandle,
												contextBuffer,
												primaryFileNum,
												XFALSE)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = MetaOpenFileRead(playConHandle,
											   contextBuffer,
											   primaryFileNum,
											   XFALSE)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}

	/*
	  Open the Secondary File, if it exists.
	 */
	if (!MetaUtlTestInvalidUI64(&secondaryEnd))
	{
		if (openMode == META_RECORD_MODE)
		{
			if ((metaStatus = MetaOpenFileWrite(masterConHandle,
											    contextBuffer,
												secondaryFileNum,
												XFALSE)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = MetaOpenFileRead(playConHandle,
											   contextBuffer,
											   secondaryFileNum,
											   XFALSE)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}

	/*
	  If the master descriptor is already initialized, we're done.
	 */
	if (pFileMasterDesc->masterConHandle != META_NULL_HANDLE)
	{
		return(META_SUCCESS);
	}

	/*
	  Assume that the Primary File base is 0.  If there's no Secondary File,
	  specify values for a dummy one preceding the Primary.
	 */
	XI64SetLong(&primaryBase, 0, 0);
	if (MetaUtlTestInvalidUI64(&secondaryEnd))
	{
		secondaryBase	= primaryBase;
		secondaryEnd	= primaryBase;
	}

	/*
	  If there is a Secondary File, read its header and adjust its data length.
	 */
	else
	{
		if ((metaStatus = readFileHeader(playConHandle,
										 contextBuffer,
										 secondaryFileNum,
										 &secondaryBase)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		XI64Sub(&secondaryEnd, &secondaryEnd, &fileHeaderLength);
		/*
		  If there's no Primary File, specify values for a dummy one preceding
		  the Secondary.
		 */
		if (MetaUtlTestInvalidUI64(&primaryEnd))
		{
			primaryBase	= secondaryBase;
			primaryEnd	= secondaryBase;
		}
		/*
		  If there is a Primary File and the Context File base in the Secondary
		  File's header is 0, then the Secondary actually follows the Primary
		  File, whose base really is 0.
		 */
		else if (XI64Equal0(&secondaryBase))
		{
			secondaryBase = primaryEnd;
		}
		/*
		  If the Context File base in the Secondary File's header is not 0,
		  read the Primary File's header and adjust its data length.  Then set
		  primaryEnd to the real value.
		 */
		else
		{
			if ((metaStatus = readFileHeader(playConHandle,
											 contextBuffer,
											 primaryFileNum,
											 &primaryBase)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			XI64Sub(&primaryEnd, &primaryEnd, &fileHeaderLength);
			XI64Add(&primaryEnd, &primaryEnd, &primaryBase);
		}
		/*
		  Now set secondaryEnd to the real value.
		 */
		XI64Add(&secondaryEnd, &secondaryEnd, &secondaryBase);
	}

	pFileMasterDesc->contextBuffer = contextBuffer;

	/*
	  If the Secondary File ends where the Primary File starts,
	  then the Primary File is the Current.
	 */
	if (XI64Equal(&secondaryEnd, &primaryBase))
	{
		pFileMasterDesc->currentFile	= primaryFileNum;
		pFileMasterDesc->previousFile	= secondaryFileNum;
		pFileMasterDesc->baseOffset		= secondaryBase;
		pFileMasterDesc->currentBase	= primaryBase;
		pFileMasterDesc->nextWriteStart	= primaryEnd;
	}

	/*
	  If the Primary File ends where the Secondary File starts,
	  then the Secondary File is the Current.
	 */
	else if (XI64Equal(&primaryEnd, &secondaryBase))
	{
		pFileMasterDesc->currentFile	= secondaryFileNum;
		pFileMasterDesc->previousFile	= primaryFileNum;
		pFileMasterDesc->baseOffset		= primaryBase;
		pFileMasterDesc->currentBase	= secondaryBase;
		pFileMasterDesc->nextWriteStart	= secondaryEnd;
	}

	/*
	  Otherwise, these files aren't valid!
	 */
	else
	{
		META_PRINT_FATAL_6( "openOldFiles(m.con=0x%lx, p.con=0x%lx, buf=%u, mod=%u): Primary file %s:%s!",
					  masterConHandle,
					  playConHandle,
					  contextBuffer,
					  openMode,
					  MetaUtlXi64ToHex(primaryBase, hex64Buffer),
					  MetaUtlXi64ToHex(primaryEnd, hex64Buffer2));
		META_PRINT_FATAL_2( "                                    Secondary file %s:%s!",
					  MetaUtlXi64ToHex(secondaryBase, hex64Buffer),
					  MetaUtlXi64ToHex(secondaryEnd, hex64Buffer2));
		return(META_FAIL_INTERNAL);
	}

	return(META_SUCCESS);

}

/******************************************************************************
 *
 * openAppendOldFilesNewFormat -- open existing Buffer Files (files of new
 *								  format) for append
 *
 * This function opens existing files which are of the new format for append
 * 1) The last File and previous File (if it exists) are opened
 * 2) The File Descriptor is initialized accordingly.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		masterConHandle			Master Context Handle
 *		contextBuffer			type of Context Buffer
 *		pFileMasterDesc 		-> Context Buffer's Master File Descriptor
 *
 * OUTPUTS
 *		returns				META_SUCCESS if file(s) opened successfully,
 *							failure status if not
 *		pFileMasterDesc		the following fields may be initialized or updated
 *			currentFile
 *			previousFile
 *			baseOffset
 *			currentBase
 *			nextWriteStart
 *
 ******************************************************************************/
static META_STATUS openAppendOldFilesNewFormat (
								 META_CONTEXT				masterConHandle,
								 META_CONTEXT_FILE			contextBuffer,
								 FILE_MASTER_DESC		   *pFileMasterDesc)
{
	META_DEBUG_DEFINE_FUNC("openAppendOldFilesNewFormat");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK		lastAssignMblock;
	META_MIT_ASSIGN_MBLOCK		prevAssignMblock;
	META_MIT_INDEX_MBLOCK		lastIndexMblock;
	META_MIT_INDEX_MBLOCK		prevIndexMblock;
	XBOOL						bIsLastFileExist;
	XBOOL						bIsPrevFileExist;
	XBOOL						bIsMITBased;
	unsigned int				lastFile;
	unsigned int				previousFile;
	META_FILE_OFF				lastBase;
	META_FILE_OFF				prevBase;
	META_FILE_OFF				lastEndByMit;
	META_FILE_OFF				lastEndByFs;
	META_FILE_OFF				lastEnd;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif


	metaStatus					= META_SUCCESS;
	bIsLastFileExist			= XFALSE;
	bIsPrevFileExist			= XFALSE;
	bIsMITBased					= XTRUE;
	lastAssignMblock.mblockNum	= META_INVALID_MBLOCK_NUM;
	prevAssignMblock.mblockNum	= META_INVALID_MBLOCK_NUM;
	lastIndexMblock.mblockNum	= META_INVALID_MBLOCK_NUM;
	prevIndexMblock.mblockNum	= META_INVALID_MBLOCK_NUM;
	previousFile				= META_INVALID_MBLOCK_NUM;
	prevBase					= Zero64;

	/*
	  Get the file last two files
	 */
	if (IS_ASSIGN_MBLOCK(contextBuffer))
	{
		metaStatus = MetaMitGetLastAssignMblockByMaster(
										masterConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&lastAssignMblock);

		if (metaStatus == META_SUCCESS)
		{
			if (lastAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				lastFile	= lastAssignMblock.mblockNum;
				lastBase	= MetaMitGetFirstOffsetInAssignMblock(
															contextBuffer,
															&lastAssignMblock);
				/*
				  Only at prepare of append the end offset is set to invalid
				  so here the last offset is valid
				 */
				lastEndByMit	= MetaMitGetLastOffsetInAssignMblock(
															contextBuffer,
															&lastAssignMblock);


				if (XTRUE == (MetaUtlTestInvalidUI64(&lastEndByMit)))
				{
					/*if the lastOffset is invalid we need to calculate it using file length - PFR*/
					META_PRINT_WARN_2(
						"openAppendOldFilesNewFormat: masterConHandle=0x%lx, lastAssignMblock.mblockNum=%u "
						"lastOffset is invalid. this case is valid only as a result of PFR",
						masterConHandle,
						lastAssignMblock.mblockNum);
				}

				metaStatus = MetaGetFileLength(masterConHandle, contextBuffer, lastAssignMblock.mblockNum, &lastEndByFs);
				switch (metaStatus)
				{
					case META_SUCCESS:
						XI64Add(&lastEndByFs, &lastBase, &lastEndByFs);
						if(lastAssignMblock.mblockNum > 1)
						{
							XI64Sub(&lastEndByFs, &lastEndByFs, &fileHeaderLength);
						}
						break;
					case META_FAIL_FILE_NOT_FOUND:
						META_PRINT_ERROR_3(
							"openAppendOldFilesNewFormat(m.con=0x%lx, buf=%u, lastAssignMblock.mblockNum=%u): No primary file.",
							masterConHandle,
							contextBuffer,
							lastAssignMblock.mblockNum);

						MetaUtlSetInvalidUI64(&lastEndByFs);
						break;
					default:
						metaStatus = META_FAIL_INTERNAL;
				}


				if (META_SUCCESS == metaStatus)
				{
					/*
						Take the lastEnd as the smaller of what is reported by FS and what is
						written in mblock
						FS size will be smaller than what is in mblock during the following case:
						If power failure occurred during truncate which crossed mblock
						boundaries (so that the last entry of MIT file was deleted), after the xmi/xma files
						were truncated and the last entry in MIT file was truncated, but the MIT file was
						not yet opened to FFFFFFF (or at least that was not flushed to the disk).
					*/
					if (XI64GR(&lastEndByFs, &lastEndByMit))
					{
						XI64Set(&lastEnd, &lastEndByMit);
						bIsMITBased = XTRUE;
					}
					else
					{
						XI64Set(&lastEnd, &lastEndByFs);
						bIsMITBased = XFALSE;
					}

					META_PRINT_DEBUG_6	(
							"openAppendOldFilesNewFormat(con=0x%lx, buf=%u): MIT reports end of assign "
							"mblock=%u, to be %s, FS reports it to be %s, setting it to be the "
							"smaller of the two %s",
							masterConHandle,
							contextBuffer,
							lastAssignMblock.mblockNum,
							MetaUtlXi64ToHex(lastEndByMit, hex64Buffer),
							MetaUtlXi64ToHex(lastEndByFs, hex64Buffer2),
							MetaUtlXi64ToHex(lastEnd, hex64Buffer3));

					bIsLastFileExist	= XTRUE;

					metaStatus = MetaMitGetPrevAssignMblockByMaster (
												masterConHandle,
												lastAssignMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_UNDEFINED,
												&prevAssignMblock);
				}
				/* Only if the adjacent previous mblock is valid and not GCed, use it */
				if (   (metaStatus == META_SUCCESS)
					&& (prevAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& ((prevAssignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0)
				  )
				{
					previousFile	= prevAssignMblock.mblockNum;
					prevBase		= MetaMitGetFirstOffsetInAssignMblock(
															contextBuffer,
															&prevAssignMblock);
					bIsPrevFileExist	= XTRUE;
				}
			}
		}
	}
	else
	{
		metaStatus = MetaMitGetLastIndexMblockByMaster(
										masterConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&lastIndexMblock);

		if (metaStatus == META_SUCCESS)
		{
			if (lastIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				lastFile			= lastIndexMblock.mblockNum;
				lastBase			= lastIndexMblock.firstIndexFileOff;

				lastEndByMit		= lastIndexMblock.lastIndexFileOff;
				/*
				  Only at prepare of append the end offset is set to invalid
				  so here the last offset is valid
				 */
				if (XTRUE == (MetaUtlTestInvalidUI64(&(lastIndexMblock.lastIndexFileOff))))
				{
					/*if the lastOffset is invalid we need to calculate it using file length - PFR*/
					META_PRINT_WARN_2(
						"openAppendOldFilesNewFormat: masterConHandle=0x%lx, lastIndexMblock.mblockNum=%u "
						"lastIndexFileOff is invalid it is valid only if is as a result of PFR",
						masterConHandle,
						lastIndexMblock.mblockNum);
				}

				metaStatus = MetaGetFileLength(masterConHandle, contextBuffer, lastIndexMblock.mblockNum, &lastEndByFs);
				switch (metaStatus)
				{
					case META_SUCCESS:
						XI64Add(&lastEndByFs, &(lastIndexMblock.firstIndexFileOff), &lastEndByFs);
						if(lastIndexMblock.mblockNum > 1)
						{
							XI64Sub(&lastEndByFs, &lastEndByFs, &fileHeaderLength);
						}
						break;
					case META_FAIL_FILE_NOT_FOUND:
						META_PRINT_ERROR_3(
							"openAppendOldFilesNewFormat(m.con=0x%lx, buf=%u, lastIndexMblock.mblockNum=%u): No primary file.",
							masterConHandle,
							contextBuffer,
							lastIndexMblock.mblockNum);

						MetaUtlSetInvalidUI64(&lastEndByFs);
						break;
					default:
						metaStatus = META_FAIL_INTERNAL;
				}

				if (META_SUCCESS == metaStatus)
				{
					/*
						Take the lastEnd as the smaller of what is reported by FS and what is
						written in mblock
						FS size will be smaller than what is in mblock during the following case:
						If power failure occurred during truncate which crossed mblock
						boundaries (so that the last entry of MIT file was deleted), after the xmi/xma files
						were truncated and the last entry in MIT file was truncated, but the MIT file was
						not yet opened to FFFFFFF (or at least that was not flushed to the disk).
					*/

					if (XI64GR(&lastEndByFs, &lastEndByMit))
					{
						XI64Set(&lastEnd, &lastEndByMit);
						bIsMITBased = XTRUE;
					}
					else
					{
						XI64Set(&lastEnd, &lastEndByFs);
						bIsMITBased = XFALSE;
					}

					META_PRINT_DEBUG_6	(
						"openAppendOldFilesNewFormat(con=0x%lx, buf=%u): MIT reports end of index "
						"mblock=%u, to be %s, FS reports it to be %s, setting it to be the "
						"smaller of the two %s",
						masterConHandle,
						contextBuffer,
						lastIndexMblock.mblockNum,
						MetaUtlXi64ToHex(lastEndByMit, hex64Buffer),
						MetaUtlXi64ToHex(lastEndByFs, hex64Buffer2),
						MetaUtlXi64ToHex(lastEnd, hex64Buffer3));

					bIsLastFileExist	= XTRUE;

					metaStatus = MetaMitGetPrevIndexMblockByMaster (
												masterConHandle,
												lastIndexMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_UNDEFINED,
												&prevIndexMblock);
				}
				/* Only if the adjacent previous mblock is valid and not GCed, use it */
				if (   (metaStatus == META_SUCCESS)
					&& (prevIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& ((prevIndexMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0)
				  )
				{
					previousFile		= prevIndexMblock.mblockNum;
					prevBase			= prevIndexMblock.firstIndexFileOff;
					bIsPrevFileExist	= XTRUE;
				}
			}
		}
	}

	if (bIsLastFileExist == XFALSE)
	{
		META_PRINT_FATAL_2(
			"openAppendOldFilesNewFormat(m.con=0x%lx, buf=%u): No file found!",
			masterConHandle,
			contextBuffer);

		metaStatus = META_FAIL_FILE_NOT_FOUND;
	}

	/* if success, there is at least one file */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaOpenFileWrite(masterConHandle,
									   contextBuffer,
									   lastFile,
									   XFALSE);
	}

	if (metaStatus == META_SUCCESS)
	{
		if (bIsPrevFileExist == XTRUE)
		{
			metaStatus = MetaOpenFileWrite(masterConHandle,
										   contextBuffer,
										   previousFile,
										   XFALSE);
		}
		else
		{
			prevBase = lastBase;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		pFileMasterDesc->contextBuffer	= contextBuffer;
		pFileMasterDesc->currentFile	= lastFile;
		pFileMasterDesc->previousFile	= previousFile;
		pFileMasterDesc->currentBase	= lastBase;
		pFileMasterDesc->baseOffset		= prevBase;
        /* if we are using MIT the end mblock is inclusive so add 1*/
		if(bIsMITBased == XTRUE)
		{
			XI64Add(&(pFileMasterDesc->nextWriteStart), &lastEnd, &One64);
		}
        /* the calculation is based on file length which is exclusive - do not add 1*/
		else
		{
			pFileMasterDesc->nextWriteStart = lastEnd;
		}

		META_PRINT_DEBUG_5  (
				"openAppendOldFilesNewFormat(con=0x%lx, buf=%u): cFil=%u, pFil=%u, nextWriteStart=%s",
				masterConHandle,
				contextBuffer,
				pFileMasterDesc->currentFile,
				pFileMasterDesc->previousFile,
				MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer));
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * openPlayOldFilesNewFormat -- open existing Buffer Files (files of new
 *								format) for play (reading)
 *
 * This function opens existing files which are of the new format for append
 * 1) The first and second (if exists) files are opened
 * 2) The File Descriptor is initialized accordingly.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		playConHandle			Play Context Handle
 *		masterConHandle			Master Context Handle
 *		contextBuffer			type of Context Buffer
 *
 * OUTPUTS
 *		returns				META_SUCCESS if file(s) opened successfully,
 *							failure status if not
 *		pFilePlayDesc		the following fields may be initialized or updated
 *			currentFile
 *			previousFile
 *			baseOffset
 *			currentBase
 *		pFileMasterDesc
 *			nextWriteStart
 *
 ******************************************************************************/
static META_STATUS openPlayOldFilesNewFormat (
								 META_CONTEXT	     		playConHandle,
								 META_CONTEXT				masterConHandle,
								 META_CONTEXT_FILE			contextBuffer,
								 FILE_PLAY_DESC			   *pFilePlayDesc,
								 FILE_MASTER_DESC		   *pFileMasterDesc)
{
	META_DEBUG_DEFINE_FUNC("openPlayOldFilesNewFormat");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK		firstAssignMblock;
	META_MIT_ASSIGN_MBLOCK		secondAssignMblock;
	META_MIT_ASSIGN_MBLOCK		lastAssignMblock;
	META_MIT_INDEX_MBLOCK		firstIndexMblock;
	META_MIT_INDEX_MBLOCK		secondIndexMblock;
	META_MIT_INDEX_MBLOCK		lastIndexMblock;
	XBOOL						bIsFirstFileExist;
	XBOOL						bIsSecondFileExist;
	XBOOL						bIsMITBased;
	unsigned int				firstFile;
	unsigned int				secondFile;
	unsigned int				lastFile;
	META_FILE_OFF				firstBase;
	META_FILE_OFF				secondBase;
	META_FILE_OFF				lastBase;
	META_FILE_OFF				lastEndByMit;
	META_FILE_OFF				lastEndByFs;
	META_FILE_OFF				lastEnd;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	metaStatus						= META_SUCCESS;
	bIsFirstFileExist				= XFALSE;
	bIsSecondFileExist				= XFALSE;
	bIsMITBased						= XTRUE;
	firstAssignMblock.mblockNum		= META_INVALID_MBLOCK_NUM;
	lastAssignMblock.mblockNum		= META_INVALID_MBLOCK_NUM;
	secondAssignMblock.mblockNum	= META_INVALID_MBLOCK_NUM;
	firstIndexMblock.mblockNum		= META_INVALID_MBLOCK_NUM;
	secondIndexMblock.mblockNum		= META_INVALID_MBLOCK_NUM;
	lastIndexMblock.mblockNum		= META_INVALID_MBLOCK_NUM;
	secondFile						= META_INVALID_MBLOCK_NUM;
	firstFile						= META_INVALID_MBLOCK_NUM;
	firstBase						= Zero64;
	secondBase						= Zero64;

	/*
	  Get the file first two files
	 */
	if (IS_ASSIGN_MBLOCK(contextBuffer))
	{
		metaStatus = MetaMitGetFirstAssignMblock(
										playConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&firstAssignMblock);

		if (metaStatus == META_SUCCESS)
		{
			if (firstAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				firstFile			= firstAssignMblock.mblockNum;
				firstBase			= MetaMitGetFirstOffsetInAssignMblock(
														contextBuffer,
														&firstAssignMblock);
				bIsFirstFileExist	= XTRUE;

				metaStatus = MetaMitGetNextAssignMblock (
											playConHandle,
											firstAssignMblock.mblockNum,
											META_MIT_ATTRIBUTE_UNDEFINED,
											META_MIT_ATTRIBUTE_UNDEFINED,
											&secondAssignMblock);

				/* Only if the adjacent next mblock is valid and not GCed, use it */
				if (   (metaStatus == META_SUCCESS)
					&& (secondAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& ((secondAssignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0)
				  )
				{
					secondFile			= secondAssignMblock.mblockNum;
					secondBase			= MetaMitGetFirstOffsetInAssignMblock(
														contextBuffer,
														&secondAssignMblock);
					bIsSecondFileExist	= XTRUE;
				}
			}
		}
		/*
		  Only during recording the end offset is set to invalid
		  so here the last offset is valid
		 */
		if (   (metaStatus == META_SUCCESS)
			&& (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		   )
		{
			metaStatus = MetaMitGetLastAssignMblock(
										playConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&lastAssignMblock);

			if (metaStatus == META_SUCCESS)
			{
				if (lastAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
				{
					lastFile			= lastAssignMblock.mblockNum;
					lastBase			= MetaMitGetFirstOffsetInAssignMblock(
															contextBuffer,
															&lastAssignMblock);
					lastEndByMit		= MetaMitGetLastOffsetInAssignMblock(
															contextBuffer,
															&lastAssignMblock);

					if (XTRUE == (MetaUtlTestInvalidUI64(&lastEndByMit)))
					{
						/*if the lastOffset is invalid we need to calculate it using file length - PFR*/
						META_PRINT_WARN_2(
							"openPlayOldFilesNewFormat: masterConHandle=0x%lx, lastAssignMblock.mblockNum=%u "
							"lastOffset is invalid. this case is valid only as a result of PFR",
							masterConHandle,
							lastAssignMblock.mblockNum);
					}


					metaStatus = MetaGetFileLength(masterConHandle, contextBuffer, lastAssignMblock.mblockNum, &lastEndByFs);
					switch (metaStatus)
					{
					case META_SUCCESS:
						XI64Add(&lastEndByFs, &lastBase, &lastEndByFs);
						if(lastAssignMblock.mblockNum > 1)
						{
							XI64Sub(&lastEndByFs, &lastEndByFs, &fileHeaderLength);
						}
						break;
					case META_FAIL_FILE_NOT_FOUND:
						META_PRINT_ERROR_3(
							"openPlayOldFilesNewFormat(m.con=0x%lx, buf=%u, lastAssignMblock.mblockNum=%u): No primary file.",
							masterConHandle,
							contextBuffer,
							lastAssignMblock.mblockNum);

						MetaUtlSetInvalidUI64(&lastEndByFs);
						break;
					default:
						metaStatus = META_FAIL_INTERNAL;
					}

					if (metaStatus == META_SUCCESS)
					{
						/*
							Take the lastEnd as the smaller of what is reported by FS and what is
							written in mblock
							FS size will be smaller than what is in mblock during the following case:
							If power failure occurred during truncate which crossed mblock
							boundaries (so that the last entry of MIT file was deleted), after the xmi/xma files
							were truncated and the last entry in MIT file was truncated, but the MIT file was
							not yet opened to FFFFFFF (or at least that was not flushed to the disk).
						*/

						if (XI64GR(&lastEndByFs, &lastEndByMit))
						{
							XI64Set(&lastEnd, &lastEndByMit);
							bIsMITBased = XTRUE;
						}
						else
						{
							XI64Set(&lastEnd, &lastEndByFs);
							bIsMITBased = XFALSE;
						}

						META_PRINT_DEBUG_6	(
								"openPlayOldFilesNewFormat(con=0x%lx, buf=%u): MIT reports end of assign "
								"mblock=%u, to be %s, FS reports it to be %s, setting it to be the "
								"smaller of the two %s",
								masterConHandle,
								contextBuffer,
								lastAssignMblock.mblockNum,
								MetaUtlXi64ToHex(lastEndByMit, hex64Buffer),
								MetaUtlXi64ToHex(lastEndByFs, hex64Buffer2),
								MetaUtlXi64ToHex(lastEnd, hex64Buffer3));
					}
				}
			}
		}
	}
	else
	{
		metaStatus = MetaMitGetFirstIndexMblock(
										playConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&firstIndexMblock);

		if (metaStatus == META_SUCCESS)
		{
			if (firstIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				firstFile			= firstIndexMblock.mblockNum;
				firstBase			= firstIndexMblock.firstIndexFileOff;
				bIsFirstFileExist	= XTRUE;

				metaStatus = MetaMitGetNextIndexMblock (
											playConHandle,
											firstIndexMblock.mblockNum,
											META_MIT_ATTRIBUTE_UNDEFINED,
											META_MIT_ATTRIBUTE_UNDEFINED,
											&secondIndexMblock);

				/* Only if the adjacent next mblock is valid and not GCed, use it */
				if (   (metaStatus == META_SUCCESS)
					&& (secondIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& ((secondIndexMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0)
				  )
				{
					secondFile			= secondIndexMblock.mblockNum;
					secondBase			= secondIndexMblock.firstIndexFileOff;
					bIsSecondFileExist	= XTRUE;
				}
			}
		}
		/*
		  Only during recording the end offset is set to invalid
		  so here the last offset is valid
		 */
		if (   (metaStatus == META_SUCCESS)
			&& (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		   )
		{
			metaStatus = MetaMitGetLastIndexMblock(
										playConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&lastIndexMblock);

			if (metaStatus == META_SUCCESS)
			{
				if (lastIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
				{
					lastFile		= lastIndexMblock.mblockNum;
					lastBase		= lastIndexMblock.firstIndexFileOff;
					lastEndByMit	= lastIndexMblock.lastIndexFileOff;
					/*
					Only at prepare of append the end offset is set to invalid
					so here the last offset is valid
				 */
				if (XTRUE == MetaUtlTestInvalidUI64(&(lastIndexMblock.lastIndexFileOff)))
				{
					/*if the lastOffset is invalid we need to calculate it using file length - PFR*/
					META_PRINT_WARN_2(
						"openPlayOldFilesNewFormat: masterConHandle=0x%lx, lastIndexMblock.mblockNum=%u "
						"lastIndexFileOff is invalid it is valid only if is as a result of PFR",
						masterConHandle,
						lastIndexMblock.mblockNum);
				}

				metaStatus = MetaGetFileLength(masterConHandle, contextBuffer, lastIndexMblock.mblockNum, &lastEndByFs);
				switch (metaStatus)
				{
				case META_SUCCESS:
					XI64Add(&lastEndByFs, &(lastIndexMblock.firstIndexFileOff), &lastEndByFs);
					if(lastIndexMblock.mblockNum > 1)
					{
						XI64Sub(&lastEndByFs, &lastEndByFs, &fileHeaderLength);
					}
					break;
				case META_FAIL_FILE_NOT_FOUND:
					META_PRINT_ERROR_3(
						"openPlayOldFilesNewFormat(m.con=0x%lx, buf=%u, lastIndexMblock.mblockNum=%u): No primary file.",
						masterConHandle,
						contextBuffer,
						lastIndexMblock.mblockNum);

					MetaUtlSetInvalidUI64(&lastEndByFs);
					break;
				default:
					metaStatus = META_FAIL_INTERNAL;
				}
				if (metaStatus == META_SUCCESS)
				{
					/*
						Take the lastEnd as the smaller of what is reported by FS and what is
						written in mblock
						FS size will be smaller than what is in mblock during the following case:
						If power failure occurred during truncate which crossed mblock
						boundaries (so that the last entry of MIT file was deleted), after the xmi/xma files
						were truncated and the last entry in MIT file was truncated, but the MIT file was
						not yet opened to FFFFFFF (or at least that was not flushed to the disk).
					*/

					if (XI64GR(&lastEndByFs, &lastEndByMit))
					{
						XI64Set(&lastEnd, &lastEndByMit);
						bIsMITBased = XTRUE;
					}
					else
					{
						XI64Set(&lastEnd, &lastEndByFs);
						bIsMITBased = XFALSE;
					}

					META_PRINT_DEBUG_6	(
						"openPlayOldFilesNewFormat(con=0x%lx, buf=%u): MIT reports end of index "
						"mblock=%u, to be %s, FS reports it to be %s, setting it to be the "
						"smaller of the two %s",
						masterConHandle,
						contextBuffer,
						lastIndexMblock.mblockNum,
						MetaUtlXi64ToHex(lastEndByMit, hex64Buffer),
						MetaUtlXi64ToHex(lastEndByFs, hex64Buffer2),
						MetaUtlXi64ToHex(lastEnd, hex64Buffer3));
				}
				}
			}
		}
	}

	if (bIsFirstFileExist == XFALSE)
	{
		META_PRINT_FATAL_2(
			"openPlayOldFilesNewFormat(p.con=0x%lx, buf=%u): No file found!",
			playConHandle,
			contextBuffer);

		metaStatus = META_FAIL_FILE_NOT_FOUND;
	}

	/* if success, there is at least one file */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaOpenFileRead(playConHandle,
									  contextBuffer,
									  firstFile,
									  XFALSE);
	}

	if (metaStatus == META_SUCCESS)
	{
		if (bIsSecondFileExist == XTRUE)
		{
			metaStatus = MetaOpenFileRead(playConHandle,
									      contextBuffer,
									      secondFile,
									      XFALSE);
		}
		else
		{
			secondBase = firstBase;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if (bIsSecondFileExist == XTRUE)
		{
			pFilePlayDesc->currentFile		= secondFile;
			pFilePlayDesc->previousFile		= firstFile;
			pFilePlayDesc->currentBase		= secondBase;
			pFilePlayDesc->baseOffset		= firstBase;
		}
		/* There is only one file, setting both bases to be the same */
		else
		{
			pFilePlayDesc->currentFile		= firstFile;
			pFilePlayDesc->previousFile		= META_INVALID_MBLOCK_NUM;
			pFilePlayDesc->currentBase		= firstBase;
			pFilePlayDesc->baseOffset		= firstBase;
		}

		META_PRINT_DEBUG_4  (
				"openPlayOldFilesNewFormat(p.con=0x%lx, buf=%u): cFil=%u, pFil=%u",
				playConHandle,
				contextBuffer,
				pFilePlayDesc->currentFile,
				pFilePlayDesc->previousFile);

		if(pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		{
            /* if we are using MIT the end mblock is inclusive so add 1*/
			if(bIsMITBased == XTRUE)
			{
				XI64Add(&(pFileMasterDesc->nextWriteStart), &lastEnd, &One64);
			}
            /* the calculation is based on file length which is exclusive - do not add 1*/
			else
			{
				pFileMasterDesc->nextWriteStart = lastEnd;
			}
		}
	}
		META_PRINT_DEBUG_6  (
				"openPlayOldFilesNewFormat status=%s, (p.con=0x%lx, buf=%u): cFil=%u, pFil=%u, nextWriteStart=%s",
				MetaUtlStatusToString(metaStatus),
				playConHandle,
				contextBuffer,
				pFilePlayDesc->currentFile,
				pFilePlayDesc->previousFile,
				MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer));

	return(metaStatus);
}

/******************************************************************************
 *
 * truncateWriteFiles -- truncate a Record Buffers Files
 *
 * This function truncates a Record Buffer's existing File(s), which already
 * have been opened by openOldFiles/openAppendOldFilesNewFormat above for writing.
 *	  -	If the append point is within the Current File, that file is truncated
 *		as required.
 *	  -	If the append point is within the Previous File, that file is truncated
 *		as required.  The Current File is recreated to start at the truncate
 *		point, and the file header is written.
 *
 * INPUTS
 *		pFileMasterDesc		-> Context Buffer's File Master Descriptor
 *		truncateOffset		offset, within the file, at which to start writing
 *
 * OUTPUTS
 *		returns				META_SUCCESS if file(s) opened successfully,
 *							failure status if not
 *		pFileMasterDesc				the following fields are modified, as required
 *			currentBase
 *			nextWriteStart
 *
 ******************************************************************************/
static META_STATUS truncateWriteFiles	(FILE_MASTER_DESC		   *pFileMasterDesc,
										 META_FILE_OFF				truncateOffset)
{
	META_DEBUG_DEFINE_FUNC("truncateWriteFiles");

	META_STATUS					metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	if (XI64GE(&truncateOffset, &pFileMasterDesc->currentBase))
	{
		/*
		  The Truncate Point is within the Current File.
			- If the Truncate Point's beyond the next data to be written, move
			  it back to that position.
			- If the Truncate Point's before the next data to be written, move
			  that position back.
		 */
		if (XI64GE(&truncateOffset, &pFileMasterDesc->nextWriteStart))
		{
			truncateOffset = pFileMasterDesc->nextWriteStart;
		}
		else
		{
			pFileMasterDesc->nextWriteStart = truncateOffset;
		}
		/*
		  Convert the Truncate Point to an offset within the Current File, and
		  truncate the Current File to that offset.
		 */
		XI64Sub(&truncateOffset, &truncateOffset, &pFileMasterDesc->currentBase);
		if (!XI64Equal0(&pFileMasterDesc->currentBase))
		{
			XI64Add(&truncateOffset, &truncateOffset, &fileHeaderLength);
		}
		if ((metaStatus = MetaTruncateWriteFile(pFileMasterDesc->masterConHandle,
												pFileMasterDesc->contextBuffer,
												pFileMasterDesc->currentFile,
												truncateOffset)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	else if (XI64GE(&truncateOffset, &pFileMasterDesc->baseOffset))
	{
		/*
		  The Truncate Point is within the Previous File.  The Current File will
		  start immediately after that.
		 */
		pFileMasterDesc->currentBase	= truncateOffset;
		pFileMasterDesc->nextWriteStart	= truncateOffset;
		/*
		  Convert the Truncate Point to an offset within the Previous File, and
		  truncate the Previous File to that offset.
		 */
		XI64Sub(&truncateOffset, &truncateOffset, &pFileMasterDesc->baseOffset);
		if (!XI64Equal0(&pFileMasterDesc->baseOffset))
		{
			XI64Add(&truncateOffset, &truncateOffset, &fileHeaderLength);
		}
		if ((metaStatus = MetaTruncateWriteFile(pFileMasterDesc->masterConHandle,
											    pFileMasterDesc->contextBuffer,
												pFileMasterDesc->previousFile,
												truncateOffset)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		/*
		  Truncate the Current File to nothing, and write the file header.
		 */
		XI64SetLong(&truncateOffset, 0, 0);
		if ((metaStatus = MetaTruncateWriteFile(pFileMasterDesc->masterConHandle,
												pFileMasterDesc->contextBuffer,
												pFileMasterDesc->currentFile,
												truncateOffset)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		if (!XI64Equal0(&pFileMasterDesc->baseOffset))
		{
			truncateOffset = pFileMasterDesc->currentBase;
		}
		if ((metaStatus = writeFileHeader(pFileMasterDesc->masterConHandle,
										  pFileMasterDesc->contextBuffer,
										  pFileMasterDesc->currentFile,
										  truncateOffset)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	else
	{
		META_PRINT_FATAL_3( "truncateWriteFiles(con=0x%lx): Truncate Offset %s < Base %s!",
					  pFileMasterDesc->masterConHandle,
					  MetaUtlXi64ToHex(truncateOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
		return(META_FAIL_OUT_OF_FILE_RANGE);
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * createNewCurrentFile -- create a new Current File for a Record Buffer
 *
 * This function ...
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		masterConHandle			the master context handle
 *		contextBuffer			type of Context Buffer
 *		pFileMasterDesc			-> Context Buffer's File Descriptor,
 *								with the following fields set:
 *			masterConHandle			the Master Context Handle (may not be yet initialized!!!)
 *			previousFile			the existing Previous File
 *			currentFile				the existing Current File
 *			currentBase				the existing Current's base
 *			nextWriteStart			the existing Current's end
 *
 * OUTPUTS
 *		returns				META_SUCCESS if file created successfully,
 *							failure status if not
 *		pFileMasterDesc				the following fields have been updated
 *			baseOffset
 *			previousFile
 *			currentFile
 *			currentBase
 *
 ******************************************************************************/
static META_STATUS createNewCurrentFile	(META_CONTEXT				masterConHandle,
										 META_CONTEXT_FILE			contextBuffer,
										 FILE_MASTER_DESC		   *pFileMasterDesc)
{
	META_DEBUG_DEFINE_FUNC("createNewCurrentFile");

	META_STATUS					metaStatus;
	unsigned int				newCurrentFile;
	META_FILE_OFF				newCurrentBase;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	META_MIT_ASSIGN_MBLOCK		lastAssignMblock;
	META_MIT_INDEX_MBLOCK		lastIndexMblock;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	META_PRINT_DEBUG_5( "createNewCurrentFile(con=0x%lx,oldCur=(%u,%s),oldPrev=%u,nxtWr=%s)",
				  masterConHandle,
				  pFileMasterDesc->currentFile,
				  MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer),
				  pFileMasterDesc->previousFile,
				  MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer2));


	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle,
										XFALSE,
										&masterConInfo);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
					  "MetaUtlGetMasterContextInfo : con=0x%lx "
					  "MetaUtlGetMasterContextInfo failed",
					  masterConHandle);
	}

	/*
	  Update the File Descriptor.
	*/
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			&& (IS_BUFFER_OLD_FORMAT(contextBuffer))
		   )
	   )
	{
		newCurrentFile = pFileMasterDesc->previousFile;
	}
	else
	{
		if(META_INDEX_FILE == contextBuffer)
		{
			metaStatus = MetaMitGetLastIndexMblockByMaster(
												masterConHandle,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_UNDEFINED,
												&lastIndexMblock);
			newCurrentFile = lastIndexMblock.mblockNum;
		}
		else
		{
			metaStatus = MetaMitGetLastAssignMblockByMaster(
												masterConHandle,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_UNDEFINED,
												&lastAssignMblock);
			newCurrentFile = lastAssignMblock.mblockNum;
		}

		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
						  "createNewCurrentFile : con=0x%lx "
						  "MetaMitGetLastAssignMblockByMaster failed",
						  masterConHandle);

			return (metaStatus);
		}
	}

	pFileMasterDesc->baseOffset		= pFileMasterDesc->currentBase;
	pFileMasterDesc->previousFile	= pFileMasterDesc->currentFile;
	pFileMasterDesc->currentBase	= pFileMasterDesc->nextWriteStart;
	pFileMasterDesc->currentFile	= newCurrentFile;

	/*
	  Create the new file, overwriting any previous one.
	 */
	if ((metaStatus = MetaCreateFileWrite(masterConHandle,
										  contextBuffer,
										  newCurrentFile)) != META_SUCCESS)
	{
		return(metaStatus);
	}


	/*
	  If there's an existing play buffer, opening the files for read
	 */
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			&& (IS_BUFFER_OLD_FORMAT(contextBuffer))
		   )
	   )
	{
		contextOff = 0;
		metaStatus = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
		while(metaStatus == META_SUCCESS)
		{
			/*
			  Get pointers to the File Play Descriptor
			 */
			if ((metaStatus = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			else
			{
				if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
					&& pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_FILE_OPENED)
				{
					if ((metaStatus = MetaOpenFileRead(playConHandle,
													   contextBuffer,
													   newCurrentFile,
													   XFALSE)) != META_SUCCESS)
					{
						return(metaStatus);
					}
				}
			}
			contextOff++;
			metaStatus = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
		}
	}

	/*
	  If this is the first cut, write 0 at the start of the new Current Set
	  file.  Otherwise, write the file's base offset.
	 */
	if (XI64Equal0(&pFileMasterDesc->baseOffset))
	{
		XI64SetLong(&newCurrentBase, 0, 0);
	}
	else
	{
		newCurrentBase = pFileMasterDesc->currentBase;
	}
	if ((metaStatus = writeFileHeader(masterConHandle,
									  contextBuffer,
									  newCurrentFile,
									  newCurrentBase)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	META_PRINT_DEBUG_3( "createNewCurrentFile(con=0x%lx,NewCur=(%u),NewPrev=%u)",
		masterConHandle,
		pFileMasterDesc->currentFile,
		pFileMasterDesc->previousFile);

	return(META_SUCCESS);
}

#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * divideRecordFile -- Divide a Record Buffer's file in two
 *
 * This function is called when a Record Buffer is divided in two, splitting off
 * its beginning into a new Context.  The function splits one of the Record
 * Buffer's files in two, moving the beginning of it into the new Context.
 *
 * On entry,
 *	- the source files must be open for write, and may also be for read.
 * On exit,
 *	- the source files will be open in the same way(s) as on entry;
 *	- the destination files will be open for write.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		srcMstrConHandle		currently recording Context
 *		dstMstrConHandle		new recording Context
 *		contextFile				Context File number
 *		contextBuffer			type of Context Buffer
 *		oldSourceBase			offset of first data in buffer, before Divide
 *		divideOffset			position, within srcMstrConHandle Buffer, to Divide
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Buffer divided, failure status if not
 *		pNewSourceBase			-> offset of first data in buffer, after Divide
 *
 ******************************************************************************/
static META_STATUS divideRecordFile	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 unsigned int			contextFile,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			oldSourceBase,
									 META_FILE_OFF			divideOffset,
									 META_FILE_OFF		   *pNewSourceBase)
{
	META_DEBUG_DEFINE_FUNC("divideRecordFile");

	META_STATUS					metaStatus;
	META_FILE_OFF				requestSourceCut;
	META_FILE_OFF				newSourceBase;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;

	META_PRINT_DEBUG_5( "divideRecordFile(c=0x%lx->%u,f=%u,oldB=%s,off=%s)",
				  srcMstrConHandle,
				  dstMstrConHandle,
				  contextFile,
				  MetaUtlXi64ToHex(oldSourceBase, hex64Buffer),
				  MetaUtlXi64ToHex(divideOffset, hex64Buffer2));

	/*
	  Convert divideOffset to one within the file.
	 */
	if (!XI64Equal0(&oldSourceBase))
	{
		XI64Sub(&divideOffset, &divideOffset, &oldSourceBase);
		XI64Add(&divideOffset, &divideOffset, &fileHeaderLength);
	}

	/*
	  Allow space for a file header at the start of the source file, after the
	  cut, if there's room for it.
	 */
	requestSourceCut = divideOffset;
	if (XI64GE(&requestSourceCut, &fileHeaderLength))
	{
		XI64Sub(&requestSourceCut, &requestSourceCut, &fileHeaderLength);
	}

	/*
	  Now divide the file, leaving the Source and Destination files open as
	  each should be.
	 */
	contextOff = 0;
	metaStatus = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
	while(metaStatus == META_SUCCESS)
	{
		/*
		  Get pointers to the File Play Descriptor
		 */
		if ((metaStatus = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		else
		{
			if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
				&& pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_FILE_OPENED)
			{
				if ((metaStatus = MetaCloseReadFile(playConHandle, contextFile)) != META_SUCCESS)
				{
					return(metaStatus);
				}
			}
		}
		contextOff++;
		metaStatus = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
	}

	if ((metaStatus = MetaDivideFile(srcMstrConHandle, dstMstrConHandle, contextFile, requestSourceCut, divideOffset, &newSourceBase)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	contextOff = 0;
	metaStatus = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
	while(metaStatus == META_SUCCESS)
	{
		/*
		  Get pointers to the File Play Descriptor
		 */
		if ((metaStatus = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		else
		{
			if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
				&& pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_FILE_OPENED)
			{
				if ((metaStatus = MetaOpenFileRead(playConHandle, contextFile)) != META_SUCCESS)
				{
					return(metaStatus);
				}
			}
		}
		contextOff++;
		metaStatus = MetaUtlGetNextPlayContext(srcMstrConHandle, &contextOff, &playConHandle);
	}

	/*
	  Convert the Source's Cut Point to its new base, and return it.
	 */
	XI64Add(&newSourceBase, &newSourceBase, &oldSourceBase);
	if (XI64Equal0(&oldSourceBase) && !XI64Equal0(&newSourceBase))
	{
		XI64Add(&newSourceBase, &newSourceBase, &fileHeaderLength);
	}
	*pNewSourceBase = newSourceBase;

	return(META_SUCCESS);
}
#endif
/******************************************************************************
 *
 * writeFileHeader -- writes a file header
 *
 * This function converts a Context File's base to MSB format and writes it
 * into the file header.
 *
 * INPUTS
 *		masterConHandle			Master Context Handle
 *		contextBuffer			Context Buffer number
 *		contextFile				Context File number
 *		baseOffset				Context File base
 *
 * OUTPUTS
 *		returns				META_SUCCESS if base successfully written,
 *							failure status if not
 *
 ******************************************************************************/
static META_STATUS writeFileHeader	(META_CONTEXT		masterConHandle,
									 META_CONTEXT_FILE	contextBuffer,
									 unsigned int		contextFile,
									 META_FILE_OFF		baseOffset)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("writeFileHeader");
#endif
	META_STATUS					metaStatus;
	META_FILE_OFF				writeOffset;
	XUCHAR						baseMsb[sizeof(META_FILE_OFF)];
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif
	META_PRINT_TRACE_4(
				  "writeFileHeader(con=0x%lx, buf=%u, fil=%u): writing base = %s.",
				  masterConHandle,
				  contextBuffer,
				  contextFile,
				  MetaUtlXi64ToHex(baseOffset, hex64Buffer));

	/*
	  Convert the Context File base to MSB format, and write it to the start
	  of the Current File.
	 */
	MetaUtlIntToMsb(&baseOffset, baseMsb, sizeof(baseOffset));
	XI64SetLong(&writeOffset, 0, 0);
	metaStatus = MetaWriteFile(masterConHandle,
							   contextBuffer,
							   contextFile,
							   XFALSE,
							   (char *) baseMsb,
							   writeOffset,
							   sizeof(baseMsb),
							   0);
	return(metaStatus);
}

/******************************************************************************
 *
 * readFileHeader -- reads a file header
 *
 * This function reads a Context File header, converts its base from MSB
 * format, and returns it to the caller.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		playConHandle			Play Context Handle
 *		contextBuffer			Context Buffer number
 *		contextFile				Context File number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if base successfully written,
 *							failure status if not
 *		pBaseOffset				-> Context File base, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS readFileHeader	(META_CONTEXT				playConHandle,
									 META_CONTEXT_FILE			contextBuffer,
									 unsigned int				contextFile,
									 META_FILE_OFF			   *pBaseOffset)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("readFileHeader");
#endif
	META_STATUS					metaStatus;
	META_FILE_OFF				fileOffset;
	XUCHAR						baseMsb[sizeof(META_FILE_OFF)];
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif
	/*
	  First read the MSB data from the start of the file.
	 */
	XI64SetLong(&fileOffset, 0, 0);
	if ((metaStatus = MetaReadFile(playConHandle,
								   contextBuffer,
								   contextFile,
								   XFALSE,
								   (char *) baseMsb,
								   fileOffset,
								   sizeof(baseMsb),
								   NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Now convert from MSB format.
	 */
	if ((metaStatus = MetaUtlMsbToInt(baseMsb, sizeof(baseMsb), &fileOffset, sizeof(fileOffset))) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_TRACE_4( "readFileHeader(con=0x%lx, buf%u, fil=%u): Context File base = %s.",
				  playConHandle,
				  contextBuffer,
				  contextFile,
				  MetaUtlXi64ToHex(fileOffset, hex64Buffer));

	/*
	  Return the value.
	 */
	*pBaseOffset = fileOffset;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * copyRecordPlayBuffer -- copy data from Record Buffer to Play buffer
 *
 * This function copies the content of the Record buffer to the Play buffer so the
 * windowing can be done despite the data are not yet in the file.
 *
 * INPUTS
 *		windowEnd           end of window to be read
 *		actualReadEnd       actual end of window read
 *      pFileMasterDesc     pointer to the file master descriptor
 *      pFilePlayDesc       pointer to the file play descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status if not
 ******************************************************************************/
static META_STATUS copyRecordPlayBuffer	(META_FILE_OFF		windowEnd,
										 META_FILE_OFF		actualReadEnd,
										 FILE_MASTER_DESC  *pFileMasterDesc,
										 FILE_PLAY_DESC    *pFilePlayDesc)

{
	META_DEBUG_DEFINE_FUNC("copyRecordPlayBuffer");

  /*
     Recorded file is read to its end, but there may be some unsaved data
     in the record buffer, which can be copied to the play buffer to be windowed.
   */

	BUFFER_DESC *pPlayBuf = &pFilePlayDesc->playbackBuffer;
	BUFFER_DESC *pRecBuf  = &pFileMasterDesc->recordBuffer;
	META_STATUS				metaStatus;
	META_BUFFER_OFF			BytesToCopy;
	META_BUFFER_OFF			playBufferOff;
	META_BUFFER_OFF			lengthInSegment;
	META_BUFFER_OFF			recBufferOff;
	XI64					temp64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	if (   (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		|| (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_FATAL_0( "copyRecordPlayBuffer: record buffer not allocated");

		META_ASSERT;
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	if (   (pFilePlayDesc->playConHandle == META_NULL_HANDLE)
		|| (pFilePlayDesc->playResources != PLAY_RESOURCES_STATUS_OK))
	{
		META_PRINT_FATAL_0( "copyRecordPlayBuffer: play buffer not allocated");


		return(META_FAIL_BUFFER_NOT_ALLOC);
	}


	XI64Sub(&temp64, &windowEnd, &actualReadEnd);
	XI64GetLong(&temp64, &tmpHigh, &BytesToCopy);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_2( "copyRecordPlayBuffer: windowEnd = %s, actualReadEnd = %s!",
					  MetaUtlXi64ToHex(windowEnd, hex64Buffer),
					  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer2));
		META_ASSERT;
		return(META_FAILURE);
	}

	XI64Sub(&temp64, &actualReadEnd, &pRecBuf->startOffset);
	XI64GetLong(&temp64, &tmpHigh, &recBufferOff);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_2( "copyRecordPlayBuffer: actualReadEnd = %s, startOffset = %s!",
					  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer),
					  MetaUtlXi64ToHex(pRecBuf->startOffset, hex64Buffer2));
		META_ASSERT;
		return(META_FAILURE);
	}

	if (XI64GR(&windowEnd, &pRecBuf->endOffset))
	{
		return(META_FAIL_DATA_NOT_IN_BUFFER);
	}

	META_PRINT_TRACE_2( "copyRecordPlayBuffer(windowEnd=%s, actualReadEnd=%s)",
						MetaUtlXi64ToHex(windowEnd, hex64Buffer),
						MetaUtlXi64ToHex(actualReadEnd, hex64Buffer2));

	/*
	  Repeatedly copy a playback segment at a time until we've got all the data.
	 */
	while (BytesToCopy > 0)
	{
		/*
		  Find the offset in the buffer and length to end of segment.  But don't
		  read more than we have to.
		 */
		if ((metaStatus = playBufferOffsetLen(pFilePlayDesc,
											  actualReadEnd,
											  &playBufferOff,
											  &lengthInSegment)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		if (lengthInSegment > BytesToCopy)
		{
			lengthInSegment = BytesToCopy;
		}
		/*
		  Copy to this segment.
		 */
		memcpy((pPlayBuf->pBuffer + playBufferOff), (pRecBuf->pBuffer + recBufferOff), (unsigned int)lengthInSegment);
		/*
		  We may have more to read, so update the pointers and count.
		 */
		XI64SetLong(&temp64, 0, lengthInSegment);
		XI64Add(&actualReadEnd, &actualReadEnd, &temp64);
		recBufferOff	+= lengthInSegment;
		BytesToCopy		-= lengthInSegment;
	}

  return(META_SUCCESS);
}

/******************************************************************************
 *
 * updatePlayFiles -- update the play files according to the window
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 *	It is assumed that windowStart and windowEnd are in the mblock boundaries
 *  so there is a valid mblock that contains them.
 *
 *  ******** It is assumed that META_INVALID_MBLOCK_NUM is 0 ********
 *
 * INPUTS
 *		pFilePlayDesc		-> Context Buffer's File Play Descriptor
 *		windowStart			start of window - inclusive
 *		windowEnd			end of window - exclusive
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data read, else Failure status
 *
 ******************************************************************************/
static META_STATUS updatePlayFiles(FILE_PLAY_DESC	   *pFilePlayDesc,
								   META_FILE_OFF		windowStart,
								   META_FILE_OFF		windowEnd)
{
	META_DEBUG_DEFINE_FUNC("updatePlayFiles");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK 	    prevAssignMblock;
	META_MIT_ASSIGN_MBLOCK 	    nextAssignMblock;
	META_MIT_INDEX_MBLOCK 	    prevIndexMblock;
	META_MIT_INDEX_MBLOCK 	    nextIndexMblock;
	XI64						windowAverage;
	XI64						mblockAverage;
	XI64						temp64;
	META_MBLOCK_NUM				startFileNum;
	META_MBLOCK_NUM				endFileNum;
	unsigned int				prevFileNum;
	unsigned int				nextFileNum;
	unsigned int				newCurrentFileNum;
	META_MBLOCK_NUM				newPrevFileNum;
	META_FILE_OFF				startFileStartOffset;
	META_FILE_OFF				startFileEndOffset;
	META_FILE_OFF				endFileStartOffset;
	META_FILE_OFF				endFileEndOffset;
	META_FILE_OFF				prevFileStartOffset;
	META_FILE_OFF				nextFileStartOffset;
	META_FILE_OFF				nextFileEndOffset;
	META_FILE_OFF				newCurrentFileStartOffset;
	META_FILE_OFF				newCurrentFileEndOffset;
	META_FILE_OFF				newPrevFileStartOffset;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	prevFileNum = META_INVALID_MBLOCK_NUM;
	nextFileNum = META_INVALID_MBLOCK_NUM;
	prevFileStartOffset = Zero64;

	META_PRINT_TRACE_4(
				  "updatePlayFiles (con=0x%lx, buf=%u): request with"
				  " windowStart=%s, and windowEnd=%s",
				  pFilePlayDesc->playConHandle,
				  pFilePlayDesc->contextBuffer,
				  MetaUtlXi64ToHex(windowStart, hex64Buffer1),
				  MetaUtlXi64ToHex(windowEnd, hex64Buffer2));

	/*
	  The assumption is that we don't skip mblocks and that windowStart and
	  windowEnd are either in the same mblock or in two adjacent mblocks.


	  Getting the following data:
	  1) data of the mblock that contains windowStart.
	  2) data of mblock that contains windowEnd.
	  3) prevAssignMblock/prevIndexMblock - the mblock that is before 1
	  4) nextAssignMblock/nextIndexMblock - the mblock that is after 2
	*/
	XI64Set(&temp64, &windowStart);
	if (XI64Equal(&windowStart, &windowEnd))
	{
		/*
		  if requesting a window where start==end, and end is exclusive,\
		  then we want to make start exclusive too.
		  For example, if requesting b0:b0, b0 of end is exclusive (and might
		  be one past the end of the last mblock), so we subtract 1 to make the
		  end be af.  But then, if the start remains as b0, then it is an invalid
		  window where start is greater than end, and the start of b0 might also
		  be one past the end of the last mblock.  Thus in the case of start==end,
		  we also subtract 1 from the start.
		 */
		if (XI64GR(&windowStart, &Zero64))
		{
			XI64Sub(&temp64, &windowStart, &One64);
		}
	}
	metaStatus = getNewNonGcedFileData (META_NULL_HANDLE,
								 pFilePlayDesc->playConHandle,
								 pFilePlayDesc->contextBuffer,
								 temp64,
								 &startFileNum,
								 &startFileStartOffset,
								 &startFileEndOffset);

	if (metaStatus == META_SUCCESS)
	{
		if (startFileNum == META_INVALID_MBLOCK_NUM)
		{
			META_PRINT_ERROR_3(
				"updatePlayFiles(con=0x%lx, buf=%u): startFileNum=%u",
				pFilePlayDesc->playConHandle,
				pFilePlayDesc->contextBuffer,
				startFileNum);

				META_ASSERT;
				metaStatus = META_FAIL_INTERNAL;
		}
		else
		{
			/*
			   windowEnd is exclusive and meta_mit expects inclusive values so
			   subtract 1 unless windowEnd is 0 as can happen when opening
			   minimal play buffer.
			 */
			if (XI64GR(&windowEnd, &Zero64))
			{
				XI64Sub(&temp64, &windowEnd, &One64);
			}
			else
			{
				XI64SetLong(&temp64, 0, 0);
			}
			metaStatus = getNewNonGcedFileData (META_NULL_HANDLE,
										 pFilePlayDesc->playConHandle,
										 pFilePlayDesc->contextBuffer,
										 temp64,
										 &endFileNum,
										 &endFileStartOffset,
										 &endFileEndOffset);

			if (metaStatus == META_SUCCESS)
			{
				if (endFileNum == META_INVALID_MBLOCK_NUM)
				{
					META_PRINT_ERROR_3(
						"updatePlayFiles(con=0x%lx, buf=%u): endFileNum=%u",
						pFilePlayDesc->playConHandle,
						pFilePlayDesc->contextBuffer,
						endFileNum);

					META_ASSERT;
					metaStatus = META_FAIL_INTERNAL;
				}
			}
		}
	}


	if (metaStatus == META_SUCCESS)
	{
		switch (pFilePlayDesc->contextBuffer)
		{
		case META_ASSIGNMENTS_FILE:
			/*
			  A GC mblock may be returned, this is done on purpose since we
			  don't want to skip GCed mblocks
			 */
			metaStatus = MetaMitGetPrevAssignMblock(
										pFilePlayDesc->playConHandle,
										startFileNum,
										(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
										(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
										&prevAssignMblock);

			if (metaStatus == META_SUCCESS)
			{
				if (   (prevAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& (!(prevAssignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED))
				  )
				{
					prevFileNum 		= prevAssignMblock.mblockNum;
					prevFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											pFilePlayDesc->contextBuffer,
											&prevAssignMblock);

				}
				/*
				  In this case, prevFileNum is META_INVALID_MBLOCK_NUM.
				  pFilePlayDesc->previousFile may be META_INVALID_MBLOCK_NUM,
				  But in this case, baseOffset must equal currentBase.
				 */
				else
				{
					prevFileStartOffset = startFileStartOffset;
				}

				metaStatus = MetaMitGetNextAssignMblock(
											pFilePlayDesc->playConHandle,
											endFileNum,
											(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
											(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
											&nextAssignMblock);
			}

			if (metaStatus == META_SUCCESS)
			{
				if (   (nextAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& (!(nextAssignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED))
				  )
				{
					nextFileNum 		= nextAssignMblock.mblockNum;
					nextFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											pFilePlayDesc->contextBuffer,
											&nextAssignMblock);

					nextFileEndOffset	= MetaMitGetLastOffsetInAssignMblock(
											pFilePlayDesc->contextBuffer,
											&nextAssignMblock);
				}
			}
		break;


		case META_VALUES_FILE:
			/*
			  A GC mblock may be returned, this is done on purpose since we
			  don't want to skip GCed mblocks
			 */
			metaStatus = MetaMitGetPrevAssignMblock(
										pFilePlayDesc->playConHandle,
										startFileNum,
										(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
										(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
										&prevAssignMblock);

			if (metaStatus == META_SUCCESS)
			{
				if (   (prevAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& (!(prevAssignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED))
				  )
				{
					prevFileNum 		= prevAssignMblock.mblockNum;
					prevFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											pFilePlayDesc->contextBuffer,
											&prevAssignMblock);

				}
				/*
				  In this case, prevFileNum is META_INVALID_MBLOCK_NUM.
				  pFilePlayDesc->previousFile may be META_INVALID_MBLOCK_NUM,
				  But in this case, baseOffset must equal currentBase.
				 */
				else
				{
					prevFileStartOffset = startFileStartOffset;
				}

				metaStatus = MetaMitGetNextAssignMblock(
											pFilePlayDesc->playConHandle,
											endFileNum,
											(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
											(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
											&nextAssignMblock);
			}

			if (metaStatus == META_SUCCESS)
			{
				if (   (nextAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& (!(nextAssignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED))
				  )
				{
					nextFileNum 		= nextAssignMblock.mblockNum;
					nextFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											pFilePlayDesc->contextBuffer,
											&nextAssignMblock);

					nextFileEndOffset	= MetaMitGetLastOffsetInAssignMblock(
											pFilePlayDesc->contextBuffer,
											&nextAssignMblock);
				}
			}
		break;


		case META_INDEX_FILE:
			/*
			  A GC mblock may be returned, this is done on purpose since we
			  don't want to skip GCed mblocks
			 */
			metaStatus = MetaMitGetPrevIndexMblock(
										pFilePlayDesc->playConHandle,
										startFileNum,
										(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
										(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
										&prevIndexMblock);

			if (metaStatus == META_SUCCESS)
			{
				if (   (prevIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& (!(prevIndexMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED))
				  )
				{
					prevFileNum			= prevIndexMblock.mblockNum;
					prevFileStartOffset	= prevIndexMblock.firstIndexFileOff;
				}
				/*
				  In this case, prevFileNum is META_INVALID_MBLOCK_NUM.
				  pFilePlayDesc->previousFile may be META_INVALID_MBLOCK_NUM,
				  But in this case, baseOffset must equal currentBase.
				 */
				else
				{
					prevFileStartOffset	= startFileStartOffset;
				}
				metaStatus = MetaMitGetNextIndexMblock(
											pFilePlayDesc->playConHandle,
											endFileNum,
											(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
											(META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED,
											&nextIndexMblock);
			}

			if (metaStatus == META_SUCCESS)
			{
				if (   (nextIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& (!(nextIndexMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED))
				  )
				{
					nextFileNum			= nextIndexMblock.mblockNum;
					nextFileStartOffset	= nextIndexMblock.firstIndexFileOff;
					nextFileEndOffset	= nextIndexMblock.lastIndexFileOff;
				}
			}
		break;
		default:
			metaStatus = META_FAILURE;

			META_PRINT_ERROR_2(
				"updatePlayFiles(con=0x%lx, buf=%u):INVALID context buffer!",
				pFilePlayDesc->playConHandle,
				pFilePlayDesc->contextBuffer);
			break;
		}
 	}

	XI64Add(&windowAverage, &windowEnd, &windowStart);
	XI64Div(&windowAverage, &windowAverage, &Two64);

    if (metaStatus == META_SUCCESS)
    {
	    META_PRINT_TRACE_6 (
			"updatePlayFiles(con=0x%lx, buf=%u): prevFil=%u, startFil=%u,"
			" endFil=%u, nextFil=%u",
			pFilePlayDesc->playConHandle,
			pFilePlayDesc->contextBuffer,
			prevFileNum,
			startFileNum,
			endFileNum,
			nextFileNum);

		/*
		    If windowStart and windowEnd are not in the same mblock take their
		    mblocks
              */
		if (startFileNum != endFileNum)
		{
			/*
				in case that the end of the window is in a GCed mblock, the
				endFileNum will be the first non GCed mblock, but it is not adjacent
				to the startFileNum. So the returen mblock will be the first and
				his prev.
			*/
			if ((startFileNum+1) != endFileNum)
			{
				META_PRINT_DEBUG_6 (
					"updatePlayFiles(con=0x%lx, buf=%u), "
					"startFileNum[%d]+1 != endFileNum[%d]. "
					"setting the newCurrent to: %d, newPrev to: %d",
					pFilePlayDesc->playConHandle,
					pFilePlayDesc->contextBuffer,
					startFileNum,
					endFileNum,
					startFileNum,
					prevFileNum);

				newCurrentFileNum			= startFileNum;
				newCurrentFileStartOffset	= startFileStartOffset;
				newCurrentFileEndOffset		= startFileEndOffset;
				newPrevFileNum				= prevFileNum;
				newPrevFileStartOffset		= prevFileStartOffset;

			}
			else
			{
				newCurrentFileNum			= endFileNum;
				newCurrentFileStartOffset	= endFileStartOffset;
				newCurrentFileEndOffset		= endFileEndOffset;
				newPrevFileNum				= startFileNum;
				newPrevFileStartOffset		= startFileStartOffset;
			}
		}
		/*
		  If windowStart and windowEnd are in the same mblock, take their
		  mblock and the previous or the next one according to the average and
		  whether the next mblock exists.
	    */
		else
		{
			if(MetaUtlTestInvalidUI64(&startFileEndOffset))
			{
				/*
				  In case end offset of the mblock is invalid (last mblock in currently recording)
				  We will keep this mlock as current and set its previous as prev.
				*/
				mblockAverage = startFileStartOffset;
			}
			else
			{
				XI64Add(&mblockAverage, &startFileEndOffset, &startFileStartOffset);
				XI64Div(&mblockAverage, &mblockAverage, &Two64);
			}

			META_PRINT_TRACE_2(
						  "updatePlayFiles : mblockAverage[%s],"
						  " windowAverage[%s]",
						  MetaUtlXi64ToHex(mblockAverage, hex64Buffer1),
						  MetaUtlXi64ToHex(windowAverage, hex64Buffer2));

			/*
			  In case nextFileNum is invalid,
			  we should open the previous mblock - even if there is no previous.
			*/
			if (   (	(XI64GE(&mblockAverage, &windowAverage))
					 &&	(prevFileNum != META_INVALID_MBLOCK_NUM)
					)
				|| (nextFileNum == META_INVALID_MBLOCK_NUM)
			   )
			{
				newCurrentFileNum			= startFileNum;
				newCurrentFileStartOffset	= startFileStartOffset;
				newCurrentFileEndOffset		= startFileEndOffset;
				newPrevFileNum				= prevFileNum;
				newPrevFileStartOffset		= prevFileStartOffset;
				META_PRINT_TRACE_5(
							  "updatePlayFiles newCurrentFileNum=%d, newCurrentFileStartOffset=%s, "
							  "newCurrentFileEndOffset=%s, newPrevFileNum=%d, and newPrevFileStartOffset=%s",
							  newCurrentFileNum,
								MetaUtlXi64ToHex(newCurrentFileStartOffset, hex64Buffer1),
								MetaUtlXi64ToHex(newCurrentFileEndOffset, hex64Buffer2),
								newPrevFileNum,
							  MetaUtlXi64ToHex(newPrevFileStartOffset, hex64Buffer3));
 			}
			else
			{
				newCurrentFileNum			= nextFileNum;
				newCurrentFileStartOffset	= nextFileStartOffset;
				newCurrentFileEndOffset		= nextFileEndOffset;
				newPrevFileNum				= startFileNum;
				newPrevFileStartOffset		= startFileStartOffset;
				META_PRINT_TRACE_5(
							  "updatePlayFiles: newCurrentFileNum=%d, newCurrentFileStartOffset=%s, "
							  "newCurrentFileEndOffset=%s, newPrevFileNum=%d, and newPrevFileStartOffset=%s",
							  newCurrentFileNum,
								MetaUtlXi64ToHex(newCurrentFileStartOffset, hex64Buffer1),
								MetaUtlXi64ToHex(newCurrentFileEndOffset, hex64Buffer2),
								newPrevFileNum,
							  MetaUtlXi64ToHex(newPrevFileStartOffset, hex64Buffer3));
			}
		}

		/* Opening and Closing the files as needed */
		metaStatus = updatePlayFilesAsNeeded(pFilePlayDesc,
											 newCurrentFileNum,
											 newCurrentFileStartOffset,
											 newCurrentFileEndOffset,
											 newPrevFileNum,
											 newPrevFileStartOffset);
    }

	return(metaStatus);
}


#define META_CATCH_THE_ERROR(metaStatus) 	if(metaStatus != META_SUCCESS) \
											{	\
												META_PRINT_FATAL_0( "FATAL error occurs"); \
											}

/******************************************************************************
 *
 * updatePlayFilesAsNeeded -- close and open play files as needed
 *
 *	If files are opened closed, the play buffer boundaries are updated.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 *	newCurrentFileNum is always valid.
 *  newPrevFileNum may be META_INVALID_MBLOCK_NUM
 *
 * INPUTS
 *		pFilePlayDesc				-> Context Buffer's File Play Descriptor
 *		newCurrentFileNum			may be new current file
 *		newCurrentFileStartOffset	new current file start offset
 *		newCurrentFileEndOffset		new current file end offset
 *		newPrevFileNum				may be new previous file
 *		newPrevFileStartOffset		new previous file start offset
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data read, else Failure status
 *
 ******************************************************************************/
static META_STATUS updatePlayFilesAsNeeded(
							FILE_PLAY_DESC	   *pFilePlayDesc,
							unsigned int		newCurrentFileNum,
							META_FILE_OFF		newCurrentFileStartOffset,
							META_FILE_OFF		newCurrentFileEndOffset,
							unsigned int		newPrevFileNum,
							META_FILE_OFF		newPrevFileStartOffset)
{
	META_DEBUG_DEFINE_FUNC("updatePlayFilesAsNeeded");

	META_STATUS		metaStatus;
	BUFFER_DESC	   *pBufferDesc;
	unsigned int	oldCurrentFileNum;
	unsigned int	oldPrevFileNum;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif


	metaStatus = META_SUCCESS;

	META_PRINT_TRACE_5(
				  "updatePlayFilesAsNeeded: newCurrentFileNum=%d, newCurrentFileStartOffset=%s, "
				  "newCurrentFileEndOffset=%s, newPrevFileNum=%d, and newPrevFileStartOffset=%s",
				  newCurrentFileNum,
					MetaUtlXi64ToHex(newCurrentFileStartOffset, hex64Buffer1),
					MetaUtlXi64ToHex(newCurrentFileEndOffset, hex64Buffer2),
					newPrevFileNum,
				  MetaUtlXi64ToHex(newPrevFileStartOffset, hex64Buffer3));

	if(		(newPrevFileNum < (newCurrentFileNum-1))
		&&	(newPrevFileNum != META_INVALID_MBLOCK_NUM)
	  )
	{
		META_PRINT_FATAL_2(
					   "updatePlayFilesAsNeeded: newPrevFileNum < (newCurrentFileNum-1)"
					   "newPrevFileNum[%d], newCurrentFileNum[%d]",
					   newPrevFileNum,
					   newCurrentFileNum);
		META_ASSERT;
	}

	oldCurrentFileNum	= pFilePlayDesc->currentFile;
	oldPrevFileNum		= pFilePlayDesc->previousFile;

	/* shifting one file backwards, newCurernt equals the previous file */
	if (newCurrentFileNum == pFilePlayDesc->previousFile)
	{
		metaStatus = MetaCloseReadFile(pFilePlayDesc->playConHandle,
									   pFilePlayDesc->contextBuffer,
									   pFilePlayDesc->currentFile,
									   XFALSE);
		META_CATCH_THE_ERROR(metaStatus);

		if (metaStatus == META_SUCCESS)
		{
			pFilePlayDesc->currentFile = pFilePlayDesc->previousFile;
			pFilePlayDesc->currentBase = pFilePlayDesc->baseOffset;

			if (newPrevFileNum != META_INVALID_MBLOCK_NUM)
			{
				metaStatus = MetaOpenFileRead(
								pFilePlayDesc->playConHandle,
								pFilePlayDesc->contextBuffer,
								newPrevFileNum,
								XFALSE);
				META_CATCH_THE_ERROR(metaStatus);
			}

			/*
			  if newPrevFileNum == META_INVALID_MBLOCK_NUM, then
			  newPrevFileStartOffset = pFilePlayDesc->currentBase as should
			 */
			if (metaStatus == META_SUCCESS)
			{
				pFilePlayDesc->previousFile = newPrevFileNum;
				pFilePlayDesc->baseOffset   = newPrevFileStartOffset;
			}
		}
	}
	/* shifting one file forwards, newPrev equals the current file */
	else if (newPrevFileNum == pFilePlayDesc->currentFile)
	{
		if (pFilePlayDesc->previousFile != META_INVALID_MBLOCK_NUM)
		{
			metaStatus = MetaCloseReadFile(pFilePlayDesc->playConHandle,
										   pFilePlayDesc->contextBuffer,
										   pFilePlayDesc->previousFile,
										   XFALSE);
			META_CATCH_THE_ERROR(metaStatus);
		}

		if (metaStatus == META_SUCCESS)
		{
			pFilePlayDesc->previousFile = pFilePlayDesc->currentFile;
			pFilePlayDesc->baseOffset   = pFilePlayDesc->currentBase;

			metaStatus = MetaOpenFileRead(
							pFilePlayDesc->playConHandle,
							pFilePlayDesc->contextBuffer,
							newCurrentFileNum,
							XFALSE);
			META_CATCH_THE_ERROR(metaStatus);

			if (metaStatus == META_SUCCESS)
			{
				pFilePlayDesc->currentFile = newCurrentFileNum;
				pFilePlayDesc->currentBase = newCurrentFileStartOffset;
			}
		}
	}
	else if (   (newCurrentFileNum != pFilePlayDesc->currentFile)
			 && (newPrevFileNum != pFilePlayDesc->previousFile)
			)
	{
		/* pFilePlayDesc->currentFile cannot be META_INVALID_MBLOCK_NUM */
		metaStatus = MetaCloseReadFile(pFilePlayDesc->playConHandle,
									   pFilePlayDesc->contextBuffer,
									   pFilePlayDesc->currentFile,
									   XFALSE);
		META_CATCH_THE_ERROR(metaStatus);

		if (metaStatus == META_SUCCESS)
		{
			pFilePlayDesc->currentFile = META_INVALID_MBLOCK_NUM;

			if (pFilePlayDesc->previousFile != META_INVALID_MBLOCK_NUM)
			{
				metaStatus = MetaCloseReadFile(pFilePlayDesc->playConHandle,
											   pFilePlayDesc->contextBuffer,
											   pFilePlayDesc->previousFile,
											   XFALSE);
				META_CATCH_THE_ERROR(metaStatus);
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			pFilePlayDesc->previousFile = META_INVALID_MBLOCK_NUM;

			metaStatus = MetaOpenFileRead(
								pFilePlayDesc->playConHandle,
								pFilePlayDesc->contextBuffer,
								newCurrentFileNum,
								XFALSE);
			META_CATCH_THE_ERROR(metaStatus);
		}

		if (metaStatus == META_SUCCESS)
		{
			pFilePlayDesc->currentFile = newCurrentFileNum;
			pFilePlayDesc->currentBase = newCurrentFileStartOffset;

			if (newPrevFileNum != META_INVALID_MBLOCK_NUM)
			{
				metaStatus = MetaOpenFileRead(
									pFilePlayDesc->playConHandle,
									pFilePlayDesc->contextBuffer,
									newPrevFileNum,
									XFALSE);
				META_CATCH_THE_ERROR(metaStatus);
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			pFilePlayDesc->previousFile = newPrevFileNum;
			pFilePlayDesc->baseOffset   = newPrevFileStartOffset;
		}
	}
	else
	{
		/* newCurrent is different from the current file */
		/*
			If newCurrent is different and prev is not different, it means that
			prev MUST be invalid
		*/
		if (newCurrentFileNum != pFilePlayDesc->currentFile)
		{
			/* pFilePlayDesc->currentFile cannot be META_INVALID_MBLOCK_NUM */
			metaStatus = MetaCloseReadFile(pFilePlayDesc->playConHandle,
										   pFilePlayDesc->contextBuffer,
										   pFilePlayDesc->currentFile,
										   XFALSE);
			META_CATCH_THE_ERROR(metaStatus);

			if (metaStatus == META_SUCCESS)
			{
				pFilePlayDesc->currentFile = META_INVALID_MBLOCK_NUM;

				metaStatus = MetaOpenFileRead(
									pFilePlayDesc->playConHandle,
									pFilePlayDesc->contextBuffer,
									newCurrentFileNum,
									XFALSE);
				META_CATCH_THE_ERROR(metaStatus);
			}

			if (metaStatus == META_SUCCESS)
			{
				pFilePlayDesc->currentFile = newCurrentFileNum;
				pFilePlayDesc->currentBase = newCurrentFileStartOffset;
				/* when prevFile is invalid, baseOffset must equal currentBase,
				but now there is a new currFile so must update baseOffset */
				if (newPrevFileNum == META_INVALID_MBLOCK_NUM)
				{
					pFilePlayDesc->baseOffset = pFilePlayDesc->currentBase;
				}
			}
		}
		/* newPrev is different from the previous file */
		/*
			since curr is the same, this can occur only when prev becomes
			INVALID
		*/
		else if (	(metaStatus == META_SUCCESS)
				 &&	(newPrevFileNum != pFilePlayDesc->previousFile)
		   )
		{
			if (pFilePlayDesc->previousFile != META_INVALID_MBLOCK_NUM)
			{
				metaStatus = MetaCloseReadFile(pFilePlayDesc->playConHandle,
											   pFilePlayDesc->contextBuffer,
											   pFilePlayDesc->previousFile,
											   XFALSE);
				META_CATCH_THE_ERROR(metaStatus);
			}
			if (metaStatus == META_SUCCESS)
			{
				pFilePlayDesc->previousFile = META_INVALID_MBLOCK_NUM;

				if (newPrevFileNum != META_INVALID_MBLOCK_NUM)
				{
					metaStatus = MetaOpenFileRead(
										pFilePlayDesc->playConHandle,
										pFilePlayDesc->contextBuffer,
										newPrevFileNum,
										XFALSE);
					META_CATCH_THE_ERROR(metaStatus);
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				pFilePlayDesc->previousFile = newPrevFileNum;
				pFilePlayDesc->baseOffset   = newPrevFileStartOffset;
			}
		}
	}

	if (   (metaStatus == META_SUCCESS)
		&& (   (oldCurrentFileNum != newCurrentFileNum)
		    || (oldPrevFileNum != newPrevFileNum)
		  )
	  )
	{
		META_PRINT_DEBUG_6 (
			"updatePlayFilesAsNeeded(con=0x%lx, buf=%u): old prev/cur (%u, %u)"
			" new prev/cur (%u, %u).",
			pFilePlayDesc->playConHandle,
			pFilePlayDesc->contextBuffer,
			oldPrevFileNum,
			oldCurrentFileNum,
			newPrevFileNum,
			newCurrentFileNum);
	}

	/*
	  Updating the play buffer's boundaries to be inside the current and
	  previous files.
	*/
	if (metaStatus == META_SUCCESS)
	{
		pBufferDesc = &pFilePlayDesc->playbackBuffer;

		if (!XI64GE(&(pBufferDesc->startOffset), &newPrevFileStartOffset))
		{
			META_PRINT_TRACE_2(
						  "updatePlayFilesAsNeeded: pBufferDesc->startOffset was=%s, changing it to %s",
							MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer1),
							MetaUtlXi64ToHex(newPrevFileStartOffset, hex64Buffer2));
			pBufferDesc->startOffset = newPrevFileStartOffset;
		}
		if (!XI64GE(&(pBufferDesc->endOffset), &newPrevFileStartOffset))
		{
			META_PRINT_TRACE_2(
						  "updatePlayFilesAsNeeded: pBufferDesc->endOffset was=%s, changing it to %s",
							MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer1),
							MetaUtlXi64ToHex(newPrevFileStartOffset, hex64Buffer2));
			pBufferDesc->endOffset = newPrevFileStartOffset;
		}
		/*
		  If both startOffset and endOffset are after the current files they
		  are set to be the previous start offset.
		 */
		if (XI64GR(&(pBufferDesc->startOffset), &newCurrentFileEndOffset))
		{
			META_PRINT_TRACE_3(
						"updatePlayFilesAsNeeded: pBufferDesc->startOffset was=%s, pBufferDesc->endOffset was=%s,"
						"changing both to %s",
						MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer1),
						MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer2),
						MetaUtlXi64ToHex(newPrevFileStartOffset, hex64Buffer3));
			pBufferDesc->startOffset = newPrevFileStartOffset;
			pBufferDesc->endOffset = newPrevFileStartOffset;
		}
		else
		{
			/*
				in active recording newCurrentFileEndOffset would be invalid (infinitiy)
			*/
			if (!MetaUtlTestInvalidUI64(&newCurrentFileEndOffset))
			{
				/*
					newCurrentFileEndOffset is inclusive (received from meta_mit), but
					pBufferDesc->endOffset is exclusive. so the comparison done to newCurrentFileEndOffset+1
				*/
				XI64Add(&newCurrentFileEndOffset, &newCurrentFileEndOffset, &One64);
				if (XI64GR(&(pBufferDesc->endOffset), &newCurrentFileEndOffset))
		{
			META_PRINT_TRACE_2(
						  "updatePlayFilesAsNeeded: pBufferDesc->endOffset was=%s, changing it to %s",
							MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer1),
							MetaUtlXi64ToHex(newCurrentFileEndOffset, hex64Buffer2));
			pBufferDesc->endOffset = newCurrentFileEndOffset;
		}
	}
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * readFilePlay -- read from file into Playback buffer
 *
 * This function reads data from a file into a Playback buffer, breaking it up
 * into segments as required.  A pointer following the read data is returned,
 * allowing end-of-file to be handled by the caller.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		pFilePlayDesc			-> Context Buffer's File Play Descriptor
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *								associated with the Play Context.
 *		startOff				file offset of the start of the data
 *		requestedEndOff			file offset following requested end of data
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data read, else Failure status
 *		pActualEndOff			-> file offset following the data actually read
 *
 ******************************************************************************/
static META_STATUS readFilePlay	(FILE_PLAY_DESC			   *pFilePlayDesc,
								 FILE_MASTER_DESC		   *pFileMasterDesc,
								 META_FILE_OFF				startOff,
								 META_FILE_OFF				requestedEndOff,
								 META_FILE_OFF			   *pActualEndOff)
{
	META_DEBUG_DEFINE_FUNC("readFilePlay");

	META_STATUS				status;
	META_FILE_RW_LENGTH		lengthRemaining;
	META_BUFFER_OFF			bufferOff;
	META_FILE_RW_LENGTH		lengthInSegment;
	META_FILE_RW_LENGTH		lengthRead;
	XI64					lengthRead64;
	XI64					temp64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_TRACE_3( "readFilePlay(con=0x%lx, startOff=%s, requestedEndOff=%s)",
				  pFilePlayDesc->playConHandle,
				  MetaUtlXi64ToHex(startOff, hex64Buffer),
				  MetaUtlXi64ToHex(requestedEndOff, hex64Buffer2));

	/*
	  Initialize how far we've actually read and the number of bytes to be read.
	 */
	*pActualEndOff = startOff;
	XI64Sub(&temp64, &requestedEndOff, &startOff);
	XI64GetLong(&temp64, &tmpHigh, &lengthRemaining);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_3( "readFilePlay(con=0x%lx): Invalid range %s:%s!",
					  pFilePlayDesc->playConHandle,
					  MetaUtlXi64ToHex(startOff, hex64Buffer),
					  MetaUtlXi64ToHex(requestedEndOff, hex64Buffer2));
		META_ASSERT;
		return(META_FAIL_INTERNAL);
	}

	/*
	  Repeatedly read a playback segment at a time until we've got all the data,
	  or until we reach end of file.
	 */
	while (lengthRemaining > 0)
	{
		/*
		  Find the offset in the buffer and length to end of segment.  But don't
		  read more than we have to.
		 */
		if ((status = playBufferOffsetLen(pFilePlayDesc,
										  startOff,
										  &bufferOff,
										  &lengthInSegment)) != META_SUCCESS)
		{
			return(status);
		}
		if (lengthInSegment > lengthRemaining)
		{
			lengthInSegment = lengthRemaining;
		}

		/*
		  Read to the end of the segment, returning if it fails.
		 */
		if ((status = readContextFile(pFilePlayDesc->playConHandle,
									  pFilePlayDesc,
									  pFileMasterDesc,
									  (pFilePlayDesc->playbackBuffer.pBuffer+bufferOff),
									  startOff,
									  lengthInSegment,
									  &lengthRead)) != META_SUCCESS)
		{
			return(status);
		}

		META_PRINT_TRACE_3(
					  "readFilePlay : readContextFile have been called with"
					  " startOff=%s, lengthInSegment=%u, lengthRead=%u",
					  MetaUtlXi64ToHex(startOff, hex64Buffer),
					  lengthInSegment,
					  lengthRead);

		/*
		  Update the end of the read.  If it was only a partial read, we're done,
		  so return success.
		 */
		XI64SetLong(&lengthRead64, 0, lengthRead);
		XI64Add(pActualEndOff, pActualEndOff, &lengthRead64);
		if (lengthRead < lengthInSegment)
		{
			META_PRINT_TRACE_2(
						  "lengthRead=%d, lengthInSegment=%d",
						  lengthRead,
						  lengthInSegment);

			return(META_SUCCESS);
		}
		/*
		  We may have more to read, so update the file pointer and count.
		 */
		XI64Add(&startOff, &startOff, &lengthRead64);
		lengthRemaining -= lengthInSegment;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * freeRecordSpace -- frees up space in a Record Buffer
 *
 * This function frees up space in a full Record Buffer, for data that is about
 * to be written into it.
 *
 * Existing data is shifted "down" the buffer, overwriting what has been written
 * to the file.  If necessary, flushRecordBuffer is called to write additional
 * data.
 *
 * INPUTS
 *		pFileMasterDesc			-> Context Buffer's Master File Descriptor
 *		dataLength				number of bytes of data to be written
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pFreedLength			-> number of bytes now available
 *      pflushNeeded        XTRUE if during operation, the files were flushed
 *
 ******************************************************************************/
static META_STATUS freeRecordSpace	(FILE_MASTER_DESC		   *pFileMasterDesc,
									 META_BUFFER_OFF			dataLength,
                                     META_BUFFER_OFF           *pFreedLength,
                                     XBOOL                     *pIsFlushed)
{
	META_DEBUG_DEFINE_FUNC("freeRecordSpace");

	META_STATUS				status;
	BUFFER_DESC			   *pBufferDesc;
	XI64					shiftOffset64;
	XI64					bytesWritten64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

    /* set the value of the flushed flag to false */
    if (pIsFlushed != NULL)
	{
        *pIsFlushed = XFALSE;
	}

	/*
	  Add the space needed to the current end of buffer and round it up to a
	  Record Segment boundary.  The difference between this and the current end
	  of buffer is the amount to shift.
	 */
	pBufferDesc	= &pFileMasterDesc->recordBuffer;
	XI64SetLong(&shiftOffset64, 0, dataLength);
	XI64Add(&shiftOffset64, &shiftOffset64, &pBufferDesc->endOffset);
	if ((status = roundUpSegment(pFileMasterDesc->currentBase,
								 pFileMasterDesc->baseOffset,
								 shiftOffset64,
								 *pRecordSegmentSize,
								 &shiftOffset64)) != META_SUCCESS)
	{
		return(status);
	}
	XI64Sub(&shiftOffset64, &shiftOffset64, &pBufferDesc->endOffset);

	/*
	  Now figure out how much data, up to a segment boundary, already has been
	  written to the file.
	 */
	if ((status = roundDownSegment(pFileMasterDesc->currentBase,
								   pFileMasterDesc->baseOffset,
								   pFileMasterDesc->nextWriteStart,
								   *pRecordSegmentSize,
								   &bytesWritten64)) != META_SUCCESS)
	{
		return(status);
	}
	XI64Sub(&bytesWritten64, &bytesWritten64, &pBufferDesc->startOffset);

	/*
	  If we need more space than is available, flush the Record Buffer to its
	  file.  But first call the Buffer Full Notification function, if any.  This
	  function could flush the record buffers in a coordinated fashion,
	  pre-empting flushRecordBuffer.
	 */
	if (!XI64GE(&bytesWritten64, &shiftOffset64))
	{
                META_PRINT_DEBUG_1( "freeRecordSpace(con=0x%lx): calling flushRecordBuffer",
                      pFileMasterDesc->masterConHandle);

		if (fnBufferFullNotify)
		{
			(*fnBufferFullNotify) (pFileMasterDesc->masterConHandle, pFileMasterDesc->currentFile);
		}
		if ((status = flushRecordBuffer(pFileMasterDesc, NULL)) != META_SUCCESS)
		{
			return(status);
		}

        /* flag that we flushed the current file, and we might have partial information in the buffer */
        if (pIsFlushed != NULL)
		{
            *pIsFlushed = XTRUE;
		}
	}

	/*
	  Shift data by the amount required.
	 */
	XI64GetLong(&shiftOffset64, &tmpHigh, &dataLength);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_3( "freeRecordSpace(con=0x%lx, fil=%u): Invalid shift offset %s",
					  pFileMasterDesc->masterConHandle,
					  pFileMasterDesc->currentFile,
					  MetaUtlXi64ToHex(shiftOffset64, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}

	memmove(pBufferDesc->pBuffer, (pBufferDesc->pBuffer + dataLength), (unsigned int)(pBufferDesc->totalWidth - dataLength));
	XI64Add(&pBufferDesc->startOffset, &pBufferDesc->startOffset, &shiftOffset64);

	META_PRINT_TRACE_5( "freeRecordSpace(con=0x%lx, fil=%u): shifted 0x%04x bytes by 0x%04x, buffer start %s.",
				  pFileMasterDesc->masterConHandle,
				  pFileMasterDesc->currentFile,
				  (pBufferDesc->totalWidth - dataLength),
				  dataLength,
				  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer));

	/*
	  Return the amount of freed space to the caller.
	 */
	*pFreedLength = dataLength;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * flushRecordBuffer -- writes data from a Record Buffer to its file
 *
 * This function writes unwritten data, if any, from the Record Buffer to the
 * associated file.
 *
 * INPUTS
 *		pFileMasterDesc			-> Context Buffer's Master File Descriptor
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pFileMasterDesc
 *			nextWriteStart			end of data written so far
 *		pBufferFlushed		Will only be initialized if pBufferFlushed != NULL.
 *							It will	be XTRUE, if buffer was flushed
 *							and XFALSE if buffer wasn't flushed.  Even upon
 *							failure status, this will contain a valid value
 *							representing what really occurred.
 *
 ******************************************************************************/
static META_STATUS flushRecordBuffer (FILE_MASTER_DESC	   *pFileMasterDesc,
									  XBOOL				   *pBufferFlushed)
{
	META_DEBUG_DEFINE_FUNC("flushRecordBuffer");

	META_STATUS				status;
	BUFFER_DESC			   *pBufferDesc;
	META_FILE_RW_LENGTH		writeLength;
	META_FILE_OFF			fileOffset;
	META_BUFFER_OFF			bufferOffset;
	XI64					temp64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	if (pBufferFlushed != NULL)
	{
		*pBufferFlushed = XFALSE;
	}
	/*
	  If no data has been written to the buffer since the last write to file,
	  just return.
	 */

	pBufferDesc	= &pFileMasterDesc->recordBuffer;

	if (XI64GE(&pFileMasterDesc->nextWriteStart, &pBufferDesc->endOffset))
	{
		return(META_SUCCESS);
	}

	/*
	  Compute the start and buffer offset of the first Record Segment containing
	  data to be written to the file.
	 */
	if ((status = roundDownSegment(pFileMasterDesc->currentBase,
								   pFileMasterDesc->baseOffset,
								   pFileMasterDesc->nextWriteStart,
								   *pRecordSegmentSize,
								   &fileOffset)) != META_SUCCESS)
	{
		return(status);
	}
	if (!XI64GE(&fileOffset, &pBufferDesc->startOffset))
	{
		fileOffset = pBufferDesc->startOffset;
	}
	XI64Sub(&temp64, &fileOffset, &pBufferDesc->startOffset);
	XI64GetLong(&temp64, &tmpHigh, &bufferOffset);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_3( "flushRecordBuffer(con=0x%lx, fil=%u): Invalid buffer offset: %s",
					  pFileMasterDesc->masterConHandle,
					  pFileMasterDesc->currentFile,
					  MetaUtlXi64ToHex(temp64, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}

	/*
	  Compute the length of the data to be written to the file.
	 */
	XI64Sub(&temp64, &pBufferDesc->endOffset, &fileOffset);
	XI64GetLong(&temp64, &tmpHigh, &writeLength);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_3( "flushRecordBuffer(con=0x%lx, fil=%u): Invalid write length: %s",
					  pFileMasterDesc->masterConHandle,
					  pFileMasterDesc->currentFile,
					  MetaUtlXi64ToHex(temp64, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}

	/*
	  Write to the file, and update the amount written.
	 */
	if ((status = writeBufferFile(pFileMasterDesc->masterConHandle,
								  pFileMasterDesc->contextBuffer,
								  pFileMasterDesc->currentFile,
								  XFALSE,
								  (pBufferDesc->pBuffer + bufferOffset),
								  writeLength,
								  pFileMasterDesc->currentBase,
								  fileOffset,
								  pFileMasterDesc->currentBase,
								  NULL)) != META_SUCCESS)
	{
		return(status);
	}
	pFileMasterDesc->nextWriteStart = pBufferDesc->endOffset;
	if (pBufferFlushed != NULL)
	{
		*pBufferFlushed = XTRUE;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * writeDataToAuxFile -- write data into an auxiliary file
 *
 * This function writes data into an auxiliary file.  The function writes
 * the number specified, or up to the Record Buffer's base offset, whichever
 * comes first.
 *
 * INPUTS
 *		masterConHandle			Context Handle
 *		pData					-> data to be written
 *		dataLength				maximum number of bytes to write
 *		fileOffset				file offset of write
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data was written successfully,
 *							failure status if an error was detected
 *		pLengthWritten			number of bytes actually written
 *
 ******************************************************************************/
static META_STATUS writeDataToAuxFile (FILE_MASTER_DESC	   *pFileMasterDesc,
									   const char		   *pData,
									   META_BUFFER_OFF		dataLength,
									   META_FILE_OFF		fileOffset,
									   META_BUFFER_OFF	   *pLengthWritten)
{
	META_DEBUG_DEFINE_FUNC("writeDataToAuxFile");

	META_STATUS					metaStatus;
	unsigned int				contextFile;
	META_FILE_OFF				fileStart;
	META_FILE_OFF				fileEnd;
	META_BUFFER_OFF				lengthWritten;
	XI64						lengthWritten64;
	XI64						end64;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_4  (
		"writeDataToAuxFile(con=0x%lx, buf=%u): fileOffset %s data length %lu",
		pFileMasterDesc->masterConHandle,
		pFileMasterDesc->contextBuffer,
		MetaUtlXi64ToHex(fileOffset, hex64Buffer),
		dataLength);

	*pLengthWritten = 0;


	/* Write as long as there is anything to write before the previous file */
	while (   (metaStatus == META_SUCCESS)
		   && (dataLength > 0)
		   && (!XI64GE(&fileOffset, &(pFileMasterDesc->baseOffset)))
		 )
	{
		metaStatus = getNewFileData (pFileMasterDesc->masterConHandle,
									 META_NULL_HANDLE,
									 pFileMasterDesc->contextBuffer,
									 fileOffset,
									 &contextFile,
									 &fileStart,
									 &fileEnd);

		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_4(
				"writeDataToAuxFile(con=0x%lx, buf=%u): fileOffset %s, "
				"data length %lu, getNewFileData failed",
				pFileMasterDesc->masterConHandle,
				pFileMasterDesc->contextBuffer,
				MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				dataLength);
			META_ASSERT;
		}

		/*
		  Closing the old aux file and opening the new aux file,
		  as needed.  Note that even if it is the same aux file,
		  but was opened for Read, we close it and open it for
		  Read/Write.
		*/
		if (   (metaStatus == META_SUCCESS)
			&& (pFileMasterDesc->auxFile != contextFile)
		   )
		{
			if (pFileMasterDesc->auxFile != META_INVALID_MBLOCK_NUM)
			{
				metaStatus = MetaCloseWriteFile(
										pFileMasterDesc->masterConHandle,
										pFileMasterDesc->contextBuffer,
										pFileMasterDesc->auxFile,
										XTRUE);
				if(metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_4(
						"writeDataToAuxFile(con=0x%lx, buf=%u): fileOffset %s, "
						"data length %lu, MetaCloseWriteFile failed",
						pFileMasterDesc->masterConHandle,
						pFileMasterDesc->contextBuffer,
						MetaUtlXi64ToHex(fileOffset, hex64Buffer),
						dataLength);
					META_ASSERT;
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				pFileMasterDesc->auxFile = META_INVALID_MBLOCK_NUM;
				metaStatus = MetaOpenFileWrite(
									pFileMasterDesc->masterConHandle,
									pFileMasterDesc->contextBuffer,
									contextFile,
									XTRUE);
				if(metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_4(
						"writeDataToAuxFile(con=0x%lx, buf=%u): fileOffset %s, "
						"data length %lu, MetaOpenFileWrite failed",
						pFileMasterDesc->masterConHandle,
						pFileMasterDesc->contextBuffer,
						MetaUtlXi64ToHex(fileOffset, hex64Buffer),
						dataLength);
					META_ASSERT;
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				pFileMasterDesc->auxFile			= contextFile;
				pFileMasterDesc->auxBase			= fileStart;
				pFileMasterDesc->auxEnd				= fileEnd;
			}
		}

		/*
		  Read from the file, returning error status if it fails.
		 */
		if (metaStatus == META_SUCCESS)
		{
			/*
			  pFileMasterDesc->auxEnd is inclusive but the parameter to
			  writeBufferFile should be exclusive
			*/
			XI64Add(&end64, &(pFileMasterDesc->auxEnd), &One64);
			metaStatus = writeBufferFile (
							pFileMasterDesc->masterConHandle,
							pFileMasterDesc->contextBuffer,
							pFileMasterDesc->auxFile,
							XTRUE,
							pData,
							dataLength,
							pFileMasterDesc->auxBase,
							fileOffset,
							end64,
							&lengthWritten);
			if(metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_4(
					"writeDataToAuxFile(con=0x%lx, buf=%u): fileOffset %s, "
					"data length %lu, writeBufferFile failed",
					pFileMasterDesc->masterConHandle,
					pFileMasterDesc->contextBuffer,
					MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					dataLength);
				META_ASSERT;
			}
		}

		/*
		  We may have more to read, so update the file pointer and count.
		 */
		if (metaStatus == META_SUCCESS)
		{
			XI64SetLong(&lengthWritten64, 0, lengthWritten);
			XI64Add(&fileOffset, &fileOffset, &lengthWritten64);
			dataLength -= lengthWritten;
			pData += lengthWritten;
			(*pLengthWritten) += lengthWritten;
		}
	} /* while */

	return(metaStatus);
}

/******************************************************************************
 *
 * writeBufferFile -- write data into a Record Buffer's file
 *
 * This function writes data into a Record Buffer's file.  The function writes
 * the number specified, or up to the specified offset, whichever comes first.
 *
 * INPUTS
 *		masterConHandle			Context Handle
 *		contextBuffer			buffer File
 *		contextFile				Context File (Current or Previous) number
 *		pData					-> data to be written
 *		dataLength				maximum number of bytes to write
 *		fileStart				offset of start of file
 *		fileOffset				file offset of write
 *		maxOffset				maximum offset at which to write
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data was written successfully,
 *							failure status if an error was detected
 *		pLengthWritten			number of bytes actually written
 *
 ******************************************************************************/
static META_STATUS writeBufferFile	(META_CONTEXT				masterConHandle,
									 META_CONTEXT_FILE			contextBuffer,
									 unsigned int				contextFile,
									 XBOOL						bIsAux,
									 const void				   *pData,
									 META_BUFFER_OFF			dataLength,
									 META_FILE_OFF				fileStart,
									 META_FILE_OFF				fileOffset,
									 META_FILE_OFF				maxOffset,
									 META_BUFFER_OFF		   *pLengthWritten)
{
	META_DEBUG_DEFINE_FUNC("writeBufferFile");

	XI64					temp64;
	XLONG					tmpHigh;
	META_STATUS				metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif
	/*
	  If we're limited in how much we can write, check that we don't go over
	  that limit and return the amount that we'll actually write.
	 */
	if (pLengthWritten)
	{
		XI64SetLong(&temp64, 0, dataLength);
		XI64Sub(&maxOffset, &maxOffset, &fileOffset);
		if (!XI64GE(&maxOffset, &temp64))
		{
			XI64GetLong(&maxOffset, &tmpHigh, &dataLength);
			if (tmpHigh != 0)
			{
				META_PRINT_FATAL_3( "writeBufferFile(con=0x%lx, fil=%u): Invalid max length: %s",
							  masterConHandle,
							  contextFile,
							  MetaUtlXi64ToHex(maxOffset, hex64Buffer));
				return(META_FAIL_INTERNAL);
			}
		}
		*pLengthWritten = dataLength;
	}

	/*
	  Convert fileOffset to an offset within the file.
	 */
	XI64Sub(&fileOffset, &fileOffset, &fileStart);
	if (!XI64Equal0(&fileStart))
	{
		XI64Add(&fileOffset, &fileOffset, &fileHeaderLength);
	}

	/* set a dirty flag */
	metaStatus = MetaUtlSetDirtyWrite(masterConHandle, XFALSE, XTRUE);

	if (metaStatus == META_SUCCESS)
	{
		/* Finally, write the data to the file and return. */
		metaStatus = MetaWriteFile(	masterConHandle,
									contextBuffer,
									contextFile,
									bIsAux,
									pData,
									fileOffset,
									dataLength,
									0);
	}
	return metaStatus;
}

/******************************************************************************
 *
 * readContextFile -- read from a Context Buffer's file
 *
 * This function reads a segment of data from a Context Buffer's file, returning
 * the actual length read.
 *
 * The function will not read past nextWriteStart of a recording buffer, since
 * the file's data beyond that point is no longer valid.  Data in that range
 * must be retrieved from the Record Buffer.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		playConHandle			Play Context Handle
 *		pFilePlayDesc			-> Context Buffer's File Play Descriptor
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *								associated with the Play Context.
 *		pData					-> buffer into which to read the data
 *		fileOffset				file offset of the start of the data
 *		requestedLength			maximum number of bytes to read
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data read, else Failure status
 *		pActualLength			-> actual number of bytes read
 *
 ******************************************************************************/
	static META_STATUS readContextFile	(
										 META_CONTEXT				playConHandle,
										 FILE_PLAY_DESC 		   *pFilePlayDesc,
										 FILE_MASTER_DESC		   *pFileMasterDesc,
										 void					   *pData,
										 META_FILE_OFF				fileOffset,
										 META_FILE_RW_LENGTH		requestedLength,
										 META_FILE_RW_LENGTH	   *pActualLength)

{
	META_STATUS					metaStatus;
	META_FILE_OFF				fileStart;
	unsigned int				contextFile;
	XI64						maxLength64;
	XLONG						maxLengthHigh;
	META_FILE_RW_LENGTH			maxLengthLow;
	MASTER_CONTEXT_INFO			masterConInfo;
	XBOOL						bIsDone;
	META_CONTEXT				contextBuffer;


	metaStatus	= META_SUCCESS;
	bIsDone		= XFALSE;


	/*
	  If there's a Record Buffer, don't read past nextWriteStart.
	 */
	if (pFileMasterDesc->recResources == REC_RESOURCES_STATUS_OK)
	{
		/*
		  If the data starts past nextWriteStart, don't read anything.
		 */
		if (XI64GE(&fileOffset, &pFileMasterDesc->nextWriteStart))
		{
			*pActualLength	= 0;
			bIsDone			= XTRUE;
		}
		/*
		  If the data ends past nextWriteStart, read only up to it.
		 */
		else
		{
			XI64Sub(&maxLength64, &pFileMasterDesc->nextWriteStart, &fileOffset);
			XI64GetLong(&maxLength64, &maxLengthHigh, &maxLengthLow);
			if ((maxLengthHigh == 0) && (maxLengthLow < requestedLength))
			{
				requestedLength = maxLengthLow;
			}
		}
	}

	/*
	  Convert fileOffset to an offset from the start of its file (Current or
	  Previous), and get the file number.
	 */
	if (bIsDone	== XFALSE)
	{
		/*
		  Get the Master Context Info, returning failure on error.
		 */
		metaStatus = MetaUtlGetMasterContextInfo(
											pFileMasterDesc->masterConHandle,
											XFALSE,
											&masterConInfo);

		if (metaStatus == META_SUCCESS)
		{
			/*
			  In old files format, the play's descriptor currentBase and
			  baseOffset are not used.
			 */
			if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
				|| (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
					&& (IS_BUFFER_OLD_FORMAT(pFilePlayDesc->contextBuffer))
				   )
			   )
			{
				contextBuffer = pFileMasterDesc->contextBuffer;
				if (XI64GE(&fileOffset, &pFileMasterDesc->currentBase))
				{
					fileStart	= pFileMasterDesc->currentBase;
					contextFile	= pFileMasterDesc->currentFile;
				}
				else
				{
					fileStart	= pFileMasterDesc->baseOffset;
					contextFile	= pFileMasterDesc->previousFile;
				}
			}
			else
			{
				contextBuffer = pFilePlayDesc->contextBuffer;
				if (XI64GE(&fileOffset, &pFilePlayDesc->currentBase))
				{
					fileStart	= pFilePlayDesc->currentBase;
					contextFile	= pFilePlayDesc->currentFile;
				}
				else
				{
					fileStart	= pFilePlayDesc->baseOffset;
					contextFile	= pFilePlayDesc->previousFile;

				}
			}

			XI64Sub(&fileOffset, &fileOffset, &fileStart);

			/*
			  If the file's base isn't 0, it has a header.  So the offset of the data
			  must be adjusted accordingly.
			 */
			if (!XI64Equal0(&fileStart))
			{
				XI64Add(&fileOffset, &fileOffset, &fileHeaderLength);
			}

			/*
			  Read from the file, returning error status if it fails.
			 */
			metaStatus = MetaReadFile(playConHandle,
									  contextBuffer,
									  contextFile,
									  XFALSE,
									  pData,
									  fileOffset,
									  requestedLength,
									  pActualLength);
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * readNewContextFile -- read from a new Context Buffer
 *
 * This function reads a segment of data from current or previous file or from
 * a Context Buffer's auxiliary file, returning the actual length read.
 *
 * The function will not read past nextWriteStart of a recording buffer, since
 * the file's data beyond that point is no longer valid.  Data in that range
 * must be retrieved from the Record Buffer.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		pFilePlayDesc			-> Context Buffer's File Play Descriptor
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *								associated with the Play Context.
 *		pData					-> buffer into which to read the data
 *		fileOffset				file offset of the start of the data
 *		requestedLength			maximum number of bytes to read
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data read, else Failure status
 *		pActualLength			-> actual number of bytes read
 *
 ******************************************************************************/
static META_STATUS readNewContextFile	(
								 FILE_PLAY_DESC			   *pFilePlayDesc,
								 FILE_MASTER_DESC		   *pFileMasterDesc,
								 char					   *pData,
								 META_FILE_OFF				fileOffset,
								 META_FILE_RW_LENGTH		requestedLength,
								 META_FILE_RW_LENGTH	   *pActualLength)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("readNewContextFile");
#endif

	META_STATUS					metaStatus;
	META_FILE_OFF				fileStart;
	unsigned int				contextFile;
	XI64						lengthRead64;
	META_FILE_RW_LENGTH		    actualLength;
	XBOOL						bIsDone;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus		= META_SUCCESS;
	bIsDone			= XFALSE;
	*pActualLength	= 0;
	actualLength	= 0;

	META_PRINT_TRACE_4  (
		"readNewContextFile(con=0x%lx, buf=%u): fileOffset %s data length %u",
		pFilePlayDesc->playConHandle,
		pFilePlayDesc->contextBuffer,
		MetaUtlXi64ToHex(fileOffset, hex64Buffer),
		requestedLength);

	metaStatus = getNewFileData (META_NULL_HANDLE,
								 pFilePlayDesc->playConHandle,
								 pFilePlayDesc->contextBuffer,
								 fileOffset,
								 &contextFile,
								 &fileStart,
								 NULL);

	/*
	  If the requested data in the current or previous files, read from them,
	*/
	if (   (metaStatus == META_SUCCESS)
		&& (   (pFilePlayDesc->previousFile == contextFile)
		    || (pFilePlayDesc->currentFile == contextFile)
		   )
	   )
	{
		metaStatus = readContextFile(pFilePlayDesc->playConHandle,
									 pFilePlayDesc,
									 pFileMasterDesc,
									 pData,
									 fileOffset,
									 requestedLength,
									 &actualLength);
	}

	/*
	  If there is more data to read, read from an aux file.

	  *** Currently we do NOT read from the record files ***
     */
	if (metaStatus == META_SUCCESS)
	{
		XI64SetLong(&lengthRead64, 0, actualLength);
		XI64Add(&fileOffset, &fileOffset, &lengthRead64);
		requestedLength -= actualLength;
		pData += actualLength;
		(*pActualLength) += actualLength;

		if (actualLength < requestedLength)
		{
			metaStatus = readDataFromAuxFile(pFilePlayDesc,
											 pFileMasterDesc,
											 pData,
											 fileOffset,
											 requestedLength,
											 &actualLength);

			if (metaStatus == META_SUCCESS)
			{
				XI64SetLong(&lengthRead64, 0, actualLength);
				XI64Add(&fileOffset, &fileOffset, &lengthRead64);
				requestedLength -= actualLength;
				pData += actualLength;
				(*pActualLength) += actualLength;
			}
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * readDataFromAuxFile -- read from a Context Buffer's auxiliary file
 *
 * This function reads a segment of data from a Context Buffer's auxiliary file,
 * returning the actual length read.
 *
 * The last aux file will remain open until MetaCloseReadBuffer will be called.
 *
 * The function will not read past nextWriteStart of a recording buffer, since
 * the file's data beyond that point is no longer valid.  Data in that range
 * must be retrieved from the Record Buffer.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		pFilePlayDesc			-> Context Buffer's File Play Descriptor
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *								associated with the Play Context.
 *		pData					-> buffer into which to read the data
 *		fileOffset				file offset of the start of the data
 *		requestedLength			maximum number of bytes to read
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data read, else Failure status
 *		pActualLength			-> actual number of bytes read
 *
 ******************************************************************************/
static META_STATUS readDataFromAuxFile	(
								FILE_PLAY_DESC			   *pFilePlayDesc,
								FILE_MASTER_DESC		   *pFileMasterDesc,
								char					   *pData,
								META_FILE_OFF				fileOffset,
								META_FILE_RW_LENGTH			requestedLength,
								META_FILE_RW_LENGTH		   *pActualLength)
{
	META_DEBUG_DEFINE_FUNC("readDataFromAuxFile");

	META_STATUS					metaStatus;
	META_FILE_OFF				fileStart;
	unsigned int				contextFile;
	XI64						maxLength64;
	XLONG						maxLengthHigh;
	META_FILE_RW_LENGTH			maxLengthLow;
	XI64						lengthRead64;
	META_FILE_RW_LENGTH		    actualLength;
	XBOOL						bIsDone;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus		= META_SUCCESS;
	bIsDone			= XFALSE;
	*pActualLength	= 0;

	META_PRINT_DEBUG_4  (
		"readDataFromAuxFile(con=0x%lx, buf=%u): fileOffset %s data length %lu",
		pFilePlayDesc->playConHandle,
		pFilePlayDesc->contextBuffer,
		MetaUtlXi64ToHex(fileOffset, hex64Buffer),
		requestedLength);

	/*
	  If there's a Record Buffer, don't read past nextWriteStart.
	 */
	if (pFileMasterDesc->recResources == REC_RESOURCES_STATUS_OK)
	{
		/*
		  If the data starts past nextWriteStart, don't read anything.
		 */
		if (XI64GE(&fileOffset, &pFileMasterDesc->nextWriteStart))
		{
			bIsDone			= XTRUE;
		}
		/*
		  If the data ends past nextWriteStart, read only up to it.
		 */
		else
		{
			XI64Sub(&maxLength64, &pFileMasterDesc->nextWriteStart, &fileOffset);
			XI64GetLong(&maxLength64, &maxLengthHigh, &maxLengthLow);
			if ((maxLengthHigh == 0) && (maxLengthLow < requestedLength))
			{
				requestedLength = maxLengthLow;
			}
		}
	}

	/*
	  Read the data from the aux file(s), one file at a time
	 */
	if (   (metaStatus == META_SUCCESS)
		&& (bIsDone == XFALSE)
	  )
	{
		while (   (metaStatus == META_SUCCESS)
			   && (requestedLength > 0)
			 )
		{
			metaStatus = getNewFileData (META_NULL_HANDLE,
										 pFilePlayDesc->playConHandle,
										 pFilePlayDesc->contextBuffer,
										 fileOffset,
										 &contextFile,
										 &fileStart,
										 NULL);

			/*
			  Closing the old aux file and opening the new aux file,
			  as needed.  If it is the same file, but was opened already
			  for write, so close it and open it for read only
			*/
			if (   (metaStatus == META_SUCCESS)
				&& (pFilePlayDesc->auxFile != contextFile)
			  )
			{
				if (pFilePlayDesc->auxFile != META_INVALID_MBLOCK_NUM)
				{
					metaStatus = MetaCloseReadFile(
											pFilePlayDesc->playConHandle,
											pFilePlayDesc->contextBuffer,
											pFilePlayDesc->auxFile,
											XTRUE);
				}

				if (metaStatus == META_SUCCESS)
				{
					pFilePlayDesc->auxFile = META_INVALID_MBLOCK_NUM;
					metaStatus = MetaOpenFileRead(
										pFilePlayDesc->playConHandle,
										pFilePlayDesc->contextBuffer,
										contextFile,
										XTRUE);
				}

				if (metaStatus == META_SUCCESS)
				{
					pFilePlayDesc->auxFile = contextFile;
					pFilePlayDesc->auxBase = fileStart;
				}
			}

			/*
			  Read from the file, returning error status if it fails.
			 */
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = readAuxFile(pFilePlayDesc,
										 pFileMasterDesc,
										 pData,
										 fileOffset,
										 requestedLength,
										 &actualLength);
			}

			/*
			  We may have more to read, so update the file pointer and count.
			 */
			if (metaStatus == META_SUCCESS)
			{
				XI64SetLong(&lengthRead64, 0, actualLength);
				XI64Add(&fileOffset, &fileOffset, &lengthRead64);
				requestedLength -= actualLength;
				pData += actualLength;
				(*pActualLength) += actualLength;
			}
			if (actualLength == 0)
			{
				/* prevent an infinite loop of reading 0 each time */
				break;
			}
		} /* while */
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * readAuxFile -- read from a Context Buffer's auxiliary file
 *
 * This function reads a segment of data from a Context Buffer's auxiliary file,
 * returning the actual length read.
 *
 * The function will not read past nextWriteStart of a recording buffer, since
 * the file's data beyond that point is no longer valid.  Data in that range
 * must be retrieved from the Record Buffer.
 *
 *** This function assumes that it is called with the Master context semaphore
 *** already acquired.
 *
 * INPUTS
 *		pFilePlayDesc			-> Context Buffer's File Play Descriptor
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *								associated with the Play Context.
 *		pData					-> buffer into which to read the data
 *		fileOffset				file offset of the start of the data
 *		requestedLength			maximum number of bytes to read
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data read, else Failure status
 *		pActualLength			-> actual number of bytes read
 *
 ******************************************************************************/
static META_STATUS readAuxFile	(
								FILE_PLAY_DESC			   *pFilePlayDesc,
								FILE_MASTER_DESC		   *pFileMasterDesc,
								void					   *pData,
								META_FILE_OFF				fileOffset,
								META_FILE_RW_LENGTH			requestedLength,
								META_FILE_RW_LENGTH		   *pActualLength)
{
	META_STATUS					metaStatus;

	metaStatus	= META_SUCCESS;

	XI64Sub(&fileOffset, &fileOffset, &(pFilePlayDesc->auxBase));

	/*
	  If the file's base isn't 0, it has a header.  So the offset of the data
	  must be adjusted accordingly.
	 */
	if (!XI64Equal0(&(pFilePlayDesc->auxBase)))
	{
		XI64Add(&fileOffset, &fileOffset, &fileHeaderLength);
	}

	/*
	  Read from the file, returning error status if it fails.
	 */
	metaStatus = MetaReadFile(pFilePlayDesc->playConHandle,
							  pFilePlayDesc->contextBuffer,
							  pFilePlayDesc->auxFile,
							  XTRUE,
							  pData,
							  fileOffset,
							  requestedLength,
							  pActualLength);

	return(metaStatus);
}

/******************************************************************************
 *
 * updatePlayBuffer -- update the contents of a Playback buffer
 *
 * This function is called by MetaWriteRecordBuffer, when data is written to the
 * Record Buffer.  If the Play Buffer overlaps the range just written, that
 * portion of the data is updated accordingly.
 *
 * INPUTS
 *		pFilePlayDesc			-> Context Buffer's File Play Descriptor
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *								associated with the Play Context.
 *		pData					-> data just written to Record Buffer
 *		dataLength				number of bytes written
 *		fileOffset				file offset of the start of the data
 *
 * OUTPUTS
 *		returns				META_SUCCESS if data copied as required,
 *							failure status if an error was detected
 *
 ******************************************************************************/
static META_STATUS updatePlayBuffer	(META_CONTEXT_FILE		contextBuffer,
									FILE_PLAY_DESC		   *pFilePlayDesc,
									 FILE_MASTER_DESC	   *pFileMasterDesc,
									 const void			   *pData,
									 META_BUFFER_OFF		dataLength,
									 META_FILE_OFF			fileOffset)
{
	META_DEBUG_DEFINE_FUNC("updatePlayBuffer");

	META_STATUS				metaStatus;
	BUFFER_DESC			   *pBufferDesc;
	const char			   *pSource;
	META_BUFFER_OFF			bufferOff;
	META_BUFFER_OFF			lengthToEnd;
	XI64					temp64;
	XI64					buffTotalWid64;
	XI64					lengthToEnd64;
	XLONG					tmpHigh;
	META_FILE_OFF			origWindowStart;
	META_FILE_OFF			origWindowEnd;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	/*
	  If there's no Playback buffer for this file, just return to the caller.
	 */
	if (pFilePlayDesc->playConHandle == META_NULL_HANDLE)
	{
		return(META_SUCCESS);
	}
	/*
	  If the playConHandle is not NULL, the resources should have been allocated
     */
	else if (pFilePlayDesc->playResources != PLAY_RESOURCES_STATUS_OK)
	{
		META_PRINT_FATAL_1( "updatePlayBuffer(con=0x%lx): No buffer allocated!",
					  pFilePlayDesc->playConHandle);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	META_PRINT_TRACE_3("[con=0x%lx buf=%u]. fileOffset %s",
						pFilePlayDesc->playConHandle,
						contextBuffer,
						MetaUtlXi64ToHex(fileOffset,hex64Buffer) );

	pBufferDesc = &pFilePlayDesc->playbackBuffer;
	XI64Set(&origWindowStart, &pBufferDesc->startOffset);
	XI64Set(&origWindowEnd, &pBufferDesc->endOffset);

	/*
	  If the data starts after the end of the buffer, there's nothing to copy.
	 */
	if (XI64GR(&fileOffset, &pBufferDesc->endOffset))
	{

		META_PRINT_TRACE_4("(con=0x%lx), [buf=%u], data starts [%s] after the end of the buffer [%s]",
								pFilePlayDesc->playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(fileOffset,hex64Buffer),
								MetaUtlXi64ToHex(pBufferDesc->endOffset,hex64Buffer2));
		return(META_SUCCESS);
	}

	/*
	  If the data starts before the beginning of the buffer, don't copy the
	  beginning of it.  If it ends before the beginning of the buffer, there's
	  nothing to copy!
	 */
	pSource = pData;
	if (XI64GR(&pBufferDesc->startOffset, &fileOffset))
	{
		/* lengthToEnd = pBufferDesc->startOffset - fileOffset; */
		XI64Sub(&lengthToEnd64, &pBufferDesc->startOffset, &fileOffset);
        XI64GetLong(&lengthToEnd64, &tmpHigh, &lengthToEnd);
		if ((dataLength <= lengthToEnd) || (tmpHigh > 0))
		{
			META_PRINT_TRACE_4("(con=0x%lx), [buf=%u], dataLength [%u] <= lengthToEnd [%u]",
									pFilePlayDesc->playConHandle,
									contextBuffer,
									dataLength,
									lengthToEnd);
			return(META_SUCCESS);
		}
		dataLength	-= lengthToEnd;
		pSource		+= lengthToEnd;
		XI64Add(&fileOffset, &fileOffset, &lengthToEnd64);
	}

	/*
	  If the data finishes after the total width of the buffer, don't copy the
	  end of it.
	 */
	XI64SetLong(&buffTotalWid64, 0, pBufferDesc->totalWidth);
	XI64Add(&temp64, &pBufferDesc->startOffset, &buffTotalWid64);
	XI64Sub(&temp64, &temp64, &fileOffset);
	XI64GetLong(&temp64, &tmpHigh, &lengthToEnd);
	if (tmpHigh != 0)
	{
		META_PRINT_ERROR_2(
			"updatePlayBuffer: (con=0x%lx)Unexpected non-zero high value in 64 bit result: %s",
			pFilePlayDesc->playConHandle,
			MetaUtlXi64ToHex(temp64, hex64Buffer));
		return(META_FAILURE);
	}
	if (dataLength > lengthToEnd)
	{
		dataLength = lengthToEnd;
	}

	/*
	  If we'll be copying past the current end of buffer, extend the end.
	 */
    XI64SetLong(&temp64, 0, dataLength);
	XI64Add(&temp64, &fileOffset, &temp64);
	if (XI64GR(&temp64, &pBufferDesc->endOffset))
	{
		pBufferDesc->endOffset = temp64;
	}

	/*
	  Repeatedly copy a playback segment at a time until we've got all the data.
	 */
	while (dataLength > 0)
	{
		/*
		  Find the offset in the buffer and length to end of segment.  But don't
		  read more than we have to.
		 */
		if ((metaStatus = playBufferOffsetLen(pFilePlayDesc,
											  fileOffset,
											  &bufferOff,
											  &lengthToEnd)) != META_SUCCESS)
		{
			META_PRINT_ERROR_3("(con=0x%lx), [buf=%u], playBufferOffsetLen failed [0x%x]",
									pFilePlayDesc->playConHandle,
									contextBuffer,
									metaStatus);
			return(metaStatus);
		}
		if (lengthToEnd > dataLength)
		{
			lengthToEnd = dataLength;
		}
		/*
		  Copy to this segment.
		 */
		memcpy((pBufferDesc->pBuffer + bufferOff), pSource, (unsigned int)lengthToEnd);
		/*
		  We may have more to read, so update the pointers and count.
		 */
		XI64SetLong(&temp64, 0, lengthToEnd);
		XI64Add(&fileOffset, &fileOffset, &temp64);
		pSource		+= lengthToEnd;
		dataLength	-= lengthToEnd;
	}

	if (	(!XI64Equal(&origWindowStart, &pBufferDesc->startOffset)) ||
			(!XI64Equal(&origWindowEnd, &pBufferDesc->endOffset)))
	{
		META_PRINT_TRACE_6("[con=0x%lx buf=%u]. Window successfully moved from %s:%s => %s:%s",
								pFilePlayDesc->playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(origWindowStart,hex64Buffer),
								MetaUtlXi64ToHex(origWindowEnd,hex64Buffer2),
								MetaUtlXi64ToHex(pBufferDesc->startOffset,hex64Buffer3),
								MetaUtlXi64ToHex(pBufferDesc->endOffset,hex64Buffer4) );

#ifdef META_AD_SMART
		/* If a callback for changing the window is registered, notify it */
		if (pFilePlayDesc->fnBufWindowChanged != NULL)
		{
			META_PRINT_TRACE_0("Callback notification for change in buffer window initiated");
			(pFilePlayDesc->fnBufWindowChanged)(pFilePlayDesc->playConHandle, contextBuffer);
		}
#endif
	}
	else
	{
		META_PRINT_TRACE_4("[con=0x%lx buf=%u]. Window not moved start=%s, end=%s",
								pFilePlayDesc->playConHandle,
								contextBuffer,
								MetaUtlXi64ToHex(pBufferDesc->startOffset,hex64Buffer3),
								MetaUtlXi64ToHex(pBufferDesc->endOffset,hex64Buffer4) );
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * playBufferOffsetLen -- convert file to buffer offset, compute length
 *
 * This function converts an offset within a buffer's files to that within the
 * buffer, and also computes the length from there to the end of the playback
 * segment.
 *
 * INPUTS
 *		pFilePlayDesc			the Play Buffer descriptor
 *		fileOffset				the offset within the buffer's files
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pBufferOffset			the offset of the end of the segment
 *		pLengthToEnd			number of bytes to end of segment
 *
 ******************************************************************************/
static META_STATUS playBufferOffsetLen	(FILE_PLAY_DESC			   *pFilePlayDesc,
										 META_FILE_OFF				fileOffset,
										 META_BUFFER_OFF		   *pBufferOffset,
										 META_BUFFER_OFF		   *pLengthToEnd)
{
	META_DEBUG_DEFINE_FUNC("playBufferOffsetLen");

	META_STATUS					metaStatus;
	META_FILE_OFF				segmentStart;
	META_FILE_OFF				segmentEnd;
	META_FILE_OFF				segmentOffset;
	XI64						totalWidth64;
	XI64						temp64;
	XLONG						tmpHigh;
	PLAY_CONTEXT_INFO			playConInfo;
	MASTER_CONTEXT_INFO			masterConInfo;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	META_FILE_OFF				currentBase;
	META_FILE_OFF				baseOffset;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
	META_HEX64					hex64Buffer5;
	META_HEX64					hex64Buffer6;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	UNUSED_ARGUMENT(hex64Buffer5);
	UNUSED_ARGUMENT(hex64Buffer6);
#endif

	/*
	Get the Play Context Info, returning failure on error.
	*/
	if ((metaStatus = MetaUtlGetPlayContextInfo(pFilePlayDesc->playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	Get the Master Context Info, returning failure on error.
	*/
	if ((metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
		XFALSE,
		&masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	Get File Master Descriptor, returning failure status on error.
	*/
	if ((metaStatus = getFileMasterDesc(playConInfo.masterConHandle,
		pFilePlayDesc->contextBuffer,
		&pFileMasterDesc)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	For recording with new file format, files are opened and closed as needed
	*/
	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		&& (!IS_BUFFER_OLD_FORMAT(pFilePlayDesc->contextBuffer))
		)
	{
		currentBase = pFilePlayDesc->currentBase;
		baseOffset  = pFilePlayDesc->baseOffset;
	}
	else
	{
		currentBase = pFileMasterDesc->currentBase;
		baseOffset  = pFileMasterDesc->baseOffset;
	}


	/*
	  Find the start and end of fileOffset's segment, and compute its offset
	  within that segment.
	 */
	if ((metaStatus = roundDownSegment(currentBase,
									   baseOffset,
									   fileOffset,
									   pFilePlayDesc->playSegmentWidth,
									   &segmentStart)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	XI64SetLong(&segmentEnd, 0, 1);
	XI64Add(&segmentEnd, &segmentEnd, &segmentStart);
	if ((metaStatus = roundUpSegment(currentBase,
									 baseOffset,
									 segmentEnd,
									 pFilePlayDesc->playSegmentWidth,
									 &segmentEnd)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	XI64Sub(&segmentOffset, &fileOffset, &segmentStart);

	/*
	  Convert segmentStart to its offset within the window.
	 */
	XI64SetLong(&totalWidth64, 0, pFilePlayDesc->playbackBuffer.totalWidth);
	XI64Div(&temp64, &segmentStart, &totalWidth64);
	XI64Mul(&temp64, &temp64, &totalWidth64);
	XI64Sub(&segmentStart, &segmentStart, &temp64);

	/*
	  Compute the offset within the window.
	 */
	XI64Add(&segmentOffset, &segmentOffset, &segmentStart);
	XI64GetLong(&segmentOffset, &tmpHigh, pBufferOffset);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_6( "playBufferOffsetLen(fileOffset=%s): Invalid buffer offset: %s!"
			"currentBase=%s, baseOffset=%s "
			"segmentStart=%s, segmentEnd=%s ",
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
			MetaUtlXi64ToHex(segmentOffset, hex64Buffer2),
			MetaUtlXi64ToHex(currentBase, hex64Buffer3),
			MetaUtlXi64ToHex(baseOffset, hex64Buffer4),
			MetaUtlXi64ToHex(segmentStart, hex64Buffer5),
			MetaUtlXi64ToHex(segmentEnd, hex64Buffer6));

		META_ASSERT;
		return(META_FAIL_INTERNAL);
	}

	/*
	  Compute the length to the end of the segment.
	 */
	XI64Sub(&segmentOffset, &segmentEnd, &fileOffset);
	XI64GetLong(&segmentOffset, &tmpHigh, pLengthToEnd);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_2( "playBufferOffsetLen(fileOffset=%s): Invalid length to end: %s!",
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  MetaUtlXi64ToHex(segmentOffset, hex64Buffer2));
		return(META_FAIL_INTERNAL);
	}

	META_PRINT_TRACE_3( "playBufferOffsetLen(fileOffset=%s): bufferOffset=0x%08x, lengthToEnd=0x%08x.",
				  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				  *pBufferOffset,
				  *pLengthToEnd);
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * roundUpSegment -- round file offset up to segment boundary
 *
 * This function computes the end of the file segment containing the
 * specified offset.  The size of a segment is specified by the caller, and the
 * base address of the file (either Current or Previous, as required) is used to
 * compute the address.
 *
 * INPUTS
 *		currentBase				the current base
 *		baseOffset				the base offset
 *		fileOffset				the offset within the buffer's files
 *		segmentLength			number of bytes in a segment
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pRoundedOffset			the offset of the end of the segment
 *
 ******************************************************************************/
static META_STATUS roundUpSegment	(META_FILE_OFF				currentBase,
									 META_FILE_OFF				baseOffset,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("roundUpSegment");
#endif
	META_STATUS					metaStatus;
	META_FILE_OFF				roundDownOffset;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif


	META_PRINT_TRACE_4( "roundUpSegment(currentBase=%s):(baseOffset=%s) :(fileOffset=%s), segmentLength = %d!",
				MetaUtlXi64ToHex(currentBase, hex64Buffer),
				MetaUtlXi64ToHex(baseOffset, hex64Buffer2),
				MetaUtlXi64ToHex(fileOffset, hex64Buffer3),
				segmentLength);

	/*
	  Round fileOffset up to a full segment boundary, but no farther than the
	  end of the file.
	 */
	XI64SetLong(&roundDownOffset, 0, (segmentLength - 1));
	XI64Add(&roundDownOffset, &roundDownOffset, &fileOffset);
	if (!XI64GE(&fileOffset, &currentBase) &&
		XI64GE(&roundDownOffset, &currentBase))
	{
		XI64SetLong(&roundDownOffset, 0, 1);
		XI64Sub(&roundDownOffset, &currentBase, &roundDownOffset);
	}
	if ((metaStatus = roundDownSegment(currentBase,
									   baseOffset,
									   roundDownOffset,
									   segmentLength,
									   pRoundedOffset)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If we rounded down from the end of the file to less than fileOffset, the
	  end of the file is the correct end of the segment.
	 */
	if (!XI64GE(pRoundedOffset, &fileOffset))
	{
		*pRoundedOffset = currentBase;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * roundDownSegment -- round file offset down to segment boundary
 *
 * This function computes the beginning of the file segment containing the
 * specified offset.  The size of a segment is specified by the caller, and the
 * base address of the file (either Current or Previous, as required) is used to
 * compute the address.
 *
 * INPUTS
 *		currentBase				the current base
 *		baseOffset				the base offset
 *		fileOffset				the offset within the buffer's files
 *		segmentLength			number of bytes in a segment
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pRoundedOffset			the offset of the start of the segment
 *
 ******************************************************************************/
static META_STATUS roundDownSegment	(META_FILE_OFF				currentBase,
									 META_FILE_OFF				baseOffset,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("roundDownSegment");
#endif

	META_FILE_OFF				fileStart;
	XI64						segmentLength64;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif


	META_PRINT_TRACE_4( "roundDownSegment(currentBase=%s):(baseOffset=%s) :(fileOffset=%s), segmentLength = %d!",
		MetaUtlXi64ToHex(currentBase, hex64Buffer),
		MetaUtlXi64ToHex(baseOffset, hex64Buffer2),
		MetaUtlXi64ToHex(fileOffset, hex64Buffer3),
		segmentLength);


	/*
	  Convert fileOffset to an offset from the start of its file (Current or
	  Previous), adjusting for the file header if the start isn't at 0.
	 */
	if (XI64GE(&fileOffset, &currentBase))
	{
		fileStart = currentBase;
	}
	else
	{
		fileStart = baseOffset;
	}
	if (!XI64Equal0(&fileStart))
	{
		XI64Sub(&fileOffset, &fileOffset, &fileStart);
		XI64Add(&fileOffset, &fileOffset, &fileHeaderLength);
	}

	/*
	  Now round that offset down to a segment boundary.
	 */
	XI64SetLong(&segmentLength64, 0, segmentLength);
	XI64Div(&fileOffset, &fileOffset, &segmentLength64);
	XI64Mul(&fileOffset, &fileOffset, &segmentLength64);

	/*
	  If the file's base isn't 0, the first segment is preceded by a header.
	  So any succeeding segment in that file must be adjusted accordingly.
	 */
	if (!XI64Equal0(&fileStart) && !XI64Equal0(&fileOffset))
	{
		XI64Sub(&fileOffset, &fileOffset, &fileHeaderLength);
	}

	/*
	  Finally, convert to a position within the overall buffer.
	 */
	XI64Add(pRoundedOffset, &fileOffset, &fileStart);
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * backupFile -- backups the primary file of the src buffer to the primary
 *				 file of the destination buffer
 *
 * INPUTS
 *		masterConHandle			master context handle
 *		srcContextBuffer		the source context buffer
 *		dstContextBuffer		the destination context buffer
 *
 * OUTPUTS
 *		pbDstExist			indicates if dstContextBuffer was created
 *		returns				META_SUCCESS if no errors, else Failure status
 *
 ******************************************************************************/
static META_STATUS backupFile   (META_CONTEXT          masterConHandle,
								 META_CONTEXT_FILE	   srcContextBuffer,
								 META_CONTEXT_FILE     dstContextBuffer,
								 XBOOL				   *pbDstExist)

{
	META_DEBUG_DEFINE_FUNC("backupFile");

	META_STATUS					metaStatus;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	META_FILE_OFF				srcFileLength;
	XLONG						tmpHigh;
	XULONG						fileLength;
	unsigned int				srcContextFile;
	unsigned int				dstContextFile;
	XBOOL						bFileCreated;
	XBOOL						bSrcFileIsEmpty;
	XBOOL						bFileExists;
	XI64						temp64;
	XULONG						bufferUsedLength;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	metaStatus		= META_SUCCESS;
	bFileCreated	= XFALSE;
	bSrcFileIsEmpty	= XFALSE;
	*pbDstExist		= XFALSE;
	pBufferDesc		= NULL;

	srcContextFile = META_BUFFER_FILE_NUM(srcContextBuffer,1);
	dstContextFile = META_BUFFER_FILE_NUM(dstContextBuffer,1);

	/*
	  Get a pointer to the File Descriptor.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getFileMasterDesc(masterConHandle, srcContextBuffer, &pFileMasterDesc);
	}
	if (metaStatus == META_SUCCESS)
	{
		pBufferDesc = &pFileMasterDesc->recordBuffer;
		metaStatus = MetaGetFileLength (masterConHandle,
										srcContextBuffer,
										srcContextFile,
										&srcFileLength);
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64GetLong(&srcFileLength, &tmpHigh, &fileLength);

		/* don't try to write to the backup if the src is an empty file */
		if (XI64Equal0(&srcFileLength))
		{
			bSrcFileIsEmpty = XTRUE;
			META_PRINT_DEBUG_1(
				"backupFile: Src file is empty (File Length=%s)"
				" creating empty xme file ",
				  MetaUtlXi64ToHex(srcFileLength, hex64Buffer));
		}
		if (	(XI64Equal0(&(pFileMasterDesc->recordBuffer.endOffset)))
			||	(tmpHigh != 0)
		   )
		{
			metaStatus = META_FAILURE;
			META_PRINT_ERROR_2(
				"backupFile: Bad file ! (File Length=%s, Buffer end offset=%s)",
				  MetaUtlXi64ToHex(srcFileLength, hex64Buffer),
				  MetaUtlXi64ToHex(pFileMasterDesc->recordBuffer.endOffset, hex64Buffer2));
		}
	}

	if (metaStatus == META_SUCCESS)
	{

		/*
			Open the new file even if it is empty since we want to be able to
			identify a case of power failure, and existence of this file will
			indicate there was power failure in the middle.
		*/
		/* First check if the file exists */
		metaStatus = MetaValidateFile(masterConHandle,
										dstContextBuffer,
										dstContextFile,
										&bFileExists);

		if (	(metaStatus == META_SUCCESS)
			&&	(bFileExists == XTRUE)
		   )
		{

			/* delete the old dest file if it exists.  Ignore errors*/
			MetaDeleteFile(masterConHandle,
						   dstContextBuffer,
						   dstContextFile);
		}

		if ((metaStatus = MetaCreateFileWrite(masterConHandle,
											  dstContextBuffer,
											  dstContextFile)) != META_SUCCESS)
		{
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
		else
		{
			bFileCreated = XTRUE;
			*pbDstExist = XTRUE;
		}
	}

	if (	(metaStatus == META_SUCCESS)
		 &&	(bSrcFileIsEmpty == XFALSE)
		 && (bFileCreated == XTRUE)
	   )
	{
		if (pBufferDesc->totalWidth < fileLength)
		{
			/*
				If the source file is bigger then the buffer,
				then there is data on the disk that is not
				in the buffer, so it must be copied to the
				backup file.
				First the entire file is copied to the backup
				file, and then the record window buffer (which
				has the most updated data for that window)
				will be written to the backup file in the
				appropriate location.
			*/
			metaStatus = copySrcFileToDstFile(masterConHandle,
											 srcContextBuffer,
											 dstContextBuffer,
											 srcContextFile,
											 dstContextFile,
											 pBufferDesc->totalWidth,
											 fileLength);
		}

		if (metaStatus == META_SUCCESS)
		{
			/*
				This takes what is currently in the
				record window buffer and writes it
				to the file at the appropriate location.
			*/
			XI64Sub(&temp64, &(pBufferDesc->endOffset), &(pBufferDesc->startOffset));
			XI64GetLong(&temp64, &tmpHigh, &bufferUsedLength);
			metaStatus = MetaWriteFile(
								masterConHandle,
								dstContextBuffer,
								dstContextFile,
								XFALSE,
	      						pBufferDesc->pBuffer,
								pBufferDesc->startOffset,
								bufferUsedLength,
								0);
		}
	}

	/* Attempt to close file in any case (if it was created) */
	if (bFileCreated == XTRUE)
	{
		if (MetaCloseWriteFile(masterConHandle,
							   dstContextBuffer,
							   dstContextFile,
							   XFALSE) != META_SUCCESS)
		{
			/* pass up the first bad status */
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = META_FAIL_FILE_SYSTEM;
			}
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * copySrcFileToDstFile --	copy source file to destination file, in a loop -
 * read from src file to a buffer and write the buffer to the dst file.
 *
 * INPUTS
 *		masterConHandle			master context handle
 *		srcContextBuffer		the source context buffer
 *		dstContextBuffer		the destination context buffer
 *		srcContextFile			the source context file
 *		dstContextFile			the destination context file
 *		bufferWidth				buffer size to be allocated
 *		srcFileLength			source file length
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *
 ******************************************************************************/
static META_STATUS copySrcFileToDstFile	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_FILE		srcContextBuffer,
										 META_CONTEXT_FILE		dstContextBuffer,
										 unsigned int			srcContextFile,
										 unsigned int			dstContextFile,
										 META_BUFFER_OFF		bufferWidth,
										 XULONG					srcFileLength)
{
	META_DEBUG_DEFINE_FUNC("copySrcFileToDstFile");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	char					*pSrcBuffer;
	META_FILE_RW_LENGTH		actualLength;
	META_FILE_RW_LENGTH		requestedLength;
	META_FILE_OFF			fileOffset;
	MASTER_CONTEXT_INFO		masterConInfo;
	XI64					temp64;
	XLONG					tmpHigh;
	XULONG					readOffset;
	int						moreToCome;
	XULONG					maxDescriptorBufferSize;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_5(
				  "copySrcFileToDstFile(con=0x%lx, srcBuf=%u, dstBuf=%u, "
				  "srcFileLength=0x%lx, bufferWidth=0x%08lx)",
				  masterConHandle,
				  srcContextBuffer,
				  dstContextBuffer,
				  srcFileLength,
				  bufferWidth);

	/* the allocation size is the maximum of (XMD, MTI, MTA) buffer size, to avoid fragmentation */
	MetaMemGetMaxRecordDescriptorSize ((XULONG*)&maxDescriptorBufferSize);
	metaStatus = META_MEM_ALLOC(maxDescriptorBufferSize, META_NULL_HANDLE, (void **)(&pSrcBuffer));

	if (metaStatus == META_SUCCESS)
	{
		requestedLength = (XULONG)bufferWidth;
		XI64SetLong(&fileOffset, 0, 0);

			/*	Master context semaphore is already
				acquired in MetaManFlushRecordSemAleradyAcquired
			*/
			metaStatus = MetaUtlGetMasterContextInfo(
												masterConHandle,
												XFALSE,
												&masterConInfo);

		if (metaStatus == META_SUCCESS)
		{
			do
			{
				metaStatus = MetaReadFile(masterConInfo.playConHandle,
										  srcContextBuffer,
										  srcContextFile,
										  XFALSE,
										  pSrcBuffer,
										  fileOffset,
										  requestedLength,
										  &actualLength);

				if (metaStatus == META_SUCCESS)
				{
					XI64GetLong(&fileOffset, &tmpHigh, &readOffset);

					/*	If we didn't read the entire file yet, then the
						next writeFile is not last one
					*/
					if ((readOffset + actualLength) < srcFileLength)
					{
						moreToCome = 1;
					}
					else
					{
						moreToCome = 0;
					}

					META_PRINT_TRACE_3(
						  "copySrcFileToDstFile(con=0x%lx,"
						  "read actualLength=%d, writing to fileOffset=%s)",
						  masterConHandle,
						  actualLength,
						  MetaUtlXi64ToHex(fileOffset, hex64Buffer));

					metaStatus = MetaWriteFile(masterConHandle,
										   dstContextBuffer,
										   dstContextFile,
										   XFALSE,
	      								   pSrcBuffer,
										   fileOffset,
										   actualLength,
										   moreToCome);
					if (metaStatus == META_SUCCESS)
					{
						XI64SetLong(&temp64, 0, actualLength);
						XI64Add(&fileOffset, &fileOffset, &temp64);

						XI64GetLong(&fileOffset, &tmpHigh, &readOffset);
					}
					else
					{
						META_PRINT_ERROR_1(
							  "copySrcFileToDstFile, MetaWriteFile failed! status=%d",
							  metaStatus);
					}
				}
				else
				{
					META_PRINT_ERROR_1(
						  "copySrcFileToDstFile, MetaReadFile failed! status=%d",
						  metaStatus);
				}
			}
			while	(	(metaStatus == META_SUCCESS)
					&&	(actualLength == requestedLength)
					&&	(readOffset < srcFileLength)
					);

			META_PRINT_DEBUG_3(
						  "copySrcFileToDstFile(con=0x%lx, status=%d, "
						  "fileOffset=%s)",
						  masterConHandle,
						  metaStatus,
						  MetaUtlXi64ToHex(fileOffset, hex64Buffer));

		}

		tempStatus = META_MEM_FREE(META_NULL_HANDLE, (void **)(&pSrcBuffer));
		if (tempStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
						   "copySrcFileToDstFile(con=0x%lx), "
						   "META_MEM_FREE failed! metaStatus=%d",
						   masterConHandle,
						   tempStatus);
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = tempStatus;
			}
		}
	}
	else
	{
		META_PRINT_ERROR_2(
					   "copySrcFileToDstFile(con=0x%lx), META_MEM_ALLOC failed! "
					   "metaStatus=%d",
			           masterConHandle,
			           metaStatus);
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * getFileStartOffset -- gets the first offset of the file
 *
 *	This function should only be called for the new format files!!!!!!
 *
 *  If there are no mblocks this this is an error.
 *
 *  Only one of master context handle or the play context handle should be
 *  valid, the other other one shoule be META_NULL_HANDLE.
 *
 * INPUTS
 *		masterConHandle			master context handle
 *		playConHandle			play context handle
 *		contextBuffer			the context buffer
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pFileStartOffset	the file's start offset
 *
 ******************************************************************************/
static META_STATUS getFileStartOffset  (META_CONTEXT        masterConHandle,
										META_CONTEXT        playConHandle,
										META_CONTEXT_FILE	contextBuffer,
										META_FILE_OFF	   *pFileStartOffset)
{
	META_DEBUG_DEFINE_FUNC("getFileStartOffset");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK		firstAssignMblock;
	META_MIT_INDEX_MBLOCK		firstIndexMblock;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	/*
	  Get the file first two files
	 */
	if (IS_ASSIGN_MBLOCK(contextBuffer))
	{
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetFirstAssignMblockByMaster(
											masterConHandle,
											META_MIT_ATTRIBUTE_UNDEFINED,
											META_MIT_ATTRIBUTE_WAS_GCED,
											&firstAssignMblock);
		}
		else
		{
			metaStatus = MetaMitGetFirstAssignMblock(
										playConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&firstAssignMblock);
		}

		if (metaStatus == META_SUCCESS)
		{
			if (firstAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				*pFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
														contextBuffer,
														&firstAssignMblock);
			}
			else
			{
				META_PRINT_ERROR_2(
					"getFileStartOffset there are no mblock for con=0x%lx buf=%u",
					(masterConHandle != META_NULL_HANDLE) ?
											masterConHandle : playConHandle,
					contextBuffer);
				metaStatus = META_FAIL_INTERNAL;
			}
		}
	}
	else
	{
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetFirstIndexMblockByMaster(
											masterConHandle,
											META_MIT_ATTRIBUTE_UNDEFINED,
											META_MIT_ATTRIBUTE_WAS_GCED,
											&firstIndexMblock);
		}
		else
		{
			metaStatus = MetaMitGetFirstIndexMblock(
											playConHandle,
											META_MIT_ATTRIBUTE_UNDEFINED,
											META_MIT_ATTRIBUTE_WAS_GCED,
											&firstIndexMblock);
		}

		if (metaStatus == META_SUCCESS)
		{
			if (firstIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				*pFileStartOffset = firstIndexMblock.firstIndexFileOff;
			}
			else
			{
				META_PRINT_ERROR_2(
					"getFileStartOffset there are no mblock for con=0x%lx buf=%u",
					(masterConHandle != META_NULL_HANDLE) ?
											masterConHandle : playConHandle,
					contextBuffer);
				metaStatus = META_FAIL_INTERNAL;
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_TRACE_3 (
					"getFileStartOffset (con=0x%lx buf=%u) start %s",
					(masterConHandle != META_NULL_HANDLE) ?
											masterConHandle : playConHandle,
					contextBuffer,
					MetaUtlXi64ToHex(*pFileStartOffset, hex64Buffer));
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * getNewFileData -- gets the file data by offset
 *
 *	***** This function should only be called for the *NEW* format files *****
 *
 *  Only one of master context handle or the play context handle should be
 *  valid, the other other one shoule be META_NULL_HANDLE.
 *
 * INPUTS
 *		masterConHandle			master context handle
 *		playConHandle			play context handle
 *		contextBuffer			the context buffer
 *		offset					the offset which the mblock should contain
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pFileNum			the file's number
 *		pFileStartOffset	the file's start offset (if not NULL)
 *		pFileEndOffset		the file's end offset (if not NULL)
 *
 ******************************************************************************/
static META_STATUS getNewFileData (META_CONTEXT        masterConHandle,
								   META_CONTEXT        playConHandle,
								   META_CONTEXT_FILE   contextBuffer,
								   META_FILE_OFF	   offset,
								   unsigned int	      *pFileNum,
								   META_FILE_OFF	  *pFileStartOffset,
								   META_FILE_OFF	  *pFileEndOffset)
{
	META_DEBUG_DEFINE_FUNC("getNewFileData");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK 	    assignMblock;
	META_MIT_INDEX_MBLOCK 	    indexMblock;

	switch(contextBuffer)
	{
	case META_ASSIGNMENTS_FILE:
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetAssignMblockByOffsetByMaster(
											masterConHandle,
											offset,
											&assignMblock);
		}
		else
		{
			metaStatus = MetaMitGetAssignMblockByOffset(
											playConHandle,
											offset,
											&assignMblock);
		}

		if (metaStatus == META_SUCCESS)
		{
			*pFileNum			= assignMblock.mblockNum;
			if (pFileStartOffset != NULL)
			{
				*pFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											contextBuffer,
											&assignMblock);
			}
			if (pFileEndOffset != NULL)
			{
				*pFileEndOffset	= MetaMitGetLastOffsetInAssignMblock(
										contextBuffer,
										&assignMblock);
			}
		}

		break;
	case META_VALUES_FILE:
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetAssignMblockByValueOffsetByMaster(
											masterConHandle,
											offset,
											&assignMblock);
		}
		else
		{
			metaStatus = MetaMitGetAssignMblockByValueOffset(
											playConHandle,
											offset,
											&assignMblock);
		}

		if (metaStatus == META_SUCCESS)
		{
			*pFileNum			= assignMblock.mblockNum;
			if (pFileStartOffset != NULL)
			{
				*pFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											contextBuffer,
											&assignMblock);
			}
			if (pFileEndOffset != NULL)
			{
				*pFileEndOffset	= MetaMitGetLastOffsetInAssignMblock(
										contextBuffer,
										&assignMblock);
			}
		}


		break;
	case META_INDEX_FILE:
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetIndexMblockByOffsetByMaster(
											masterConHandle,
											offset,
											&indexMblock);
		}
		else
		{
			metaStatus = MetaMitGetIndexMblockByOffset(
											playConHandle,
											offset,
											&indexMblock);
		}

		if (metaStatus == META_SUCCESS)
		{
			*pFileNum			= indexMblock.mblockNum;
			if (pFileStartOffset != NULL)
			{
				*pFileStartOffset = indexMblock.firstIndexFileOff;
			}
			if (pFileEndOffset != NULL)
			{
				*pFileEndOffset	= indexMblock.lastIndexFileOff;
			}
		}
		break;
	default:
		META_PRINT_DEBUG_1( "getNewFileData: got invalid contextBuffer=%d",contextBuffer);
		metaStatus = META_FAILURE;
	}

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "getNewFileData: contextBuffer=%d. The function failed",contextBuffer);
		META_ASSERT;
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * getNewNonGcedFileData -- gets the file data of the first non-gced file by offset
 *
 *	***** This function should only be called for the *NEW* format files *****
 *
 *  Only one of master context handle or the play context handle should be
 *  valid, the other other one shoule be META_NULL_HANDLE.
 *
 * INPUTS
 *		masterConHandle			master context handle
 *		playConHandle			play context handle
 *		contextBuffer			the context buffer
 *		offset					the offset which the mblock should contain
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pFileNum			the file's number
 *		pFileStartOffset	the file's start offset (if not NULL)
 *		pFileEndOffset		the file's end offset (if not NULL)
 *
 ******************************************************************************/
static META_STATUS getNewNonGcedFileData (META_CONTEXT        masterConHandle,
								   META_CONTEXT        playConHandle,
								   META_CONTEXT_FILE   contextBuffer,
								   META_FILE_OFF	   offset,
								   META_MBLOCK_NUM    *pFileNum,
								   META_FILE_OFF	  *pFileStartOffset,
								   META_FILE_OFF	  *pFileEndOffset)
{
	META_DEBUG_DEFINE_FUNC("getNewNonGcedFileData");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK 	    assignMblock;
	META_MIT_INDEX_MBLOCK 	    indexMblock;

	switch(contextBuffer)
	{
	case META_ASSIGNMENTS_FILE:
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetAssignMblockByOffsetByMaster(
											masterConHandle,
											offset,
											&assignMblock);
		}
		else
		{
			metaStatus = MetaMitGetAssignMblockByOffset(
											playConHandle,
											offset,
											&assignMblock);
		}

		/*
		  If the mblock has been GCed, get the first non-gced mblock
		*/

		if (assignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED)
		{
			if (masterConHandle != META_NULL_HANDLE)
			{
				metaStatus = MetaMitGetNextAssignMblockByMaster(
												masterConHandle,
												assignMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_WAS_GCED,
												&assignMblock);
			}
			else
			{
				metaStatus = MetaMitGetNextAssignMblock(
												playConHandle,
												assignMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_WAS_GCED,
												&assignMblock);
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			*pFileNum			= assignMblock.mblockNum;
			if (pFileStartOffset != NULL)
			{
				*pFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											contextBuffer,
											&assignMblock);
			}
			if (pFileEndOffset != NULL)
			{
				*pFileEndOffset	= MetaMitGetLastOffsetInAssignMblock(
										contextBuffer,
										&assignMblock);
			}
		}

		break;
	case META_VALUES_FILE:
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetAssignMblockByValueOffsetByMaster(
											masterConHandle,
											offset,
											&assignMblock);
		}
		else
		{
			metaStatus = MetaMitGetAssignMblockByValueOffset(
											playConHandle,
											offset,
											&assignMblock);
		}

		/*
		  If the mblock has been GCed, get the first non-gced mblock
		*/

		if (assignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED)
		{
			if (masterConHandle != META_NULL_HANDLE)
			{
				metaStatus = MetaMitGetNextAssignMblockByMaster(
												masterConHandle,
												assignMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_WAS_GCED,
												&assignMblock);
			}
			else
			{
				metaStatus = MetaMitGetNextAssignMblock(
												playConHandle,
												assignMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_WAS_GCED,
												&assignMblock);
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			*pFileNum			= assignMblock.mblockNum;
			if (pFileStartOffset != NULL)
			{
				*pFileStartOffset = MetaMitGetFirstOffsetInAssignMblock(
											contextBuffer,
											&assignMblock);
			}
			if (pFileEndOffset != NULL)
			{
				*pFileEndOffset	= MetaMitGetLastOffsetInAssignMblock(
										contextBuffer,
										&assignMblock);
			}
		}


		break;
	case META_INDEX_FILE:
		if (masterConHandle != META_NULL_HANDLE)
		{
			metaStatus = MetaMitGetIndexMblockByOffsetByMaster(
											masterConHandle,
											offset,
											&indexMblock);
		}
		else
		{
			metaStatus = MetaMitGetIndexMblockByOffset(
											playConHandle,
											offset,
											&indexMblock);
		}

		/*
		  If the mblock has been GCed, get the first non-gced mblock
		*/

		if (indexMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED)
		{
			if (masterConHandle != META_NULL_HANDLE)
			{
				metaStatus = MetaMitGetNextIndexMblockByMaster(
												masterConHandle,
												indexMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_WAS_GCED,
												&indexMblock);
			}
			else
			{
				metaStatus = MetaMitGetNextIndexMblock(
												playConHandle,
												indexMblock.mblockNum,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_WAS_GCED,
												&indexMblock);
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			*pFileNum			= indexMblock.mblockNum;
			if (pFileStartOffset != NULL)
			{
				*pFileStartOffset = indexMblock.firstIndexFileOff;
			}
			if (pFileEndOffset != NULL)
			{
				*pFileEndOffset	= indexMblock.lastIndexFileOff;
			}
		}
		break;
	default:
		META_PRINT_DEBUG_1( "getNewNonGcedFileData: got invalid contextBuffer=%d",contextBuffer);
		metaStatus = META_FAILURE;
	}

	return(metaStatus);
}
/******************************************************************************
 *
 * getFileMasterDesc -- get File Master Descriptor
 *
 * This function returns a pointer to a File Master Descriptor, after checking
 * that the parameters are valid.
 *
 * INPUTS
 *		masterConHandle		Master Context Handle
 *		contextBuffer		type of Context Buffer
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Pointer returned,
 *						failure status if not
 *		ppFileMasterDesc	-> File Master Descriptor Pointer that has been set
 *
 ******************************************************************************/
static META_STATUS getFileMasterDesc	(META_CONTEXT				masterConHandle,
										 META_CONTEXT_FILE			contextBuffer,
										 FILE_MASTER_DESC		  **ppFileMasterDesc)
{
	META_DEBUG_DEFINE_FUNC("getFileMasterDesc");

	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}

	if (contextBuffer >= META_NUM_CONTEXT_BUFFERS)
	{
		META_PRINT_FATAL_2( "meta_buf getFileMasterDesc(con=0x%lx, buf=%u): Invalid buffer type!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_INVALID_BUFFER_TYPE);
	}

	/*
	  Return a pointer to the requested Descriptor.
	 */
	*ppFileMasterDesc = &FileMasterDescs[(contextOff*META_NUM_CONTEXT_BUFFERS)+contextBuffer];
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getFilePlayDesc -- get File Play Descriptor
 *
 * This function returns a pointer to a File Play Descriptor, after checking
 * that the parameters are valid.
 *
 * INPUTS
 *		playConHandle		Play Context Handle
 *		contextBuffer		type of Context Buffer
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Pointer returned,
 *						failure status if not
 *		ppFilePlayDesc	-> File Play Descriptor Pointer that has been set
 *
 ******************************************************************************/
static META_STATUS getFilePlayDesc	(META_CONTEXT				playConHandle,
									 META_CONTEXT_FILE			contextBuffer,
									 FILE_PLAY_DESC			  **ppFilePlayDesc)
{
	META_DEBUG_DEFINE_FUNC("getFilePlayDesc");

	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((status = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}

	if (contextBuffer >= META_NUM_CONTEXT_BUFFERS)
	{
		META_PRINT_FATAL_2( "meta_buf getFilePlayDesc(con=0x%lx, buf=%u): Invalid buffer type!",
					  playConHandle,
					  contextBuffer);
		return(META_FAIL_INVALID_BUFFER_TYPE);
	}

	/*
	  Return a pointer to the requested Descriptor.
	 */
	*ppFilePlayDesc = &FilePlayDescs[(contextOff*META_NUM_CONTEXT_BUFFERS)+contextBuffer];
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * updatePlayBuffersBeforeTruncate --
 *
 * This function finds all the playbacks that belong to the given master
 * and update the play buffer handles to before the given truncate point
 *
 * This update is made before the call to truncate files (in append) -
 * in order to prevent a situation where doing an append on a recording that is
 * currently being played. This can cause a problem where the truncate will
 * fail because the handle for reading is in the truncated area.
 *
 * INPUTS
 *		masterConHandle		Master Context Handle
 *		pFileMasterDesc		pointer to the file master descriptor
 *		contextBuffer		the context buffer
 *		truncateOffset		the truncate point
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Pointer returned,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS updatePlayBuffersBeforeTruncate	(
									META_CONTEXT		masterConHandle,
									FILE_MASTER_DESC   *pFileMasterDesc,
									META_CONTEXT_FILE	contextBuffer,
									META_FILE_OFF		truncateOffset)
{
	META_DEBUG_DEFINE_FUNC("updatePlayBuffersBeforeTruncate");

	META_STATUS					status;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	unsigned int				contextFile;
	META_FILE_OFF				fileStart;
	BUFFER_DESC				   *pBufferDesc;
	META_FILE_OFF				tempOffset;
	MASTER_CONTEXT_INFO 		masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status = META_SUCCESS;
	contextFile = 0U;


	META_PRINT_DEBUG_1(
				  "updatePlayBuffersBeforeTruncate, (truncateOffset=%s)",
				  MetaUtlXi64ToHex(truncateOffset, hex64Buffer));

	/*
	  Convert fileOffset to an offset from the start of its file (Current or
	  Previous), and get the file number.
	 */
	if (XI64GE(&truncateOffset, &pFileMasterDesc->currentBase))
	{
		contextFile	= pFileMasterDesc->currentFile;
		fileStart	= pFileMasterDesc->currentBase;
	}
	else if (XI64GE(&truncateOffset, &pFileMasterDesc->baseOffset))
	{
		contextFile	= pFileMasterDesc->previousFile;
		fileStart	= pFileMasterDesc->baseOffset;
	}
	else
	{
		META_PRINT_ERROR_3(
					  "updatePlayBuffersBeforeTruncate(con=0x%lx):"
					  " Truncate Offset %s < Base %s!",
					  masterConHandle,
					  MetaUtlXi64ToHex(truncateOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
		status = META_FAIL_OUT_OF_FILE_RANGE;
	}

	if (status == META_SUCCESS)
	{
		status = MetaUtlGetMasterContextInfo(masterConHandle,
											 XFALSE,
											 &masterConInfo);
	}

	if (status == META_SUCCESS)
	{
		XI64Sub(&truncateOffset, &truncateOffset, &fileStart);

		/*
		If the file's base isn't 0, it has a header.  So the offset of the data
		must be adjusted accordingly.
		*/
		if (!XI64Equal0(&fileStart))
		{
			XI64Add(&truncateOffset, &truncateOffset, &fileHeaderLength);
		}

		/*
		Going over all the playbacks that belong to this context.
		If there are Play Buffers, make sure that they don't start or end
		past the truncate point.
		*/
		contextOff = 0;

		status = MetaUtlGetNextPlayContext(
									masterConHandle,
									&contextOff,
									&playConHandle);
	}

	while(status == META_SUCCESS)
	{
		/* Get pointers to the File Play Descriptor */
		status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc);

		/* if there is play buffer on the truncate file - move it */
		if (	(status == META_SUCCESS)
			&&	(pFilePlayDesc->playConHandle != META_NULL_HANDLE)
			&&	(pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK)
			&&	(	  (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
			     || (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				     && (IS_BUFFER_OLD_FORMAT(contextBuffer)))
				 || (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				     &&	(!IS_BUFFER_OLD_FORMAT(contextBuffer))
				     &&	(	(pFilePlayDesc->currentFile == contextFile)
						 ||	(pFilePlayDesc->previousFile == contextFile))
				   	)
				)
			)
		{
			/*
			  Make sure that the Play Buffer doesn't start or end past
			  the trunacate point.
			 */
			status = MetaSeekFile(playConHandle,
								  contextBuffer,
								  contextFile,
								  truncateOffset,
								  XFALSE);

			if (status == META_SUCCESS)
			{
				pBufferDesc = &pFilePlayDesc->playbackBuffer;
				if (!XI64GE(&truncateOffset, &pBufferDesc->startOffset))
				{
					pBufferDesc->startOffset = truncateOffset;
				}
				if (!XI64GE(&truncateOffset, &pBufferDesc->endOffset))
				{
					pBufferDesc->endOffset = truncateOffset;
				}
			}

			if (	(status == META_SUCCESS)
				&&	(contextFile == pFileMasterDesc->previousFile)	)
			{
				if (	(masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
				     || (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
					     && (IS_BUFFER_OLD_FORMAT(contextBuffer)))
					)
				{
				/*
				  The Truncate Point was within the Previous File. A seek
				  was performed and now points to the Previous File.
				  Now need to update the current file.
				 */
				XI64SetLong(&tempOffset, 0, 0);

				status = MetaSeekFile(	playConHandle,
				  						contextBuffer,
									  	pFileMasterDesc->currentFile,
									  	tempOffset,
									  	XFALSE);
			}
				else
				{
					META_PRINT_ERROR_5(
						"(Mcon=0x%lx, Pcon=0x%lx, contextBuffer=%d): pFileMasterDesc->previousFile[%u] == contextFile[%u]"
						" unexpected situation in fusion",
						masterConHandle,
						playConHandle,
						contextBuffer,
						pFileMasterDesc->previousFile,
						contextFile);
				}
			}
		}

		contextOff++;
		if (status == META_SUCCESS)
		{
			status = MetaUtlGetNextPlayContext(
									masterConHandle,
									&contextOff,
									&playConHandle);
		}
	}


	/*we finished going over all the playbacks that belong to this context*/
	if (status == META_FAIL_NO_AVAIL_CONTEXT)
	{
		status = META_SUCCESS;
	}

	return(status);
}


/*===========================================================================*/
/** @brief Sets the header of the last file
*
*  *** This function should ONLY be called as a result of late assignment
*		arrival and for the assignment and values file so there are at least
*		two files and the last is at least the second file ***
*
*  @param[in]  masterConHandle		Master Context Handle
*
*  @param[in]  contextBuffer		type of Context Buffer
*
*  @param[in]  startOffset			start offset of the file
*
*  @return META_SUCCESS META_SUCCESS if successful, failure status if not
*
*/
/*============================================================================*/
static META_STATUS setHeaderOfLastFile(META_CONTEXT			masterConHandle,
									   META_CONTEXT_FILE	contextBuffer,
									   unsigned int			contextFile,
									   META_FILE_OFF		startOffset)
{
	META_DEBUG_DEFINE_FUNC("setHeaderOfLastFile");

	META_STATUS					metaStatus;
	META_FILE_OFF				fileBase;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
		XFALSE,
		&masterConInfo);

	/*
	Currently this operation should only be done for assignment and values
	files
	*/


	if (metaStatus == META_SUCCESS)
	{
		metaStatus = readFileHeader(masterConInfo.playConHandle,
			contextBuffer,
			contextFile,
			&fileBase);
	}

	/*
	The base of the second file is 0 so we don't change it, otherwise the
	base is updated according to the new base.
	*/
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_4  (
			"setHeaderOfLastFile(con=0x%lx, buf=%u): old header %s, new"
			" startOffset %s",
			masterConHandle,
			contextBuffer,
			MetaUtlXi64ToHex(fileBase, hex64Buffer),
			MetaUtlXi64ToHex(startOffset, hex64Buffer2));

		if (!XI64Equal0(&fileBase))
		{
			metaStatus = writeFileHeader(masterConHandle,
				contextBuffer,
				contextFile,
				startOffset);
		}
	}

	return(metaStatus);
}



/*===========================================================================*/
/** @brief Sets the header of the last file
*
*  *** This function should ONLY be called as a result of late assignment
*		arrival and for the assignment and values file so there are at least
*		two files and the last is at least the second file ***
*
*  @param[in]  masterConHandle		Master Context Handle
*
*  @param[in]  contextBuffer		type of Context Buffer
*
*  @param[in]  startOffset			start offset of the file
*
*  @return META_SUCCESS META_SUCCESS if successful, failure status if not
*
*/
/*============================================================================*/
static META_STATUS getMblockEndOffset(META_CONTEXT		playConHandle,
									   META_CONTEXT_FILE	contextBuffer,
										unsigned int		currentFile,
										META_FILE_OFF		*mblockEndOffset)
{
	META_DEBUG_DEFINE_FUNC("getMblockEndOffset");

	META_STATUS status;
	META_MIT_ASSIGN_MBLOCK 	   assignMblock;
	META_MIT_INDEX_MBLOCK 	   indexMblock;

	status = META_SUCCESS;

	switch(contextBuffer)
	{
	case META_ASSIGNMENTS_FILE:
		status = MetaMitGetAssignMblock(
											playConHandle,
											currentFile,
											&assignMblock);
		if (status == META_SUCCESS)
		{
			XI64Set(mblockEndOffset, &(assignMblock.lastAssignFileOff));
		}
		break;
	case META_VALUES_FILE:
		status = MetaMitGetAssignMblock(
											playConHandle,
											currentFile,
											&assignMblock);
		if (status == META_SUCCESS)
		{
			XI64Set(mblockEndOffset, &(assignMblock.lastValFileOff));
		}
		break;
	case META_INDEX_FILE:
		status = MetaMitGetIndexMblock(
											playConHandle,
											currentFile,
											&indexMblock);
		if (status == META_SUCCESS)
		{
			XI64Set(mblockEndOffset, &(indexMblock.lastIndexFileOff));
		}
		break;
	default:
		META_PRINT_ERROR_2(
					   "getMblockEndOffset(con=0x%lx,buf=%u):,"
					   " INVALID BUFFER!!!!",
					   playConHandle,
					   contextBuffer);
		status = META_FAILURE;
	}

	return(status);
}




/*===========================================================================*/
/** @brief Sets the header of the last file
*
*  *** This function should ONLY be called as a result of late assignment
*		arrival and for the assignment and values file so there are at least
*		two files and the last is at least the second file ***
*
*  @param[in]  masterConHandle		Master Context Handle
*
*  @param[in]  contextBuffer		type of Context Buffer
*
*  @param[in]  startOffset			start offset of the file
*
*  @return META_SUCCESS META_SUCCESS if successful, failure status if not
*
*/
/*============================================================================*/
static META_STATUS isNextMblockGced(META_CONTEXT		playConHandle,
									   META_CONTEXT_FILE	contextBuffer,
									   unsigned int			currentFile,
										META_FILE_OFF		fileOffset,
										XBOOL		*bIsNextMblockGced)
{
	META_DEBUG_DEFINE_FUNC("isNextMblockGced");

	META_STATUS status;
	META_MIT_ASSIGN_MBLOCK 	   nextAssignMblock;
	META_MIT_INDEX_MBLOCK 	   nextIndexMblock;


	status = META_SUCCESS;

	switch(contextBuffer)
	{
	case META_ASSIGNMENTS_FILE:
	case META_VALUES_FILE:
		status = MetaMitGetNextAssignMblock(playConHandle,
												currentFile,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_UNDEFINED,
												&nextAssignMblock);
		if (status == META_SUCCESS)
		{
			if (nextAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				if ((nextAssignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == META_MIT_ATTRIBUTE_WAS_GCED)
				{
					/* Next mblock was GCed */
					*bIsNextMblockGced = XTRUE;
				}
				else
				{
					/* Next mblock was not GCed */
					*bIsNextMblockGced = XFALSE;
				}
			}
			else
			{
				/* The next mblock does not exist */
				*bIsNextMblockGced = XFALSE;
			}
		}
		break;
	case META_INDEX_FILE:
		status = MetaMitGetNextIndexMblock(playConHandle,
												currentFile,
												META_MIT_ATTRIBUTE_UNDEFINED,
												META_MIT_ATTRIBUTE_UNDEFINED,
												&nextIndexMblock);
		if (status == META_SUCCESS)
		{
			if (nextIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			{
				if ((nextIndexMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == META_MIT_ATTRIBUTE_WAS_GCED)
				{
					/* Next mblock was GCed */
					*bIsNextMblockGced = XTRUE;
				}
				else
				{
					/* Next mblock was not GCed */
					*bIsNextMblockGced = XFALSE;
				}
			}
			else
			{
				/* The next mblock does not exist */
				*bIsNextMblockGced = XFALSE;
			}
		}
		break;
	default:
		META_PRINT_ERROR_2(
					   "isNextMblockGced(con=0x%lx,buf=%u):,"
					   " INVALID BUFFER!!!!",
					   playConHandle,
					   contextBuffer);
		status = META_FAILURE;
	}

	return(status);
}


#ifdef DEBUG_PRINT_FILE_MASTER_DESC
/*===========================================================================*/
/** @brief Prints contents of master file descriptor
*
*  @param[in]  pFileMasterDesc		Master file descriptor
*/
/*============================================================================*/
static void printFileMasterDesc(FILE_MASTER_DESC *pFileMasterDesc)
{
	META_DEBUG_DEFINE_FUNC("printFileMasterDesc");

#ifndef META_NON_DEBUG
		META_HEX64					hex64Buffer;
		META_HEX64					hex64Buffer2;
		META_HEX64					hex64Buffer3;
#endif
	META_PRINT_DEBUG_5("printFileMasterDesc: con=%x,buf=%d,currFile=%d,prevFile=%d,auxFile=%d",
		pFileMasterDesc->masterConHandle,
		pFileMasterDesc->contextBuffer,
		pFileMasterDesc->currentFile,
		pFileMasterDesc->previousFile,
		pFileMasterDesc->auxFile);
	META_PRINT_DEBUG_3("printFileMasterDesc: baseOffset=%s,currentBase=%s,nextWriteStart=%s",
		MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer),
		MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer2),
		MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer3));
}
#endif

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * contextRecordBufferStat -- print information about a Context's record buffer
 *
 *  *** It is assumed that the context semaphore is already acquired ***
 *
 * INPUTS
 *		masterConHandle		Master Context Handle
 *		contextBuffer		type of Context Buffer
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static META_STATUS contextRecordBufferStat	(META_CONTEXT				masterConHandle,
											 META_CONTEXT_FILE			contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("contextRecordBufferStat");

	META_STATUS				status;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;
	char				   *bufferName;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_MODES			fileActiveModes;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  In order to know whether there is a previous file, we get the previous file's active modes.
	 */
	if ((status = MetaGetFileMasterActiveModes(masterConHandle,
											   contextBuffer,
											   pFileMasterDesc->previousFile,
											   &fileActiveModes)) != META_SUCCESS)
	{
		return(status);
	}

	switch (contextBuffer)
	{
	case META_ASSIGNMENTS_FILE:
		bufferName = " Assignments";
		break;
	case META_ASSIGNMENTS2_FILE:
		bufferName = "Assignments2";
		break;
	case META_VALUES_FILE:
		bufferName = "      Values";
		break;
	case META_VALUES2_FILE:
		bufferName = "     Values2";
		break;
	case META_INDEX_FILE:
		bufferName = "       Index";
		break;
	case META_DESC_FILE:
		bufferName = " Descriptors";
		break;
	default:
		bufferName = "???";
		break;
	}

	META_PRINT_DEBUG_7( "M.Con 0x%lx, Minimal P.Con 0x%lx, %s Buffer: Curr (%u) %s, Prev (%u) %s",
				  masterConHandle,
				  masterConInfo.playConHandle,
				  bufferName,
				  pFileMasterDesc->currentFile,
				  MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer),
				  pFileMasterDesc->previousFile,
				  ((fileActiveModes == META_FILE_MODE_NULL) ? "<none>" : MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2)));

	META_PRINT_DEBUG_1( "                 nextWr %s",
				  MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer));
	/*
	  Get pointer to the Record Buffer Descriptor, and report its status.
	 */
	pBufferDesc = &pFileMasterDesc->recordBuffer;
	if (pFileMasterDesc->recResources == REC_RESOURCES_STATUS_OK)
	{
		META_PRINT_DEBUG_3( "      Record Buffer width 0x%08lx, range %s:%s",
					  pBufferDesc->totalWidth,
					  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer2));
	}
	else
	{
		META_PRINT_DEBUG_0( "    no Record Buffer");
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * contextPlayBufferStat -- print information about a Context's play buffer
 *
 *
 * INPUTS
 *		playConHandle		Play Context Handle
 *		contextBuffer		type of Context Buffer
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static META_STATUS contextPlayBufferStat	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("contextPlayBufferStat");

	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	BUFFER_DESC			   *pBufferDesc;
	char				   *bufferName;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	META_FILE_OFF			currentBase;
	META_FILE_OFF			baseOffset;
	unsigned int			previousFile;
	unsigned int			currentFile;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	if ((status = getFilePlayDesc(playConHandle, contextBuffer, &pFilePlayDesc)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Get the Play Context Info, returning failure on error.
	*/
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
		XFALSE,
		&masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}
	/*
	Get File Master Descriptor, returning failure status on error.
	*/
	if ((status = getFileMasterDesc(playConInfo.masterConHandle,
		contextBuffer,
		&pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}


	if (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		&& (!IS_BUFFER_OLD_FORMAT(contextBuffer))
		)
	{
		currentBase  = pFilePlayDesc->currentBase;
		baseOffset   = pFilePlayDesc->baseOffset;
		currentFile  = pFilePlayDesc->currentFile;
		previousFile = pFilePlayDesc->previousFile;
	}
	else
	{
		currentBase  = pFileMasterDesc->currentBase;
		baseOffset   = pFileMasterDesc->baseOffset;
		currentFile  = pFileMasterDesc->currentFile;
		previousFile = pFileMasterDesc->previousFile;
	}

	switch (contextBuffer)
	{
	case META_ASSIGNMENTS_FILE:
		bufferName = " Assignments";
		break;
	case META_ASSIGNMENTS2_FILE:
		bufferName = "Assignments2";
		break;
	case META_VALUES_FILE:
		bufferName = "      Values";
		break;
	case META_VALUES2_FILE:
		bufferName = "     Values2";
		break;
	case META_INDEX_FILE:
		bufferName = "       Index";
		break;
	case META_DESC_FILE:
		bufferName = " Descriptors";
		break;
	default:
		bufferName = "???";
		break;
	}

	META_PRINT_DEBUG_3( "P.Con 0x%lx, %s Buffer: plSeg 0x%08lx",
				  playConHandle,
				  bufferName,
				  pFilePlayDesc->playSegmentWidth);

	META_PRINT_DEBUG_5( "M.Con %lu, Curr (%u) %s, Prev (%u) %s",
				  playConInfo.masterConHandle,
				  currentFile,
				  MetaUtlXi64ToHex(currentBase, hex64Buffer),
				  previousFile,
				  ((XI64Equal(&currentBase, &baseOffset)) ? "<none>" : MetaUtlXi64ToHex(baseOffset, hex64Buffer2)));

	/*
	  Get pointer to the Playback Buffer Descriptor, and report its status.
	 */
	pBufferDesc = &pFilePlayDesc->playbackBuffer;
	if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
		&& pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK)
	{
		META_PRINT_DEBUG_3( "    Playback Buffer width 0x%08lx, range %s:%s",
					  pBufferDesc->totalWidth,
					  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer2));
	}
	else
	{
		META_PRINT_DEBUG_0( "    no Playback Buffer");
	}

	return(META_SUCCESS);
}

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaBufRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaBufRecordContextStat");

	META_STATUS				status;
	META_STATUS				tmpStatus;

/*
 NOTE: contextBuffer is of type unsigned int and not META_CONTEXT_FILE, because
 META_CONTEXT_FILE is an enum and some compilers warn about arithmetic operations
 that (implicitly) include assignments (e.g., ++) that are done on enum type.
 */
	unsigned int			contextBuffer;

	META_PRINT_DEBUG_1( "%s", helloString);

	/*
	  Acquire the semaphore, returning failure on error.
	  contextRecordBufferStat requires the semaphore to be acquired
	 */
	if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Report the status of every buffer file for the Context.
	 */
	for (contextBuffer = 0; contextBuffer < META_NUM_CONTEXT_BUFFERS; contextBuffer++)
	{
		if ((status = contextRecordBufferStat(masterConHandle, (META_CONTEXT_FILE) contextBuffer)) != META_SUCCESS)
		{
			break;
		}
	}

	/*
	  Release the semaphore, returning failed status (if any).
	 */
	if ((tmpStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tmpStatus;
	}

	return(status);
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaBufPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaBufPlayContextStat");

	META_STATUS				status;

/*
 NOTE: contextBuffer is of type unsigned int and not META_CONTEXT_FILE, because
 META_CONTEXT_FILE is an enum and some compilers warn about arithmetic operations
 that (implicitly) include assignments (e.g., ++) that are done on enum type.
 */
	unsigned int			contextBuffer;

	META_PRINT_DEBUG_1( "%s", helloString);

	/*
	  Report the status of every buffer file for the Context.
	 */
	for (contextBuffer = 0; contextBuffer < META_NUM_CONTEXT_BUFFERS; contextBuffer++)
	{
		if ((status = contextPlayBufferStat(playConHandle, (META_CONTEXT_FILE) contextBuffer)) != META_SUCCESS)
		{
			return(status);
		}
	}

	return(META_SUCCESS);
}
#endif

