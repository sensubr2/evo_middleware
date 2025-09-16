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

#define FILE_NAME			"$Workfile: Meta_man.c $"

static const char *helloString		= FILE_NAME;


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
										 META_CONTEXT		   *pMasterConHandle);

static META_STATUS getContextAppendPlay	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT_MODES		contextMode,
										 META_CONTEXT		   *pMasterConHandle,
										 META_CONTEXT		   *pPlayConHandle,
										 META_PLAYBACK_TYPE		playType);

static META_STATUS flushRecord	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextBuffer);

static META_STATUS getMasterContextModes	(META_CONTEXT			masterConHandle,
											 META_CONTEXT_MODES	    *pContextModes);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

/*
  Define the offsets of the data written to the Descriptors File, and the width
  of its Record Buffer.
 */
static META_FILE_OFF			RecVarDescOffset;
static META_FILE_OFF			RecIndexDescOffset;
static META_FILE_OFF			RecVarFlushOffset;
static META_BUFFER_OFF			DescBufferWidth;


/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaManInit -- Meta Manager initialization
 *
 * This function initializes the Meta Manager.  This involves any required
 * initialization of static data within this module, plus calling initialization
 * functions in subsidiary Meta Manager files.
 *
 * INPUTS
 *		pStbStdRecordParams		maximal Set Top Box parameters for Record
 *		pStbPlayParams			maximal Set Top Box parameters for Play
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaManInit	(const STB_RECORD_PARAMS	   *pStbRecordParams,
						 const STB_PLAY_PARAMS		   *pStbPlayParams)
{
	META_STATUS				status;
	unsigned int			varDescLength;
	unsigned int			varFlushMax;
	unsigned int			indexDescLength;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Now initialize other modules in the Meta Manager.
	 */
	if ((status = MetaUtlInit()) != META_SUCCESS)
	{
		return(status);
	}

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
	XI64SetLong(&RecVarFlushOffset, 0, (varDescLength + indexDescLength));
	DescBufferWidth = varDescLength + indexDescLength + varFlushMax;

	return(META_SUCCESS);
}



#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaManStartRecord -- start a new Context for Recording
 *
 * This function opens a new Meta Data Context to start recording a program.
 *
 * INPUTS
 *		directoryHandle			handle passed to file open function;
 *		pStbStdRecordParams		Set Top Box parameters for Record
 *			indexWinWid			Index Entries in buffer for writing to file
 *			groupLevels			max levels of Groups that may be defined
 *			maxGroups			max Groups that may be defined
 *			maxVars				max Variables that may be defined
 *			nameBlockLen		length of block to store Group and Variable names
 *			assignBufWid		Assignments in Record Assignments Buffer
 *			assignWinWid		Assignments in buffer for writing to file
 *			valueWinWid			bytes in buffer for writing to Values file
 *			versionId			version string to store in Metadata files
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle	Master Context Handle, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaManStartRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_FILE_OFF			baseOffset;

	/*
	  Initialize the Context for Record, returning to the caller on error.
	 */
	if ((status = initContextRecord(directoryHandle, &masterConHandle)) != META_SUCCESS)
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
	  Create a new Descriptors Record Buffer.
	 */
	XI64SetLong(&baseOffset, 0, 0);
	if ((status = MetaCreateRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, baseOffset)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopRecord(masterConHandle);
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
	  Start recording the Variables and Index information, specifying their
	  offsets within the Descriptors File.
	 */
	if ((status = MetaVarOpenRecord(masterConHandle,
									RecVarDescOffset,
									RecVarFlushOffset,
				 (META_GROUP_LEVEL) pStbRecordParams->groupLevels,
					   (META_GROUP) pStbRecordParams->maxGroups,
					(META_VARIABLE) pStbRecordParams->maxVars,
			 						pStbRecordParams->nameBlockLen,
				  (META_ASSIGNMENT) pStbRecordParams->assignBufWid,
				  (META_ASSIGNMENT) pStbRecordParams->assignWinWid,
									pStbRecordParams->valueWinWid,
									pStbRecordParams->versionId)) != META_SUCCESS)
	{
		MetaManStopRecord(masterConHandle);
		return(status);
	}
	if ((status = MetaIndexOpenRecord(masterConHandle,
									  RecIndexDescOffset,
									  pStbRecordParams->indexWinWid)) != META_SUCCESS)
	{
		MetaManStopRecord(masterConHandle);
		return(status);
	}

	*pMasterConHandle = masterConHandle;
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaManAppendRecord -- open a Context for Appending to a Recording
 *
 * This function opens a new Meta Data Context to start Appending to a program,
 * or an existing Context that already is Playing it.
 *
 * INPUTS
 *		directoryHandle			handle passed to file open function
 *		pStbStdRecordParams		Set Top Box parameters for Record
 *			indexWinWid			Index Entries in buffer for writing to file
 *			assignBufWid		Assignments in Record Assignments Buffer
 *			assignWinWid		Assignments in buffer for writing to file
 *			valueWinWid			bytes in buffer for writing to Values file
 *		initialPacketNum		number of packets in existing program to be
 *								appended to
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle	Master Context Handle, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaManAppendRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_PACKET_NUM				initialPacketNum,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_OFF			descFileEnd;
	META_FILE_OFF			indexDescOffset;

	/*
	  Set up the Context for Append, returning to the caller on error.
	 */
	if ((status = getContextAppendPlay(directoryHandle,
									 META_RECORD_MODE, 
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
	if ((status = MetaOpenRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, NULL, NULL)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopRecord(masterConHandle);
		return(status);
	}
	
	if ((status = MetaOpenPlayBuffer(playConHandle, META_DESC_FILE, 0, NULL, &descFileEnd)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopRecord(masterConHandle);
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
	  Resume recording the Variables and Index information, specifying their
	  offsets within the Descriptors (and possibly Index) File.
	 */
	if ((status = MetaVarOpenAppend(masterConHandle,
									RecVarDescOffset,
									descFileEnd,
				  (META_ASSIGNMENT) pStbRecordParams->assignBufWid,
				  (META_ASSIGNMENT) pStbRecordParams->assignWinWid,
									pStbRecordParams->valueWinWid,
									initialPacketNum,
									&indexDescOffset)) != META_SUCCESS)
	{
		MetaUtlAcquireContextSem(masterConHandle);
		MetaClosePlayBuffer(playConHandle, META_DESC_FILE);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopRecord(masterConHandle);
		return(status);
	}
	if ((status = MetaIndexOpenAppend(masterConHandle,
									  indexDescOffset,
									  descFileEnd,
									  pStbRecordParams->indexWinWid,
									  initialPacketNum)) != META_SUCCESS)
	{
		MetaUtlAcquireContextSem(masterConHandle);
		MetaClosePlayBuffer(playConHandle, META_DESC_FILE);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopRecord(masterConHandle);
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
		MetaManStopRecord(masterConHandle);
		return(status);
	}

	*pMasterConHandle = masterConHandle;

	/*
	  Release the semaphore, returning failed status (if any).
	 */
	status = MetaUtlReleaseContextSem(masterConHandle);
	
	return(status);
}
#endif

/******************************************************************************
 *
 * MetaManStartPlay -- open a Context for Playing
 *
 * This function opens a new Meta Data Context to start Playing a program, or
 * an existing Context that already is Recording it.
 *
 * INPUTS
 *		src_url					source of data
 *		dest_url				destination (use) for the data
 *		pStbPlayParams			Set Top Box parameters for Play;
 *								if NULL, we use default minimal parameters
 *			indexWinWid			Index Entries in buffer for reading from file
 *			assignWinWid		Assignments in buffer for reading from file
 *			valueWinWid			bytes in buffer for reading from Values file
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPlayConHandle		Play Context Handle, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaManStartPlay	(META_FILE_DIR					src_url,
								 const char					   *dest_url,
								 const STB_PLAY_PARAMS		   *pStbPlayParams,
								 META_CONTEXT				   *pPlayConHandle)
{
	META_STATUS				status;
	STB_PLAY_PARAMS			minStbPlayParams = {0, 0, 0};
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;
	META_FILE_OFF			descFileEnd;
	META_FILE_OFF			indexDescOffset;
	META_PLAYBACK_TYPE		playType;
	XBOOL				validSrcPath;
	META_URL			srcPath;

	playType = META_PLAYBACK_INVALID;

	if (MetaUtlGetPath((char *)src_url, &srcPath) == META_SUCCESS)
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStartPlay: play is server type but alreayd labeled as type=%d",
						  playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_SERVER;
	}

	if (MetaUtlGetAddrAct((char *)src_url, NULL, NULL) == META_SUCCESS)
	{
		if (playType != META_PLAYBACK_INVALID)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStartPlay: play is client type but alreayd labeled as type=%d",
						  playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_CLIENT;
	}

	if ((validSrcPath == XTRUE) && (MetaUtlGetDisplay(dest_url) == META_SUCCESS))
	{
		if (playType != META_PLAYBACK_INVALID)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStartPlay: play is standalone type but already labeled as type=%d",
						  playType);
			return(META_FAIL_NO_PLAY_TYPE);
		}
		playType = META_PLAYBACK_STANDALONE;
	}

	MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaManStartPlay: playType=%d", playType);

	if (playType == META_PLAYBACK_INVALID)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStartPlay: no play type detected src_url=%s dest_url=%s",
					(char *) src_url,
					dest_url);
		return(META_FAIL_NO_PLAY_TYPE);
	}

	/*
	  Set up the Context for Play, returning to the caller on error.
	 */
	if ((status = getContextAppendPlay(srcPath,
									 META_PLAY_MODE,
									&masterConHandle,
									&playConHandle,
									 playType)) != META_SUCCESS)
	{
		return(status);
	}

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
								  &indexDescOffset)) != META_SUCCESS)
	{
		MetaUtlAcquireContextSem(masterConHandle);
		MetaClosePlayBuffer(playConHandle, META_DESC_FILE);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopPlay(playConHandle);
		return(status);
	}
	if ((status = MetaIndexOpenPlay(playConHandle,
									indexDescOffset,
									descFileEnd,
									pStbPlayParams->indexWinWid)) != META_SUCCESS)
	{
		MetaUtlAcquireContextSem(masterConHandle);
		MetaClosePlayBuffer(playConHandle, META_DESC_FILE);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopPlay(playConHandle);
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
	  Close the Descriptors Buffer, since we don't use it during playback.
	 */
	if ((status = MetaClosePlayBuffer(playConHandle, META_DESC_FILE)) != META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
		MetaManStopPlay(playConHandle);
		return(status);
	}
	}

	*pPlayConHandle = playConHandle;

	status = MetaUtlReleaseContextSem(masterConHandle);
	return(status);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaManDivideRecord -- Divides a Recording Context in two
 *
 * This function divides a Metadata Context that is open for recording,
 * splitting off its beginning into a new Context.
 *
 * INPUTS
 *		srcMasterConHandle			currently recording Context
 *		destDirectory			new recording directory specification
 *		sourcePacket			position, within srcMasterConHandle, of the Divide
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pDstMasterConHandle		set to new Master Context Handle, if META_SUCCESS
 *
 ******************************************************************************/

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
	if ((status = initContextRecord(destDirectory, &dstMasterConHandle)) != META_SUCCESS)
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
	if ((status = MetaCreateRecordBuffer(dstMasterConHandle, META_DESC_FILE, DescBufferWidth, baseOffset)) != META_SUCCESS)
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


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaManStartConversion -- open a Context for Converting a Recording
 *
 * This function opens a new Meta Data Context to start Appending to a program,
 * or an existing Context that already is Playing it.
 *
 * INPUTS
 *		directoryHandle			handle passed to file open function
 *		pStbStdRecordParams		Set Top Box parameters for Record
 *			indexWinWid			Index Entries in buffer for writing to file
 *			assignBufWid		Assignments in Record Assignments Buffer
 *			assignWinWid		Assignments in buffer for writing to file
 *			valueWinWid			bytes in buffer for writing to Values file
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle	Master Context Handle, if META_SUCCESS
 *
 ******************************************************************************/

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
	if ((status = getContextAppendPlay(directoryHandle, META_RECORD_MODE, &masterConHandle, &playConHandle, META_PLAYBACK_STANDALONE)) != META_SUCCESS)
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
	if ((status = MetaOpenRecordBuffer(masterConHandle, META_DESC_FILE, DescBufferWidth, NULL, NULL)) != META_SUCCESS)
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

#if 1
	/*
	  For debug purposes, print all of the Context information.
	 */
	MetaManRecordContextStat(masterConHandle, 1);
#endif

	*pMasterConHandle = masterConHandle;

	/*
	  Release the semaphore, returning failed status (if any).
	 */
	status = MetaUtlReleaseContextSem(masterConHandle);
	return(status);
}
#endif


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaManFlushRecord -- flush recording's data
 *
 * This function may called, during a Record session, to flush the accumulated
 * data to disk.  This probably would be done after adding important data, which
 * should not be lost if there is a failure before the next periodic flush.
 *
 * INPUTS
 *		masterConHandle		Master Context handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successfully written,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaManFlushRecord	(META_CONTEXT		masterConHandle)
{
	META_STATUS				status;
	META_STATUS				tempStatus;

	/*
	  Acquire the semaphore, returning failure on error.
	 */
	if ((status = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Flush the Recording's Data.  Keep going if an error occurs.
	 */
	status = flushRecord(masterConHandle, META_NUM_CONTEXT_FILES);

	/*
	  Release the semaphore, returning failed status (if any).
	 */
	if ((tempStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	return(status);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaManCutRecordStart -- cut start of active recording
 *
 * This function is called, during a Record session, to remove the Metadata
 * associated with the beginning of the recording.
 *
 * INPUTS
 *		masterConHandle			Master Context handle
 *		packetNumber			point before which to remove Metadata
 *
 * OUTPUTS
 *		returns			META_SUCCESS if no errors encountered,
 *						failure status if there were
 *
 ******************************************************************************/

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
/******************************************************************************
 *
 * MetaManStopRecord -- stop Recording in a Context
 *
 * This function stops Recording in a Meta Data Context.
 *
 * INPUTS
 *		masterConHandle		Master Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if no errors occurred, else error status
 *
 ******************************************************************************/

META_STATUS MetaManStopRecord	(META_CONTEXT			masterConHandle)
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStopRecord: Not recording Context %u!",
					  masterConHandle);
		status = META_FAIL_INVALID_CONTEXT;
	}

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
	if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, META_DESC_FILE)) != META_SUCCESS)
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

	if ((tempStatus = MetaReportRecordStopped(masterConHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStopRecord: failed to report Record Stopped. Context %u!",
					masterConHandle);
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

/******************************************************************************
 *
 * MetaManStopPlay -- stop Playing in a Context
 *
 * This function stops Playing in a Meta Data Context.
 *
 * INPUTS
 *		playConHandle		Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if no errors occurred, else error status
 *
 ******************************************************************************/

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStopPlay: Not playing Context %u!",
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


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaManStopConversion -- stop Converting a Context
 *
 * This function stops Converting a Meta Data Context.
 *
 * INPUTS
 *		masterConHandle			Master Context Handle
 *		conversionStatus		completion status of the Conversion
 *
 * OUTPUTS
 *		returns			META_SUCCESS if no errors occurred, else error status
 *
 ******************************************************************************/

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManStopConversion: Not recording Context %u!",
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
	if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, META_DESC_FILE)) != META_SUCCESS)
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
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pMasterConHandle			Context Handle, if META_SUCCESS
 *		ContextModes			META_RECORD_MODE for Context, if META_SUCCESS
 *
 ******************************************************************************/

static META_STATUS initContextRecord	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT		   *pMasterConHandle)
{
	META_STATUS				status;
	META_CONTEXT			masterConHandle;
	META_CONTEXT			playConHandle;

	/*
	  First initialize the Context Handle to be returned.
	 */
	*pMasterConHandle = META_NULL_HANDLE;

	/*
	  Make sure that the files aren't already being written to or read from.
	 */
	if ((status = MetaFilesGetMasterContext(directoryHandle, NULL)) == META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_man initContextRecord: Directory already in use!");
		return(META_FAIL_FILE_ALREADY_OPEN);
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

	/*
	  Setting the modes of the master context to META_RECORD_MODE.
	  No need to acquire the Master Context semaphore since no playback is 
	  already running or will be started during the start of the record
	 */
	if ((status = MetaUtlRecordPlayAttach(masterConHandle,
										  META_RECORD_MODE|META_PLAY_MODE,
										  playConHandle)) != META_SUCCESS)
	{
		MetaUtlDeallocPlayContextHandle(playConHandle);
		MetaUtlReleaseContextSem(masterConHandle);
		MetaUtlDeallocMasterContextHandle(masterConHandle);
		return(status);
	}

	/*
	  Return the Context to the caller.
	 */
	*pMasterConHandle = masterConHandle;

	status = MetaUtlReleaseContextSem(masterConHandle);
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

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_man getContextAppendPlay: directoryHandle=%s playType=%d",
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
		MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_man getContextAppendPlay: join existing masterCon:=%d directoryHandle=%s playType=%d",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_man getContextAppendPlay: Context %u already active for recordking!",
					  masterConHandle,
					  contextMode);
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
										 playConHandle)) != META_SUCCESS)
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
 *		contextBuffer		ignored -- This parameter is included for
 *							compatibility with the META_FN_BUFFER_FULL type
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/

static META_STATUS flushRecord	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextBuffer)
{
	META_STATUS				status;

	MetaUtlPrintf(moduleDebug, "flushRecord(con=%x, buf=%u) ...",
				  masterConHandle,
				  contextBuffer);   /*** ***/

	if ((status = MetaIndexFlushRecord(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaVarFlushRecord(masterConHandle)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = MetaFlushRecordBuffer(masterConHandle, META_DESC_FILE)) != META_SUCCESS)
	{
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
/******************************************************************************
 *
 * MetaManRecordContextStat -- show status of Meta Manager context
 *
 * This function is called, for test purposes, to show a master context's status.
 *
 * INPUTS
 *		masterConHandle			master context to be shown
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

META_STATUS MetaManRecordContextStat	(META_CONTEXT			masterConHandle,
										 int					fullStat)
{
	META_STATUS					finalStatus;
	META_STATUS					tempStatus;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;

	MetaUtlPrintf(moduleDebug, helloString);

	finalStatus = META_SUCCESS;

	MetaUtlPrintf(moduleDebug, "MetaManRecordContextStat: Var/Index Desc offsets %s / %s",
				  MetaUtlXi64ToHex(RecVarDescOffset, hex64Buffer),
				  MetaUtlXi64ToHex(RecIndexDescOffset, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "                    Var Flush offset %s, Desc Buffer 0x%04x",
				  MetaUtlXi64ToHex(RecVarFlushOffset, hex64Buffer),
				  DescBufferWidth);

	if ((tempStatus = MetaIndexRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaIndexRecordContextStat(%d,%d) returned status %d.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	if ((tempStatus = MetaVarRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaVarRecordContextStat(%d,%d) returned status %d.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	if ((tempStatus = MetaBufRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaBufRecordContextStat(%d,%d) returned status %d.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	if ((tempStatus = MetaUtlStat(fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaUtlStat(%d) returned status %d.",
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	if ((tempStatus = MetaFilRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaFilRecordContextStat(%d,%d) returned status %d.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	return(finalStatus);
}
#endif

/******************************************************************************
 *
 * MetaManPlayContextStat -- show status of Meta Manager context
 *
 * This function is called, for test purposes, to show a play context's status.
 *
 * INPUTS
 *		playConHandle			play context to be shown
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

META_STATUS MetaManPlayContextStat	(META_CONTEXT			playConHandle,
										 int					fullStat)
{
	META_STATUS					finalStatus;
	META_STATUS					tempStatus;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_PLAYBACK_TYPE				playType;

	MetaUtlPrintf(moduleDebug, helloString);

	finalStatus = META_SUCCESS;

	MetaUtlPrintf(moduleDebug, "MetaManPlayContextStat: Var/Index Desc offsets %s / %s",
				  MetaUtlXi64ToHex(RecVarDescOffset, hex64Buffer),
				  MetaUtlXi64ToHex(RecIndexDescOffset, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "                    Var Flush offset %s, Desc Buffer 0x%04x",
				  MetaUtlXi64ToHex(RecVarFlushOffset, hex64Buffer),
				  DescBufferWidth);

	if (tempStatus = MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaManContextStat(%d,%d) MetaUtlGetPlaybackType returned status %d.",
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
			MetaUtlPrintf(moduleDebug, "MetaIndexPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaVarPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			MetaUtlPrintf(moduleDebug, "MetaVarPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}

		if ((tempStatus = MetaBufPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			MetaUtlPrintf(moduleDebug, "MetaBufPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}
	}

	if ((tempStatus = MetaUtlStat(fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaUtlStat(%d) returned status %d.",
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	if ((playType == META_PLAYBACK_SERVER) || 
		(playType == META_PLAYBACK_STANDALONE))
	{
		if ((tempStatus = MetaFilPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
		{
			MetaUtlPrintf(moduleDebug, "MetaFilPlayContextStat(%d,%d) returned status %d.",
						playConHandle,
						fullStat,
						tempStatus);
			finalStatus = tempStatus;
		}
	}
	return(finalStatus);
}
