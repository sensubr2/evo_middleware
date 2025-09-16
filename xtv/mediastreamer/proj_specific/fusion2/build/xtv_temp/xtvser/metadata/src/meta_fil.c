/******************************************************************************
 *
 * meta_fil.c -- Meta Manager File Services source
 *
 * This file contains functions that provide platform-specific File Services for
 * the Meta Manager.  There will be a different implementation of this file for
 * each platform; this implementation is for
 *		XTV file system -- run on any (we hope) platform
 *
 * This implementation is designed to use standard ANSI C services, except in
 * situations where no such services are available.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 14-11-04 15:02 $
 *					 $Revision: 40 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_fil.c $"

static const char *helloString		= FILE_NAME;


#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define XTV_STANDARD		/* required by (some versions of) xtvfsapi.h */

#include "xtvfsapi.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_fil.h"		/* platform-independent include file for this module */


/*
  This module may be compiled either for the standard 64-bit version of XTVFS,
  or for the older 32-bit version.  In the latter case, include this information
  in a string that will be displayed by the What utility.
 */
#ifndef XTVFS_64
static const char *whatString = "@(#)XTV Services (Metadata) for 32-bit XTVFS";
#endif

/*
  Define XTVFS Access Modes values.
 */
#define XTVFS_MODES_CREATE	(XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE)
#define XTVFS_MODES_APPEND	(XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE )
#define XTVFS_MODES_READ	(XFS_MODE_READ | XFS_MODE_DFS)

/*
  Define the platform's file access granularity, to be returned by
  MetaGetSegmentLength.
 */
#define BUFFER_SEGMENT_UNIT		512

/******************** TYPE DEFINITIONS ****************************************/

/*
  Define the type used to save the directory used for a Context.
 */
typedef char				DIRECTORY_PATH[EMAXPATH];

/*
  Define the File Handle type, and the value for an invalid File Handle.
 */
typedef xtvfsFile			FILE_HANDLE;
#define NULL_FILE_HANDLE	((xtvfsFile) (-1))

typedef struct
{
	META_CONTEXT			masterConHandle;
	DIRECTORY_PATH			dirPath;		/* Context's files directory */
	FILE_HANDLE				fileWriteHandles[META_NUM_CONTEXT_FILES];
} FILES_MASTER_CONTEXT;

typedef struct
{
	META_CONTEXT			playConHandle;
	FILE_HANDLE	    		fileReadHandles[META_NUM_CONTEXT_FILES];
} FILES_PLAY_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS openFile	(DIRECTORY_PATH				fileSpec,
							 xtvfsMode					accessModes,
							 FILE_HANDLE			   *pFileHandle);

static META_STATUS closeFile	(DIRECTORY_PATH				fileSpec,
								 FILE_HANDLE			   *pFileHandle);

static META_STATUS getFileLength	(DIRECTORY_PATH				fileSpec,
									 META_FILE_OFF			   *pFileLength);

static META_STATUS truncateWriteFile	(FILE_HANDLE				fileWriteHandle,
										 META_FILE_OFF				fileLength,
										 DIRECTORY_PATH				fileSpec);

static META_STATUS divideWriteFile	(FILE_HANDLE				sourceWriteHandle,
									 DIRECTORY_PATH				sourceSpec,
									 DIRECTORY_PATH				destSpec,
									 META_FILE_OFF				requestSourceCut,
									 META_FILE_OFF			   *pActualSourceCut);

static META_STATUS deleteFile	(DIRECTORY_PATH				fileSpec);

static META_STATUS renameFile	(DIRECTORY_PATH				oldSpec,
								 DIRECTORY_PATH				newSpec);

static META_STATUS writeFile	(FILE_HANDLE				fileWriteHandle,
								 DIRECTORY_PATH				fileSpec,
								 const void				   *pData,
								 META_FILE_RW_LENGTH		dataLength);

static META_STATUS readFile	(FILE_HANDLE				fileHandle,
							 DIRECTORY_PATH				fileSpec,
							 void					   *pData,
							 META_FILE_RW_LENGTH		requestedLength,
							 META_FILE_RW_LENGTH	   *pActualLength);

static META_STATUS seekFile	(FILE_HANDLE			fileHandle,
							 META_FILE_OFF			fileOffset,
							 DIRECTORY_PATH			fileSpec);

static META_STATUS getFilePlayHandleSpec	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextFile,
											 FILE_HANDLE			  **ppFileReadHandle,
											 DIRECTORY_PATH				fileSpec);

static META_STATUS getFileMasterHandleSpec	(META_CONTEXT				masterConHandle,
											 META_CONTEXT_FILE			contextFile,
											 FILE_HANDLE			  **ppFileWriteHandle,
											 DIRECTORY_PATH				fileSpec);

static META_STATUS getFileType	(META_CONTEXT_FILE		contextFile,
								 FILE_HANDLE		  **ppFileHandle,
								 char				   *dirPath,
								 char				   *fileType);

static META_STATUS initMasterContext	(META_CONTEXT			masterConHandle,
										 char				   *dirPath,
										 FILES_MASTER_CONTEXT **ppMasterContext);

static META_STATUS initPlayContext		(META_CONTEXT			playConHandle,										 
										 FILES_PLAY_CONTEXT	  **ppPlayContext);

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 FILES_MASTER_CONTEXT	  **ppMasterContext);

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 FILES_PLAY_CONTEXT		  **ppPlayContext);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

static const XULONG				CopyBufferLength = 0x2000;

static FILES_MASTER_CONTEXT		FilesMasterCon[META_MAX_CONTEXTS];
static FILES_PLAY_CONTEXT		FilesPlayCon[META_MAX_CONTEXTS];

/*
  Define the name of the standard Metadata file, and the length of the type
  (including the separating dot).
*/
static const char			   *fileName = "\\meta_man";
#define FILE_TYPE_LENGTH		4

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaFilesInit -- Meta Manager File Services initialization
 *
 * This function initializes the module.  This involves any required
 * initialization of static data within this module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaFilesInit	(void)
{
	int		i;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Initialize the Context Descriptors.
	 */
	for (i = 0; i < META_MAX_CONTEXTS; i++)
	{
		FilesMasterCon[i].masterConHandle = META_NULL_HANDLE;
		FilesPlayCon[i].playConHandle	  = META_NULL_HANDLE;
	}

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaFilesCreateNew -- initialize structure for new files
 *
 * This function prepares for the creation of new files, for Recording a program.
 *
 * The caller may specify the name of an existing file or directory, or the name
 * of a new directory to be created.
 *	- If the name is of a file, the Metadata creates its files with the same
 *	  name, but different types.
 *	- If the name is of a directory, the Metadata creates its files within that
 *	  directory.
 * Either way, the function saves the name of the file or directory for later
 * use.
 *
 * The function does not initialize the minimal play context, it assumes that the
 * function MetaFilesPlayOpenOld is called later.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		directoryHandle		directory specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file structure initialized,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaFilesCreateNew	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle)
{
	META_STATUS				metaStatus;
	XTVFSSTATUS				fsStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	char				   *dirPath;
	Nboolean				dirExist;

	/*
	  Check whether the file/directory exists; if not, create it as a directory.
	 */
	dirPath = (char *) directoryHandle;
	if (XFS_IsDir(dirPath, &dirExist) != XTVFS_SUCCEED)
	{
		if (XTVFS_MkDir(dirPath) != XTVFS_SUCCEED)
		{
			fsStatus = XTVFS_GetLastError();
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaFilesCreateNew: XTVFS_MkDir %s failed, XTVFS_GetLastError() = 0x%08x!",
						  dirPath,
						  fsStatus);
			return(META_FAIL_FILE_SYSTEM);
		}
	}

	/*
	  Initialize the Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = initMasterContext(masterConHandle, dirPath, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "MetaFilesCreateNew created %s",
				  dirPath);
	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaFilesMasterOpenOld -- initialize a master structure for existing files
 *
 * This function prepares for the opening of existing files, for Appending to or
 * Playing a program.
 *
 * The caller may specify the name of an existing file or directory.
 *	- If the name is of a file, the Metadata creates its files with the same
 *	  name, but different types.
 *	- If the name is of a directory, the Metadata creates its files within that
 *	  directory.
 * Either way, the function saves the name of the file or directory for later
 * use.
 *
 * The function does not initialize the minimal play context, it assumes that the
 * function MetaFilesPlayOpenOld is called later.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		directoryHandle		directory specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file structure initialized,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaFilesMasterOpenOld	(META_CONTEXT			masterConHandle,
									 META_FILE_DIR			directoryHandle)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	char				   *dirPath;

	/*
	  Initialize the Context, returning failure if the Handle is not valid.
	 */
	dirPath = (char *) directoryHandle;
	if ((metaStatus = initMasterContext(masterConHandle, dirPath, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "MetaFilesMasterOpenOld opened %s",
				  dirPath);
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaFilesPlayOpenOld -- initialize a play structure for existing files
 *
 * This function prepares for the opening of existing files, for Playing a program.
 *
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file structure initialized,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaFilesPlayOpenOld	(META_CONTEXT			playConHandle)
{
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT	   *pPlayContext;

	/*
	  Initialize the Play Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = initPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaCreateFileWrite -- create file and open for Writing
 *
 * This function opens a new file for Writing, for use in Record.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file opened,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaCreateFileWrite	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE	     	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	MetaUtlPrintf(moduleDebug, "MetaCreateFileWrite (con=%x, file=%u) ...",
				  masterConHandle,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(openFile(fileSpec, XTVFS_MODES_CREATE, pFileWriteHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaOpenFileWrite -- open file for Writing
 *
 * This function opens an existing file for Writing, for use in Append.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file opened,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaOpenFileWrite	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE	    	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	MetaUtlPrintf(moduleDebug, "MetaOpenFileWrite (con=%x, file=%u) ...",
				  masterConHandle,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(openFile(fileSpec, XTVFS_MODES_APPEND, pFileWriteHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaOpenFileRead -- open existing file for Reading
 *
 * This function opens an existing file for reading, for use in Playback.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file opened,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaOpenFileRead	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextFile)
{
	META_STATUS					metaStatus;
	FILE_HANDLE				   *pFileReadHandle;
	FILE_HANDLE				   *pFileWriteHandle;
	DIRECTORY_PATH				fileSpec;
	PLAY_CONTEXT_INFO		    playConInfo;
	MASTER_CONTEXT_INFO		    masterConInfo;

	MetaUtlPrintf(moduleDebug, "MetaOpenFileRead (con=%x, file=%u) ...",
				  playConHandle,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle, contextFile, &pFileReadHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If it is the play context of the master context (minimal play buffer) 
	  then it uses the handle of the master context.
     */
	if(masterConInfo.playConHandle == playConHandle)
	{
		/*
		  Get File Handles and spec, returning failure status on error.
		 */
		if ((metaStatus = getFileMasterHandleSpec(playConInfo.masterConHandle,
												   contextFile, 
												   &pFileWriteHandle, 
												   NULL)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		/*
		  If the write handle is not initialized, it is an error.
		 */
		if(*pFileWriteHandle == NULL_FILE_HANDLE)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaOpenFileRead(con=%x,fil=%u) with play con. of master con.: %s isn't open!",
					  playConHandle,
					  contextFile,
					  fileSpec);

			return(META_FAIL_FILE_NOT_OPEN);
		}

		*pFileReadHandle = *pFileWriteHandle;
		return(META_SUCCESS);
	}

	return(openFile(fileSpec, XTVFS_MODES_READ, pFileReadHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaTruncateWriteFile -- truncate a file that is open for Writing
 *
 * This function truncates a file that has been opened for Writing.
 *
 * INPUTS
 *		masterConHandle		Context number
 *		contextFile			type of Context File
 *		truncateOffset		offset within the file at which to truncate
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaTruncateWriteFile	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextFile,
									 META_FILE_OFF			truncateOffset)
{
	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
	META_HEX64				hex64Buffer;

	MetaUtlPrintf(moduleDebug, "MetaTruncateWriteFile (con=%x, file=%u, trunc=%s) ...",
				  masterConHandle,
				  contextFile,
				  MetaUtlXi64ToHex(truncateOffset, hex64Buffer));

	/*
	  Get File Handles and spec, returning failure status on error or if the
	  file isn't open for writing.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((*pFileWriteHandle) == NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTruncateWriteFile(con=%x,fil=%u,tr=%s): %s isn't open for write!",
					  masterConHandle,
					  contextFile,
					  MetaUtlXi64ToHex(truncateOffset, hex64Buffer),
					  fileSpec);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	return(truncateWriteFile(*pFileWriteHandle, truncateOffset, fileSpec));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaDivideFile -- divide a file across two Contexts
 *
 * This function divides a Context File, moving the beginning of it to a new
 * file in a different Context.  The source and destination files may overlap,
 * with some data remaining in both following the Divide.
 * 
 * The source cut point must be "rounded" down, based on the granularity imposed
 * by XTVFS; the overlap is copied from the source file to the destination one.
 *
 * On entry, only the source file MUST be only open for write.
 * On exit, both the source and destination files will be only open for write.
 *
 * INPUTS
 *		srcMstrConHandle		Master Context to move from
 *		dstMstrConHandle		Master Context to move to
 *		contextFile				type of Context File
 *		requestSourceCut		requested bytes to cut from start of source file
 *		destLength				bytes to move from start to destination file
 *
 * OUTPUTS
 *		returns				META_SUCCESS if length returned,
 *							failure status if not
 *		pActualSourceCut		-> actual position at which the source file was
 *								   cut, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaDivideFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 META_CONTEXT_FILE		contextFile,
							 META_FILE_OFF			requestSourceCut,
							 META_FILE_OFF			destLength,
							 META_FILE_OFF		   *pActualSourceCut)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	char					   *copyBuffer;
	FILE_HANDLE				   *pSrcWriteHandle;
	FILE_HANDLE				   *pDestWriteHandle;
	DIRECTORY_PATH				sourceSpec;
	DIRECTORY_PATH				destSpec;
	META_FILE_OFF				copyOffset;
	xtvfsMode					openWriteMode;
	META_FILE_RW_LENGTH			copyTotal;
	META_FILE_RW_LENGTH			copyRemaining;
	META_FILE_RW_LENGTH			copyIncrement;
	XLONG						tmpHigh;
	XULONG						elapsedTimer;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;

	MetaUtlPrintf(moduleDebug, "MetaDivideFile(con=%x->%u,fil=%u,reqSrc=%s,dst=%s) ...",
				  srcMstrConHandle,
				  dstMstrConHandle,
				  contextFile,
				  MetaUtlXi64ToHex(requestSourceCut, hex64Buffer),
				  MetaUtlXi64ToHex(destLength, hex64Buffer2));

	/*
	  Get the Source and Destination File handles and specs.
	 */
	if ((metaStatus = getFileMasterHandleSpec(srcMstrConHandle, contextFile, &pSrcWriteHandle, sourceSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = getFileMasterHandleSpec(dstMstrConHandle, contextFile, &pDestWriteHandle, destSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  The source file must already be opened for write
	 */
	if(*pSrcWriteHandle == NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaDivideFile(con=%x, file=%u): Source File not opened!",
					  srcMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The destination file must not be opened for write
	 */
	if(*pDestWriteHandle != NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaDivideFile(con=%x, file=%u): Destination File already opened!",
					  dstMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  Divide the source file.
	 */
	if ((metaStatus = divideWriteFile(*pSrcWriteHandle,
									  sourceSpec,
									  destSpec, 
									  requestSourceCut, 
									  pActualSourceCut)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  - If divideWriteFile created a destination file, open it for append.
		Also close and reopen the source file.
	  -	Otherwise, create a new destination file now.
	 */
	if (!XI64Equal0(pActualSourceCut))
	{
		if ((metaStatus = closeFile(sourceSpec, pSrcWriteHandle)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		if ((metaStatus = openFile(sourceSpec, XTVFS_MODES_APPEND, pSrcWriteHandle)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		openWriteMode = XTVFS_MODES_APPEND;
	}
	else
	{
		openWriteMode = XTVFS_MODES_CREATE;
	}

	if ((metaStatus = openFile(destSpec, openWriteMode, pDestWriteHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Move to the beginning of the source file and the end of the destination
	  file, in preparation for the copy.
	 */
	XI64SetLong(&copyOffset, 0, 0);
	if ((metaStatus = seekFile(*pSrcWriteHandle, copyOffset, sourceSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = seekFile(*pDestWriteHandle, *pActualSourceCut, destSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the number of bytes to copy.
	 */
	XI64Sub(&destLength, &destLength, pActualSourceCut);
	XI64GetLong(&destLength, &tmpHigh, &copyTotal);
	if (tmpHigh != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaDivideFile: Can't copy %s bytes",
					  MetaUtlXi64ToHex(destLength, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}

	if ((metaStatus = MetaMemAlloc(CopyBufferLength, &copyBuffer)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Copy the data incrementally, saving the start time.
	 */
	copyRemaining	= copyTotal;
	copyIncrement	= CopyBufferLength;
	MetaUtlMsecSinceLast(&elapsedTimer);
	while ((copyRemaining > 0) && (metaStatus == META_SUCCESS))
	{
		if (copyIncrement > copyRemaining)
		{
			copyIncrement = copyRemaining;
		}
		if ((metaStatus = readFile(*pSrcWriteHandle, sourceSpec, copyBuffer, copyIncrement, NULL)) == META_SUCCESS)
		{
			metaStatus = writeFile(*pDestWriteHandle, destSpec, copyBuffer, copyIncrement);
		}
		copyRemaining -= copyIncrement;
	}

	MetaUtlPrintf(moduleDebug, "MetaDivideFile: Copied 0x%04x bytes to %s in %u msec.",
				  copyTotal,
				  MetaUtlXi64ToHex(*pActualSourceCut, hex64Buffer),
				  MetaUtlMsecSinceLast(&elapsedTimer));

	if ((tempStatus = MetaMemFree(&copyBuffer))	!= META_SUCCESS)
	{
		metaStatus = tempStatus;
	}

	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaGetFileLength -- get length of file
 *
 * This function returns the length of the specified file.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if length returned,
 *						failure status if not
 *		pFileLength			-> file length
 *
 ******************************************************************************/

META_STATUS MetaGetFileLength	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile,
								 META_FILE_OFF		   *pFileLength)
{
	META_STATUS				metaStatus;
	DIRECTORY_PATH			fileSpec;

	/*
	  Get File spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, NULL, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the file length, returning failure status on error.
	 */
	return(getFileLength(fileSpec, pFileLength));
}
#endif


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaWriteFile -- write to file
 *
 * This function writes contiguous data from a user-supplied buffer into a
 * file.  The data is flushed to the disk file, unless there will be another
 * write to the file immediately after this one.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextFile			type of Context File
 *		pData				buffer from which to read the data
 *		fileOffset			file offset at which to write the data,
 *							or META_MAX_FILE_OFF to write at end of file
 *		dataLength			number of bytes to write
 *		moreToCome			True if additional write(s) will follow this one,
 *							False if not
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data written,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaWriteFile	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE		contextFile,
							 const void			   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	dataLength,
							 int					moreToCome)
{
	META_STATUS				metaStatus;
	XTVFSSTATUS				fsStatus;
	FILE_HANDLE 		   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
	META_HEX64				hex64Buffer;

	/*
	  Get File Handles and spec, returning failure status on error or if the
	  file isn't open for writing.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((*pFileWriteHandle) == NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaWriteFile(con=%x,fil=%u): %s isn't open for write!",
					  masterConHandle,
					  contextFile,
					  fileSpec);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  Go to the requested position in the file.
	 */
	if ((metaStatus = seekFile(*pFileWriteHandle, fileOffset, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Write the data.
	 */
	if ((metaStatus = writeFile(*pFileWriteHandle, fileSpec, pData, dataLength)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	MetaUtlPrintf(moduleDebug, "MetaWrFil(c=%x,f=%u): 0x%04x at %s, %s%s",
				  masterConHandle,
				  contextFile,
				  dataLength,
				  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				  fileSpec,
				  ((moreToCome) ? "." : "; flsh"));

	/*
	  If there isn't another write on the way, flush the file to disk.
	 */
	if (!moreToCome)
	{
		if (XTVFS_Flush(*pFileWriteHandle) != XTVFS_SUCCEED)
		{
			fsStatus = XTVFS_GetLastError();
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaWriteFile(con=%x,fil=%u): XTVFS_Flush %s failed, XTVFS_GetLastError() = 0x%08x!",
						  masterConHandle,
						  contextFile,
						  fileSpec,
						  fsStatus);
			return(META_FAIL_FILE_SYSTEM);
		}
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaReadFile -- read from file by a Play Context
 *
 * This function reads contiguous data from a file into a user-supplied buffer.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		contextFile			type of Context File
 *		pData				buffer from which to read the data
 *		fileOffset			file offset of the start of the data
 *		requestedLength		(maximum) number of bytes to read
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data read,
 *						failure status if not
 *		pActualLength		-> number of bytes actually read, if META_SUCCESS;
 *							if NULL, META_SUCCESS returned only if
 *							requestedLength bytes read
 *
 ******************************************************************************/

META_STATUS MetaReadFile	(META_CONTEXT			playConHandle,
							 META_CONTEXT_FILE		contextFile,
							 void				   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	requestedLength,
							 META_FILE_RW_LENGTH   *pActualLength)
{
	META_STATUS				metaStatus;
	FILE_HANDLE 		   *pFileReadHandle;
	FILE_HANDLE				fileReadHandle;
	FILE_HANDLE 		   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
	META_HEX64				hex64Buffer;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle, contextFile, &pFileReadHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If the handle is NULL, trying to get the handle of the master in case this Play 
	  Context is the Play Context associated with the Master Context.
	*/
	if ((*pFileReadHandle) == NULL_FILE_HANDLE)
	{
		/*
		  Get the Play Context Info, returning failure on error.
		 */
		if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
		{
			return(metaStatus);
		}

		/*
		  Get the Master Context Info, returning failure on error.
		 */
		if ((metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
		{
			return(metaStatus);
		}

		/*
		  If it is the play context of the master context (minimal play buffer) 
		  then it uses the handle of the master context.
		 */
		if(masterConInfo.playConHandle == playConHandle)
		{
			/*
			  Get File Handles and spec, returning failure status on error.
			 */
			if ((metaStatus = getFileMasterHandleSpec(playConInfo.masterConHandle,
													   contextFile, 
													   &pFileWriteHandle, 
													   NULL)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			/*
			  If the write handle is not initialized, it is an error.
			 */
			if(*pFileWriteHandle == NULL_FILE_HANDLE)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaReadFile(con=%x,fil=%u) with play con. of master con.: %s isn't open!",
						  playConHandle,
						  contextFile,
						  fileSpec);

				return(META_FAIL_FILE_NOT_OPEN);
			}

			fileReadHandle = *pFileWriteHandle;
		}
		else
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaReadFile(con=%x,fil=%u): %s isn't open!",
						  playConHandle,
						  contextFile,
						  fileSpec);
			return(META_FAIL_FILE_NOT_OPEN);
		}
	}
	else
	{
		fileReadHandle = *pFileReadHandle;
	}


	/*
	  Go to the requested position in the file, returning failure on error.
	 */
	if ((metaStatus = seekFile(fileReadHandle, fileOffset, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Read the data, returning the number of bytes read.
	 */
	if ((metaStatus = readFile(fileReadHandle, fileSpec, pData, requestedLength, pActualLength)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if (pActualLength != NULL)
	{
		MetaUtlPrintf(moduleDebug, "MetaPlRdFil(c=%x,f=%u): 0x%04x/0x%04x at %s, %s",
					  playConHandle,
					  contextFile,
					  *pActualLength,
					  requestedLength,
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  fileSpec);
	}
	else
	{
		MetaUtlPrintf(moduleDebug, "MetaPlRdFil(c=%x,f=%u): 0x%04x        at %s, %s",
					  playConHandle,
					  contextFile,
					  requestedLength,
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  fileSpec);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaCloseWriteFile -- close a file
 *
 * This function closes a file that was open for Writing.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaCloseWriteFile	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	MetaUtlPrintf(moduleDebug, "MetaCloseWriteFile(con=%x, file=%u) ...",
				  masterConHandle,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(closeFile(fileSpec, pFileWriteHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaCloseReadFile -- close a file
 *
 * This function closes a file that was open for Reading.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 * INPUTS
 *		playConHandle		Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaCloseReadFile	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileReadHandle;
	DIRECTORY_PATH			fileSpec;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;

	MetaUtlPrintf(moduleDebug, "MetaCloseReadFile(con=%x, file=%u) ...",
				  playConHandle,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle, contextFile, &pFileReadHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If it is the play context of the master context (minimal play buffer) 
	  then it uses the handle of the master context so no need to close it.
     */
	if(masterConInfo.playConHandle == playConHandle)
	{
		*pFileReadHandle = NULL_FILE_HANDLE;
		return(META_SUCCESS);
	}

	return(closeFile(fileSpec, pFileReadHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaFilesRecordClose -- verifies that there are no open write handles 
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file structure closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaFilesRecordClose	(META_CONTEXT			masterConHandle)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	FILE_HANDLE			   *pFileWriteHandle;

	/*
	  Get the Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Check every File Handle for the Context, generating an error if the file is
	  open.
	 */
	for (pFileWriteHandle = &pMasterContext->fileWriteHandles[0];
		 pFileWriteHandle < &pMasterContext->fileWriteHandles[META_NUM_CONTEXT_FILES];
		 pFileWriteHandle++)
	{
		if ((*pFileWriteHandle) != NULL_FILE_HANDLE) 
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaFilesRecordClose(con=%x): File %u still open for w!",
						  masterConHandle,
						  (pFileWriteHandle - &pMasterContext->fileWriteHandles[0]));
			metaStatus = META_FAIL_FILE_ALREADY_OPEN;
		}
	}

	return(metaStatus);
}
#endif

/******************************************************************************
 *
 * MetaFilesMasterClose -- close master structure if it is not used
 *
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file structure closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaFilesMasterClose	(META_CONTEXT			masterConHandle)
{
	META_STATUS				status;
	MASTER_CONTEXT_INFO     masterConInfo;
	FILES_MASTER_CONTEXT   *pMasterContext;

	/*
	  Get the Context, returning failure if the Handle is not valid.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  If there are no Contexts clear the Context handle so that no more 
	  operations will be performed in it.
	 */
	if(masterConInfo.contextModes == META_NULL_MODE)
	{
		memset(pMasterContext->dirPath, 0, sizeof(DIRECTORY_PATH));
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}

	return(status);
}


/******************************************************************************
 *
 * MetaFilesPlayClose -- close play structure for files
 *
 * This function verifies that there are no open read handles and closes the 
 * play structure
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file structure closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaFilesPlayClose	(META_CONTEXT			playConHandle)
{
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT     *pPlayContext;
	FILE_HANDLE			   *pFileReadHandle;

	/*
	  Get the Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Check every File Handle for the Context, generating an error if the file is
	  open.
	 */
	for (pFileReadHandle = &pPlayContext->fileReadHandles[0];
		 pFileReadHandle < &pPlayContext->fileReadHandles[META_NUM_CONTEXT_FILES];
		 pFileReadHandle++)
	{
		if ((*pFileReadHandle) != NULL_FILE_HANDLE) 
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaFilesPlayClose(con=%x): File %u still open for r!",
						  playConHandle,
						  (pFileReadHandle - &pPlayContext->fileReadHandles[0]));
			metaStatus = META_FAIL_FILE_ALREADY_OPEN;
		}
	}

	/*
	  Clear the Context handle, so that no more operations will be performed in
	  it.
	 */
	pPlayContext->playConHandle = META_NULL_HANDLE;

	return(metaStatus);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaDeleteFile -- delete a file, if it exists
 *
 * This function deletes a file.  If the file does not exist, the function
 * returns the appropriate status, but does not print an error message.
 *
 * INPUTS
 *		masterConHandle		Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if length returned,
 *						failure status if not
 *		pFileLength			-> file length
 *
 ******************************************************************************/

META_STATUS MetaDeleteFile	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE		contextFile)
{
	META_STATUS				metaStatus;
	DIRECTORY_PATH			fileSpec;

	/*
	  Get File spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, NULL, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Delete the file, returning the appropriate status.
	 */
	return(deleteFile(fileSpec));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaMoveFile -- move a file from one Context to another
 *
 * This function moves a file from one Context to another, using the
 * XTVFS_Rename function.
 *	--	If the file is open, it is closed and reopened in the same mode.
 *	--	If a file of that name already exists in the Destination Context, it is
 *		deleted.
 *
 * On entry, the source file MUST be only open for write.
 *
 * INPUTS
 *		srcMstrConHandle		Master Context to move from
 *		dstMstrConHandle		Master Context to move to
 *		contextFile				type of Context File
 *
 * OUTPUTS
 *		returns				META_SUCCESS if length returned,
 *							failure status if not
 *
 ******************************************************************************/

META_STATUS MetaMoveFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 META_CONTEXT_FILE		contextFile)
{
	META_STATUS					metaStatus;
	FILE_HANDLE				   *pSrcWriteHandle;
	FILE_HANDLE				   *pDestWriteHandle;
	DIRECTORY_PATH				sourceSpec;
	DIRECTORY_PATH				destSpec;

	MetaUtlPrintf(moduleDebug, "MetaMoveFile (con=%x->%u, file=%u) ...",
				  srcMstrConHandle,
				  dstMstrConHandle,
				  contextFile);

	/*
	  Get the Source and Destination File handles and specs.
	 */
	if ((metaStatus = getFileMasterHandleSpec(srcMstrConHandle, contextFile, &pSrcWriteHandle, sourceSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = getFileMasterHandleSpec(dstMstrConHandle, contextFile, &pDestWriteHandle, destSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  The source file must already be opened for write
	 */
	if(*pSrcWriteHandle == NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMoveFile(con=%x, file=%u): Source File not opened!",
					  srcMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The destination file must not be opened for write
	 */
	if(*pDestWriteHandle != NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMoveFile(con=%x, file=%u): Destination File already opened!",
					  dstMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  Closing the File for writing
	 */
	if ((metaStatus = closeFile(sourceSpec, pSrcWriteHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Delete a file with the Destination spec, if it exists.
	 */
	switch (metaStatus = deleteFile(destSpec))
	{
		case META_SUCCESS:
		case META_FAIL_FILE_NOT_FOUND:
			break;
		default:
			return(metaStatus);
	}

	/*
	  Rename the file, returning failure status on error.
	 */
	if ((metaStatus = renameFile(sourceSpec, destSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Open the Destination File for writing.
	 */
	if ((metaStatus = openFile(destSpec, XTVFS_MODES_APPEND, pDestWriteHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaFilesGetMasterContext -- get Master Context Handle of open files
 *
 * This function returns the Handle of the Context for which the specified
 * files (directory) are in use.  An error status is returned if no Context
 * currently is using the specified files.
 *
 * INPUTS
 *		directoryHandle		directory specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if directoryHandle's Context found,
 *						failure status if not
 *		pMasterConHandle		Context Handle, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaFilesGetMasterContext	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT		   *pMasterConHandle)
{
	FILES_MASTER_CONTEXT   *pMasterContext;
	char				   *dirPath;

	dirPath = (char *) directoryHandle;

	for (pMasterContext = &FilesMasterCon[0];
		 pMasterContext < &FilesMasterCon[META_MAX_CONTEXTS];
		 pMasterContext++)
	{
		/*
		  We've found the Context if
			1)  it has a Handle and
			2)  its dirPath is identical to the argument or to the argument
				concatenated with fileName.
		 */
		if ((pMasterContext->masterConHandle != META_NULL_HANDLE) &&
			((strcmp(dirPath, pMasterContext->dirPath) == 0) ||
			 ((strstr(pMasterContext->dirPath, dirPath) == pMasterContext->dirPath) &&
			  (strstr(pMasterContext->dirPath, fileName) == (pMasterContext->dirPath + strlen(dirPath))))))
		{
			if (pMasterConHandle != NULL)
			{
				*pMasterConHandle = pMasterContext->masterConHandle;
			}
			return(META_SUCCESS);
		}
	}

	if (pMasterConHandle != NULL)
	{
		*pMasterConHandle = META_NULL_HANDLE;
	}
	return(META_FAIL_FILE_NOT_OPEN);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaGetSegmentLength -- get file segment length
 *
 * This function returns the segment length, the unit of access to be used
 * (when possible) for file operations.  The calling function passes the minimum
 * width of its buffer, which may be used to help compute the optimal segment
 * length.
 *
 * For optimal buffer XTVFS performance, the segment length should be a power of
 * 2.  To allow a buffer whose size is not too much greater than bufferWidth, we
 * return the largest value of 2 that is no greater than (bufferWidth/2).
 *
 * INPUTS
 *		bufferWidth			minimum number of bytes in buffer
 *
 * OUTPUTS
 *		returns			META_SUCCESS if length returned,
 *						failure status if not
 *		pSegmentLength		-> segment length to be used
 *
 ******************************************************************************/

META_STATUS MetaGetSegmentLength	(META_BUFFER_OFF		bufferWidth,
									 META_FILE_RW_LENGTH   *pSegmentLength)
{

	*pSegmentLength = BUFFER_SEGMENT_UNIT;

	while (*pSegmentLength <= (bufferWidth / 4))
	{
		*pSegmentLength *= 2;
	}
	return(META_SUCCESS);
}
#endif

/******************** LOCAL FUNCTIONS *****************************************/

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * openFile -- open a file
 *
 * This function opens a new or existing file, for reading and/or writing, as
 * specified by a parameter.
 *
 * The file is opened using the caller-specified XTVFS flags ("access modes").
 * Separate File Handles are used for Reading and Writing.
 *
 * INPUTS
 *		fileSpec			full specification for opening file
 *		accessModes			types of access, to be passed to XTVFS_Open
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file opened and other Outputs supplied,
 *						failure status if not
 *		pFileHandle			-> File Handle for reading and/or writing
 *
 ******************************************************************************/

static META_STATUS openFile	(DIRECTORY_PATH				fileSpec,
							 xtvfsMode					accessModes,
							 FILE_HANDLE			   *pFileHandle)
{
	XTVFSSTATUS				fsStatus;
#ifdef XTVFS_64
	XI64					fileLength64;
#endif

	/*
	  If the file's already open, report an error and return.
	 */
	if (*pFileHandle != NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil openFile(%s, modes 0x%08x): File already open!",
					  fileSpec,
					  accessModes);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  Open the file, returning error status on failure..
	 */
#ifdef XTVFS_64
	XI64SetLong(&fileLength64, 0, 0);
	if (XTVFS_Open(fileSpec, accessModes, &fileLength64, pFileHandle) != XTVFS_SUCCEED)
#else
	if (XTVFS_Open(fileSpec, accessModes, 0, pFileHandle) != XTVFS_SUCCEED)
#endif
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil openFile(%s, modes 0x%08x): XTVFS_GetLastError() = 0x%08x!",
					  fileSpec,
					  accessModes,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	MetaUtlPrintf(moduleDebug, "meta_fil openFile(%s, modes 0x%08x): File opened.",
				  fileSpec,
				  accessModes);
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * closeFile -- close a file
 *
 * This function closes an open file, clearing its handle so that it will not
 * be mistakenly accessed.
 *
 * INPUTS
 *		fileSpec			file name, for use in debug messages
 *		pFileHandle			-> File Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file closed,
 *						failure status if not
 *		pFileHandle			-> NULL_FILE_HANDLE
 *
 ******************************************************************************/

static META_STATUS closeFile	(DIRECTORY_PATH				fileSpec,
								 FILE_HANDLE			   *pFileHandle)
{
	META_STATUS				metaStatus;
	XTVFSSTATUS				fsStatus;

	/*
	  If the file isn't open, report an error and return.
	 */
	if (*pFileHandle == NULL_FILE_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil closeFile(%s): File isn't open!",
					  fileSpec);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The file is open, so try to close it.
	 */
	if (XTVFS_Close(*pFileHandle) == XTVFS_SUCCEED)
	{
		MetaUtlPrintf(moduleDebug, "meta_fil closeFile(%s): File closed.",
					  fileSpec);
		metaStatus = META_SUCCESS;
	}
	else
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil closeFile(%s): XTVFS_GetLastError() = 0x%08x!",
					  fileSpec,
					  fsStatus);
		metaStatus = META_FAIL_FILE_SYSTEM;
	}

	/*
	  Clear the file handle, whether or not we closed successfully.
	 */
	*pFileHandle = NULL_FILE_HANDLE;
	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getFileLength -- return a file's length
 *
 * This function gets the length of a file, using an XTVFS function.
 *
 * INPUTS
 *		fileSpec			full file specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file found and length returned,
 *						META_FAIL_FILE_NOT_FOUND if file doesn't exist,
 *						other failure status if error occurred
 *		pFileLength			file length, if META_SUCCESS
 *							otherwise, Invalid
 *
 ******************************************************************************/

static META_STATUS getFileLength	(DIRECTORY_PATH				fileSpec,
									 META_FILE_OFF			   *pFileLength)
{
	XTVFSSTATUS					fsStatus;
	XTVFSFileStatus				fileInfo;
	META_HEX64					hex64Buffer;

	/*
	  Initialize return value, in case of error return.
	 */
	XI64SetLong(pFileLength, 0, 0);

	/*
	  Get the file length, returning error status on failure.
	 */
	if (XTVFS_stat(fileSpec, &fileInfo) != XTVFS_SUCCEED)
	{
		fsStatus = XTVFS_GetLastError();
		if (fsStatus == XTVFS_E_NOENT)
		{
			return(META_FAIL_FILE_NOT_FOUND);
		}
		else
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil getFileLength: XTVFS_stat %s failed, XTVFS_GetLastError() = 0x%08x!",
						  fileSpec,
						  fsStatus);
#if 0
			return(META_FAIL_FILE_SYSTEM);
#else
			/*
			  Because of XTVFS bug, error may be "file not found" even though
			  XTVFS_GetLastError returned something different.  As per decision
			  by Moshe Shlissel (27-08-02), assume "file not found".
			 */
			return(META_FAIL_FILE_NOT_FOUND);
#endif
		}
	}

#ifdef XTVFS_64
	if(XI64Negative(&fileInfo.st_size))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil getFileLength(%s): XTVFS_stat returned file length %s!",
					  fileSpec,
					  MetaUtlXi64ToHex(fileInfo.st_size, hex64Buffer));
		return(META_FAIL_FILE_SYSTEM);
	}
	*pFileLength = fileInfo.st_size;
#else
	if (fileInfo.st_size < 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil getFileLength(%s): XTVFS_stat returned file length %d!",
					  fileSpec,
					  fileInfo.st_size);
		return(META_FAIL_FILE_SYSTEM);
	}
	XI64SetLong(pFileLength, 0, fileInfo.st_size);
#endif

	MetaUtlPrintf(moduleDebug, "meta_fil getFileLength(%s): length %s",
				  fileSpec,
				  MetaUtlXi64ToHex(*pFileLength, hex64Buffer));

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * truncateWriteFile -- truncate file open for writing
 *
 * This function sets the length of a file, using an XTVFS function.
 *
 * INPUTS
 *		fileWriteHandle		File write Handle
 *		fileLength			length to which to truncate
 *		fileSpec			full file specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file size set,
 *						failure status if not
 *
 ******************************************************************************/

static META_STATUS truncateWriteFile	(FILE_HANDLE				fileWriteHandle,
										 META_FILE_OFF				fileLength,
										 DIRECTORY_PATH				fileSpec)
{
	XTVFSSTATUS					fsStatus;
	META_HEX64					hex64Buffer;
#ifndef XTVFS_64
	XLONG						tmpHigh;
	long						setSize;
#endif

	/*
	  Set the file length, returning error status on failure.
	 */
#ifdef XTVFS_64
	if (XTVFS_SetSize(fileWriteHandle, &fileLength) != XTVFS_SUCCEED)
#else
	XI64GetLong(&fileLength, &tmpHigh, (XULONG *) &setSize);
	if ((tmpHigh != 0) || (setSize < 0))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "truncateWriteFile(%s): Requested size %s too long!",
					  fileSpec,
					  MetaUtlXi64ToHex(fileLength, hex64Buffer));
		return(META_FAIL_OUT_OF_FILE_RANGE);
	}
	if (XTVFS_SetSize(fileWriteHandle, setSize) != XTVFS_SUCCEED)
#endif
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "truncateWriteFile(%s): XTVFS_SetSize to %s failed, XTVFS_GetLastError() = 0x%08x!",
					  fileSpec,
					  MetaUtlXi64ToHex(fileLength, hex64Buffer),
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	MetaUtlPrintf(moduleDebug, "truncateWriteFile(%s): Size now %s.",
				  fileSpec,
				  MetaUtlXi64ToHex(fileLength, hex64Buffer));

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * divideWriteFile -- divide file open for writing
 *
 * This function splits a file in two, using an XTVFS function.
 *
 * INPUTS
 *		sourceWriteHandle	File write Handle
 *		sourceSpec          The file to copy from
 *		destSpec            The file to copy to
 *		requestSourceCut	requested cut point
 *		pActualSourceCut	actual cut point according to cluster boundary
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file size set,
 *						failure status if not
 *
 ******************************************************************************/

static META_STATUS divideWriteFile	(FILE_HANDLE				sourceWriteHandle,
									 DIRECTORY_PATH				sourceSpec,
									 DIRECTORY_PATH				destSpec,
									 META_FILE_OFF				requestSourceCut,
									 META_FILE_OFF			   *pActualSourceCut)
{
	XTVFSSTATUS					fsStatus;
	XTVFSFileStatus				fileInfo;
	XI64						clusterSize64;
	XULONG						cutSector;
	XLONG						tmpHigh;
	META_HEX64					hex64Buffer;

	/*
	  Get the source file statistics and check that the cluster size is valid,
	  returning error status on failure.
	 */
	if (XTVFS_stat(sourceSpec, &fileInfo) != XTVFS_SUCCEED)
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "divideWriteFile: XTVFS_stat %s failed, XTVFS_GetLastError() = 0x%08x!",
					  sourceSpec,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}
	if (fileInfo.st_blksize <= 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "divideWriteFile: %s cluster = 0x%08x!",
					  sourceSpec,
					  fileInfo.st_blksize);
		return(META_FAIL_FILE_SYSTEM);
	}

	/*
	  Round the Divide Point down to a cluster boundary, where we'll actually
	  Divide, and return that value.
	 */
	XI64SetLong(&clusterSize64, 0, (XULONG) fileInfo.st_blksize);
	XI64Div(&requestSourceCut, &requestSourceCut, &clusterSize64);
	XI64Mul(&requestSourceCut, &requestSourceCut, &clusterSize64);
	*pActualSourceCut = requestSourceCut;

	/*
	  If the Divide Point is within the first cluster, just return.
	 */
	if (XI64Equal0(&requestSourceCut))
	{
		MetaUtlPrintf(moduleDebug, "divideWriteFile: %s cluster 0x%08x, so no cut.",
					  sourceSpec,
					  fileInfo.st_blksize);
		return(META_SUCCESS);
	}

	/*
	  If the Divide Point is beyond the first cluster, convert it to a disk
	  sector offset and Divide!.
	 */
	MetaUtlPrintf(moduleDebug, "divideWriteFile: %s clst 0x%08x, cut %s.",
				  sourceSpec,
				  fileInfo.st_blksize,
				  MetaUtlXi64ToHex(requestSourceCut, hex64Buffer));
	XI64ShiftR(&requestSourceCut, &requestSourceCut, 9);
	XI64GetLong(&requestSourceCut, &tmpHigh, &cutSector);
	if (tmpHigh != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "cutSector: Invalid sector count %s!",
					  MetaUtlXi64ToHex(requestSourceCut, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}
	if (XTVFS_FileDivide(sourceWriteHandle, cutSector, destSpec) != XTVFS_SUCCEED)
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "divideWriteFile: XTVFS_FileDivide %s -> %s failed, XTVFS_GetLastError() = 0x%08x!",
					  sourceSpec,
					  destSpec,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * deleteFile -- delete a file
 *
 * This function deletes a file, if it exists.  If XTVFS returns a valid
 * "file not found", the function returns the appropriate status, but does not
 * print an error message.
 *
 * INPUTS
 *		fileSpec			full file specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file deleted,
 *						META_FAIL_FILE_NOT_FOUND if file doesn't exist
 *						other failure status if error occurred
 *
 ******************************************************************************/

static META_STATUS deleteFile	(DIRECTORY_PATH				fileSpec)
{
	XTVFSSTATUS				fsStatus;

	if (XTVFS_Delete(fileSpec) != XTVFS_SUCCEED)
	{
		fsStatus = XTVFS_GetLastError();
		if (fsStatus == XTVFS_E_NOENT)
		{
			return(META_FAIL_FILE_NOT_FOUND);
		}
		else
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil deleteFile: File %s failed, XTVFS_GetLastError() = 0x%08x!",
						  fileSpec,
						  fsStatus);
#if 0
			return(META_FAIL_FILE_SYSTEM);
#else
			/*
			  Because of XTVFS bug, error may be "file not found" even though
			  XTVFS_GetLastError returned something different.  As per decision
			  by Moshe Shlissel (27-08-02), assume "file not found".
			 */
			return(META_FAIL_FILE_NOT_FOUND);
#endif
		}
	}

	MetaUtlPrintf(moduleDebug, "meta_fil deleteFile: Deleted %s.",
				  fileSpec);
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * renameFile -- delete a file
 *
 * This function renames a file.
 *
 * INPUTS
 *		oldSpec				old file specification
 *		newSpec				new file specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file renamed,
 *						failure status if error occurred
 *
 ******************************************************************************/

static META_STATUS renameFile	(DIRECTORY_PATH				oldSpec,
								 DIRECTORY_PATH				newSpec)
{
	XTVFSSTATUS				fsStatus;

	if (XTVFS_Rename(oldSpec, newSpec) != XTVFS_SUCCEED)
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil renameFile(%s -> %s): Failed, XTVFS_GetLastError() = 0x%08x!",
					  oldSpec,
					  newSpec,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	MetaUtlPrintf(moduleDebug, "meta_fil renameFile: Renamed %s -> %s.",
				  oldSpec,
				  newSpec);
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * writeFile -- write to file
 *
 * This function writes contiguous data to a file from a user-supplied buffer.
 *
 * INPUTS
 *		fileWriteHandle		File write Handle
 *		fileSpec			full file specification, for messages
 *		pData				buffer from which to write the data
 *		dataLength			number of bytes to write
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data written,
 *						failure status if not
 *
 ******************************************************************************/

static META_STATUS writeFile	(FILE_HANDLE				fileWriteHandle,
								 DIRECTORY_PATH				fileSpec,
								 const void				   *pData,
								 META_FILE_RW_LENGTH		dataLength)
{
	XTVFSSTATUS					fsStatus;

	if (XTVFS_Write(fileWriteHandle, (char *) pData, (int) dataLength, (XTVFS_Trans) (-1)) == 0xFFFF)
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "writeFile: XTVFS_Write 0x%04x bytes to %s failed, XTVFS_GetLastError() = 0x%08x!",
					  dataLength,
					  fileSpec,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	return(META_SUCCESS);
}
#endif


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * readFile -- read from file
 *
 * This function reads contiguous data from a file into a user-supplied buffer.
 *
 * INPUTS
 *		fileHandle			File Handle
 *		fileSpec			full file specification, for messages
 *		pData				buffer into which to read the data
 *		requestedLength		(maximum) number of bytes to read
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data read,
 *						failure status if not
 *		pActualLength		-> number of bytes actually read, if META_SUCCESS;
 *							if NULL, META_SUCCESS returned only if
 *							requestedLength bytes read
 *
 ******************************************************************************/

static META_STATUS readFile	(FILE_HANDLE				fileHandle,
							 DIRECTORY_PATH				fileSpec,
							 void					   *pData,
							 META_FILE_RW_LENGTH		requestedLength,
							 META_FILE_RW_LENGTH	   *pActualLength)
{
	XTVFSSTATUS					fsStatus;
	int							bytesRead;

	/*
	  Read the data.
	 */
	bytesRead = XTVFS_Read(fileHandle, (char *) pData, (int) requestedLength);
	if (bytesRead == 0xFFFF)
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "readFile: XTVFS_Read 0x%04x from %s failed, XTVFS_GetLastError() = 0x%08x!",
					  requestedLength,
					  fileSpec,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	/*
	  If we were expecting to read the maximum, return an error if we didn't.
	 */
	if (pActualLength == NULL)
	{
		if (bytesRead < (int) requestedLength)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "readFile: only 0x%04x/0x%04x from %s!",
					  bytesRead,
					  requestedLength,
					  fileSpec);
			return(META_FAIL_OUT_OF_FILE_RANGE);
		}
	}

	/*
	  Otherwise, just return the amount read.
	 */
	else
	{
		*pActualLength = (META_FILE_RW_LENGTH) bytesRead;
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * seekFile -- seeks within a file
 *
 * This function sets a specified position within a specified file, for
 * subsequent reading or writing.
 *
 * INPUTS
 *		fileHandle			File Handle
 *		fileOffset			position within the file,
 *							or META_MAX_FILE_OFF for end of file
 *		fileSpec			file name, for use in debug messages
 *
 * OUTPUTS
 *		returns			META_SUCCESS if seek succeeded,
 *						failure status if not
 *
 ******************************************************************************/

static META_STATUS seekFile	(FILE_HANDLE			fileHandle,
							 META_FILE_OFF			fileOffset,
							 DIRECTORY_PATH			fileSpec)
{
	XTVFSSTATUS				fsStatus;
	int						seekOrigin;
	META_HEX64				hex64Buffer;
#ifdef XTVFS_64
	XI64					newOffset;
#else
	XLONG					tmpHigh;
	XULONG					seekOffset;
#endif

	/*
	  First convert fileOffset to origin and relative offset.
	 */
	if (MetaUtlTestInvalidUI64(&fileOffset))
	{
		seekOrigin	= XFS_SEEK_MODE_END;
		XI64SetLong(&fileOffset, 0, 0);
	}
	else
	{
		seekOrigin	= XFS_SEEK_MODE_SET;
	}

	/*
	  Go to the requested position in the file, returning failure on error.
	 */
#ifdef XTVFS_64
	if (XTVFS_Seek(fileHandle, &fileOffset, seekOrigin, &newOffset) != XTVFS_SUCCEED)
#else
	XI64GetLong(&fileOffset, &tmpHigh, &seekOffset);
	if (tmpHigh != 0) 
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "seekFile: Can't seek to %s in %s!",
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  fileSpec);
		return(META_FAIL_OUT_OF_FILE_RANGE);
	}
	if (XTVFS_Seek(fileHandle, (long) seekOffset, seekOrigin) == -1)
#endif
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "seekFile: XTVFS_Seek to %s(%u) of file %s failed, XTVFS_GetLastError() = 0x%08x!",
	                  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
	   				  seekOrigin,
					  fileSpec,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getFilePlayHandleSpec -- get File Play Handles and Spec
 *
 * This function returns a pointer to the File Play Handles for a Context file and
 * also its file spec, after checking that the parameters are valid.
 *
 * If the specified file type never exists and File Handles were *not*
 * requested, the function returns META_FAIL_FILE_NOT_FOUND without printing an
 * error message.  For any other error, it returns an error status and prints a
 * message.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if information is returned,
 *						META_FAIL_FILE_NOT_FOUND if file never exists and
 *							handles were not requested,
 *						other failure status otherwise
 *		ppFileHandles		if not NULL, -> File Handles
 *		fileSpec			if not NULL, file name
 *
 ******************************************************************************/

static META_STATUS getFilePlayHandleSpec	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextFile,
											 FILE_HANDLE			  **ppFileReadHandle,
											 DIRECTORY_PATH				fileSpec)
{
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT     *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	FILE_HANDLE			  **ppTempFileHandle;

	/*
	  Get the Play Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle,	&playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the file spec, the returned value (if at all) of ppTempFileHandle is not used.
	  It is sent so the returned status will be the correct one.
     */
	ppTempFileHandle = ppFileReadHandle;
	if ((metaStatus = getFileMasterHandleSpec(playConInfo.masterConHandle,
											   contextFile,
											   ppTempFileHandle,
											   fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Return a pointer to the appropriate Handles, if requested.
	 */
	if (ppFileReadHandle != NULL)
	{
		*ppFileReadHandle = &pPlayContext->fileReadHandles[contextFile];
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getFileMasterHandleSpec -- get File Master Handles and Spec
 *
 * This function returns a pointer to the File Master Handles for a Context file and
 * also its file spec, after checking that the parameters are valid.
 *
 * If the specified file type never exists and File Handles were *not*
 * requested, the function returns META_FAIL_FILE_NOT_FOUND without printing an
 * error message.  For any other error, it returns an error status and prints a
 * message.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns				META_SUCCESS if information is returned,
 *							META_FAIL_FILE_NOT_FOUND if file never exists and
 *							handles were not requested,
 *							other failure status otherwise
 *		ppFileWriteHandles	if not NULL, -> File Write Handles
 *		fileSpec			if not NULL, file name
 *
 ******************************************************************************/

static META_STATUS getFileMasterHandleSpec	(META_CONTEXT				masterConHandle,
											 META_CONTEXT_FILE			contextFile,
											 FILE_HANDLE			  **ppFileWriteHandle,
											 DIRECTORY_PATH				fileSpec)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	char				    fileType[FILE_TYPE_LENGTH+1];

	/*
	  Get the Master Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	memset(fileType, 0, FILE_TYPE_LENGTH+1);

	/*
	  Get the file type
	 */
	if ((metaStatus = getFileType(contextFile, ppFileWriteHandle, pMasterContext->dirPath, fileType)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Generate the file spec, if requested.  Take the Context's directory,
	  including the file name, and concatenate the Context File's type.
	 */
	if (fileSpec != NULL)
	{
		strcpy(fileSpec, pMasterContext->dirPath);
		strcat(fileSpec, fileType);
	}

	/*
	  Return a pointer to the appropriate Handles, if requested.
	 */
	if (ppFileWriteHandle != NULL)
	{
		*ppFileWriteHandle = &pMasterContext->fileWriteHandles[contextFile];
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getFileType -- get the File's type
 *
 * If the specified file type never exists and File Handle were *not*
 * requested, the function returns META_FAIL_FILE_NOT_FOUND without printing an
 * error message.  For any other error, it returns an error status and prints a
 * message.
 *
 *
 * INPUTS
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if information is returned,
 *						META_FAIL_FILE_NOT_FOUND if file never exists and
 *							handles were not requested,
 *						other failure status otherwise
 *		fileType		if not NULL, the file type
 *
 ******************************************************************************/

static META_STATUS getFileType	(META_CONTEXT_FILE		contextFile,
								 FILE_HANDLE		  **ppFileHandle,
								 char				   *dirPath,
								 char				    fileType[])
{
	/*
	  Get the type string, which must be <= FILE_TYPE_LENGTH characters, or
	  return error if the type is invalid.
	 */
	switch (contextFile)
	{
		case META_BUFFER_FILE_NUM(META_INDEX_FILE,1):
			strcpy(fileType, ".xmi");
			break;
		case META_BUFFER_FILE_NUM(META_INDEX_FILE,0):
			strcpy(fileType, ".xmj");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES_FILE,1):
			strcpy(fileType, ".xmv");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES_FILE,0):
			strcpy(fileType, ".xmw");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES2_FILE,1):
			strcpy(fileType, ".xmx");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES2_FILE,0):
			strcpy(fileType, ".xmy");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS_FILE,1):
			strcpy(fileType, ".xma");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS_FILE,0):
			strcpy(fileType, ".xmb");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS2_FILE,1):
			strcpy(fileType, ".xmf");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS2_FILE,0):
			strcpy(fileType, ".xmg");
			break;
		case META_BUFFER_FILE_NUM(META_DESC_FILE,1):
			strcpy(fileType, ".xmd");
			break;
		/*
		  Files of the following types are never created.
		 */
		case META_BUFFER_FILE_NUM(META_DESC_FILE,0):
			/*
			  When the handles are not asked the return status is 
			  META_FAIL_FILE_NOT_FOUND.
			  This status is not treated as an error, see openOldFiles in meta_buf.c
			  which calls MetaGetFileLength.
			 */
			if (ppFileHandle == NULL)
			{
				return(META_FAIL_FILE_NOT_FOUND);
			}
		default:
			MetaUtlPrintf(META_MESSAGE_ERROR, "getFileType: Invalid file %u for %s!",
						  contextFile,
						  dirPath);
			return(META_FAIL_INVALID_BUFFER_TYPE);
	}
	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * initMasterContext -- initialize a Master Context and return a pointer
 *
 * This function initializes a Context Descriptor, returning a pointer to it.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		dirPath				path of the stream file, or a directory that will
 *							contain the stream and Metadata files
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppMasterContext	-> Master Context Descriptor if successful
 *						The fields masterConHandle and dirPath are initialized.
 *
 ******************************************************************************/

static META_STATUS initMasterContext	(META_CONTEXT			masterConHandle,
										 char				   *dirPath,
										 FILES_MASTER_CONTEXT **ppMasterContext)
{
	META_STATUS				metaStatus;
	XTVFSSTATUS				fsStatus;
	FILES_MASTER_CONTEXT   *pMstrContext;
	FILE_HANDLE			   *pFileWriteHandle;
	META_CONTEXT_OFF		contextOff;
	Nboolean				isDirectory;
	unsigned int			maxLength;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil initMasterContext: MetaUtlGetMasterContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it's already in use.
	 */
	pMstrContext = &FilesMasterCon[contextOff];
	if (pMstrContext->masterConHandle != META_NULL_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil initMasterContext(con=%x): Descriptor used for Context %u!",
					  masterConHandle,
					  pMstrContext->masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

#ifdef META_BUILD_HN_CLIENT
	isDirectory = 0;
#else
	/*
	  Make sure that the file exists, and check whether or not it's a directory.
	 */
	if (XFS_IsDir(dirPath, &isDirectory) != XTVFS_SUCCEED)
	{
		fsStatus = XTVFS_GetLastError();
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil initMasterContext: XFS_IsDir %s failed, XTVFS_GetLastError() = 0x%08x!",
					  dirPath,
					  fsStatus);
		return(META_FAIL_FILE_SYSTEM);
	}

	/*
	  Check whether the path is too long.  We'll need room for the file type,
	  and also the file name if we've got a directory.
	 */
	maxLength = sizeof(DIRECTORY_PATH);
	if (isDirectory)
	{
		maxLength -= strlen(fileName);
	}
	if ((strlen(dirPath) + FILE_TYPE_LENGTH) >= maxLength)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil initMasterContext: File name %s too long!",
					  dirPath);
		return(META_FAIL_NAME_TOO_LONG);
	}

#endif
	/*
	  All of the parameters are OK, so now we can initialize the Descriptor.
	  First copy the path to the Context Descriptor, appending the file name if
	  we've got a directory.
	 */
	strcpy(pMstrContext->dirPath, dirPath);
	if (isDirectory)
	{
		strcat(pMstrContext->dirPath, fileName);
	}

	/*
	  Now set the Context Handle and initialize the file handles.
	 */
	pMstrContext->masterConHandle	= masterConHandle;
	for (pFileWriteHandle = &pMstrContext->fileWriteHandles[0];
		 pFileWriteHandle < &pMstrContext->fileWriteHandles[META_NUM_CONTEXT_FILES];
		 pFileWriteHandle++)
	{
		(*pFileWriteHandle)	= NULL_FILE_HANDLE;
	}

	*ppMasterContext = pMstrContext;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * initPlayContext -- initialize a Play Context and return a pointer
 *
 * This function initializes a Context Descriptor, returning a pointer to it.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppPlayContext		-> Play Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS initPlayContext		(META_CONTEXT			playConHandle,
										 FILES_PLAY_CONTEXT	  **ppPlayContext)
{
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT	   *pPlayContext;
	FILE_HANDLE			   *pFileReadHandle;
	META_CONTEXT_OFF		contextOff;
	
	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil initPlayContext: MetaUtlGetPlayContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it's already in use.
	 */
	pPlayContext = &FilesPlayCon[contextOff];
	if (pPlayContext->playConHandle != META_NULL_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil initPlayContext(con=%x): Descriptor used for Context %u!",
					  playConHandle,
					  pPlayContext->playConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  Now set the Context Handle and initialize the file handles.
	 */
	pPlayContext->playConHandle		= playConHandle;
	for (pFileReadHandle = &pPlayContext->fileReadHandles[0];
		 pFileReadHandle < &pPlayContext->fileReadHandles[META_NUM_CONTEXT_FILES];
		 pFileReadHandle++)
	{
		(*pFileReadHandle)	= NULL_FILE_HANDLE;
	}

	*ppPlayContext = pPlayContext;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getMasterContext -- get pointer to a Master Context
 *
 * This function returns a pointer to an active Master Context Descriptor.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppMasterContext		-> Master Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 FILES_MASTER_CONTEXT	  **ppMasterContext)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil getMasterContext: MetaUtlGetMasterContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it isn't for this Context.
	 */
	pMasterContext = &FilesMasterCon[contextOff];
	if (pMasterContext->masterConHandle != masterConHandle)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil getMasterContext(con=%x): Descriptor used for Context %u!",
					  masterConHandle,
					  pMasterContext->masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	*ppMasterContext = pMasterContext;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getPlayContext -- get pointer to a Play Context
 *
 * This function returns a pointer to an active Play Context Descriptor.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppPlayContext		-> Play Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 FILES_PLAY_CONTEXT		  **ppPlayContext)
{
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT	   *pPlayContext;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil getPlayContext: MetaUtlGetPlayContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it isn't for this Context.
	 */
	pPlayContext = &FilesPlayCon[contextOff];
	if (pPlayContext->playConHandle != playConHandle)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_fil getPlayContext(con=%x): Descriptor used for Context %u!",
					  playConHandle,
					  pPlayContext->playConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	*ppPlayContext = pPlayContext;
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaFilRecordContextStat -- print information about the Record Context's files
 *
 * This function shows the current status of the Context's files.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 * INPUTS
 *		masterConHandle		Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaFilRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	FILE_HANDLE	    	   *pFileWriteHandle;
	char				   *fileName;
	META_CONTEXT_FILE		contextBuffer;
	MASTER_CONTEXT_INFO	    masterConInfo;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Get the Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "Master Context %x Minimal Play context %x path <%s>",
				  masterConHandle,
				  masterConInfo.playConHandle,
				  pMasterContext->dirPath);
	for (contextBuffer = 0; contextBuffer < META_NUM_CONTEXT_BUFFERS; contextBuffer++)
	{
		switch (contextBuffer)
		{
		case META_ASSIGNMENTS_FILE:
			fileName = " Assignments";
			break;
		case META_ASSIGNMENTS2_FILE:
			fileName = "Assignments2";
			break;
		case META_VALUES_FILE:
			fileName = "      Values";
			break;
		case META_VALUES2_FILE:
			fileName = "     Values2";
			break;
		case META_INDEX_FILE:
			fileName = "       Index";
			break;
		case META_DESC_FILE:
			fileName = " Descriptors";
			break;
		default:
			fileName = "???";
			break;
		}
		pFileWriteHandle = &pMasterContext->fileWriteHandles[META_BUFFER_FILE_NUM(contextBuffer,1)];
		MetaUtlPrintf(moduleDebug,          "    %s Primary: Write %s",
					  fileName,
					  ((*pFileWriteHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
		pFileWriteHandle = &pMasterContext->fileWriteHandles[META_BUFFER_FILE_NUM(contextBuffer,0)];
		MetaUtlPrintf(moduleDebug, "               Secondary: Write %s",
					  ((*pFileWriteHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
	}

	/*
	  Printing the play context of the master context (MPB)
     */
	MetaFilPlayContextStat(masterConInfo.playConHandle, fullStat);

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaFilPlayContextStat -- print information about the Play Context's files
 *
 * This function shows the current status of the Context's files.
 *
 * INPUTS
 *		playConHandle		Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaFilPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT     *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	FILES_MASTER_CONTEXT   *pMasterContext;
	FILE_HANDLE	    	   *pFileReadHandle;
	char				   *fileName;
	META_CONTEXT_FILE		contextBuffer;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Get the Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle,	&playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Master Context, returning failure if the Handle is not valid.
	 */
	if ((metaStatus = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "Play Context %x Master Context %x path <%s>",
				  playConHandle,
				  playConInfo.masterConHandle,
				  pMasterContext->dirPath);
	for (contextBuffer = 0; contextBuffer < META_NUM_CONTEXT_BUFFERS; contextBuffer++)
	{
		switch (contextBuffer)
		{
		case META_ASSIGNMENTS_FILE:
			fileName = " Assignments";
			break;
		case META_ASSIGNMENTS2_FILE:
			fileName = "Assignments2";
			break;
		case META_VALUES_FILE:
			fileName = "      Values";
			break;
		case META_VALUES2_FILE:
			fileName = "     Values2";
			break;
		case META_INDEX_FILE:
			fileName = "       Index";
			break;
		case META_DESC_FILE:
			fileName = " Descriptors";
			break;
		default:
			fileName = "???";
			break;
		}
		pFileReadHandle = &pPlayContext->fileReadHandles[META_BUFFER_FILE_NUM(contextBuffer,1)];
		MetaUtlPrintf(moduleDebug,          "    %s Primary: Read %s",
					  fileName,
					  ((*pFileReadHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
		pFileReadHandle = &pPlayContext->fileReadHandles[META_BUFFER_FILE_NUM(contextBuffer,0)];
		MetaUtlPrintf(moduleDebug, "               Secondary: Read %s",
					  ((*pFileReadHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
	}

	return(META_SUCCESS);
}
