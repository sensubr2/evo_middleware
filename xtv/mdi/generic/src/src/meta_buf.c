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
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_fil.h"
#include "meta_buf.h"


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
	BUFFER_DESC				recordBuffer;
	unsigned int			currentFile;		/* number of most recent file */
	unsigned int			previousFile;		/* file before currentFile, if any */
	META_FILE_OFF			baseOffset;			/* base offset of oldest file */
	META_FILE_OFF			currentBase;		/* base offset of currentFile */
	META_FILE_OFF			nextWriteStart;		/* first unwritten data */
	REC_RESOURCES_STATUS	recResources;		/* the allocated resources for the recording */
} FILE_MASTER_DESC;

typedef struct _FILE_PLAY_DESC
{
	META_CONTEXT			playConHandle;
	BUFFER_DESC				playbackBuffer;
	META_BUFFER_OFF			playSegmentWidth;	/* bytes in Playback segment */
	PLAY_RESOURCES_STATUS	playResources;		/* the allocated resources for the playback */
} FILE_PLAY_DESC;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS createOpenNewFile	(META_CONTEXT				masterConHandle,
										 META_CONTEXT_FILE			contextBuffer,
										 META_FILE_OFF				baseOffset,
										 FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS openOldFiles	(META_CONTEXT				masterConHandle,
								 META_CONTEXT	     		playConHandle,
								 META_CONTEXT_FILE			contextBuffer,
								 META_CONTEXT_MODES			openMode,
								 FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS truncateWriteFiles	(FILE_MASTER_DESC		   *pFileMasterDesc,
										 META_FILE_OFF				truncateOffset);

static META_STATUS createNewCurrentFile	(META_CONTEXT				masterConHandle,
										 META_CONTEXT_FILE			contextBuffer,
										 FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS divideRecordFile	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 unsigned int			contextFile,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			oldSourceBase,
									 META_FILE_OFF			divideOffset,
									 META_FILE_OFF		   *pNewSourceBase);

static META_STATUS writeFileHeader	(META_CONTEXT				masterConHandle,
									 unsigned int				contextFile,
									 META_FILE_OFF				baseOffset);

static META_STATUS readFileHeader	(META_CONTEXT				playConHandle,
									 unsigned int				contextFile,
									 META_FILE_OFF			   *pBaseOffset);

static META_STATUS copyRecordPlayBuffer	(META_FILE_OFF		windowEnd,
										 META_FILE_OFF		actualReadEnd,
										 FILE_MASTER_DESC  *pFileMasterDesc,
										 FILE_PLAY_DESC    *pFilePlayDesc);

static META_STATUS readFilePlay	(FILE_PLAY_DESC			   *pFilePlayDesc,
								 FILE_MASTER_DESC		   *pFileMasterDesc,
								 META_FILE_OFF				startOff,
								 META_FILE_OFF				requestedEndOff,
								 META_FILE_OFF			   *pActualEndOff);

static META_STATUS freeRecordSpace	(FILE_MASTER_DESC		   *pFileMasterDesc,
									 META_BUFFER_OFF			dataLength,
                                     META_BUFFER_OFF           *pFreedLength,
                                     XBOOL                     *pIsFlushed);

static META_STATUS flushRecordBuffer	(FILE_MASTER_DESC		   *pFileMasterDesc);

static META_STATUS writeBufferFile	(META_CONTEXT				masterConHandle,
									 unsigned int				contextFile,
									 const void				   *pData,
									 META_BUFFER_OFF			dataLength,
									 META_FILE_OFF				fileStart,
									 META_FILE_OFF				fileOffset,
									 META_FILE_OFF				maxOffset,
									 META_BUFFER_OFF		   *pLengthWritten);

static META_STATUS readContextFile	(META_CONTEXT				playConHandle,
									 FILE_MASTER_DESC		   *pFileMasterDesc,
									 void					   *pData,
									 META_FILE_OFF				fileOffset,
									 META_FILE_RW_LENGTH		requestedLength,
									 META_FILE_RW_LENGTH	   *pActualLength);

static META_STATUS updatePlayBuffer	(FILE_PLAY_DESC			   *pFilePlayDesc,
									 FILE_MASTER_DESC		   *pFileMasterDesc,
									 const void				   *pData,
									 META_BUFFER_OFF			dataLength,
									 META_FILE_OFF				fileOffset);

static META_STATUS playBufferOffsetLen	(FILE_PLAY_DESC			   *pFilePlayDesc,
										 FILE_MASTER_DESC		   *pFileMasterDesc,
										 META_FILE_OFF				fileOffset,
										 META_BUFFER_OFF		   *pBufferOffset,
										 META_BUFFER_OFF		   *pLengthToEnd);

static META_STATUS roundUpSegment	(FILE_MASTER_DESC		   *pFileMasterDesc,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset);

static META_STATUS roundDownSegment	(FILE_MASTER_DESC		   *pFileMasterDesc,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset);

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

static META_STATUS contextRecordBufferStat	(META_CONTEXT				masterConHandle,
											 META_CONTEXT_FILE			contextBuffer);

static META_STATUS contextPlayBufferStat	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextBuffer);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
  fullModuleDebug may be set to META_MESSAGE_DEBUG to print debug messages
  that we normally don't bother with.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug		= META_MESSAGE_DEBUG;
#ifdef META_BUILD_CUNIT
static META_MESSAGE_LEVEL		fullModuleDebug	= META_MESSAGE_NONE;
#else
static META_MESSAGE_LEVEL		fullModuleDebug	= META_MESSAGE_NONE;
#endif
#endif

static META_FN_BUFFER_FULL		fnBufferFullNotify = NULL;

/*
  Save the length of a Record Segment, on which writes to a file will be
  aligned.
 */
static META_BUFFER_OFF			recordSegment;

/*
  This variable is set to the length of the Header placed at the beginning of
  every Context File, except for the first.
 */
static META_FILE_OFF			fileHeaderLength;

static FILE_MASTER_DESC		FileMasterDescs[META_MAX_CONTEXTS*META_NUM_CONTEXT_BUFFERS];
static FILE_PLAY_DESC		FilePlayDescs[META_MAX_CONTEXTS*META_NUM_CONTEXT_BUFFERS];

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaBuffersInit	(META_FN_BUFFER_FULL		fnBufferFull)
{
	META_STATUS					status;
	int						i;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	if (fnBufferFull)
	{
		fnBufferFullNotify = fnBufferFull;
	}

	/*
	  Record write alignment is smallest unit defined by the File System.
	 */
	if ((status = MetaGetSegmentLength(1, &recordSegment)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  The File Header will contain the base offset of the Context File.
	 */
	XI64SetLong(&fileHeaderLength, 0, sizeof(META_FILE_OFF));

	/*
	  Initialize the Context Descriptors.
	 */
	for (i = 0; i < META_MAX_CONTEXTS*META_NUM_CONTEXT_BUFFERS; i++)
	{
		FileMasterDescs[i].masterConHandle	= META_NULL_HANDLE;
		FileMasterDescs[i].recResources		= REC_RESOURCES_STATUS_UNDEFINED;
		FilePlayDescs[i].playConHandle		= META_NULL_HANDLE;
		FilePlayDescs[i].playResources		= PLAY_RESOURCES_STATUS_UNDEFINED;
	}

	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaCreateRecordBuffer	(META_CONTEXT			masterConHandle,
									META_CONTEXT_FILE		contextBuffer,
									META_BUFFER_OFF 		bufferWidth,
									XBOOL					bMaxWidth,
									META_FILE_OFF			baseOffset)
{
	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	BUFFER_DESC				   *pBufferDesc;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_5  (moduleDebug, "MetaCreateRecordBuffer(con=%#x, buf=%u, wid=0x%08x, base=%s, bMaxWidth=%s)",
				  masterConHandle,
				  contextBuffer,
				  bufferWidth,
				  MetaUtlXi64ToHex(baseOffset, hex64Buffer),
				  (bMaxWidth==XTRUE)?"XTRUE":"XFALSE");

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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaCreateRecordBuffer(m.con=%#x, buf=%u): Record Buffer already allocated!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	if (pFilePlayDesc->playConHandle != META_NULL_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaCreateRecordBuffer(p.con=%#x, buf=%u): Play Buffer already allocated!",
					  masterConInfo.playConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	if (masterConInfo.playbackCounter > 1)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaCreateRecordBuffer(m.con=%#x, buf=%u): there is an active playback!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}
	
	/*
	  Create the buffer's initial file.
	 */
	if ((status = createOpenNewFile(masterConHandle, contextBuffer, baseOffset, pFileMasterDesc)) != META_SUCCESS)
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
	if (bMaxWidth==XTRUE)
	{
		if (bufferWidth < 1)
		{
			META_PRINT_3  (META_MESSAGE_ERROR, "MetaCreateRecordBuffer(m.con=%#x, buf=%u) bufferWidth (%d) is smaller than 1",
						  masterConHandle,
						  contextBuffer,
						  bufferWidth);
			bufferWidth = 1;
		}
		/* 
			doing round up to the segment size.
			since bMaxWidth==XTRUE, the file won't be bigger than bufferWidth. 
			so the buffer alwys starts at 0 and ends at bufferWidth, in order to 
			make the write more efficient, the buffer will be alligned to sgment size.
		*/
		pBufferDesc->totalWidth = ((bufferWidth - 1) / recordSegment + 1) * recordSegment;
	}
	else
	{
		if (bufferWidth < 2)
		{
			META_PRINT_3  (META_MESSAGE_ERROR, "MetaCreateRecordBuffer(m.con=%#x, buf=%u) bufferWidth (%d) is smaller than 2",
						  masterConHandle,
						  contextBuffer,
						  bufferWidth);
			bufferWidth = 2;
		}
		/* 
			doing round up to the segment size, verify that bufferWidth will be included in totalWidth, 
			without dependency on the read location (alignment issue).
			e.g. sector = 512, ;bufferWidth=600, the totalWidth will be set to 3*512=1536
			it is requiered to enable reading from 1500 to 2100, and keeping the buffer segment alignment,
			The buffer will be 1024-2560.
		*/
		pBufferDesc->totalWidth = ((bufferWidth - 2) / recordSegment + 2) * recordSegment;
	}
	
	if ((status = MetaMemAlloc((XULONG)pBufferDesc->totalWidth, (void **)(&pBufferDesc->pBuffer)))	!= META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_4  (moduleDebug, "MetaCreateRecordBuffer(con=%#x, buf=%u, totalWidth=%#x, bMaxWidth=%s)",
				  masterConHandle,
				  contextBuffer,
				  pBufferDesc->totalWidth,
				  (bMaxWidth==XTRUE)?"XTRUE":"XFALSE");

	pFileMasterDesc->recResources |= REC_RESOURCES_STATUS_BUFFER_ALLOCATED;

	/*
	  Initialize the Buffer Descriptor fields.
	 */
	pBufferDesc->startOffset	= baseOffset;
	pBufferDesc->endOffset		= pBufferDesc->startOffset;

	/*
	  Print the buffer status, and return success.
	 */
	contextRecordBufferStat(masterConHandle, contextBuffer);
	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaOpenRecordBuffer  (META_CONTEXT			masterConHandle,
									 		META_CONTEXT_FILE		contextBuffer,
											META_BUFFER_OFF			bufferWidth,
											XBOOL					bMaxWidth,
											META_FILE_OFF		   *pBaseOffset,
											META_FILE_OFF		   *pEndOffset)
{
	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_4  (moduleDebug, "MetaOpenRecordBuffer(con=%#x, buf=%u, wid=0x%08x, bMaxWidth=%s)",
					masterConHandle,
					contextBuffer,
					bufferWidth,
					bMaxWidth==XTRUE?"XTRUE":"XFALSE");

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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaOpenRecordBuffer(con=%#x, buf=%u): Rec Buffer already allocated or file exist!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	/*
	  Open the files for writing.
	 */
	if ((status = openOldFiles(masterConHandle, 
							   masterConInfo.playConHandle,
							   contextBuffer, 
							   META_RECORD_MODE, 
							   pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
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
	if (bMaxWidth==XTRUE)
	{
		if (bufferWidth < 1)
		{
			META_PRINT_3  (META_MESSAGE_ERROR, "MetaOpenRecordBuffer(m.con=%#x, buf=%u) bufferWidth (%d) is smaller than 1",
						  masterConHandle,
						  contextBuffer,
						  bufferWidth);
			bufferWidth = 1;
		}
		/* 
			doing round up to the segment size.
			since bMaxWidth==XTRUE, the file won't be bigger than bufferWidth. 
			so the buffer alwys starts at 0 and ends at bufferWidth, in order to 
			make the write more efficient, the buffer will be alligned to sgment size.
		*/
		pBufferDesc->totalWidth = ((bufferWidth - 1) / recordSegment + 1) * recordSegment;
	}
	else
	{
		if (bufferWidth < 2)
		{
			META_PRINT_3  (META_MESSAGE_ERROR, "MetaOpenRecordBuffer(m.con=%#x, buf=%u) bufferWidth (%d) is smaller than 2",
						  masterConHandle,
						  contextBuffer,
						  bufferWidth);
			bufferWidth = 2;
		}
		/* 
			doing round up to the segment size, verify that bufferWidth will be included in totalWidth, 
			without dependency on the read location (alignment issue).
			e.g. sector = 512, ;bufferWidth=600, the totalWidth will be set to 3*512=1536
			it is requiered to enable reading from 1500 to 2100, and keeping the buffer segment alignment,
			The buffer will be 1024-2560.
		*/
		pBufferDesc->totalWidth = ((bufferWidth - 2) / recordSegment + 2) * recordSegment;
	}
	if ((status = MetaMemAlloc((XULONG)pBufferDesc->totalWidth, (void **)(&pBufferDesc->pBuffer)))	!= META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_3  (moduleDebug, "MetaOpenRecordBuffer(con=%#x, buf=%u, totalWidth=%#x)",
					masterConHandle,
					contextBuffer,
					pBufferDesc->totalWidth);

	pFileMasterDesc->recResources |= REC_RESOURCES_STATUS_BUFFER_ALLOCATED;

	/*
	  Initialize the Buffer Descriptor fields.
	 */
	pBufferDesc->startOffset	= pFileMasterDesc->nextWriteStart;
	pBufferDesc->endOffset		= pBufferDesc->startOffset;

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
META_STATUS MetaReadDescIntoMemory	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF		    startOffset,
									 META_BUFFER_OFF		dataLength)

{
	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	MASTER_CONTEXT_INFO			masterConInfo;

    status = META_SUCCESS;

	if (contextBuffer != META_DESC_FILE)
	{
		status = META_FAILURE;
	}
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

	if (status == META_SUCCESS)
	{
		pBufferDesc = &pFileMasterDesc->recordBuffer;
		/* Note: Really reading from the record buffer, not the play buffer */
		status = MetaReadPlayBuffer(masterConInfo.playConHandle, 
									 contextBuffer, 
									 pBufferDesc->pBuffer, 
									 dataLength, 
									 startOffset);
	}

	if (status == META_SUCCESS)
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
										 XBOOL					bMinPlay,
										 META_FILE_OFF		   *pBaseOffset,
										 META_FILE_OFF		   *pEndOffset)
{
	META_STATUS					status;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	PLAY_CONTEXT_INFO			playConInfo;
	META_BUFFER_OFF				allocationSize;

	META_PRINT_4  (moduleDebug, "MetaOpenPlayBuffer(con=%#x, buf=%u, wid=0x%08x, bMinPlay=%s)",
				  playConHandle,
				  contextBuffer,
				  bufferWidth,
				  (bMinPlay==XTRUE)?"XTRUE":"XFALSE");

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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaOpenPlayBuffer(P.con=%#x, buf=%u): Play Buffer already allocated!",
					  playConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_ALREADY_ALLOC);
	}

	/*
	  Open the files for reading.
	 */
	if ((status = openOldFiles(playConInfo.masterConHandle,
							   playConHandle, 
		                       contextBuffer, 
							   META_PLAY_MODE, 
							   pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}

	if (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
	{
		pFileMasterDesc->masterConHandle = playConInfo.masterConHandle;
	}
	pFilePlayDesc->playConHandle = playConHandle;
	pFilePlayDesc->playResources = PLAY_RESOURCES_STATUS_FILE_OPENED;

	/* create minimal play buffer */
	if (bMinPlay == XTRUE)
	{
		/*
			the playSegmentWidth set to 512 since the bufferWidh may be maller 
			than disk segment, and playSegmentWidth must be smaller (or equal) 
			than disk segment.
		*/
		pFilePlayDesc->playSegmentWidth	= 512U;
		/* removing playSegmentWidth from the totalWidth
			this playSegmentWidth will be add during the allocation */
		pBufferDesc->totalWidth = bufferWidth - pFilePlayDesc->playSegmentWidth;
	}
	else
	{
		/*
		  Get the Play Buffer segment length and extend the buffer to be an integral
		  number of segments, large enough that it always can contain a block of the
		  requested size, no matter how it is aligned.  Allow for a minimal Play
		  Buffer.
		 */
		if ((status = MetaGetSegmentLength(bufferWidth, &pFilePlayDesc->playSegmentWidth)) != META_SUCCESS)
		{
			return(status);
		}
		if (bufferWidth < 2)
		{
			META_PRINT_3  (META_MESSAGE_ERROR, "MetaOpenPlayBuffer(con=%#x, buf=%u) bufferWidth (%d) is smaller than 2",
						  playConHandle,
						  contextBuffer,
						  bufferWidth);
			bufferWidth = 2;
		}
		pBufferDesc->totalWidth = ((bufferWidth - 2) / pFilePlayDesc->playSegmentWidth + 2) * pFilePlayDesc->playSegmentWidth;
	}

	/* 18/11/2010 - adding playSegmentWidth to the allocation size done as a magic solution to cut crash.
		we don't know why it needed, but without it the box get crashed after few cuts.	*/
	allocationSize = pBufferDesc->totalWidth + pFilePlayDesc->playSegmentWidth;

	if ((status = MetaMemAlloc((XULONG)allocationSize, (void **)(&pBufferDesc->pBuffer)))	!= META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_5  (moduleDebug, "MetaOpenPlayBuffer(con=%#x, buf=%u, totalWidth=%#x, playSegmentWidth=%#x, allocationSize=%#x)",
				  playConHandle,
				  contextBuffer,
				  pBufferDesc->totalWidth,
				  pFilePlayDesc->playSegmentWidth,
				  allocationSize);


	pFilePlayDesc->playResources |= PLAY_RESOURCES_STATUS_BUFFER_ALLOCATED;

	/*
	  Initialize the Buffer Descriptor fields.
	 */
	pBufferDesc->startOffset	= pFileMasterDesc->baseOffset;
	pBufferDesc->endOffset		= pFileMasterDesc->baseOffset;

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
	contextPlayBufferStat(playConHandle, contextBuffer);
	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaTruncateRecordBuffer	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_FILE		contextBuffer,
										 META_FILE_OFF			truncateOffset)
{
	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif

	META_PRINT_3  (moduleDebug, "MetaTruncateRecordBuffer(con=%#x, buf=%u, trunc=%s)",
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
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaTruncateRecordBuffer(con=%#x, buf=%u, trunc=%s): No buffer allocated!",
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
	if ((status = truncateWriteFiles(pFileMasterDesc, truncateOffset)) != META_SUCCESS)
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


/*===========================================================================*/
META_STATUS MetaDivideRecordBuffer	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			divideOffset,
									 META_FILE_OFF		   *pSourceBase)
{
	META_STATUS					status;
	FILE_MASTER_DESC		   *pSrcMstrFileDesc;
	FILE_MASTER_DESC		   *pDstMstrFileDesc;
	BUFFER_DESC				   *pBufferDesc;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	META_FILE_MODES				fileActiveModes;

	META_PRINT_4  (moduleDebug, "MetaDivideRecordBuffer(con=%#x->%#x, buf=%u, offset=%s)",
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaDivideRecordBuffer(con=%#x, buf=%u): Source Rec Buffer not allocated or file exist!",
					  srcMstrConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}
	if (pDstMstrFileDesc->masterConHandle != META_NULL_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaDivideRecordBuffer(con=%#x, buf=%u): Destination Record Buffer already allocated!",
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
		META_PRINT_4  (META_MESSAGE_FATAL, "MetaDivideRecordBuffer(con=%#x, buf=%u): Offset %s before base %s!",
					  srcMstrConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(divideOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrFileDesc->baseOffset, hex64Buffer2));
		return(META_FAIL_OUT_OF_FILE_RANGE);
	}
	if (!XI64GE(&pSrcMstrFileDesc->recordBuffer.endOffset, &divideOffset))
	{
		META_PRINT_4  (META_MESSAGE_FATAL, "MetaDivideRecordBuffer(con=%#x, buf=%u): Offset %s beyond buffer end %s!",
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
	if ((status = flushRecordBuffer(pSrcMstrFileDesc)) != META_SUCCESS)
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

	if ((status = MetaMemAlloc((XULONG)pBufferDesc->totalWidth, (void **)(&pBufferDesc->pBuffer)))	!= META_SUCCESS)
	{
		return(status);
	}
	pDstMstrFileDesc->recResources |= REC_RESOURCES_STATUS_BUFFER_ALLOCATED;

	pBufferDesc->startOffset	= divideOffset;
	pBufferDesc->endOffset		= divideOffset;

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
			MetaMemFree((void **)(&pBufferDesc->pBuffer));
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


/*===========================================================================*/
META_STATUS MetaWriteRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 const void			   *pData,
									 META_BUFFER_OFF		dataLength,
									 META_FILE_OFF			fileOffset)
{
	META_STATUS					status;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	const char				   *pWrite;
	META_BUFFER_OFF				bufferOff;
	META_BUFFER_OFF				lengthToEnd;
	META_FILE_OFF				newWindowStart;
	XI64						temp64;
	XLONG						tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
#endif
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	MASTER_CONTEXT_INFO			masterConInfo;
    XBOOL                       flushNeeded;

	/*
	  Get pointers to the File Descriptor and Buffer Descriptor, returning
	  failure status on error.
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

	pBufferDesc = &pFileMasterDesc->recordBuffer;
	if (   (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		|| (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaWriteRecordBuffer(con=%#x, buf=%u): No buffer allocated!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	META_PRINT_6  (fullModuleDebug, "MetaWrRecBuf(con=%#x,buf=%u): 0x%04x bytes at %s, buffer %s:%s.",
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
		META_PRINT_4  (META_MESSAGE_FATAL, "MetaWriteRecordBuffer(con=%#x, buf=%u): Data too long (0x%08x bytes) for buffer (0x%08x bytes)!",
					  masterConHandle,
					  contextBuffer,
					  dataLength,
					  pBufferDesc->totalWidth);
		return(META_FAIL_DATA_TOO_LONG);
	}

	/*
	  If the data starts before the Record Buffer base, that's an error!
	 */
	if (!XI64GE(&fileOffset, &pFileMasterDesc->baseOffset))
	{
		META_PRINT_4  (META_MESSAGE_FATAL, "MetaWriteRecordBuffer(con=%#x, buf=%u): Offset %s before base %s!",
					  masterConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
		return(META_FAIL_OUT_OF_FILE_RANGE);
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
			if ((status = updatePlayBuffer(pFilePlayDesc, 
										   pFileMasterDesc, 
										   pData, 
										   dataLength, 
										   fileOffset)) != META_SUCCESS)
			{
				return(status);
			}
		}
		contextOff++;
		status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
	}

	/*
	  If part of the data is before the start of the Current File, write that
	  part straight to the Previous File.
	 */
	pWrite = pData;
	if (!XI64GE(&fileOffset, &pFileMasterDesc->currentBase))
	{
		if ((status = writeBufferFile(masterConHandle, 
									  pFileMasterDesc->previousFile, 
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
		if ((status = roundDownSegment(pFileMasterDesc, fileOffset, recordSegment, &newWindowStart)) != META_SUCCESS)
		{
			return(status);
		}
		XI64Sub(&temp64, &pBufferDesc->endOffset, &newWindowStart);
		XI64GetLong(&temp64, &tmpHigh, &lengthToEnd);
		if (tmpHigh != 0)
		{
			META_PRINT_4  (META_MESSAGE_FATAL, "MetaWriteRecordBuffer(con=%#x, buf=%u): Buffer end = %s, newWindowStart = %s!",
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
		if (lengthToEnd <= pBufferDesc->totalWidth)
		{
			XI64Sub(&temp64, &pBufferDesc->startOffset, &newWindowStart);
			XI64GetLong(&temp64, &tmpHigh, &bufferOff);
			if (tmpHigh != 0)
			{
				META_PRINT_4  (META_MESSAGE_FATAL, "MetaWriteRecordBuffer(con=%#x, buf=%u): Buffer start = %s, newWindowStart = %s!",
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
									  pFileMasterDesc->currentFile, 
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

	/*
	  Initialize pointers for writing into the buffer.
	 */
	XI64Sub(&temp64, &fileOffset, &pBufferDesc->startOffset);
	XI64GetLong(&temp64, &tmpHigh, &bufferOff);
	if (tmpHigh != 0)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaWriteRecordBuffer(con=%#x, buf=%u): Invalid buffer offset: %s!",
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
        META_PRINT_5  (moduleDebug, "MetaWrRecBuf(con=%#x,buf=%u): needed 0x%04x free 0x%04x bytes, offset 0x%08x.",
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
        if ((status = freeRecordSpace(pFileMasterDesc, dataLength, &bufferOff, &flushNeeded)) != META_SUCCESS)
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
		if ((status = flushRecordBuffer(pFileMasterDesc)) != META_SUCCESS)
		{
			return(status);
		}
    }

	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaCopyRecordBuffer	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_CONTEXT_FILE		sourceBuffer,
									 META_CONTEXT_FILE		destBuffer,
									 META_BUFFER_OFF		dataLength,
									 META_FILE_OFF			sourceOffset)
{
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaCopyRecordBuffer(con=%#x, buf=%u): No buffer allocated!",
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

	META_PRINT_7  (fullModuleDebug, "MetaCopyRecordBuffer(con=%#x->%#x,buf=%u->%u): 0x%04x bytes, buffer %s:%s.",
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
		META_PRINT_4  (META_MESSAGE_FATAL, "MetaCopyRecordBuffer(con=%#x, buf=%u): Data too long (0x%08x bytes) for buffer (0x%08x bytes)!",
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
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaCopyRecordBuffer(con=%#x, buf=%u): Invalid buffer offset: %s!",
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
		META_PRINT_4  (fullModuleDebug, "MetaCopyRecordBuffer(con=%#x,buf=%u): 0x%04x bytes, offset 0x%08x.",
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
        if ((status = freeRecordSpace(pFileDstMstrDesc, dataLength, &bufferOff, &flushNeeded)) != META_SUCCESS)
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
        if ((status = flushRecordBuffer(pFileDstMstrDesc)) != META_SUCCESS)
		{
			return(status);
		}
    }

	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaWindowPlayBuffer	(META_CONTEXT			playConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			windowStart,
									 META_FILE_OFF			windowEnd)
{
	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;
	META_FILE_OFF			readEnd;
	META_FILE_OFF			actualReadEnd;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
#endif
	XI64					temp64;
    XI64					buffTotalWid64;
	PLAY_CONTEXT_INFO		playConInfo;
	META_FILE_OFF			margin64;
	META_FILE_OFF			bufferOffset;
	XI64					one64;
	XI64					length64;
	XBOOL					forceMove;

	/*
	  Get File Play Descriptor, returning failure status on error.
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
	  Get File Master Descriptor, returning failure status on error.
	 */
	if ((status = getFileMasterDesc(playConInfo.masterConHandle, 
									contextBuffer, 
									&pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}
	pBufferDesc = &pFilePlayDesc->playbackBuffer;

	XI64SetLong(&one64, 0, 1);

	/*
	  If there's no Playback buffer, we'll have to do any reads from the file
	  and/or the Record window.  Just return success.
	 */
	if (pFilePlayDesc->playConHandle == META_NULL_HANDLE)
	{
		META_PRINT_0  (fullModuleDebug, "MetaWindowPlayBuffer: No buffer allocated.");
		return(META_SUCCESS);
	}
	/*
	  If the playConHandle is not NULL, the resources should have been allocated
     */
	else if (pFilePlayDesc->playResources != PLAY_RESOURCES_STATUS_OK)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaWindowPlayBuffer(con=%#x, buf=%u): No buffer allocated!",
					  playConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}


	META_PRINT_6  (fullModuleDebug, "MetaWindowPlayBuffer(con=%#x,buf=%u): request %s:%s; initial %s:%s.",
				  playConHandle,
				  contextBuffer,
				  MetaUtlXi64ToHex(windowStart, hex64Buffer),
				  MetaUtlXi64ToHex(windowEnd, hex64Buffer2),
				  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer3),
				  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));

	/* 
      Setting the margin from the start/end of the buffer that will trigger an update
	  to the buffer. The number 1000 was chosen empirically.
	 */
	if (pFilePlayDesc->playSegmentWidth/2 > 1000)
	{
		XI64SetLong(&margin64, 0, 1000);	
	}
	else
	{
		XI64SetLong(&margin64, 0, pFilePlayDesc->playSegmentWidth/2);
	}

	/*
      Setting the start offset in the buffer that will be used to know whether
	  an update should be done.
     */
	XI64Sub(&length64, &pBufferDesc->endOffset, &pBufferDesc->startOffset);
	if (XI64GE(&length64, &margin64))
	{
		XI64Add(&bufferOffset, &pBufferDesc->startOffset, &margin64);
	}
	else
	{
		XI64Set(&bufferOffset, &pBufferDesc->endOffset);	
	}

	XI64SetLong(&buffTotalWid64, 0, pBufferDesc->totalWidth);

	/*
	  Updating the window if windowStart is before the start of the buffer when
	  taking into consideration the margin, in case there is more to read.
     */
	if (   XI64GR(&bufferOffset, &windowStart)
		&& XI64GR(&pBufferDesc->startOffset, &pFileMasterDesc->baseOffset))
	{
		/*
		  The requested window starts before the existing one.  Shift back to
		  the beginning of the segment containing the start of the window, but
		  not before the start of the file.
		 */
		if (!XI64GE(&windowStart, &pFileMasterDesc->baseOffset))
		{
			META_PRINT_4  (META_MESSAGE_FATAL, "MetaWindowPlayBuffer(con=%#x, buf=%u): Requested start %s before base %s!",
						  playConHandle,
						  contextBuffer,
						  MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
			return(META_FAIL_OUT_OF_FILE_RANGE);
		}

		/*
		  The requested window starts before the existing one (when also taking 
		  into consideration the margin). Try to read through the segment 
		  containing the requested end.	Making sure that the window is moved.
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
			XI64Sub(&windowStart, &pBufferDesc->startOffset, &one64);
			forceMove = XTRUE;
		}

		if ((status = roundDownSegment(pFileMasterDesc, 
									   windowStart, 
									   pFilePlayDesc->playSegmentWidth, 
									   &windowStart)) != META_SUCCESS)
		{
			return(status);
		}

		META_PRINT_4  (fullModuleDebug, "MetaWindowPlayBuffer(con=%#x,buf=%u): winStart %s start %s.",
					  playConHandle,
					  contextBuffer,
					  MetaUtlXi64ToHex(windowStart, hex64Buffer),
					  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer2));

		/*
		  If the resulting range is too wide for the buffer, this is an error.
		 */
		XI64Sub(&temp64, &windowEnd, &windowStart);
        if (XI64GR(&temp64, &buffTotalWid64))
		{
			/*
			  If the width is too wide because we have decreased windowStart, then there is no error and 
			  all the data is in the buffer.
			*/
			if (forceMove == XTRUE)
			{
				return(META_SUCCESS);
			}

			META_PRINT_5  (META_MESSAGE_FATAL, "MetaWindowPlayBuffer(con=%#x, buf=%u): Desired %s:%s greater than buffer width 0x%08x!",
						  playConHandle,
						  contextBuffer,
						  MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  MetaUtlXi64ToHex(windowEnd, hex64Buffer2),
						  pBufferDesc->totalWidth);
			return(META_FAIL_DATA_NOT_IN_BUFFER);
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
			}
		}
		else
		{
			/*
			  The requested window is entirely before the existing one, so read
			  through the segment containing the requested end.
			 */
			if ((status = roundUpSegment(pFileMasterDesc, 
										 windowEnd, 
										 pFilePlayDesc->playSegmentWidth, 
										 &readEnd)) != META_SUCCESS)
			{
				return(status);
			}
			pBufferDesc->endOffset = readEnd;
		}
		/*
		  Read the data, copying from the record buffer if we don't get it all.
		 */
		if ((status = readFilePlay(pFilePlayDesc, 
								   pFileMasterDesc,
								   windowStart, 
								   readEnd, 
								   &actualReadEnd)) != META_SUCCESS)
		{
			return(status);
		}
		if (XI64GR(&readEnd, &actualReadEnd))
		{
			META_PRINT_3  (fullModuleDebug, "MetaWindowPlayBuffer: Attempted read %s:%s; actual to %s.",
						  MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  MetaUtlXi64ToHex(readEnd, hex64Buffer2),
						  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer3));
           if ((status = copyRecordPlayBuffer(readEnd, actualReadEnd, pFileMasterDesc, pFilePlayDesc)) != META_SUCCESS)
		   {
				META_PRINT_4  (META_MESSAGE_FATAL, "MetaWindowPlayBuffer(con=%#x, buf=%u): Requested read %s:%s",
							  playConHandle,
							  contextBuffer,
							  MetaUtlXi64ToHex(windowStart, hex64Buffer),
							  MetaUtlXi64ToHex(readEnd, hex64Buffer2));
				META_PRINT_2  (META_MESSAGE_FATAL, "                     read only to %s; copyRecordPlayBuffer returned %u!",
							  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer),
							  status);
				return(status);
		   }
		}
		pBufferDesc->startOffset = windowStart;
	}

	/*
      Setting the end offset in the buffer that will be used to know whether
	  an update should be done.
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
			XI64Add(&windowEnd, &pBufferDesc->endOffset, &one64);
			forceMove = XTRUE;
		}

		if ((status = roundUpSegment(pFileMasterDesc, 
									 windowEnd, 
									 pFilePlayDesc->playSegmentWidth, 
									 &readEnd)) != META_SUCCESS)
		{
			return(status);
		}

		META_PRINT_5  (fullModuleDebug, "MetaWindowPlayBuffer(con=%#x,buf=%u): winEnd %s endOff %s readEnd %s.",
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
			if (forceMove == XTRUE)
			{
				return(META_SUCCESS);
			}

			META_PRINT_4  (META_MESSAGE_FATAL, "MetaWindowPlayBuffer(con=%#x, buf=%u): Desired %s:%s",
						  playConHandle,
						  contextBuffer,
						  MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  MetaUtlXi64ToHex(readEnd, hex64Buffer2));
			META_PRINT_1  (META_MESSAGE_FATAL, "                     greater than buffer width 0x%08x!",
						  pBufferDesc->totalWidth);

			return(META_FAIL_DATA_NOT_IN_BUFFER);
		}
		/* if ((readEnd - pBufferDesc->endOffset) < pBufferDesc->totalWidth) */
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
			}
		}
		else
		{
			/*
			  The requested window is entirely after the existing one, so read
			  from the beginning of the segment containing the start.
			 */
			if ((status = roundDownSegment(pFileMasterDesc, 
										   windowStart, 
										   pFilePlayDesc->playSegmentWidth, 
										   &windowStart)) != META_SUCCESS)
			{
				return(status);
			}
			pBufferDesc->startOffset	= windowStart;
			pBufferDesc->endOffset		= windowStart;
		}
		/*
		  Read the data, trying to copy from the record buffer if we don't get
		  at least as much as requested.
		 */
		if ((status = readFilePlay(pFilePlayDesc,
								   pFileMasterDesc,
								   windowStart, 
								   readEnd, 
								   &actualReadEnd)) != META_SUCCESS)
		{
			return(status);
		}
		if (XI64GR(&windowEnd, &actualReadEnd))
		{
			META_PRINT_3  (fullModuleDebug, "MetaWindowPlayBuffer: Attempted read %s:%s; actual to %s.",
						  MetaUtlXi64ToHex(windowStart, hex64Buffer),
						  MetaUtlXi64ToHex(readEnd, hex64Buffer2),
						  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer3));
			if (copyRecordPlayBuffer(windowEnd, actualReadEnd, pFileMasterDesc, pFilePlayDesc) == META_SUCCESS)
			{
			   actualReadEnd = windowEnd;
			}
		}
		pBufferDesc->endOffset = actualReadEnd;
	}

	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaReadPlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 void				   *pData,
								 META_BUFFER_OFF		dataLength,
								 META_FILE_OFF			fileOffset)
{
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
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	int						isBufferAllocated;
#endif
	XLONG					tmpHigh;
	PLAY_CONTEXT_INFO		playConInfo;

	/*
	  Get pointers to the File Descriptor and Buffer Descriptor, returning
	  failure status on error.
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaReadPlayBuffer(con=%#x, buf=%u): No buffer allocated!",
					  playConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	pBufferDesc = &pFilePlayDesc->playbackBuffer;
	pRead = pData;
#ifndef META_NON_DEBUG
	isBufferAllocated =    (pFilePlayDesc->playConHandle != META_NULL_HANDLE)
						&& (pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK);
#endif
	META_PRINT_6  (fullModuleDebug, "MetaRdPlayBuf(con=%#x,buf=%u): 0x%08x bytes at %s; window %s:%s.",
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
			if (!XI64GE(&fileOffset, &pFileMasterDesc->baseOffset))
			{
				META_PRINT_4  (META_MESSAGE_FATAL, "MetaReadPlayBuffer(con=%#x, buf=%u): Requested start %s before base %s!",
							  playConHandle,
							  contextBuffer,
							  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
							  MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
				return(META_FAIL_OUT_OF_FILE_RANGE);
			}
			if ((status = readContextFile(playConHandle, 
										  pFileMasterDesc, 
										  pRead, 
										  fileOffset, 
										  dataLength, 
										  &actualLength)) != META_SUCCESS)
			{
				return(status);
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
			if (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK ||
				(XI64GR(&pBufferDesc->startOffset, &fileOffset)) ||
				(XI64GR(&temp64, &pBufferDesc->endOffset)))
			{
				META_PRINT_4  (META_MESSAGE_FATAL, "MetaReadPlayBuffer(con=%#x, buf=%u): Couldn't read only 0x%08x bytes at offset %s!",
							  playConHandle,
							  contextBuffer,
							  dataLength,
							  MetaUtlXi64ToHex(fileOffset, hex64Buffer));
				return(META_FAIL_DATA_NOT_IN_BUFFER);
			}
			XI64Sub(&temp64, &fileOffset, &pBufferDesc->startOffset);
			XI64GetLong(&temp64, &tmpHigh, &bufferOff);
			if (tmpHigh != 0)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "MetaReadPlayBuffer: Unexpected non-zero high value in 64 bit result: %s",
					MetaUtlXi64ToHex(temp64, hex64Buffer));
				return(META_FAILURE);
			}
			META_PRINT_4  (fullModuleDebug, "MetaRdPlayBuf: 0x%04x bytes, offset 0x%08x, from Record %s:%s.",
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
										  pFileMasterDesc, 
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


/*===========================================================================*/
META_STATUS MetaFlushRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer)
{
	META_STATUS				status;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;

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
		|| (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaFlushRecordBuffer(con=%#x, buf=%u): No buffer allocated!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	/* force flush for XMD file */
	if (contextBuffer == META_DESC_FILE)
	{
		/* verify that the startOffset for the buffer is 0 */
		if (XI64Equal0(&pBufferDesc->startOffset) != XTRUE)
		{
			/* if it's not zero - don't change the nextWriteStart, flush as always */
			META_PRINT_3  (META_MESSAGE_ERROR, "MetaFlushRecordBuffer(con=%#x, buf=%u): pBufferDesc->startOffset = %d!",
				masterConHandle,
				contextBuffer,
				pBufferDesc->startOffset);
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
	return(flushRecordBuffer(pFileMasterDesc));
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

	/*
	  Get a pointer to the File Descriptor, returning failure status on error.
	 */
	if ((status = getFileMasterDesc(masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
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
											   pFileMasterDesc->previousFile, 
											   &fileActiveModes)) != META_SUCCESS)
	{
		return(status);
	}

	if (   pFileMasterDesc->recResources & REC_RESOURCES_STATUS_FILE_OPENED
		&& fileActiveModes != META_FILE_MODE_NULL)
	{
		if ((status = MetaCloseWriteFile(masterConHandle, pFileMasterDesc->previousFile)) != META_SUCCESS)
		{
			return(status);
		}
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
					if ((status = MetaCloseReadFile(playConHandle, pFileMasterDesc->previousFile)) != META_SUCCESS)
					{
						return(status);
					}
				}
			}
			contextOff++;
			status = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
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
	META_STATUS				status;
	META_STATUS				tempStatus;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_MODES			fileActiveModes;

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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaCloseRecordBuffer(con=%#x, buf=%u): Not open for recording or playback!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	if (pFileMasterDesc->recResources == REC_RESOURCES_STATUS_OK)
	{
    /* 
	   Flush unsaved data to the file, if any.  Continue, even if error.
	 */
    status = flushRecordBuffer(pFileMasterDesc);
	}
	
	/*
	  Close the Current File and Previous File (if there is one) for Write
	 */
	META_PRINT_2  (moduleDebug, "MetaCloseRecordBuffer(c=%#x,b=%u): Closing Write file(s).",
				  masterConHandle,
				  contextBuffer);
	if (pFileMasterDesc->recResources & REC_RESOURCES_STATUS_FILE_OPENED)
	{
	if ((tempStatus = MetaCloseWriteFile(masterConHandle, pFileMasterDesc->currentFile)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/* 
	  In order to know whether there is a previous file, we get the previous file's active modes.
	 */
	fileActiveModes = META_FILE_MODE_NULL;
	if ((tempStatus = MetaGetFileMasterActiveModes(masterConHandle, 
										           pFileMasterDesc->previousFile, 
												   &fileActiveModes)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	else if(fileActiveModes != META_FILE_MODE_NULL)
	{
		if ((tempStatus = MetaCloseWriteFile(masterConHandle, pFileMasterDesc->previousFile)) != META_SUCCESS)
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
		META_PRINT_2  (moduleDebug, "MetaCloseRecordBuffer(c=%#x,b=%u): No file opened!",
					  masterConHandle,
				      contextBuffer);
	}

	/*
	  Release the buffer (if allocated).
	 */
	if (pFileMasterDesc->recResources & REC_RESOURCES_STATUS_BUFFER_ALLOCATED)
	{
	if ((tempStatus = MetaMemFree((void **)(&pBufferDesc->pBuffer))) != META_SUCCESS)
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
		META_PRINT_2  (moduleDebug, "MetaCloseRecordBuffer(c=%#x,b=%u): No buffer allocated!",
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
	META_STATUS				status;
	META_STATUS				tempStatus;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	FILE_MASTER_DESC	   *pFileMasterDesc;
	BUFFER_DESC			   *pBufferDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_MODES			fileActiveModes;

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
		/* 
		  It is printed as warn since MetaSrvGetDuration may be called
		  before the recording starts so there are no MDI files and thus
		  MetaOpenPlayBuffer may fail when openOldFiles is called so no buffers
		  were allocated
		*/
		META_PRINT_2  (META_MESSAGE_WARN, "MetaClosePlayBuffer(con=%#x, buf=%u): Not open for playback!",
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
	  In order to know whether there is a previous file, we get the previous file's active modes.
	 */
	fileActiveModes = META_FILE_MODE_NULL;
	if ((tempStatus = MetaGetFilePlayActiveModes(playConHandle, 
												 pFileMasterDesc->previousFile, 
												 &fileActiveModes)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	
	META_PRINT_2  (moduleDebug, "MetaClosePlayBuffer(c=%#x,b=%u): Closing Read file(s).",
				  playConHandle,
				  contextBuffer);

	if (pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_FILE_OPENED)
	{
	if ((tempStatus = MetaCloseReadFile(playConHandle, pFileMasterDesc->currentFile)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if(fileActiveModes != META_FILE_MODE_NULL)
	{
		if ((tempStatus = MetaCloseReadFile(playConHandle, pFileMasterDesc->previousFile)) != META_SUCCESS)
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaClosePlayBuffer(P.con=%#x, buf=%u): No file opened!",
					  playConHandle,
					  contextBuffer);
	}

	/*
	  Release the buffer (if any).  Continue, even if error.
	 */
	if (pFilePlayDesc->playResources & PLAY_RESOURCES_STATUS_BUFFER_ALLOCATED)
	{
		if ((tempStatus = MetaMemFree((void **)(&pBufferDesc->pBuffer))) != META_SUCCESS)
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaClosePlayBuffer(P.con=%#x, buf=%u): No buffer allocated!",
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
META_STATUS MetaBufDeleteBuffer(META_FILE_DIR        directoryHandle,
								unsigned int    contextBuffer)
{
	META_STATUS		status;
	META_STATUS     primStatus;
	META_STATUS		secStatus;
	unsigned int    primaryFileNum;
	unsigned int	secondaryFileNum;
	XBOOL           bNoPrimFile;
	XBOOL           bNoSecondFile;

	status = META_SUCCESS;
	bNoPrimFile		= XFALSE;
	bNoSecondFile	= XFALSE;

	META_PRINT_2 (moduleDebug, 
				  "calling MetaBufDeleteBuffer(dir=%d, buf=%u)",
				  directoryHandle, 
				  contextBuffer);

	primaryFileNum = META_BUFFER_FILE_NUM(contextBuffer, 1);
	
	primStatus = MetaDeleteFileByDir(directoryHandle,
								     primaryFileNum);

	if (primStatus == META_FAIL_FILE_NOT_FOUND)
	{
		bNoPrimFile = XTRUE;
	}
	else if(primStatus != META_SUCCESS)
	{
		META_PRINT_3 (META_MESSAGE_FATAL,
					  "Error in MetaBufDeleteBuffer(dir=%d, primary file=%d): "
					  "MetaDeleteFileByDir returned status=%d",
					  directoryHandle,
					  contextBuffer,
					  primStatus);

		status = primStatus;
	}

	secondaryFileNum = META_BUFFER_FILE_NUM(contextBuffer, 0);

	secStatus = MetaDeleteFileByDir(directoryHandle,
									secondaryFileNum);

	if (secStatus == META_FAIL_FILE_NOT_FOUND)
	{
		bNoSecondFile = XTRUE;
	}
	else if(secStatus != META_SUCCESS)
	{
		META_PRINT_3 (META_MESSAGE_FATAL,
					  "Error in MetaBufDeleteBuffer(dir=%d, secondary "
					  "file=%d): MetaDeleteFileByDir returned status=%d",
					  directoryHandle,
					  contextBuffer,
					  secStatus);

		status = secStatus;
	}

	if(   (bNoPrimFile == XTRUE)
	   && (bNoSecondFile == XTRUE)
	  )
	{
		META_PRINT_2 (
			moduleDebug,
			"metaBufDeleteBuffer(dir=%s, contextBuffer=%d): no files",
			directoryHandle,
			contextBuffer);
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaBufBackupFile   (META_CONTEXT           masterConHandle,
								 META_CONTEXT_FILE		srcContextBuffer,
								 META_CONTEXT_FILE      dstContextBuffer)
							
{
	META_STATUS					metaStatus;
	FILE_MASTER_DESC		   *pFileMasterDesc;
	BUFFER_DESC				   *pBufferDesc;
	META_FILE_OFF				writeOffset;
	META_FILE_OFF				srcFileLength;
	XLONG						tmpHigh;
	XULONG						fileLength;
	unsigned int				srcBufferFileNum;
	unsigned int				dstBufferFileNum;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif 
	XBOOL						bFileCreated;


	metaStatus = META_SUCCESS;
	bFileCreated	= XFALSE;

	srcBufferFileNum = META_BUFFER_FILE_NUM(srcContextBuffer,1);
	dstBufferFileNum = META_BUFFER_FILE_NUM(dstContextBuffer,1);

	/*
	  Get a pointer to the File Descriptor.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getFileMasterDesc(masterConHandle, srcContextBuffer, &pFileMasterDesc);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaGetFileLength (masterConHandle, srcBufferFileNum, XFALSE, &srcFileLength);
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64GetLong(&srcFileLength, &tmpHigh, &fileLength);

		/* don't try to copy an empty file */
		if ((XI64Equal0(&srcFileLength)) || (XI64Equal0(&(pFileMasterDesc->recordBuffer.endOffset))) ||
			(tmpHigh != 0))
		{
			metaStatus = META_FAILURE;
			META_PRINT_2  (moduleDebug,
				"MetaBufBackupFile: Cannot do backup - File Length=%s, Buffer end offset=%s!",
				  MetaUtlXi64ToHex(srcFileLength, hex64Buffer),
				  MetaUtlXi64ToHex(pFileMasterDesc->recordBuffer.endOffset, hex64Buffer2));
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/* delete the old dest file if it exists.  Ignore errors*/
		MetaDeleteFile(masterConHandle, dstBufferFileNum);

		if ((metaStatus = MetaCreateFileWrite(masterConHandle, dstBufferFileNum)) != META_SUCCESS)
		{
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
		else
		{
			bFileCreated = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		pBufferDesc	= &pFileMasterDesc->recordBuffer;
		XI64SetLong(&writeOffset, 0, 0);
		metaStatus = MetaWriteFile(masterConHandle, 
							       dstBufferFileNum,
	      						  pBufferDesc->pBuffer,
								  writeOffset,
								  fileLength,
								  0);
	}

	/* Attempt to close file in any case (if it was created) */
	if (bFileCreated == XTRUE)
	{
		if (MetaCloseWriteFile(masterConHandle, dstBufferFileNum) != META_SUCCESS)
		{
				/* pass up the first bad status */
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = META_FAIL_FILE_SYSTEM;
			}
		}
	}

	return (metaStatus);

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
static META_STATUS createOpenNewFile	(META_CONTEXT				masterConHandle,
										 META_CONTEXT_FILE			contextBuffer,
										 META_FILE_OFF				baseOffset,
										 FILE_MASTER_DESC		   *pFileMasterDesc)
{
	META_STATUS					metaStatus;

	/*
	  The files should not be open.
	 */
	if (pFileMasterDesc->masterConHandle != META_NULL_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "createOpenNewFile(con=%#x, buf=%u): Files already open!",
					  masterConHandle,
					  contextBuffer);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  The initial Current file will have the
		- Primary name if the base is 0; or
		- Secondary name if the base is not 0.
	  The previous file file have the other name.
	 */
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

	/*
	  Create the Current file and delete the Previous file, if it exists.
	 */
	if ((metaStatus = MetaCreateFileWrite(masterConHandle, pFileMasterDesc->currentFile)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	switch (metaStatus = MetaDeleteFile(masterConHandle, pFileMasterDesc->previousFile))
	{
		case META_SUCCESS:
		case META_FAIL_FILE_NOT_FOUND:
			break;
		default:
			return(metaStatus);
	}

	/*
	  Write the Current File's base, if it isn't 0.
	 */
	if (!XI64Equal0(&baseOffset))
	{
		if ((metaStatus = writeFileHeader(masterConHandle, pFileMasterDesc->currentFile, baseOffset)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	/*
	  Initialize the remaining fields in the Descriptor.
	 */
	pFileMasterDesc->baseOffset		= baseOffset;
	pFileMasterDesc->currentBase	= pFileMasterDesc->baseOffset;
	pFileMasterDesc->nextWriteStart	= pFileMasterDesc->baseOffset;

	return(META_SUCCESS);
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
	META_STATUS					metaStatus;
	unsigned int				primaryFileNum;
	unsigned int				secondaryFileNum;
	META_FILE_OFF				primaryEnd;
	META_FILE_OFF				secondaryEnd;
	META_FILE_OFF				primaryBase;
	META_FILE_OFF				secondaryBase;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO			masterConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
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
		switch (metaStatus = MetaGetFileLength(masterConHandle, primaryFileNum, XTRUE, &primaryEnd))
		{
		case META_SUCCESS:
			break;
		case META_FAIL_FILE_NOT_FOUND:
			META_PRINT_4  (moduleDebug, "openOldFiles(m.con=%#x, p.con=%#x, buf=%u, mod=%u): No primary file.",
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
		switch (metaStatus = MetaGetFileLength(masterConHandle, secondaryFileNum, XTRUE, &secondaryEnd))
		{
		case META_SUCCESS:
			break;
		case META_FAIL_FILE_NOT_FOUND:
			META_PRINT_4  (moduleDebug, "openOldFiles(m.con=%#x, p.con=%#x, buf=%u, mod=%u): No secondary file.",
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
			/* 
			  It is printed as warn since MetaSrvGetDuration may be called
			  before the recording starts so there are no MDI files
			*/
			META_PRINT_4  (META_MESSAGE_WARN, "openOldFiles(m.con=%#x, p.con=%#x, buf=%u, mod=%u): No file found!",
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
		META_PRINT_4  (moduleDebug, "openOldFiles(m.con=%#x, p.con=%#x, buf=%u, mod=%u): Already open in other mode.",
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
			if ((metaStatus = MetaOpenFileWrite(masterConHandle, primaryFileNum)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = MetaOpenFileRead(playConHandle, primaryFileNum)) != META_SUCCESS)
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
			if ((metaStatus = MetaOpenFileWrite(masterConHandle, secondaryFileNum)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
		else
		{
			if ((metaStatus = MetaOpenFileRead(playConHandle, secondaryFileNum)) != META_SUCCESS)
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
		if ((metaStatus = readFileHeader(playConHandle, secondaryFileNum, &secondaryBase)) != META_SUCCESS)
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
			if ((metaStatus = readFileHeader(playConHandle, primaryFileNum, &primaryBase)) != META_SUCCESS)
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
		META_PRINT_6  (META_MESSAGE_FATAL, "openOldFiles(m.con=%#x, p.con=%#x, buf=%u, mod=%u): Primary file %s:%s!",
					  masterConHandle,
					  playConHandle,
					  contextBuffer,
					  openMode,
					  MetaUtlXi64ToHex(primaryBase, hex64Buffer),
					  MetaUtlXi64ToHex(primaryEnd, hex64Buffer2));
		META_PRINT_2  (META_MESSAGE_FATAL, "                                    Secondary file %s:%s!",
					  MetaUtlXi64ToHex(secondaryBase, hex64Buffer),
					  MetaUtlXi64ToHex(secondaryEnd, hex64Buffer2));
		return(META_FAIL_INTERNAL);
	}

	return(META_SUCCESS);

}

/******************************************************************************
 *
 * truncateWriteFiles -- truncate a Record Buffers Files
 *
 * This function truncates a Record Buffer's existing File(s), which already
 * have been opened by openOldFiles above for writing.
 *	  -	If the append point is within the Current File, that file is truncated
 *		as required.
 *	  -	If the append point is within the Previous File, that file is truncated
 *		as required.  The Current File is recreated to start at the truncate
 *		point, and the file header is written.
 *
 * INPUTS
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *		truncateOffset			offset, within the file, at which to start writing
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
	META_STATUS					metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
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
		pFileMasterDesc->currentBase		= truncateOffset;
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
										  pFileMasterDesc->currentFile, 
										  truncateOffset)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	else
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "truncateWriteFiles(con=%#x): Truncate Offset %s < Base %s!",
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
	META_STATUS					metaStatus;
	unsigned int				newCurrentFile;
	META_FILE_OFF				newCurrentBase;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;

	META_PRINT_4  (moduleDebug, "createNewCurrentFile(con=%#x,oldCur=(%u,%s),nxtWr=%s)",
				  masterConHandle,
				  pFileMasterDesc->currentFile,
				  MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer),
				  MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer2));

	/*
	  Update the File Descriptor.
	 */
	newCurrentFile					= pFileMasterDesc->previousFile;
	pFileMasterDesc->baseOffset		= pFileMasterDesc->currentBase;
	pFileMasterDesc->previousFile	= pFileMasterDesc->currentFile;
	pFileMasterDesc->currentBase	= pFileMasterDesc->nextWriteStart;
	pFileMasterDesc->currentFile	= newCurrentFile;

	/*
	  Create the new file, overwriting any previous one.
	 */
	if ((metaStatus = MetaCreateFileWrite(masterConHandle, newCurrentFile)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If there's an existing play buffer, opening the files for read
	 */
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
				if ((metaStatus = MetaOpenFileRead(playConHandle, newCurrentFile)) != META_SUCCESS)
				{
					return(metaStatus);
				}
			}
		}
		contextOff++;
		metaStatus = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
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
	if ((metaStatus = writeFileHeader(masterConHandle, newCurrentFile, newCurrentBase)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}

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

	META_PRINT_5  (moduleDebug, "divideRecordFile(c=%#x->%u,f=%u,oldB=%s,off=%s)",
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

/******************************************************************************
 *
 * writeFileHeader -- writes a file header
 *
 * This function converts a Context File's base to MSB format and writes it
 * into the file header.
 *
 * INPUTS
 *		masterConHandle			Master Context Handle
 *		contextFile				Context File number
 *		baseOffset				Context File base
 *
 * OUTPUTS
 *		returns				META_SUCCESS if base successfully written,
 *							failure status if not
 *
 ******************************************************************************/
static META_STATUS writeFileHeader	(META_CONTEXT				masterConHandle,
									 unsigned int				contextFile,
									 META_FILE_OFF				baseOffset)
{
	META_STATUS					metaStatus;
	META_FILE_OFF				writeOffset;
	XUCHAR						baseMsb[sizeof(META_FILE_OFF)];
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	META_PRINT_3  (moduleDebug, "writeFileHeader(con=%#x, fil=%u): writing base = %s.",
				  masterConHandle,
				  contextFile,
				  MetaUtlXi64ToHex(baseOffset, hex64Buffer));

	/*
	  Convert the Context File base to MSB format, and write it to the start
	  of the Current File.
	 */
	MetaUtlIntToMsb(&baseOffset, baseMsb, sizeof(baseOffset));
	XI64SetLong(&writeOffset, 0, 0);
	if ((metaStatus = MetaWriteFile(masterConHandle, contextFile, (char *) baseMsb, writeOffset, sizeof(baseMsb), 0)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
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
 *		contextFile				Context File number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if base successfully written,
 *							failure status if not
 *		pBaseOffset				-> Context File base, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS readFileHeader	(META_CONTEXT				playConHandle,
									 unsigned int				contextFile,
									 META_FILE_OFF			   *pBaseOffset)
{
	META_STATUS					metaStatus;
	META_FILE_OFF				fileOffset;
	XUCHAR						baseMsb[sizeof(META_FILE_OFF)];
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	/*
	  First read the MSB data from the start of the file.
	 */
	XI64SetLong(&fileOffset, 0, 0);
	if ((metaStatus = MetaReadFile(playConHandle, contextFile, (char *) baseMsb, fileOffset, sizeof(baseMsb), NULL)) != META_SUCCESS)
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

	META_PRINT_3  (moduleDebug, "readFileHeader(con=%#x, fil=%u): Context File base = %s.",
				  playConHandle,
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
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	XLONG					tmpHigh;

	if (   (pFileMasterDesc->masterConHandle == META_NULL_HANDLE)
		|| (pFileMasterDesc->recResources != REC_RESOURCES_STATUS_OK))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "copyRecordPlayBuffer: record buffer not allocated");
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	if (   (pFilePlayDesc->playConHandle == META_NULL_HANDLE)
		|| (pFilePlayDesc->playResources != PLAY_RESOURCES_STATUS_OK))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "copyRecordPlayBuffer: play buffer not allocated");
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	XI64Sub(&temp64, &windowEnd, &actualReadEnd);
	XI64GetLong(&temp64, &tmpHigh, &BytesToCopy);
	if (tmpHigh != 0)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "copyRecordPlayBuffer: windowEnd = %s, actualReadEnd = %s!",
					  MetaUtlXi64ToHex(windowEnd, hex64Buffer),
					  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer2));
		return(META_FAILURE);
	}

	XI64Sub(&temp64, &actualReadEnd, &pRecBuf->startOffset);
	XI64GetLong(&temp64, &tmpHigh, &recBufferOff);
	if (tmpHigh != 0)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "copyRecordPlayBuffer: actualReadEnd = %s, startOffset = %s!",
					  MetaUtlXi64ToHex(actualReadEnd, hex64Buffer),
					  MetaUtlXi64ToHex(pRecBuf->startOffset, hex64Buffer2));

		return(META_FAILURE);
	}

  if (XI64GR(&windowEnd, &pRecBuf->endOffset))
  {
		return(META_FAIL_DATA_NOT_IN_BUFFER);
  }

	META_PRINT_2  (fullModuleDebug, "copyRecordPlayBuffer(windowEnd=%s, actualReadEnd=%s)",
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
											  pFileMasterDesc,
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
	META_STATUS				status;
	META_FILE_RW_LENGTH		lengthRemaining;
	META_BUFFER_OFF			bufferOff;
	META_FILE_RW_LENGTH		lengthInSegment;
	META_FILE_RW_LENGTH		lengthRead;
	XI64					lengthRead64;
	XI64					temp64;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	XLONG					tmpHigh;

	META_PRINT_3  (fullModuleDebug, "readFilePlay(con=%#x, startOff=%s, requestedEndOff=%s)",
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
		META_PRINT_3  (META_MESSAGE_FATAL, "readFilePlay(con=%#x): Invalid range %s:%s!",
					  pFilePlayDesc->playConHandle,
					  MetaUtlXi64ToHex(startOff, hex64Buffer),
					  MetaUtlXi64ToHex(requestedEndOff, hex64Buffer2));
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
										  pFileMasterDesc,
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
									  pFileMasterDesc, 
									  (pFilePlayDesc->playbackBuffer.pBuffer+bufferOff),
									  startOff, 
									  lengthInSegment, 
									  &lengthRead)) != META_SUCCESS)
		{
			return(status);
		}
		/*
		  Update the end of the read.  If it was only a partial read, we're done,
		  so return success.
		 */
		XI64SetLong(&lengthRead64, 0, lengthRead);
		XI64Add(pActualEndOff, pActualEndOff, &lengthRead64);
		if (lengthRead < lengthInSegment)
		{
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
	META_STATUS				status;
	BUFFER_DESC			   *pBufferDesc;
	XI64					shiftOffset64;
	XI64					bytesWritten64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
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
	if ((status = roundUpSegment(pFileMasterDesc, shiftOffset64, recordSegment, &shiftOffset64)) != META_SUCCESS)
	{
		return(status);
	}
	XI64Sub(&shiftOffset64, &shiftOffset64, &pBufferDesc->endOffset);

	/*
	  Now figure out how much data, up to a segment boundary, already has been
	  written to the file.
	 */
	if ((status = roundDownSegment(pFileMasterDesc, 
								   pFileMasterDesc->nextWriteStart, 
								   recordSegment, 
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
        META_PRINT_1  (moduleDebug, "freeRecordSpace(con=%#x): calling flushRecordBuffer",
                      pFileMasterDesc->masterConHandle);

		if (fnBufferFullNotify)
		{
			(*fnBufferFullNotify) (pFileMasterDesc->masterConHandle, pFileMasterDesc->currentFile);
		}
		if ((status = flushRecordBuffer(pFileMasterDesc)) != META_SUCCESS)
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
		META_PRINT_3  (META_MESSAGE_FATAL, "freeRecordSpace(con=%#x, fil=%u): Invalid shift offset %s",
					  pFileMasterDesc->masterConHandle,
					  pFileMasterDesc->currentFile,
					  MetaUtlXi64ToHex(shiftOffset64, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}
	
	memmove(pBufferDesc->pBuffer, (pBufferDesc->pBuffer + dataLength), (unsigned int)(pBufferDesc->totalWidth - dataLength));
	XI64Add(&pBufferDesc->startOffset, &pBufferDesc->startOffset, &shiftOffset64);
	
	META_PRINT_5  (fullModuleDebug, "freeRecordSpace(con=%#x, fil=%u): shifted 0x%04x bytes by 0x%04x, buffer start %s.",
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
 *
 ******************************************************************************/
static META_STATUS flushRecordBuffer	(FILE_MASTER_DESC		   *pFileMasterDesc)
{
	META_STATUS				status;
	BUFFER_DESC			   *pBufferDesc;
	META_FILE_RW_LENGTH		writeLength;
	META_FILE_OFF			fileOffset;
	META_BUFFER_OFF			bufferOffset;
	XI64					temp64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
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
	if ((status = roundDownSegment(pFileMasterDesc, 
								   pFileMasterDesc->nextWriteStart, 
								   recordSegment, 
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
		META_PRINT_3  (META_MESSAGE_FATAL, "flushRecordBuffer(con=%#x, fil=%u): Invalid buffer offset: %s",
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
		META_PRINT_3  (META_MESSAGE_FATAL, "flushRecordBuffer(con=%#x, fil=%u): Invalid write length: %s",
					  pFileMasterDesc->masterConHandle,
					  pFileMasterDesc->currentFile,
					  MetaUtlXi64ToHex(temp64, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}

	/*
	  Write to the file, and update the amount written.
	 */
	if ((status = writeBufferFile(pFileMasterDesc->masterConHandle, 
								  pFileMasterDesc->currentFile, 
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

	return(META_SUCCESS);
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
									 unsigned int				contextFile,
									 const void				   *pData,
									 META_BUFFER_OFF			dataLength,
									 META_FILE_OFF				fileStart,
									 META_FILE_OFF				fileOffset,
									 META_FILE_OFF				maxOffset,
									 META_BUFFER_OFF		   *pLengthWritten)
{
	XI64					temp64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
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
				META_PRINT_3  (META_MESSAGE_FATAL, "writeBufferFile(con=%#x, fil=%u): Invalid max length: %s",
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

	/*
	  Finally, write the data to the file and return.
	 */
	return(MetaWriteFile(masterConHandle, contextFile, pData, fileOffset, dataLength, 0));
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
static META_STATUS readContextFile	(META_CONTEXT				playConHandle,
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
			*pActualLength = 0;
			return(META_SUCCESS);
		}
		/*
		  If the data ends past nextWriteStart, read only up to it.
		 */
		XI64Sub(&maxLength64, &pFileMasterDesc->nextWriteStart, &fileOffset);
		XI64GetLong(&maxLength64, &maxLengthHigh, &maxLengthLow);
		if ((maxLengthHigh == 0) && (maxLengthLow < requestedLength))
		{
			requestedLength = maxLengthLow;
		}
	}

	/*
	  Convert fileOffset to an offset from the start of its file (Current or
	  Previous), and get the file number.
	 */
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
	if ((metaStatus = MetaReadFile(playConHandle, 
								   contextFile, 
								   pData, 
								   fileOffset, 
								   requestedLength, 
								   pActualLength)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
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
static META_STATUS updatePlayBuffer	(FILE_PLAY_DESC			   *pFilePlayDesc,
									 FILE_MASTER_DESC		   *pFileMasterDesc,
									 const void				   *pData,
									 META_BUFFER_OFF			dataLength,
									 META_FILE_OFF				fileOffset)
{
	META_STATUS				metaStatus;
	BUFFER_DESC			   *pBufferDesc;
	const char			   *pSource;
	META_BUFFER_OFF			bufferOff;
	META_BUFFER_OFF			lengthToEnd;
	XI64					temp64;
	XI64					buffTotalWid64;
	XI64					lengthToEnd64;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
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
		META_PRINT_1  (META_MESSAGE_FATAL, "updatePlayBuffer(con=%#x): No buffer allocated!",
					  pFilePlayDesc->playConHandle);
		return(META_FAIL_BUFFER_NOT_ALLOC);
	}

	pBufferDesc = &pFilePlayDesc->playbackBuffer;

	/*
	  If the data starts after the end of the buffer, there's nothing to copy.
	 */
	if (XI64GR(&fileOffset, &pBufferDesc->endOffset))
	{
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
		META_PRINT_1  (META_MESSAGE_ERROR, "updatePlayBuffer: Unexpected non-zero high value in 64 bit result: %s",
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
											  pFileMasterDesc,
											  fileOffset, 
											  &bufferOff, 
											  &lengthToEnd)) != META_SUCCESS)
		{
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
 *		pFileMasterDesc			-> Context Buffer's File Master Descriptor
 *								associated with the Play Context.
 *		fileOffset				the offset within the buffer's files
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pBufferOffset			the offset of the end of the segment
 *		pLengthToEnd			number of bytes to end of segment
 *
 ******************************************************************************/
static META_STATUS playBufferOffsetLen	(FILE_PLAY_DESC			   *pFilePlayDesc,
										 FILE_MASTER_DESC		   *pFileMasterDesc,
										 META_FILE_OFF				fileOffset,
										 META_BUFFER_OFF		   *pBufferOffset,
										 META_BUFFER_OFF		   *pLengthToEnd)
{
	META_STATUS					metaStatus;
	META_FILE_OFF				segmentStart;
	META_FILE_OFF				segmentEnd;
	META_FILE_OFF				segmentOffset;
	XI64						totalWidth64;
	XI64						temp64;
	XLONG						tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	/*
	  Find the start and end of fileOffset's segment, and compute its offset
	  within that segment.
	 */
	if ((metaStatus = roundDownSegment(pFileMasterDesc, 
									   fileOffset, 
									   pFilePlayDesc->playSegmentWidth, 
									   &segmentStart)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	XI64SetLong(&segmentEnd, 0, 1);
	XI64Add(&segmentEnd, &segmentEnd, &segmentStart);
	if ((metaStatus = roundUpSegment(pFileMasterDesc, 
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
		META_PRINT_2  (META_MESSAGE_FATAL, "playBufferOffsetLen(fileOffset=%s): Invalid buffer offset: %s!",
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  MetaUtlXi64ToHex(segmentOffset, hex64Buffer2));
		return(META_FAIL_INTERNAL);
	}

	/*
	  Compute the length to the end of the segment.
	 */
	XI64Sub(&segmentOffset, &segmentEnd, &fileOffset);
	XI64GetLong(&segmentOffset, &tmpHigh, pLengthToEnd);
	if (tmpHigh != 0)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "playBufferOffsetLen(fileOffset=%s): Invalid length to end: %s!",
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  MetaUtlXi64ToHex(segmentOffset, hex64Buffer2));
		return(META_FAIL_INTERNAL);
	}

	META_PRINT_3  (fullModuleDebug, "playBufferOffsetLen(fileOffset=%s): bufferOffset=0x%08x, lengthToEnd=0x%08x.",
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
 *		pFileMasterDesc			the Buffer Master descriptor
 *		fileOffset				the offset within the buffer's files
 *		segmentLength			number of bytes in a segment
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pRoundedOffset			the offset of the end of the segment
 *
 ******************************************************************************/
static META_STATUS roundUpSegment	(FILE_MASTER_DESC		   *pFileMasterDesc,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset)
{
	META_STATUS					metaStatus;
	META_FILE_OFF				roundDownOffset;

	/*
	  Round fileOffset up to a full segment boundary, but no farther than the
	  end of the file.
	 */
	XI64SetLong(&roundDownOffset, 0, (segmentLength - 1));
	XI64Add(&roundDownOffset, &roundDownOffset, &fileOffset);
	if (!XI64GE(&fileOffset, &pFileMasterDesc->currentBase) &&
		XI64GE(&roundDownOffset, &pFileMasterDesc->currentBase))
	{
		XI64SetLong(&roundDownOffset, 0, 1);
		XI64Sub(&roundDownOffset, &pFileMasterDesc->currentBase, &roundDownOffset);
	}
	if ((metaStatus = roundDownSegment(pFileMasterDesc, roundDownOffset, segmentLength, pRoundedOffset)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If we rounded down from the end of the file to less than fileOffset, the
	  end of the file is the correct end of the segment.
	 */
	if (!XI64GE(pRoundedOffset, &fileOffset))
	{
		*pRoundedOffset = pFileMasterDesc->currentBase;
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
 *		pFileMasterDesc			the Buffer Master descriptor
 *		fileOffset				the offset within the buffer's files
 *		segmentLength			number of bytes in a segment
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors, else Failure status
 *		pRoundedOffset			the offset of the start of the segment
 *
 ******************************************************************************/
static META_STATUS roundDownSegment	(FILE_MASTER_DESC		   *pFileMasterDesc,
									 META_FILE_OFF				fileOffset,
									 META_BUFFER_OFF			segmentLength,
									 META_FILE_OFF			   *pRoundedOffset)
{
	META_FILE_OFF				fileStart;
	XI64						segmentLength64;

	/*
	  Convert fileOffset to an offset from the start of its file (Current or
	  Previous), adjusting for the file header if the start isn't at 0.
	 */
	if (XI64GE(&fileOffset, &pFileMasterDesc->currentBase))
	{
		fileStart = pFileMasterDesc->currentBase;
	}
	else
	{
		fileStart = pFileMasterDesc->baseOffset;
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
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_buf getFileMasterDesc(con=%#x, buf=%u): Invalid buffer type!",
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
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_buf getFilePlayDesc(con=%#x, buf=%u): Invalid buffer type!",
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
 *		contextBuffer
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
	META_STATUS					status;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	FILE_PLAY_DESC			   *pFilePlayDesc;
	unsigned int				contextFile;
	META_FILE_OFF				fileStart;
	BUFFER_DESC				   *pBufferDesc;
	META_FILE_OFF				tempOffset;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	META_PRINT_1  (moduleDebug, "updatePlayBuffersBeforeTruncate, (truncateOffset=%s)",
		  MetaUtlXi64ToHex(truncateOffset, hex64Buffer));
											 
	status = META_SUCCESS;
	contextFile = 0; /* initialized to prevent false compiler warning*/
											 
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
		META_PRINT_3  (
			META_MESSAGE_ERROR, 
			"updatePlayBuffersBeforeTruncate(con=%#x): Truncate Offset %s < Base %s!",
		    masterConHandle,
		    MetaUtlXi64ToHex(truncateOffset, hex64Buffer),
		    MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2));
		status = META_FAIL_OUT_OF_FILE_RANGE;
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

		if (	(status == META_SUCCESS)
			&&	(pFilePlayDesc->playConHandle != META_NULL_HANDLE)
			&&	(pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK)	)
		{	
			/*
			  Make sure that the Play Buffer doesn't start or end past 
			  the trunacate point.
			 */
			status = MetaSeekFile(playConHandle, contextFile, truncateOffset);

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
				/*
				  The Truncate Point was within the Previous File. A seek
				  was performed and now points to the Previous File. 
				  Now need to update the current file.
				 */
				XI64SetLong(&tempOffset, 0, 0);

				status = MetaSeekFile(
									playConHandle, 
									pFileMasterDesc->currentFile, 
									tempOffset);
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
	META_STATUS				status;
	FILE_MASTER_DESC	   *pFileMasterDesc;
#ifndef META_NON_DEBUG
	BUFFER_DESC			   *pBufferDesc;
	char				   *bufferName;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO		masterConInfo;
	META_FILE_MODES			fileActiveModes;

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
											   pFileMasterDesc->previousFile, 
											   &fileActiveModes)) != META_SUCCESS)
	{
		return(status);
	}
#ifndef META_NON_DEBUG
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
#endif

	META_PRINT_7  (moduleDebug, "M.Con %#x, Minimal P.Con %#x, %s Buffer: Curr (%u) %s, Prev (%u) %s",
				  masterConHandle,
				  masterConInfo.playConHandle,
				  bufferName,
				  pFileMasterDesc->currentFile,
				  MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer),
				  pFileMasterDesc->previousFile,
				  ((fileActiveModes == META_FILE_MODE_NULL) ? "<none>" : MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2)));

	META_PRINT_1  (moduleDebug, "                 nextWr %s",
				  MetaUtlXi64ToHex(pFileMasterDesc->nextWriteStart, hex64Buffer));
	/*
	  Get pointer to the Record Buffer Descriptor, and report its status.
	 */
#ifndef META_NON_DEBUG
	pBufferDesc = &pFileMasterDesc->recordBuffer;
#endif
	if (pFileMasterDesc->recResources == REC_RESOURCES_STATUS_OK)
	{
		META_PRINT_3  (moduleDebug, "      Record Buffer width 0x%08x, range %s:%s",
					  pBufferDesc->totalWidth,
					  MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer2));
	}
	else
	{
		META_PRINT_0  (moduleDebug, "    no Record Buffer");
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
	META_STATUS				status;
	FILE_PLAY_DESC		   *pFilePlayDesc;
	FILE_MASTER_DESC	   *pFileMasterDesc;
#ifndef META_NON_DEBUG
	BUFFER_DESC			   *pBufferDesc;
	char				   *bufferName;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
#endif
	PLAY_CONTEXT_INFO		playConInfo;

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

	if ((status = getFileMasterDesc(playConInfo.masterConHandle, contextBuffer, &pFileMasterDesc)) != META_SUCCESS)
	{
		return(status);
	}
#ifndef META_NON_DEBUG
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
#endif
	META_PRINT_4  (moduleDebug, "M.Con %#x, P.Con %#x, %s Buffer: plSeg 0x%08x",
				  playConInfo.masterConHandle,
				  playConHandle,
				  bufferName,
				  pFilePlayDesc->playSegmentWidth);

	/*
	  Get pointer to the Playback Buffer Descriptor, and report its status.
	 */
#ifndef META_NON_DEBUG
	pBufferDesc = &pFilePlayDesc->playbackBuffer;
#endif
	if (   pFilePlayDesc->playConHandle != META_NULL_HANDLE
		&& pFilePlayDesc->playResources == PLAY_RESOURCES_STATUS_OK)
	{
		META_PRINT_7   (moduleDebug, " Curr (%u) %s, Prev (%u) %s    Playback Buffer width 0x%08x, range %s:%s",
						pFileMasterDesc->currentFile,
						MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer),
						pFileMasterDesc->previousFile,
						((XI64Equal(&pFileMasterDesc->currentBase, &pFileMasterDesc->baseOffset)) ? "<none>" : MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2)),
						pBufferDesc->totalWidth,
						MetaUtlXi64ToHex(pBufferDesc->startOffset, hex64Buffer3),
						MetaUtlXi64ToHex(pBufferDesc->endOffset, hex64Buffer4));
	}
	else
	{
		META_PRINT_4  (moduleDebug, "Curr (%u) %s, Prev (%u) %s      no Playback Buffer",
					  pFileMasterDesc->currentFile,
					  MetaUtlXi64ToHex(pFileMasterDesc->currentBase, hex64Buffer),
					  pFileMasterDesc->previousFile,
					  ((XI64Equal(&pFileMasterDesc->currentBase, &pFileMasterDesc->baseOffset)) ? "<none>" : MetaUtlXi64ToHex(pFileMasterDesc->baseOffset, hex64Buffer2)));
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaBufRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS				status;
	META_STATUS				tmpStatus;
	
/*
 NOTE: contextBuffer is of type unsigned int and not META_CONTEXT_FILE, because
 META_CONTEXT_FILE is an enum and some compilers warn about arithmetic operations 
 that (implicitly) include assignments (e.g., ++) that are done on enum type.
 */
	unsigned int			contextBuffer;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fullStat);

	META_PRINT_1  (moduleDebug, "%s", helloString);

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

/*===========================================================================*/
META_STATUS MetaBufPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_STATUS				status;

/*
 NOTE: contextBuffer is of type unsigned int and not META_CONTEXT_FILE, because
 META_CONTEXT_FILE is an enum and some compilers warn about arithmetic operations 
 that (implicitly) include assignments (e.g., ++) that are done on enum type.
 */
	unsigned int			contextBuffer;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fullStat);

	META_PRINT_1  (moduleDebug, "%s", helloString);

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
