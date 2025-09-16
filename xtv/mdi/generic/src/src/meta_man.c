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

/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS initContextRecord	(META_FILE_DIR			directoryHandle,
										 META_ACTION_TYPE		actionType,
										 META_CONTEXT		   *pMasterConHandle);

static META_STATUS getContextAppendPlay	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT_MODES		contextMode,
										 META_ACTION_TYPE		actionType,
										 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
										 META_CONTEXT		   *pMasterConHandle,
										 META_CONTEXT		   *pPlayConHandle,
										 META_PLAYBACK_TYPE		playType);

static META_STATUS flushRecord	(META_CONTEXT			masterConHandle,
								 unsigned int		contextFile);

static META_STATUS getMasterContextModes	(META_CONTEXT			masterConHandle,
											 META_CONTEXT_MODES	    *pContextModes);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

/*
  Define the offsets of the data written to the Descriptors File, and the width
  of its Record Buffer.
 */
static META_FILE_OFF			RecVarDescOffset;
static META_FILE_OFF			RecIndexDescOffset;
static META_FILE_OFF			RecVarFlushOffset;
static META_BUFFER_OFF			DescBufferWidth;


/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaManInit	(const STB_RECORD_PARAMS	   *pStbRecordParams,
						 const STB_PLAY_PARAMS		   *pStbPlayParams)
{
	META_STATUS				status;
	unsigned int			varDescLength;
	unsigned int			varFlushMax;
	unsigned int			indexDescLength;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(pStbPlayParams);

	META_PRINT_1  (moduleDebug, "%s", helloString);

#ifndef META_BUILD_HN_CLIENT
	if ((status = MetaFilesInit()) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaBuffersInit(flushRecord)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Initialize the Variables and Index modules, saving information about data
	  they write to the Descriptors File.
		- The Index Descriptor follows the Variables Descriptor.
		- The Variables Flush data follows the Index Descriptor.
		- The Descriptors Buffer should be large enough to hold all of this.
	 */
	if ((status = MetaVarInit(
				 (META_GROUP) pStbRecordParams->maxGroups,
			  (META_VARIABLE) pStbRecordParams->maxVars,
							  pStbRecordParams->nameBlockLen,
							  &varDescLength,
							  &varFlushMax)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaIndexInit(&indexDescLength)) != META_SUCCESS)
	{
		return(status);
	}
#endif

	XI64SetLong(&RecVarDescOffset, 0, 0);
	XI64SetLong(&RecIndexDescOffset, 0, varDescLength);
	XI64SetLong(&RecVarFlushOffset, 0, (XULONG)varDescLength + (XULONG)indexDescLength);
	DescBufferWidth = (XULONG)varDescLength + (XULONG)indexDescLength + (XULONG)varFlushMax;

	return(META_SUCCESS);
}



#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaManStartRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_ACTION_TYPE				actionType,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_STATUS				status;
	META_STATUS				tempStatus;
	META_CONTEXT			masterConHandle;
	META_FILE_OFF			baseOffset;
	XBOOL					bAcquiredSem;
	XBOOL					bStopRecord;

	bAcquiredSem = XFALSE;
	bStopRecord = XFALSE;
	tempStatus = META_SUCCESS;

	/*
	  Initialize the Context for Record, returning to the caller on error.
	 */
	status = initContextRecord(directoryHandle, actionType, &masterConHandle);

	if (	(status == META_SUCCESS)
		&&	(META_ARE_FILES_USED_IN_REC(actionType))
		)
	{
		/* Set record state - ignore any errors */
   		status = MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_STARTING);
		
		if (status != META_SUCCESS)
		{
			bStopRecord = XTRUE;
		}


		/*
		  Acquire the semaphore, returning failure on error.
		 */
		if (status == META_SUCCESS)
		{
		   status = MetaUtlAcquireContextSem(masterConHandle);
		}

		if (status == META_SUCCESS)
		{
			/*Set the content encryption type*/
			status = MetaUtlSetContentEncryptionType(masterConHandle,contentEncryptionType);
		}

		/*
		  Create a new Descriptors Record Buffer.
		 */
		if (status == META_SUCCESS)
		{
			bAcquiredSem = XTRUE;
			XI64SetLong(&baseOffset, 0, 0);
			status = MetaCreateRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, XFALSE, baseOffset);
			if (status != META_SUCCESS)
			{
				bStopRecord = XTRUE;
			}
		}

		if (bAcquiredSem == XTRUE)
		{
			tempStatus = MetaUtlReleaseContextSem(masterConHandle);
			if (status == META_SUCCESS)
			{
				status = tempStatus;
			}
		}

		/*
		  Start recording the Variables and Index information, specifying their
		  offsets within the Descriptors File.
		 */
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
			if (status != META_SUCCESS)
			{
				bStopRecord = XTRUE;
			}
		}

		if (status == META_SUCCESS)
		{
			status = MetaIndexOpenRecord(masterConHandle,
										 RecIndexDescOffset,
										 pStbRecordParams->indexWinWid);
			if (status != META_SUCCESS)
			{
				bStopRecord = XTRUE;
			}
		}
	}
	
	if (status == META_SUCCESS)
	{
		/* Set record state - ignore any errors */
    	 MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_STARTED);
		*pMasterConHandle = masterConHandle;
	}

	/* 
		error handling
	*/
	if (bStopRecord == XTRUE)
	{
		/* Ignore any errors - tempStatus used only for MISRA */
		tempStatus = MetaManStopRecord(masterConHandle);
	}

	return (status);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaManAppendRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_PACKET_NUM				initialPacketNum,
							 	 META_ACTION_TYPE				actionType,
							 	 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_STATUS				status;
	META_STATUS				tempStatus;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_OFF			descFileEnd;
	META_FILE_OFF			indexDescOffset;
	META_BUFFER_OFF			dataLen;
	XI64					zero64;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
	XLONG					tmpHigh;
	XBOOL					bAcquiredSem;
	XBOOL					bStopRecord;
	XBOOL					bClosePlayBuffer;



	bAcquiredSem		= XFALSE;
	bStopRecord			= XFALSE;
	bClosePlayBuffer	= XFALSE;
	tempStatus			= META_SUCCESS;

	/*
	  Set up the Context for Append, returning to the caller on error.
	 */
	status = getContextAppendPlay(directoryHandle,
									 META_RECORD_MODE, 
									 actionType,
									 contentEncryptionType,
									&masterConHandle,
									&playConHandle,
									 META_PLAYBACK_STANDALONE);

	if (status == META_SUCCESS)
	{
		/* Set record state - ignore any errors */
    	status = MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_STARTING);

		if (status != META_SUCCESS)
		{
			bStopRecord = XTRUE;
		}
	}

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
		bAcquiredSem = XTRUE;
	    status = MetaOpenRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, XFALSE, NULL, NULL);
		if (status != META_SUCCESS)
		{
			bStopRecord = XTRUE;
		}
	}
	
	if (status == META_SUCCESS)
	{
		/*
			Open a Play Buffer, of minimal size, to allow entries to be read efficiently.
			bufferWidth set to 1536 (3*512), as a megic number.
			1536 was the buffer size of minimal playback before supporting 4K disk.  
		 */
	    status = MetaOpenPlayBuffer(playConHandle, META_DESC_FILE, 1536, XTRUE, NULL, &descFileEnd);
		if (status != META_SUCCESS)
		{
			bStopRecord			= XTRUE;
			bClosePlayBuffer	= XTRUE;
		}
	}

	if (status == META_SUCCESS)
	{
		XI64GetLong(&descFileEnd, &tmpHigh, &dataLen);
		if (tmpHigh != 0)
		{
			META_PRINT_2  (
				META_MESSAGE_ERROR, 
				"MetaManAppendRecord(directoryHandle=%s): Invalid end DESC file offset %s!",
			    (char *) directoryHandle,
			    MetaUtlXi64ToHex(descFileEnd, hex64Buffer));
			status = META_FAIL_INTERNAL;
			bStopRecord			= XTRUE;
			bClosePlayBuffer	= XTRUE;
		}
	}
	
	if (status == META_SUCCESS)
	{
		XI64SetLong(&zero64, 0, 0);

        /* Make sure descriptor is in memory and set its start offset to beginning of file to avoid error */
		status = MetaReadDescIntoMemory(masterConHandle, META_DESC_FILE, zero64, dataLen);
		if (status != META_SUCCESS)
		{
			bStopRecord			= XTRUE;
			bClosePlayBuffer	= XTRUE;
		}
	}
    
	/*
	  Release the semaphore, returning failed status (if any).
	 */
	if (bAcquiredSem == XTRUE)
	{
	   tempStatus = MetaUtlReleaseContextSem(masterConHandle);
	   if (status == META_SUCCESS)
	   {
	      status = tempStatus;
	   }
	}

	/*
	  Resume recording the Variables and Index information, specifying their
	  offsets within the Descriptors (and possibly Index) File.
	 */
	if (status == META_SUCCESS)
	{
		bAcquiredSem = XFALSE;
		status = MetaVarOpenAppend(masterConHandle,
								   RecVarDescOffset,
								   descFileEnd,
			     (META_ASSIGNMENT) pStbRecordParams->assignBufWid,
				 (META_ASSIGNMENT) pStbRecordParams->assignWinWid,
				 				   pStbRecordParams->valueWinWid,
								   initialPacketNum,
								   &indexDescOffset);
		if (status != META_SUCCESS) // catch errors from MetaVarOpenAppend and from MetaIndexOpenAppend
		{
			bClosePlayBuffer = XTRUE;
			bStopRecord = XTRUE;
		}
	}

	if (status == META_SUCCESS)
	{
		status = MetaIndexOpenAppend(masterConHandle,
									 indexDescOffset,
									 descFileEnd,
									 pStbRecordParams->indexWinWid,
									 initialPacketNum);
		if (status != META_SUCCESS)
		{
			bClosePlayBuffer = XTRUE;
			bStopRecord = XTRUE;
		}
	}


	if (status == META_SUCCESS)
	{
		/*
		  Acquire the semaphore, returning failure on error.
		*/
		status = MetaUtlAcquireContextSem(masterConHandle);

		if (status == META_SUCCESS)
		{
			bAcquiredSem = XTRUE;
		}

	    /*
		  Close the Descriptors Buffer, since we don't use it during append.
		*/
        tempStatus = MetaClosePlayBuffer(playConHandle, META_DESC_FILE);

    	if (status == META_SUCCESS)
		{
			status = tempStatus;
		}
		else
		{
			bStopRecord = XTRUE;
		}

		/*
	      Release the semaphore, returning failed status (if any).
	    */
		if (bAcquiredSem == XTRUE)
		{
			tempStatus = MetaUtlReleaseContextSem(masterConHandle);
			if (status == META_SUCCESS)
			{
				status = tempStatus;
			}
		}

		if (status == META_SUCCESS)
		{
			/* Set record state - ignore any errors */
	    	MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_STARTED);
			*pMasterConHandle = masterConHandle;
		}
	}

	/* 
		error handling
	*/
	if (bClosePlayBuffer == XTRUE)
	{
		/* Ignore any errors - tempStatus used only for MISRA */
		tempStatus = MetaUtlAcquireContextSem(masterConHandle);
		tempStatus = MetaClosePlayBuffer(playConHandle, META_DESC_FILE);
		tempStatus = MetaUtlReleaseContextSem(masterConHandle);
	}

	if (bStopRecord == XTRUE)
	{
		/* Ignore any errors - tempStatus used only for MISRA */
		tempStatus = MetaManStopRecord(masterConHandle);
	}
	
	return(status);
}
#endif

/*===========================================================================*/
META_STATUS MetaManStartPlay	(META_FILE_DIR					src_url,
								 const char					   *dest_url,
								 const STB_PLAY_PARAMS		   *pStbPlayParams,
								 const XBOOL					bConvertOnly,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT				   *pPlayConHandle)
{
	META_STATUS				status;
	STB_PLAY_PARAMS			minStbPlayParams = {0, 0, 0};
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_OFF			descFileEnd;
	META_FILE_OFF			indexDescOffset;
	META_PLAYBACK_TYPE		playType;

#ifdef HR20
	XBOOL				validSrcPath;
	META_URL			srcPath;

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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaManStartPlay: play is server type but alreayd labeled as type=%d",
						  playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_SERVER;
	}

	if (MetaUtlGetAddrAct((char *)src_url, NULL, NULL) == META_SUCCESS)
	{
		if (playType != META_PLAYBACK_INVALID)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaManStartPlay: play is client type but alreayd labeled as type=%d",
						  playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_CLIENT;
	}

	if ((validSrcPath == XTRUE) && (MetaUtlGetDisplay(dest_url) == META_SUCCESS))
	{
		if (playType != META_PLAYBACK_INVALID)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaManStartPlay: play is standalone type but already labeled as type=%d",
						  playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_STANDALONE;
	}

	META_PRINT_1  (META_MESSAGE_DEBUG, "MetaManStartPlay: playType=%d", playType);

	if (playType == META_PLAYBACK_INVALID)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaManStartPlay: no play type detected src_url=%s dest_url=%s",
					(char *) src_url,
					dest_url);
		return(META_FAIL_NO_PLAY_TYPE);
	}

	/*
	  Set up the Context for Play, returning to the caller on error.
	 */
	if ((status = getContextAppendPlay((META_FILE_DIR) &srcPath,
									 META_PLAY_MODE,
									 META_ACTION_TYPE_PLAYBACK,
									 contentEncryptionType,
									&masterConHandle,
									&playConHandle,
									 playType)) != META_SUCCESS)
	{
		return(status);
	}
#else	
	playType = META_PLAYBACK_STANDALONE;
	/*
	  Set up the Context for Play, returning to the caller on error.
	 */
	if ((status = getContextAppendPlay(src_url,
									 META_PLAY_MODE,
									 META_ACTION_TYPE_PLAYBACK,
									 contentEncryptionType,
									&masterConHandle,
									&playConHandle,
									 playType)) != META_SUCCESS)
	{
		return(status);
	}

#endif

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(dest_url);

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
		bufferWidth set to 1536 (3*512), as a megic number.
		1536 was the buffer size of minimal playback before supporting 4K disk.  
	 */
	status = MetaOpenPlayBuffer(playConHandle, META_DESC_FILE, 1536, XTRUE, NULL, &descFileEnd);
	if (status != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopPlay(playConHandle);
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
	  Start playing the Variables and Index information, specifying their
	  offsets within the Descriptors (and possibly Index) File.
	 */
	if ((status = MetaVarOpenPlay(playConHandle,
								  RecVarDescOffset,
								  descFileEnd,
				(META_ASSIGNMENT) pStbPlayParams->assignWinWid,
								  pStbPlayParams->valueWinWid,
								  bConvertOnly,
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
	if ((status = MetaCreateRecordBuffer(dstMasterConHandle, META_DESC_FILE, DescBufferWidth, XFALSE, baseOffset)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(dstMasterConHandle);
		MetaManStopRecord(dstMasterConHandle);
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
		MetaManStopRecord(dstMasterConHandle);
		return(status);
	}
	if ((status = MetaIndexDivideRecord(srcMasterConHandle, 
										dstMasterConHandle, 
										RecIndexDescOffset, 
										sourcePacket)) != META_SUCCESS)
	{
		MetaManStopRecord(dstMasterConHandle);
		return(status);
	}

	*pDstMasterConHandle = dstMasterConHandle;
	return(META_SUCCESS);
}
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
	if ((status = getContextAppendPlay(
								directoryHandle, 
								META_RECORD_MODE, 
								META_ACTION_TYPE_RECORD,
								META_CONTENT_ENCRYPTION_TYPE_INVALID,
								&masterConHandle, 
								&playConHandle, 
								META_PLAYBACK_STANDALONE)) != META_SUCCESS)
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
	if ((status = MetaOpenRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, XFALSE, NULL, NULL)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopConversion(masterConHandle, status);
		return(status);
	}
	
	/*
		Open a Play Buffer, of minimal size.
		bufferWidth set to 1536 (3*512), as a megic number.
		1536 was the buffer size of minimal playback before supporting 4K disk.  
	 */
	status = MetaOpenPlayBuffer(playConHandle, META_DESC_FILE, 1536, XTRUE, NULL, &descFileEnd);
	if (() != META_SUCCESS)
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
META_STATUS MetaManFlushRecord	(META_CONTEXT		masterConHandle)
{
	META_STATUS				status;
	META_STATUS				tempStatus;
	MASTER_CONTEXT_INFO     masterConInfo;


	META_PRINT_1  (moduleDebug, "Calling MetaManFlushRecord for context handle %u", 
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

	/* Only flush if recording not in process of starting or closing */
	if (masterConInfo.recordState == META_RECORD_STATE_STARTED)
	{
		/*
	  Flush the Recording's Data.  Keep going if an error occurs.
	 */
	status = flushRecord(masterConHandle, META_NUM_CONTEXT_FILES);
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
		META_PRINT_2  (
			META_MESSAGE_ERROR, 
			"MetaManFlushRecord returning status = %d for context handle %#x", 
			status, 
			masterConHandle);
	}

	return(status);
}
#endif

#ifndef META_BUILD_HN_CLIENT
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
META_STATUS MetaManStopRecord	(META_CONTEXT			masterConHandle)
{
	META_STATUS				status;
	META_STATUS				tempStatus;
	MASTER_CONTEXT_INFO     masterConInfo;
	

	/* Set record state - ignore any errors */
    MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_CLOSING);
	
	/*
	  Get Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if (!(masterConInfo.contextModes & META_RECORD_MODE))
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaManStopRecord: Not recording context %#x!",
					  masterConHandle);
		status = META_FAIL_INVALID_CONTEXT;
	}

	/*if broadcast download,no record buffer,files or play context opened.only these action are requited.*/
	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{

		/*
		  Stop Recording this Context.  Keep going if an error occurs, since there's
		  nothing we can do about it.
		 */
		if ((tempStatus = MetaIndexCloseRecord(masterConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		if ((tempStatus = MetaVarCloseRecord(masterConHandle)) != META_SUCCESS)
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
		   /* delete the backup file, the recording is complete and safe.
		If there's an error - return it to caller */
		if ((tempStatus = MetaDeleteFile(
							masterConHandle, 
							META_BUFFER_FILE_NUM(META_DESC2_FILE,1))) == META_FAIL_FILE_SYSTEM)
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
	}

	if ((tempStatus = MetaReportRecordStopped(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaManStopRecord: failed to report Record Stopped. context %#x!",
					masterConHandle);
	}

	/* Set record state - ignore any errors */
    MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_UNDEF);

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

	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		/*
		  Deallocating the master context in meta_fil if it is not needed

			It is important not to change the order of this 
			call (MetaFilesMasterClose)- 
			It should stay AFTER calling MetaReportRecordStopped (above).
			Because inside MetaReportRecordStopped, we ask for the dir path,
			which is set to zero in meta_fil context (by MetaFilesMasterClose).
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
META_STATUS MetaManStopPlay	(META_CONTEXT		playConHandle)
{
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
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaManStopPlay: Not playing context %#x!",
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
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaManStopConversion: Not recording context %#x!",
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
	META_STATUS    bufStatus;
	META_STATUS    varStatus;
	META_STATUS    indexStatus;
	META_STATUS	   status;

	status = META_SUCCESS;

	bufStatus = MetaBufDeleteBuffer(directoryHandle,
									META_DESC_FILE);
	if(bufStatus != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_ERROR,
					  "Error in MetaManDeleteFiles(dir=%d): "
					  "MetaBufDeleteBuffer(META_DESC_FILE) returned "
					  "status=%d",
					  directoryHandle,
					  bufStatus);

		status = bufStatus;
	}

	varStatus = MetaVarDeleteFiles(directoryHandle);
	if(varStatus != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_ERROR,
					  "Error in MetaManDeleteFiles(dir=%d): "
					  "MetaVarDeleteFiles returned status=%d",
					  directoryHandle,
					  varStatus);

		status = varStatus;
	}

	indexStatus = MetaIndexDeleteFiles(directoryHandle);
	if(indexStatus != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_ERROR,
					  "Error in MetaManDeleteFiles(dir=%d): "
					  "MetaIndexDeleteFile returned status=%d",
					  directoryHandle,
					  indexStatus);

		status = indexStatus;
	}
	
	return(status);
}

/******************** LOCAL FUNCTIONS *****************************************/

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
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pMasterConHandle			Context Handle, if META_SUCCESS
 *		ContextModes			META_RECORD_MODE for Context, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS initContextRecord	(META_FILE_DIR			directoryHandle,
										 META_ACTION_TYPE		actionType,
										 META_CONTEXT		   *pMasterConHandle)
{
	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;

	/*
	  First initialize the Context Handle to be returned.
	 */
	*pMasterConHandle = META_NULL_HANDLE;

	/*if broadcast download, no need to open/write to the files*/
	if (META_ARE_FILES_USED_IN_REC(actionType))
	{
		/*
		  Make sure that the files aren't already being written to or read from.
		 */
		if ((status = MetaFilesGetMasterContext(directoryHandle, NULL)) == META_SUCCESS)
		{
			META_PRINT_0  (META_MESSAGE_FATAL, "meta_man initContextRecord: Directory already in use!");
			return(META_FAIL_FILE_ALREADY_OPEN);
		}
	}

	/*
	  Get a Context Handle and Context Status.
	 */
	if ((status = MetaUtlAllocMasterContextHandle(&masterConHandle)) != META_SUCCESS)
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

	/*
	  A Play Context is always allocated for minimal play buffer during record.
	 */
	if ((status = MetaUtlAllocPlayContextHandle(masterConHandle, &playConHandle, META_PLAYBACK_STANDALONE)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaUtlDeallocMasterContextHandle(masterConHandle);	
		return(status);
	}

	if (META_ARE_FILES_USED_IN_REC(actionType))
	{    
		/*
		  Set the directory for the Recording, and indicate that it's now being
		  recorded.
		 */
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
	if ((status = MetaUtlRecordPlayAttach(masterConHandle,
										  META_RECORD_MODE|META_PLAY_MODE,
										  playConHandle,
										  actionType)) != META_SUCCESS)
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
	/*
	  Return the Context to the caller.
	 */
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
 *		directoryHandle			handle passed to file open function
 *		contextMode				META_RECORD_MODE or META_PLAY_MODE
 *		actionType				actionType for this context
 *           contentEncryptionType		content encryption type(whether CA content or DRM content)
 *		playType				if META_PLAY_MODE, what is the type of the playback
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pMasterConHandle	Master Context Handle, if META_SUCCESS
 *		pPlayConHandle		Play Context Handle, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getContextAppendPlay	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT_MODES		contextMode,
										 META_ACTION_TYPE		actionType,
										 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
										 META_CONTEXT		   *pMasterConHandle,
										 META_CONTEXT		   *pPlayConHandle,
										 META_PLAYBACK_TYPE		playType)
{
	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_CONTEXT_MODES	    contextModes;

	/*
	  First initialize the Context Handle to be returned.
	 */
	*pMasterConHandle	= META_NULL_HANDLE;
	*pPlayConHandle		= META_NULL_HANDLE;

	META_PRINT_2  (META_MESSAGE_DEBUG, "meta_man getContextAppendPlay: directoryHandle=%s playType=%d",
					(char *) directoryHandle,
					playType);
	/*
	  If the files are not being written to or read start a new Master Context.
	 */
	if ((status = MetaFilesGetMasterContext(directoryHandle, &masterConHandle)) != META_SUCCESS)
	{
		if ((status = MetaUtlAllocMasterContextHandle(&masterConHandle)) != META_SUCCESS)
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

		if ((status = getMasterContextModes(masterConHandle, &contextModes)) != META_SUCCESS)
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
	}
	else
	{
		META_PRINT_3  (META_MESSAGE_DEBUG, "meta_man getContextAppendPlay: join existing masterCon:=%d directoryHandle=%s playType=%d",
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
		if ((status = getMasterContextModes(masterConHandle, &contextModes)) != META_SUCCESS)
		{
			MetaUtlReleaseContextSem(masterConHandle);
			return(status);
		}

	}

	/*
	  Return failure if it's already active in record mode and META_RECORD_MODE
	  was requested.
	 */
	if (   contextMode == META_RECORD_MODE
		&& contextModes & META_RECORD_MODE)
	{
		META_PRINT_1  (
			META_MESSAGE_FATAL, 
			"meta_man getContextAppendPlay: context %#x already active for recording!",
			masterConHandle);
		MetaUtlReleaseContextSem(masterConHandle);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  A Play Context is always allocated either for playback or for minimal
	  play buffer for append.
	 */
	if ((status = MetaUtlAllocPlayContextHandle(masterConHandle, &playConHandle, playType)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		return(status);
	}

	/*
	  Set the content Encryption type in the Master Context.
	 */

	if((status = MetaUtlSetContentEncryptionType(masterConHandle,contentEncryptionType))!= META_SUCCESS)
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
	if((status = MetaUtlRecordPlayAttach(masterConHandle,
										 contextMode|META_PLAY_MODE,
										 playConHandle,
										 actionType)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		return(status);
	}

	*pMasterConHandle	= masterConHandle;
	*pPlayConHandle		= playConHandle;

	status = MetaUtlReleaseContextSem(masterConHandle);
	return(status);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * flushRecord -- flush the Recording data to disk
 *
 * This function is called periodically, during a Record session, to flush the
 * Context's accumulated data to disk.  It call functions to flush the Index and
 * Variables data, and then flushes the Descriptors File Buffer.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextFile		This parameter is included for
 *							compatibility with the META_FN_BUFFER_FULL type
 *						AND for debug prints.
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS flushRecord	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile)
{
	META_STATUS				status;

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(contextFile);
#endif

	META_PRINT_2 (moduleDebug, "flushRecord(con=%#x, buf=%u) ...",
				  masterConHandle,
				  contextFile);   /*** ***/

	/* backup descriptors file, ignore any error other than file system error */
	if ((status = MetaBackupFile(
					masterConHandle,
					META_DESC_FILE,
					META_DESC2_FILE)) == META_FAIL_FILE_SYSTEM)
	{
		return (status);
	}

	if ((status = MetaIndexFlushRecord(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_2 (moduleDebug, "flushRecord(con=%#x): failed call to MetaIndexFlushRecord, status =%d",
					  masterConHandle,
					  status); 
		return(status);
	}
	if ((status = MetaVarFlushRecord(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_2 (moduleDebug, "flushRecord(con=%#x): failed call to MetaVarFlushRecord, status =%d",
					  masterConHandle,
					  status); 
		return(status);
	}

	if ((status = MetaFlushRecordBuffer(masterConHandle, META_DESC_FILE)) != META_SUCCESS)
	{
		META_PRINT_2 (moduleDebug, "flushRecord(con=%#x): failed call to MetaFlushRecordBuffer, status =%d",
					  masterConHandle,
					  status); 
		return(status);
	}

	return(META_SUCCESS);
}
#endif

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

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaManRecordContextStat	(META_CONTEXT			masterConHandle,
										 int					fullStat)
{
	META_STATUS					finalStatus;
	META_STATUS					tempStatus;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_1  (moduleDebug, "%s", helloString);

	finalStatus = META_SUCCESS;
	/*	get master context info - to extract the action type for this context */
	finalStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
										XTRUE, 
										&masterConInfo);

	/* print status only if it is not broadcast download */
	if(   (finalStatus == META_SUCCESS)
		&& (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		)
	{
		META_PRINT_2  (moduleDebug, "MetaManRecordContextStat: Var/Index Desc offsets %s / %s",
					  MetaUtlXi64ToHex(RecVarDescOffset, hex64Buffer),
					  MetaUtlXi64ToHex(RecIndexDescOffset, hex64Buffer2));
		META_PRINT_2  (moduleDebug, "                    Var Flush offset %s, Desc Buffer 0x%04x",
					  MetaUtlXi64ToHex(RecVarFlushOffset, hex64Buffer),
					  DescBufferWidth);

		if ((tempStatus = MetaIndexRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaIndexRecordContextStat(%d,%d) returned status %d.",
						  masterConHandle,
						  fullStat,
						  tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaVarRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaVarRecordContextStat(%d,%d) returned status %d.",
						  masterConHandle,
						  fullStat,
						  tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaBufRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaBufRecordContextStat(%d,%d) returned status %d.",
						  masterConHandle,
						  fullStat,
						  tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaUtlStat(fullStat)) != META_SUCCESS)
		{
			META_PRINT_2  (moduleDebug, "MetaUtlStat(%d) returned status %d.",
						  fullStat,
						  tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaFilRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaFilRecordContextStat(%d,%d) returned status %d.",
						  masterConHandle,
						  fullStat,
						  tempStatus);
			finalStatus = tempStatus;
		}
	}

	return(finalStatus);
}
#endif

/*===========================================================================*/
META_STATUS MetaManPlayContextStat	(META_CONTEXT			playConHandle,
										 int					fullStat)
{
	META_STATUS					finalStatus;
	META_STATUS					tempStatus;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	META_PLAYBACK_TYPE				playType;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	finalStatus = META_SUCCESS;

	META_PRINT_2  (moduleDebug, "MetaManPlayContextStat: Var/Index Desc offsets %s / %s",
				  MetaUtlXi64ToHex(RecVarDescOffset, hex64Buffer),
				  MetaUtlXi64ToHex(RecIndexDescOffset, hex64Buffer2));
	META_PRINT_2  (moduleDebug, "                    Var Flush offset %s, Desc Buffer 0x%04x",
				  MetaUtlXi64ToHex(RecVarFlushOffset, hex64Buffer),
				  DescBufferWidth);

	if ((tempStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		META_PRINT_3  (moduleDebug, "MetaManContextStat(%d,%d) MetaUtlGetPlaybackType returned status %d.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		playType = META_PLAYBACK_INVALID;
		finalStatus = tempStatus;
	}

	if ((playType == META_PLAYBACK_SERVER) || 
		(playType == META_PLAYBACK_STANDALONE))
	{
		if ((tempStatus = MetaIndexPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaIndexPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaVarPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaVarPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaBufPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaBufPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}
	}

	if ((tempStatus = MetaUtlStat(fullStat)) != META_SUCCESS)
	{
		META_PRINT_2  (moduleDebug, "MetaUtlStat(%d) returned status %d.",
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	if ((playType == META_PLAYBACK_SERVER) || 
		(playType == META_PLAYBACK_STANDALONE))
	{
		if ((tempStatus = MetaFilPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			META_PRINT_3  (moduleDebug, "MetaFilPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}
	}
	return(finalStatus);
}
